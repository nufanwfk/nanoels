// The motion of straight threads. A cut is: get up to speed, get onto the thread, cut to its
// end and get X out. Then Z goes back with X clear, and the next cut goes the same way.
//
// DIAMOND makes the same cut, but cuts the other hand on the way back, with the spindle still
// turning the same way, so that the two hands cross. Once X is out, Z goes the rest of the way
// to its stop on its own if that is faster. It needs the full lead-in and a length.
//
// Z 0 is where the thread starts, and X starts to back out at its length. The X start stop
// is the surface of the work, so between cuts X backs out past it by the safe distance.
// No other move goes past a stop. Z speeds up between the start stop and the thread, and slows
// down between the thread and the other stop. The tool can be at depth in both places.
// There may be a shoulder at either stop, so it never counts on X being out.
//
// With enough lead-in X goes in part way first, and fully once Z is on the thread. With less,
// X is fully in before Z sets off. With less room at the end Z brakes harder there. Without a
// length it cuts from Z 0 to the end stop.
//
// It doesn't cut a thread that would be off pitch: the lead-in must be enough for Z to get up
// to speed and onto the thread. If it isn't, the spindle has to be slower.
//
// With an infeed angle, the leading edge of the tool does most of the cutting, see
// threadInfeedShift().
//
// A cut starts when the spindle speed has been steady for a turn. If the speed changes on
// the way so that Z can't get onto the thread in time, X backs out while it can still be
// clear before the work, and the cut starts again.
//
// Stop backs X out first too, see stopThreadCut(). Pressed again, it stops everything at once.
//
// Tapered threads are still in modeTurn(). Moves are only made through axis_motion.h.
#pragma once
#include "axis_motion.h"

String printDeciMicrons(long deciMicrons, int precisionPointsMax);
long stepsToDu(Axis* a, long steps);
long getNumpadResult();
int getApproxRpm();
void setIsOnFromLoop(bool on);
void beep();

const double THREAD_LAUNCH_DEPTH = 0.5;        // Part of the pass depth that X goes to before the cut.
const double THREAD_TOLERANCE_DU = 127;        // 0.0005" either side of the thread to go in, twice that in the cut.
const double THREAD_USABLE_ACCELERATION = 0.8; // Keep the rest for following the spindle.
const int THREAD_START_TRIES = 5;              // For one cut, if Z isn't on the thread in time.
const double THREAD_STEADY = 0.025;            // Speed range over the last turn to call it steady.
const unsigned long THREAD_STEADY_WAIT_US = 3000000; // Then go anyway, for lathes that never are.
const int THREAD_HAND_RPM = 30;                // Slower than this may be by hand, so how far off Z is doesn't matter.

const unsigned long THREAD_HAND_WAIT_US = 1500000; // As slow as that for this long to be by hand.

enum CutStep { CUT_CLEAR_X, CUT_GO_TO_START, CUT_LINE_UP, CUT_LAUNCH, CUT_FOLLOW, CUT_ABORT, CUT_GO_BACK, CUT_FINISH };

// Positions are in steps that don't change when an axis is zeroed, see fixedPos().
struct ThreadCut {
  CutStep step;
  bool bothHands;            // DIAMOND.
  bool returning;            // Cutting the second hand, back towards Z 0.
  int direction;             // Of the first hand, 1 is left.
  double lead;               // Steps per turn.
  bool hasLength;            // Otherwise it ends at the stop.
  long threadStart, threadEnd;
  long stopStart, stopEnd;   // Z stops beyond the start and the end of the thread.
  long xStart, xFull;        // The surface of the work and full depth.
  long xClear;               // Backed out from the surface.
  // This cut. Travel is in steps from where Z sets off.
  long launch, depth;
  long commit, cutStart, cutEnd, end;
  bool xFirst;               // X is fully in before Z sets off.
  bool byHand;               // Slower than THREAD_HAND_RPM since Z set off.
  bool committed, ended, xIn, xOut;
  bool leaving;              // DIAMOND: X is out and Z has left the thread for its stop.
  bool slowed;
  bool joined;               // Z has been on the thread in this run-up.
  bool checked;              // Past the last place to back X out before the work.
  unsigned long waitSince;   // For a steady speed, in micros(). 0 is not waiting.
  int tries;                 // Missed starts of this cut.
  bool tryAgain;
  bool stopping;             // Stop was pressed.
};
ThreadCut threadCut;
long threadLength = 0;             // Steps, from setup. 0 is up to the end stop.
long threadPromptPos = 0;          // Where Z was when setup asked for the length, see fixedPos().
const char* threadNote = nullptr;  // Why it refused, waits or stopped.
long threadNotePos = 0;            // Where Z was then.

bool isThreadCutMode() {
  return mode == MODE_DIAMOND || (mode == MODE_THREAD && coneRatio == 0);
}

bool isThreadCutRunning() {
  return isOn && isThreadCutMode();
}

long fixedPos(const Axis* a, long pos) {
  return a->posGlobal - a->motorPos + pos;
}

long posFromFixed(const Axis* a, long fixed) {
  return fixed - (a->posGlobal - a->motorPos);
}

// Set by the keyboard thread, for loop() to act on.
volatile bool threadStopFlag = false;
volatile bool threadStopReleased = false;
volatile unsigned long threadStopMillis = 0;

// Stop was pressed. False if everything has to stop at once: no thread is being cut, or
// it is the second press. A key that is held down repeats, which isn't a second press.
bool requestThreadStop() {
  if (!isThreadCutRunning()) return false;
  if (threadStopFlag && (threadStopReleased || millis() - threadStopMillis > 1000)) return false;
  if (!threadStopFlag) threadStopReleased = false;
  threadStopMillis = millis();
  threadStopFlag = true;
  return true;
}

void setThreadNote(const char* note) {
  if (threadNote == note) return;
  threadNote = note;
  threadNotePos = fixedPos(&z, z.pos);
  lcdHashLine3 = LCD_HASH_INITIAL;
}

bool threadRefuse(const char* note) {
  setThreadNote(note);
  beepFlag = true;
  return false;
}

// ------------------------------------------------------------------ spindle speed

// Over the last whole turn, so that small speed changes within a turn average out.
const int THREAD_TURN_PARTS = 16;
long threadTurnCount[THREAD_TURN_PARTS + 1];
unsigned long threadTurnUs[THREAD_TURN_PARTS + 1];
int threadTurnSamples = 0; // The newest is at (samples - 1) % size.
long threadCount = 0;
int threadAngle = 0;
long threadPeak = 0;         // The highest count, to notice when it turns backwards.
bool threadWentBack = false; // The spindle turned backwards, and Z isn't on the thread again yet.
int threadForwardParts = 0;  // Parts of a turn forwards since then.
// While it is turned by hand, with pauses. Fast is above THREAD_HAND_RPM.
unsigned long threadFastUs = 0; // Last time that it was fast, or that the operation started.
int threadHandParts = 0;        // Parts of a turn forwards since then.
double threadHandRate = 0;      // The fastest of them, in counts per second.

void watchThreadSpindle() {
  const int size = THREAD_TURN_PARTS + 1;
  int delta = spindlePosGlobal - threadAngle;
  if (delta > ENCODER_STEPS_INT / 2) delta -= ENCODER_STEPS_INT;
  if (delta < -ENCODER_STEPS_INT / 2) delta += ENCODER_STEPS_INT;
  threadAngle = spindlePosGlobal;
  threadCount += delta;
  if (threadCount > threadPeak) {
    threadPeak = threadCount;
  } else if (threadCount < threadPeak - ENCODER_BACKLASH) { // More than jitter.
    threadPeak = threadCount;
    threadTurnSamples = 0;
    threadWentBack = true;
    threadForwardParts = 0;
  }
  if (threadTurnSamples > 0) {
    long since = threadCount - threadTurnCount[(threadTurnSamples - 1) % size];
    if (since < ENCODER_STEPS_INT / THREAD_TURN_PARTS) {
      return;
    } else {
      double rate = since * 1000000.0 / max(1UL, (unsigned long)(micros() - threadTurnUs[(threadTurnSamples - 1) % size]));
      if (rate * 60 / ENCODER_STEPS_INT >= THREAD_HAND_RPM) {
        threadFastUs = micros();
        threadHandParts = 0;
        threadHandRate = 0;
      } else {
        threadHandParts = min(threadHandParts + 1, 1000);
        threadHandRate = max(threadHandRate, rate);
      }
      threadForwardParts = min(threadForwardParts + 1, 1000);
    }
  }
  threadTurnCount[threadTurnSamples % size] = threadCount;
  threadTurnUs[threadTurnSamples % size] = micros();
  if (++threadTurnSamples >= 2 * size) threadTurnSamples -= size;
}

// Encoder counts per second, 0 if it hasn't turned forward for a whole turn.
double threadSpindleRate() {
  const int size = THREAD_TURN_PARTS + 1;
  if (threadTurnSamples < size) return 0;
  int first = threadTurnSamples % size, last = (threadTurnSamples - 1) % size;
  unsigned long us = threadTurnUs[last] - threadTurnUs[first];
  // Stopped or stopping.
  if (us == 0 || micros() - threadTurnUs[last] > us / 4) return 0;
  return (threadTurnCount[last] - threadTurnCount[first]) * 1000000.0 / us;
}

// Over the last parts of a turn. Follows a change sooner, but is less smooth.
double threadRecentRate(int parts, int ago = 0) {
  const int size = THREAD_TURN_PARTS + 1;
  if (threadTurnSamples < size) return 0;
  int last = (threadTurnSamples - 1 - ago) % size, first = (threadTurnSamples - 1 - ago - parts) % size;
  unsigned long us = threadTurnUs[last] - threadTurnUs[first];
  return us == 0 ? 0 : (threadTurnCount[last] - threadTurnCount[first]) * 1000000.0 / us;
}

// Compares the eighths of the last turn.
bool isThreadSpindleSteady() {
  double low = INFINITY, high = 0;
  for (int ago = 0; ago < THREAD_TURN_PARTS; ago += 2) {
    double rate = threadRecentRate(2, ago);
    low = min(low, rate);
    high = max(high, rate);
  }
  // At high speeds the time of a reading matters too, to about 0.2 ms.
  return low > 0 && high - low <= low * (THREAD_STEADY + 0.0004 * low * 8 / ENCODER_STEPS_INT);
}

// ------------------------------------------------------------------ room needed

long threadBackOut() {
  return ceil(SAFE_DISTANCE_DU * x.motorSteps / x.screwPitch);
}

double threadLead() {
  return fabs(double(dupr)) * starts * z.motorSteps / z.screwPitch;
}

double threadMoveSeconds(const Axis* a, double steps) {
  double acceleration = THREAD_USABLE_ACCELERATION * a->acceleration;
  double start = a->speedStart;
  double top = min(double(a->speedManualMove), sqrt(start * start + steps * acceleration));
  if (top <= start) return steps / start;
  double ramps = (top * top - start * start) / acceleration;
  return 2 * (top - start) / acceleration + max(0.0, steps - ramps) / top;
}

// Z steps before the thread where X must start going in to be ready in time. It
// also has to be able to back out from there instead. Feed is in Z steps per second.
double threadCommitRoom(double feed, double xSteps) {
  double part = xSteps * max(THREAD_LAUNCH_DEPTH, 1 - THREAD_LAUNCH_DEPTH);
  return feed * (1.1 * threadMoveSeconds(&x, part + x.backlashSteps) + 0.027) + 2;
}

double threadRampSteps(double feed) {
  double start = z.speedStart;
  return max(0.0, feed * feed - start * start) / (2 * THREAD_USABLE_ACCELERATION * z.acceleration);
}

// To get up to speed and onto the thread.
double threadRunUp(double feed) {
  return threadRampSteps(feed) + 0.108 * feed;
}

// The same, and then for X to go in.
double threadLeadIn(double feed, double xSteps) {
  return threadRunUp(feed) + threadCommitRoom(feed, xSteps) + 4;
}

// How far Z still goes at this speed until X, this deep in the work, is out of it.
// Both start at once, and Z slows down meanwhile.
double threadClearTravel(double speed, double xDeep) {
  if (xDeep <= 0) return 0;
  double xAcceleration = THREAD_USABLE_ACCELERATION * x.acceleration, xBeyond = threadBackOut();
  double xSeconds = threadMoveSeconds(&x, xDeep + xBeyond + x.backlashSteps);
  // The last part of the move is past the surface.
  xSeconds -= (sqrt(double(x.speedStart) * x.speedStart + 2 * xAcceleration * xBeyond) - x.speedStart) / xAcceleration;
  double seconds = 1.1 * xSeconds + 0.005, start = z.speedStart;
  double acceleration = THREAD_USABLE_ACCELERATION * z.acceleration;
  double travel = 0.022 * speed;
  if (speed <= start) return travel;
  if (speed - start <= acceleration * seconds) return travel + (speed * speed - start * start) / (2 * acceleration);
  return travel + speed * seconds - acceleration * seconds * seconds / 2;
}

// Lead-in with X fully in, from which a missed start can still back out before the work.
double threadSafeLeadIn(double feed, double xDeep) {
  return max(threadRunUp(1.1 * feed), threadRampSteps(feed) + threadClearTravel(feed, xDeep));
}

// Where Z will be on the thread, if it now moves at this speed this far behind it.
double threadJoinTravel(double travel, double speed, double error, double feed) {
  double acceleration = THREAD_USABLE_ACCELERATION * z.acceleration;
  double faster = speed - feed, top = z.speedManualMove - feed;
  double squared = acceleration * error + faster * faster / 2;
  if (squared <= 0) return travel + feed * max(0.0, -faster) / acceleration; // Only has to get up to speed.
  double most = sqrt(squared), seconds = (2 * most - faster) / acceleration;
  if (most > top) {
    if (top <= 0) return INFINITY;
    double gained = (2 * top * top - faster * faster) / (2 * acceleration);
    seconds = (2 * top - faster) / acceleration + max(0.0, error - gained) / top;
  }
  return travel + feed * seconds + error;
}

// To slow down at the acceleration setting.
double threadRunOut(double feed) {
  return threadRampSteps(feed) + 0.022 * feed + 4;
}

// How fast to slow down between the thread and the stop, with 10% in hand for the speed.
// 0 is the acceleration setting. INFINITY keeps up with the thread to the stop.
double threadEndBraking(double feed, double room) {
  if (room <= 0) return INFINITY; // The thread goes up to the stop.
  double start = z.speedStart;
  feed *= 1.1;
  if (feed <= start) return 0; // Can stop at once.
  if (threadRunOut(feed) <= room) return 0;
  room -= 0.022 * feed + 4;
  double braking = room > 0 ? (feed * feed - start * start) / (2 * THREAD_USABLE_ACCELERATION * room) : INFINITY;
  return braking * 0.008 > feed ? INFINITY : braking; // Over in 8 ms is as good as at once.
}

// Highest spindle speed that Z can follow, with 10% in hand.
int threadMaxFollowRpm(double lead) {
  return lead <= 0 ? 0 : min(100000.0, z.speedManualMove * 60 / 1.1 / lead);
}

// The same, and that there is room for. THREAD needs to be on the thread where it starts.
// DIAMOND also needs the room for X to go in, and to slow down, at both ends.
int threadMaxRpm(double startRoom, double endRoom, double lead, double xSteps) {
  int low = 0, high = threadMaxFollowRpm(lead);
  while (low < high) {
    int rpm = (low + high + 1) / 2;
    double feed = 1.1 * rpm * lead / 60;
    bool fits = mode == MODE_DIAMOND ? max(threadLeadIn(feed, xSteps), threadRunOut(feed)) <= min(startRoom, endRoom) : threadRunUp(feed) <= startRoom;
    if (fits) low = rpm;
    else high = rpm - 1;
  }
  return low;
}

// ------------------------------------------------------------------ setup

int threadDirection() {
  return dupr > 0 ? 1 : -1;
}

int threadLengthSetupIndex() {
  return mode == MODE_DIAMOND ? 3 : 4; // THREAD asks for the cone ratio first.
}

bool threadAsksLength() {
  return !isOn && isThreadCutMode() && setupIndex == threadLengthSetupIndex();
}

// From Z 0 to the tool, in the direction of the thread.
long threadJoggedLength() {
  return (z.pos + z.originPos) * threadDirection();
}

long threadTypedLength() {
  long du = getNumpadResult() * (measure == MEASURE_METRIC ? 10 : 254);
  return round(du * double(z.motorSteps) / z.screwPitch);
}

long threadStopStart() {
  return threadDirection() > 0 ? z.rightStop : z.leftStop;
}

long threadStopEnd() {
  return threadDirection() > 0 ? z.leftStop : z.rightStop;
}

// Room before and after the thread.
long threadStartRoom() {
  return (-z.originPos - threadStopStart()) * threadDirection();
}

long threadEndRoom() {
  return threadLength == 0 ? 0 : (threadStopEnd() + z.originPos) * threadDirection() - threadLength;
}

int threadSetupMaxRpm() {
  // Z sets off one step from the stop.
  return threadMaxRpm(threadStartRoom() - 1, threadEndRoom(), threadLead(), double(x.leftStop) - x.rightStop + threadBackOut());
}

bool setThreadLength(long steps) {
  threadLength = steps;
  if (dupr == 0) return threadRefuse("Set pitch");
  if (z.leftStop == LONG_MAX || z.rightStop == LONG_MIN || z.leftStop <= z.rightStop) return threadRefuse("Set all stops");
  if (threadStartRoom() < 0 || (threadStopEnd() + z.originPos) * threadDirection() <= 0) return threadRefuse("Z 0 is past a Z stop");
  if (mode == MODE_DIAMOND || steps != 0) {
    if (steps <= 0) return threadRefuse("Thread end must be past Z 0");
    if (threadEndRoom() < 0) return threadRefuse("Thread end is past a Z stop");
  }
  if (threadMaxFollowRpm(threadLead()) <= 0) return threadRefuse("Pitch is too large");
  if (threadSetupMaxRpm() <= 0) return threadRefuse(mode == MODE_DIAMOND ? "Not enough room past the thread" : "Not enough room before the thread");
  setThreadNote(nullptr);
  return true;
}

// THREAD skips the length for a taper, which is always from stop to stop.
void nextSetupStep() {
  setupIndex++;
  if (mode != MODE_THREAD || setupIndex != threadLengthSetupIndex()) return;
  if ((nextConeRatioFlag ? nextConeRatio : coneRatio) != 0) setupIndex++;
  else threadPromptPos = fixedPos(&z, z.pos);
}

// Up to the end stop unless the tool was moved to the end of the thread.
bool setThreadLengthFromTool() {
  return setThreadLength(mode == MODE_DIAMOND || fixedPos(&z, z.pos) != threadPromptPos ? threadJoggedLength() : 0);
}

// The stops can change between cuts of THREAD.
void readThreadStops() {
  ThreadCut& d = threadCut;
  d.stopStart = fixedPos(&z, d.direction > 0 ? z.rightStop : z.leftStop);
  d.stopEnd = fixedPos(&z, d.direction > 0 ? z.leftStop : z.rightStop);
  d.xStart = fixedPos(&x, auxForward ? x.rightStop : x.leftStop);
  d.xClear = d.xStart + (auxForward ? -1 : 1) * threadBackOut();
  d.xFull = fixedPos(&x, auxForward ? x.leftStop : x.rightStop);
}

// Called when turning on.
bool startThreadCut() {
  if (x.leftStop == LONG_MAX || x.rightStop == LONG_MIN || x.leftStop <= x.rightStop) return threadRefuse("Set all stops");
  if (turnPasses <= 0 || starts < 1 || z.disabled || x.disabled) return threadRefuse("Check setup");
  if (!setThreadLength(threadLength)) return false;
  ThreadCut d = {};
  d.step = CUT_CLEAR_X;
  d.bothHands = mode == MODE_DIAMOND;
  d.direction = threadDirection();
  d.lead = threadLead();
  d.hasLength = threadLength != 0;
  d.threadStart = fixedPos(&z, -z.originPos);
  d.threadEnd = d.threadStart + d.direction * threadLength;
  threadCut = d;
  threadStopFlag = false;
  readThreadStops();
  threadTurnSamples = 0;
  threadPeak = threadCount;
  threadWentBack = false;
  threadHandParts = 0;
  threadHandRate = 0;
  threadFastUs = micros();
  threadAngle = spindlePosGlobal;
  return true;
}

// ------------------------------------------------------------------ cutting

// True once the axis is there and has nothing left to do.
bool threadMoved(Axis* a, long fixed) {
  long pos = posFromFixed(a, fixed);
  if (axisReport(a).busy) return false;
  if (a->pos == pos) return true;
  axisGoTo(a, pos);
  return false;
}

// True once the axis has accepted the move, or is there already.
bool threadSend(Axis* a, long fixed) {
  return axisGoTo(a, posFromFixed(a, fixed));
}

int threadCutDirection() {
  return threadCut.returning ? -threadCut.direction : threadCut.direction;
}

// The ends of this cut, whichever hand it is.
long threadLaunchStop() {
  return threadCut.returning ? threadCut.stopEnd : threadCut.stopStart;
}

long threadFarStop() {
  return threadCut.returning ? threadCut.stopStart : threadCut.stopEnd;
}

// One step towards the cut from the stop, which takes up the backlash.
long threadLaunchPos() {
  return threadLaunchStop() + threadCutDirection();
}

long threadCutBegin() {
  const ThreadCut& d = threadCut;
  return d.returning ? d.threadEnd : d.threadStart;
}

long threadCutFinish() {
  const ThreadCut& d = threadCut;
  return !d.hasLength ? threadFarStop() : d.returning ? d.threadStart : d.threadEnd;
}

int threadPasses() {
  return turnPasses + springPasses;
}

// Bigger passes first. Spring passes are at full depth.
long threadPassDepth() {
  double left = max(0.0, (turnPasses - ceil(opIndex / double(starts))) / turnPasses);
  return threadCut.xFull - lround((threadCut.xFull - threadCut.xStart) * left * left);
}

// How far this pass stays behind the full depth groove, in Z steps. The tool then moves
// along the back side of the groove as it gets deeper, and cuts with the edge that leads.
// It leads the other way for the other hand. The push on the tool is always against the
// travel, which keeps the backlash taken up. 0 at full depth, so that the angle doesn't
// change where the thread ends up.
double threadInfeedShift() {
  double left = labs(threadCut.xFull - threadCut.depth) * double(x.screwPitch) / x.motorSteps;
  return left * tan(THREAD_INFEED_ANGLE / 10.0 * PI / 180) * z.motorSteps / z.screwPitch;
}

long threadLaunchX() {
  if (threadCut.xFirst) return threadCut.depth;
  return threadCut.xClear + lround((threadCut.depth - threadCut.xClear) * THREAD_LAUNCH_DEPTH);
}

// Not finer than the encoder can tell.
float threadTolerance() {
  return max(max(2.0, threadCut.lead / ENCODER_STEPS_INT), THREAD_TOLERANCE_DU * z.motorSteps / z.screwPitch);
}

// Z steps per second at the present spindle speed, 0 if it isn't steady yet.
double threadFeed() {
  double rate = threadSpindleRate();
  // Turned by hand it may never turn a whole turn without a pause. Plan for a bit more than the
  // fastest pull so far. A motor that starts is above the hand speed by then.
  if (rate <= 0 && threadHandParts >= 2 && micros() - threadFastUs > THREAD_HAND_WAIT_US) {
    rate = min(1.5 * threadHandRate, 0.99 * THREAD_HAND_RPM * ENCODER_STEPS_INT / 60);
  }
  double feed = rate * threadCut.lead / ENCODER_STEPS_INT;
  if (feed <= 0) setThreadNote("Waiting for spindle");
  return feed;
}

// THREAD with too little lead-in for X to go in on the way.
bool threadNeedsXFirst(double feed) {
  const ThreadCut& d = threadCut;
  if (d.bothHands) return false;
  long room = (threadCutBegin() - threadLaunchPos()) * threadCutDirection();
  return room < threadLeadIn(1.1 * feed, labs(d.depth - d.xClear));
}

// Waits for a steady speed, and then until shortly before the start angle, so that the
// plan is for the speed at that time.
bool isTimeToLaunch(int startAngle) {
  ThreadCut& d = threadCut;
  if (d.waitSince == 0) d.waitSince = max((unsigned long)1, (unsigned long)micros());
  if (!isThreadSpindleSteady() && micros() - d.waitSince < THREAD_STEADY_WAIT_US) {
    setThreadNote("Waiting for a steady speed");
    return false;
  }
  double rate = threadSpindleRate();
  if (rate <= 0) return false;
  double turn = ENCODER_STEPS_INT / rate;
  int counts = startAngle - spindlePosGlobal;
  if (counts < 0) counts += ENCODER_STEPS_INT;
  double seconds = counts / rate;
  // Takes a few ms to hand over. Very fast spindles come round again soon.
  return turn < 0.06 || (seconds >= 0.02 && seconds <= 0.02 + turn / 4);
}

// Plans this cut for the present spindle speed and asks Z to follow the thread.
bool launchThreadCut() {
  ThreadCut& d = threadCut;
  double feed = threadFeed();
  if (feed <= 0) return false;
  double perCount = d.lead / ENCODER_STEPS_INT;
  int direction = threadCutDirection();
  double xSteps = labs(d.depth - d.xClear);
  d.launch = fixedPos(&z, z.pos);
  d.end = direction * (threadFarStop() - d.launch);
  d.cutStart = max(0L, direction * (threadCutBegin() - d.launch));
  d.cutEnd = min(d.end, direction * (threadCutFinish() - d.launch));
  // THREAD has to be on the thread where it starts. By hand too.
  if (feed > z.speedManualMove || (!d.bothHands && threadRunUp(1.1 * feed) > d.cutStart) ||
      (d.bothHands && max(threadLeadIn(feed, xSteps), threadRunOut(feed)) > min(d.cutStart, d.end - d.cutEnd))) {
    setThreadNote("Slow the spindle down");
    return false;
  }
  if (!d.xFirst && threadNeedsXFirst(feed)) {
    d.xFirst = true; // The spindle got faster.
    d.step = CUT_LINE_UP;
    return false;
  }
  d.commit = d.xFirst ? max(d.cutStart, long(threadRunUp(1.1 * feed))) : d.cutStart - long(ceil(threadCommitRoom(1.1 * feed, xSteps)));
  d.byHand = feed < THREAD_HAND_RPM * d.lead / 60;
  d.committed = d.ended = d.xIn = d.xOut = d.leaving = d.slowed = d.joined = d.checked = false;

  // The angle depends on where the motor is, not on zero or the stops, so every pass
  // lands in the same groove. One hand mirrors the other. Starts are spaced from the
  // first one, without adding up rounding.
  double angle = direction * d.launch / perCount + double((opIndex - 1) % starts) * ENCODER_STEPS_INT / starts;
  angle += threadInfeedShift() / perCount;
  // The thread gains this much on Z while Z speeds up, so set off that much sooner.
  double gain = max(0.0, feed - z.speedStart);
  double behind = gain * gain / (2 * THREAD_USABLE_ACCELERATION * z.acceleration);
  double startAngle = floor(angle - behind / perCount);
  double turns = floor(startAngle / ENCODER_STEPS_INT);
  SpindleLine line;
  line.startAngle = int(startAngle - turns * ENCODER_STEPS_INT);
  if (!d.byHand && !isTimeToLaunch(line.startAngle)) return false;
  d.waitSince = 0;
  line.behind = (angle - startAngle) * perCount;
  line.stepsPerCount = perCount;
  if (!d.bothHands) line.endBraking = threadEndBraking(feed, d.end - d.cutEnd);
  if (!axisFollow(&z, posFromFixed(&z, threadFarStop()), line)) {
    setThreadNote("Waiting to follow the spindle");
    return false;
  }
  setThreadNote(nullptr);
  return true;
}

// Before Z is on the thread, X backs out while Z slows. In the cut X backs out first,
// with Z still on the thread. Z stops before the stop in any case.
void abortThreadCut(const char* note) {
  setThreadNote(note);
  threadCut.xIn = false;
  threadCut.xOut = true;
  threadCut.slowed = false;
  axisSlowToStop(&x); // It may still be going in.
  if (!threadCut.committed) {
    axisSlowToStop(&z);
    threadCut.slowed = true;
  }
  threadCut.step = CUT_ABORT;
}

// Before X goes fully in.
long threadXDeep() {
  const ThreadCut& d = threadCut;
  return max(0L, (threadLaunchX() - d.xStart) * (d.xFull > d.xStart ? 1 : -1));
}

// How fast Z can be during the run-up, this far behind the thread.
double threadRunUpSpeed(long travel, double error, double feed) {
  double start = z.speedStart, twice = 2 * THREAD_USABLE_ACCELERATION * z.acceleration;
  double most = min(double(z.speedManualMove), feed + sqrt(twice * max(0.0, error)));
  return min(most, sqrt(start * start + twice * max(0L, travel)));
}

// Whether X can be out of the work before Z gets there, if it starts now.
bool canClearThread(long travel, double spareSeconds) {
  const ThreadCut& d = threadCut;
  double feed = threadRecentRate(2) * d.lead / ENCODER_STEPS_INT;
  double error = max(0.0f, axisReport(&z).error);
  double speed = threadRunUpSpeed(travel, error, feed);
  // It can still speed up a little before it slows down.
  if (speed < feed || error > 2 * threadTolerance()) speed = min(double(z.speedManualMove), speed + 0.022 * z.acceleration);
  return travel + spareSeconds * speed + threadClearTravel(speed, threadXDeep()) <= d.cutStart;
}

// Looks ahead during the run-up. A speed change may pass, so it only decides at the last
// place where X can still be clear before the work, and from there on.
bool willMissThread(long travel, const AxisReport& report) {
  ThreadCut& d = threadCut;
  if (d.byHand || !report.following) return false;
  double feed = threadRecentRate(2) * d.lead / ENCODER_STEPS_INT;
  if (feed <= 0) return false;
  if (fabs(report.error) <= threadTolerance()) d.joined = true;
  if (!d.checked && canClearThread(travel, 0.01)) return false;
  // Errors take a little longer to settle than to close.
  double settle = d.checked ? 0 : 0.03 * feed;
  d.checked = true;
  if (d.joined && fabs(report.error) <= 2 * threadTolerance()) return false;
  return threadJoinTravel(travel, d.joined ? feed : threadRunUpSpeed(travel, report.error, feed), report.error, feed) + settle > d.commit;
}

// Z isn't on the thread, for example because the spindle changed speed during the run-up.
// If X can be clear before the work, nothing is lost and it can start again.
void missedThreadStart(const char* note, long travel) {
  ThreadCut& d = threadCut;
  d.tryAgain = canClearThread(travel, 0) && ++d.tries < THREAD_START_TRIES;
  abortThreadCut(d.tryAgain ? "Missed the start, trying again" : note);
}

// Whether Z gets to the stop sooner if it leaves the thread. It has to stop in between.
bool isLeavingFaster(double left) {
  double feed = threadRecentRate(4) * threadCut.lead / ENCODER_STEPS_INT;
  if (feed <= 0) return false; // The spindle was stopped, so wait for it.
  double slowing = threadRunOut(feed);
  if (left <= slowing) return false;
  double seconds = max(0.0, feed - z.speedStart) / (THREAD_USABLE_ACCELERATION * z.acceleration) + 0.05;
  return seconds + threadMoveSeconds(&z, left - slowing) < left / feed;
}

// True when the cut is complete, with Z stopped and X clear.
bool watchThreadCut() {
  ThreadCut& d = threadCut;
  AxisReport report = axisReport(&z);
  long travel = threadCutDirection() * (fixedPos(&z, report.pos) - d.launch);
  // Stricter before the cut, as long as it can start again.
  bool strict = !d.committed && canClearThread(travel, 0);
  // Not by hand after all, or the spindle was still speeding up. Averaged over half a turn,
  // as a pull by hand can be quick.
  bool spedUp = d.byHand && threadRecentRate(THREAD_TURN_PARTS / 2) * 60 / ENCODER_STEPS_INT > THREAD_HAND_RPM;
  if (spedUp) d.byHand = false;
  // One turn to be on the thread again, or at most three.
  if (threadForwardParts >= THREAD_TURN_PARTS && (fabs(report.error) <= threadTolerance() || threadForwardParts >= 3 * THREAD_TURN_PARTS)) threadWentBack = false;
  // When the spindle turns back in the cut, Z is late while it takes up its backlash. That isn't a
  // lost thread: Z goes back and forth in step with the spindle. Before the cut it has to be on it.
  bool off = !d.byHand && !(threadWentBack && d.committed) && (!report.following || fabs(report.error) > (strict ? 1 : 2) * threadTolerance());
  if (!d.ended) {
    if (travel >= d.cutEnd) {
      d.ended = d.xOut = true;
      d.xIn = false;
    } else if (!report.busy) {
      bool before = !d.committed;
      d.committed = false;
      if (before) missedThreadStart("Z stopped early", travel);
      else abortThreadCut("Z stopped early");
      return false;
    } else if (spedUp && !d.committed) {
      missedThreadStart("Spindle sped up", travel); // The run-up was planned for a low speed.
      return false;
    } else if (off && d.committed) {
      abortThreadCut("Lost the thread");
      return false;
    } else if (!d.committed && ((off && travel >= d.commit) || willMissThread(travel, report))) {
      missedThreadStart("Not on the thread in time", travel);
      return false;
    } else if (!d.committed && travel >= d.commit) {
      d.committed = d.xIn = true;
      d.tries = 0;
    }
  }
  if (d.xIn && threadSend(&x, d.depth)) d.xIn = false;
  if (d.xOut && threadSend(&x, d.xClear)) d.xOut = false;
  if (!d.ended || d.xOut || axisReport(&x).busy) return false;
  if (d.bothHands && !d.leaving && report.busy && isLeavingFaster(d.end - travel)) {
    d.leaving = true;
    axisSlowToStop(&z);
  }
  // All the way to the stop, so that the next cut takes up the backlash from there.
  return d.leaving ? threadMoved(&z, threadFarStop()) : !report.busy;
}

// Stop. In the work X backs out first, with Z still on the thread, and only then does Z
// slow down. Z ends at the stop of this cut at the latest, as without Stop.
void stopThreadCut() {
  ThreadCut& d = threadCut;
  switch (d.step) {
    case CUT_LINE_UP:
    case CUT_LAUNCH: // Z is at its stop, but X can be at depth.
      d.committed = false;
      abortThreadCut("Stopped");
      break;
    case CUT_FOLLOW: {
      long travel = threadCutDirection() * (fixedPos(&z, axisReport(&z).pos) - d.launch);
      // Z may be in the work before the thread is checked, if X went in first.
      if (travel > 0 && !canClearThread(travel, 0)) d.committed = true;
      abortThreadCut("Stopped");
      break;
    }
    case CUT_ABORT: // Already backing out.
      setThreadNote("Stopped");
      break;
    default: // X is clear or on its way there.
      setThreadNote("Stopped");
      setIsOnFromLoop(false);
      return;
  }
  d.tryAgain = false;
}

// On to the next start, or the next pass after the last start.
void nextThreadCut() {
  long pass = (opIndex - 1) / starts;
  opIndex++;
  // Start pressed: leave the other starts at this depth and begin the next one.
  if (opIndexAdvanceFlag && pass + 1 < threadPasses()) opIndex = (pass + 1) * starts + 1;
  opIndexAdvanceFlag = false;
}

void modeThreading() {
  ThreadCut& d = threadCut;
  watchThreadSpindle();
  if (threadStopFlag && !d.stopping) {
    d.stopping = true;
    stopThreadCut();
    if (!isOn) return;
  }
  switch (d.step) {
    case CUT_CLEAR_X:
      if (threadMoved(&x, d.xClear)) d.step = CUT_GO_TO_START;
      break;
    case CUT_GO_TO_START: // X is clear.
      readThreadStops();
      if (!threadMoved(&z, d.stopStart)) break;
      if (opIndex == 0) opIndex = 1;
      d.step = opIndex > threadPasses() * starts ? CUT_FINISH : CUT_LINE_UP;
      d.xFirst = false;
      break;
    case CUT_LINE_UP: {
      if (!d.bothHands) {
        readThreadStops();
        d.depth = threadPassDepth();
        double feed = d.xFirst ? 0 : threadFeed();
        if (!d.xFirst && feed <= 0) break;
        d.xFirst = d.xFirst || threadNeedsXFirst(feed);
      } else {
        d.depth = threadPassDepth();
      }
      bool zReady = threadMoved(&z, threadLaunchPos());
      bool xReady = threadMoved(&x, threadLaunchX());
      if (xReady && zReady) d.step = CUT_LAUNCH;
      break;
    }
    case CUT_LAUNCH:
      if (!d.bothHands) {
        // The stops may have changed while it waited for the spindle.
        readThreadStops();
        d.depth = threadPassDepth();
        if (!threadMoved(&z, threadLaunchPos()) || !threadMoved(&x, threadLaunchX())) break;
      }
      if (launchThreadCut()) d.step = CUT_FOLLOW;
      break;
    case CUT_FOLLOW:
      if (!watchThreadCut()) break;
      if (!d.bothHands) {
        nextThreadCut();
        d.step = CUT_GO_TO_START;
        break;
      }
      if (d.returning) nextThreadCut();
      d.returning = !d.returning;
      d.step = opIndex > threadPasses() * starts ? CUT_FINISH : CUT_LINE_UP;
      break;
    case CUT_ABORT:
      if (d.xOut && threadSend(&x, d.xClear)) d.xOut = false;
      if (d.xOut || axisReport(&x).busy) break;
      if (!d.slowed) {
        axisSlowToStop(&z);
        d.slowed = true;
      }
      if (axisReport(&z).busy) break;
      if (d.tryAgain) {
        d.tryAgain = false;
        d.step = CUT_GO_BACK;
        break;
      }
      setIsOnFromLoop(false);
      if (!d.stopping) beepFlag = true;
      break;
    case CUT_GO_BACK: // X is clear. The same cut again.
      if (!threadMoved(&z, threadLaunchStop())) break;
      d.xFirst = false;
      d.step = CUT_LINE_UP;
      break;
    case CUT_FINISH: // Z is at a stop, away from the thread.
      if (!threadMoved(&x, d.xStart)) break;
      setIsOnFromLoop(false);
      beepFlag = true;
      break;
  }
}

// ------------------------------------------------------------------ display

String threadDistance(long steps) {
  // A quote mark for inches would end the text on a Nextion.
  String text = printDeciMicrons(stepsToDu(&z, steps), measure == MEASURE_METRIC ? 2 : 3);
  return text + (measure == MEASURE_METRIC ? " mm" : " in");
}

String threadLengthPrompt(long steps) {
  return "Thread length " + threadDistance(steps) + "? Press ON";
}

// Empty to show what the other pass modes show.
String threadMessage() {
  bool asks = threadAsksLength();
  if (asks && inNumpad) return threadLengthPrompt(threadTypedLength());
  bool jogged = asks && fixedPos(&z, z.pos) != threadNotePos;
  if (threadNote != nullptr && !jogged) return threadNote;
  if (isOn) return "";
  if (setupIndex == 2) return String(auxForward ? "External, " : "Internal, ") + starts + (starts == 1 ? " start?" : " starts?");
  if (!asks) return "";
  if (mode == MODE_THREAD && fixedPos(&z, z.pos) == threadPromptPos) return "Thread from Z 0 to stop? Or type length";
  if (threadJoggedLength() <= 0) return "Move tool to thread end, or type length";
  return threadLengthPrompt(threadJoggedLength());
}

bool threadGoTurn() {
  return millis() / 2000 % 2 == 0;
}

// In mm or inches.
String threadRoundUp(double steps) {
  double scale = double(z.screwPitch) / z.motorSteps / (measure == MEASURE_METRIC ? 10000 : 254000);
  double unit = measure == MEASURE_METRIC ? 0.1 : 0.01;
  return String(ceil(steps * scale / unit) * unit, measure == MEASURE_METRIC ? 1 : 2);
}

// Such as "Gutter 0.24, needs 0.59", in mm or inches.
String threadShortage(const char* what, double have, double needs) {
  double scale = double(z.screwPitch) / z.motorSteps / (measure == MEASURE_METRIC ? 10000 : 254000);
  return String(what) + " " + String(have * scale, measure == MEASURE_METRIC ? 1 : 2) + ", needs " + threadRoundUp(needs);
}

// What to know before starting: the highest spindle speed, and what is short for the
// speed it turns at, or else for the highest.
String threadGoText() {
  int maxRpm = threadSetupMaxRpm();
  String text = "Max " + String(maxRpm) + " RPM";
  if (mode == MODE_DIAMOND) return text;
  int rpm = getApproxRpm();
  double feed = 1.1 * (rpm > 0 ? min(rpm, maxRpm) : maxRpm) * threadLead() / 60;
  bool hardStop = threadLength == 0;
  bool gutter = hardStop || (feed > z.speedStart && threadEndRoom() < threadRunOut(feed));
  double safeLeadIn = threadSafeLeadIn(feed / 1.1, double(x.leftStop) - x.rightStop);
  bool leadIn = threadStartRoom() < safeLeadIn;
  // The line has room for one of them, so take turns.
  if (gutter && leadIn) gutter = threadGoTurn();
  if (gutter && hardStop) return text + ". Hard stop at end";
  if (gutter) return text + ". " + threadShortage("Gutter", threadEndRoom(), threadRunOut(feed));
  if (leadIn) return text + ". " + threadShortage("Lead-in", threadStartRoom(), safeLeadIn);
  return text;
}
