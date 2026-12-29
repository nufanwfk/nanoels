// What a mode can ask of an axis: go to a position, follow the spindle, slow to a
// stop, and report. A mode that uses only these does not care what makes the steps.
//
// Call them from loop(), like the modes do. A request keeps running until it is
// done, so ask once and then watch the report. All positions are Axis::pos steps.
// Following starts with the spindle turning forward. It waits for that if it has to. If the
// spindle then turns backwards, the axis goes back the same way, as far as where it started.
// There it waits, and leaves again when the spindle is back at that angle.
//
// Stops are up to the mode: a request must already end within them. Turning the
// operation off or zeroing an axis drops its request.
//
// This version hands the moves to motion_worker.cpp, which makes the steps with the
// RMT hardware. The axis belongs to it from the request until it has stopped and the
// step count is confirmed. moveAxis() and stepTo() leave it alone meanwhile.
#pragma once
#include "motion/axis_owner.h"
#include "motion/soft_encoder.h"
#include "motion/worker.h"

// A thread, or any other path locked to the spindle.
struct SpindleLine {
  int startAngle;       // Start when the spindle next passes this encoder count, 0 to ENCODER_STEPS_INT - 1.
  // How far the path is behind the axis at that moment, in steps. The axis sets
  // off right away, and the path catches up with it as it gets up to speed.
  double behind;
  double stepsPerCount; // Axis steps per encoder count.
  // How fast it may slow down for the end, in steps/s^2. 0 is the acceleration setting.
  // INFINITY follows right up to the end and stops dead there.
  double endBraking = 0;
};

struct AxisReport {
  bool busy;      // Still working on the last request.
  bool following; // Started on a SpindleLine.
  long pos;
  float error; // Steps behind the line. Negative is ahead. Only valid while following.
};

// Each returns false if it can't be accepted now, for example while the axis is
// busy with something else. Repeating the same axisGoTo() is fine.
bool axisGoTo(Axis* a, long pos);
// Go to a position that may change on the way. Ask again at any time with another position or
// speed, 0 for the manual speed. If it can't stop in time, or has to turn around, it slows down
// first and then comes back. It never goes past where it was going before.
bool axisMoveTo(Axis* a, long pos, long speed = 0);
// At a steady speed, away or towards 0 by the sign, up to low or high. Ask in every loop, with whatever is
// right then. It ends when the asking stops.
bool axisRun(Axis* a, long low, long high, long speed);
// Like the gears of a lathe, both ways: at steps for each count of spindlePosAvg, from low to
// high. Ask in every loop, with whatever is right then. It ends when the asking stops.
bool axisFollowGears(Axis* a, long low, long high, double steps);
// These three are for a path that the caller works out. Ask in every loop, with whatever is right then. It
// ends when the asking stops. They go both ways, and keep up as well as they can.
// Along the spindle: at pos when it is at spindlePosAvg, and with steps for each count from there. For a
// curve, that changes from loop to loop. Within low and high.
bool axisFollowCurve(Axis* a, long low, long high, double pos, double steps);
// Keep to another axis, from where that one really is: steps for each step of lead, and at offset when lead
// is at 0. So a taper stays right if lead comes late.
bool axisFollowAxis(Axis* a, const Axis* lead, long low, long high, double steps, double offset);
// Go along with a position that the caller moves, up to end, which it reaches exactly. That may change its
// speed by the start speed at once, and by the acceleration in between. Positions are
// Axis::pos + Axis::originPos, speed and acceleration are in steps with a sign.
bool axisGuide(Axis* a, long end, double at, float speed, float acceleration);
// Follows until it has to slow down to stop at end.
bool axisFollow(Axis* a, long end, const SpindleLine& line);
// Slow down as fast as the axis can and stop, at the latest at the end of the request.
void axisSlowToStop(Axis* a);
AxisReport axisReport(const Axis* a);

// ---------------------------------------------------------------- hardware version

long spindleModulo(long value);
void setDir(Axis* a, bool dir);
double spindleRatio(const Axis* a);
void cancelAxisMotion(Axis* a);

const float RMT_USABLE_ACCELERATION = 0.8; // The worker keeps the rest for corrections.
const unsigned long RMT_REPORT_MAX_AGE_US = 8000;
const unsigned long RMT_CAPTURE_KEEP_US = 2000000; // Keep timing the spindle between cuts.

motion::AxisOwner axisOwners[2] = {motion::AxisOwner(motion::slots[0]), motion::AxisOwner(motion::slots[1])};
bool axisSlowRequested[2] = {};
// A path that goes back and forth with the spindle. The hardware makes one move for each way.
struct HardwareFollow {
  bool live = false;     // The axis belongs to it, also between two moves.
  bool slowing = false;  // It ends with the move that is running.
  bool launched = false; // It has set off, at the spindle count lineCount.
  long start, end;
  SpindleLine line;
  double lineCount;
};
HardwareFollow axisFollows[2];
// The last axisMoveTo(). The hardware makes one move after the other until it is there.
struct HardwareGoal {
  bool live = false;
  long pos, speed;
  bool jog = false;       // For a jog or a handwheel, not for a mode.
  bool keepSpeed = false; // More will probably follow, so don't slow down for the end yet.
  long moveSpeed;         // Of the move that is running.
  bool moveKeepSpeed;
  long sentSpeed;         // Of the change that was sent.
  bool sentKeepSpeed;
  bool run = false;       // By axisRun(), so only as long as it is asked for.
  bool asked = false;     // Since the last service.
};
HardwareGoal axisGoals[2];
// A jog, a handwheel or a typed distance comes from another task. loop() makes it the goal. Under the
// axis mutex.
struct AxisRequest {
  volatile bool waiting = false;
  volatile long pos, speed;
  volatile bool jog, keepSpeed;
};
AxisRequest axisRequests[2];
// The last axisFollowGears(), axisFollowAxis() or axisGuide(), and what the move that is running was made for.
struct HardwareGears {
  bool asked = false;  // Since the last service.
  bool moving = false; // The move that is running, or the last one, is for gears.
  long low, high;
  long farLow, farHigh; // Ends without a stop.
  const Axis* lead = nullptr; // Instead of the spindle.
  bool guided = false;        // By axisGuide(), also instead of the spindle.
  double guide;
  double steps;
  double zero;         // Encoder count at which pos is 0. With lead, its steps as the hardware counts them.
  int moveWay;
  const Axis* moveLead;
  bool moveGuided;
  long moveEnd;
  double moveSteps, moveZero;
  long sentEnd; // The same of the change that was sent.
  double sentSteps, sentZero;
  const Axis* sentLead;
  bool sentGuided;
  unsigned long restSince; // In micros(), 0 is not at rest.
  bool resting = false;    // The spindle stands still, and the last target was restTarget.
  long restTarget;
};
HardwareGears axisGears[2];
// A move that isn't right any more can often change on the way.
enum AxisMoveState { AXIS_MOVE_FINE, AXIS_MOVE_CHANGE, AXIS_MOVE_END };
bool axisMotionReady = false;
unsigned long lastFollowUs = 0;
const char* axisMotionFault = ""; // Shown with ESTOP_MOTION.
const char* axisMotionReason = "";

// 0 for Z, 1 for X, -1 for Y which is not supported.
int axisOwnerIndex(const Axis* a) {
  return a == &z ? 0 : a == &x ? 1 : -1;
}

bool isAxisOwned(const Axis* a) {
  int i = axisOwnerIndex(a);
  return i >= 0 && (axisOwners[i].active() || axisFollows[i].live);
}

void stopAxisMotion(const char* fault, const char* reason = "") {
  axisMotionFault = fault;
  axisMotionReason = reason;
  motion::slots[0].withdraw();
  motion::slots[1].withdraw();
  axisFollows[0].live = axisFollows[1].live = false;
  axisGoals[0].live = axisGoals[1].live = false;
  axisGears[0].asked = axisGears[1].asked = false;
  setEmergencyStop(ESTOP_MOTION);
}

void releaseAxis(int i) {
  axisSlowRequested[i] = false;
  motion::ownStepPin(i, false);
  flashGate.endMove();
}

// The step pulses, set in Machine Config, leave no time for more. In steps per second.
long maxAxisSpeed() {
  return motion::maxStepRate(STEP_PULSE_WIDTH, STEP_PULSE_GAP);
}

bool canUseAxisMotion(const Axis* a) {
  if (!axisMotionReady) {
    stopAxisMotion("Motion hardware didn't start");
    return false;
  }
  if (a->speedStart <= 0 || a->speedStart > maxAxisSpeed() || a->speedManualMove < a->speedStart || a->acceleration <= 0) {
    stopAxisMotion("Check speeds and acceleration");
    return false;
  }
  return true;
}

// The caller has set how the move follows the spindle, if it does.
void setAxisMoveSpeeds(const Axis* a, motion::Move& move, long speed);
bool startAxisMove(Axis* a, long pos, int direction, motion::Move& move, long speed = 0) {
  int i = axisOwnerIndex(a);
  if (i < 0 || axisOwners[i].active() || a->pendingPos != 0) return false;
  if (a->movingManually && !(axisGoals[i].live && axisGoals[i].jog)) return false;
  if (!canUseAxisMotion(a) || !flashGate.beginMove()) return false;
  if (xSemaphoreTake(a->mutex, 1) != pdTRUE) {
    flashGate.endMove();
    return false;
  }
  // The motor can't lag behind the tool by more than the backlash, unless that setting
  // was lowered since the last move. Such a move would be refused forever.
  a->motorPos = max(a->motorPos, long(a->pos - a->backlashSteps));
  a->directionInitialized = false; // Also makes the next stock move start slow.
  setDir(a, direction > 0);
  move.motor = motion::SignedMove::build(motion::snapshotLocked(*a), pos, direction);
  move.takeUp = move.motor.target - labs(pos - a->pos);
  setAxisMoveSpeeds(a, move, speed);
  motion::ownStepPin(i, true);
  axisSlowRequested[i] = false;
  bool accepted = axisOwners[i].admitLocked(*a, move, micros());
  xSemaphoreGive(a->mutex);
  if (accepted) motion::wakeWorker();
  else releaseAxis(i);
  return accepted;
}

bool axisGoTo(Axis* a, long pos) {
  int i = axisOwnerIndex(a);
  if (i >= 0 && (axisFollows[i].live || axisGoals[i].live)) return false;
  if (i >= 0 && axisOwners[i].active()) {
    const auto& move = axisOwners[i].ledger.move;
    return !axisSlowRequested[i] && motion::slots[i].brakeBoundary.load() == 0 && move.toolGoal == pos;
  }
  if (a->pos == pos && a->pendingPos == 0) return true;
  if (a->disabled) return false;
  motion::Move move;
  return startAxisMove(a, pos, pos > a->pos ? 1 : -1, move);
}

bool axisMoveTo(Axis* a, long pos, long speed) {
  int i = axisOwnerIndex(a);
  if (i < 0 || axisFollows[i].live || a->movingManually) return false;
  axisGoals[i].jog = axisGoals[i].keepSpeed = axisGoals[i].run = false;
  axisGoals[i].pos = pos;
  axisGoals[i].speed = speed > 0 ? min(speed, a->speedManualMove) : a->speedManualMove;
  axisGoals[i].live = true;
  return true;
}

// Not more than the machine has, see ESTOP_POS.
long axisFarSteps(const Axis* a) {
  return max(1000L, a->estopSteps / 2);
}

bool axisRun(Axis* a, long low, long high, long speed) {
  int i = axisOwnerIndex(a);
  if (i < 0 || axisFollows[i].live || a->movingManually || speed == 0) return false;
  HardwareGoal& goal = axisGoals[i];
  // Without a stop there is always enough room left, and only another end now and then.
  const long far = axisFarSteps(a);
  long end = speed > 0 ? high : low, way = speed > 0 ? 1 : -1;
  if (end == (speed > 0 ? LONG_MAX : LONG_MIN)) {
    long left = goal.live && goal.run ? way * (goal.pos - a->pos) : 0;
    end = left < far / 2 || left > far ? a->pos + way * far : goal.pos;
  } else if (way * (end - a->pos) < 0) {
    end = a->pos; // Beyond the stop already.
  }
  goal.jog = goal.keepSpeed = false;
  goal.pos = end;
  goal.speed = min(labs(speed), a->speedManualMove);
  goal.live = goal.run = goal.asked = true;
  return true;
}

bool askAxisGears(Axis* a, long low, long high, double steps, const Axis* lead, double zero) {
  int i = axisOwnerIndex(a);
  if (i < 0 || axisFollows[i].live || a->movingManually || steps == 0 || low > high) return false;
  HardwareGears& g = axisGears[i];
  // Without a stop there is always enough room left, and only another end now and then.
  const long far = axisFarSteps(a);
  long left = a->pos - g.farLow, right = g.farHigh - a->pos;
  if (!g.moving || left < far / 2 || left > far) g.farLow = a->pos - far;
  if (!g.moving || right < far / 2 || right > far) g.farHigh = a->pos + far;
  g.low = max(low, g.farLow);
  g.high = min(high, g.farHigh);
  g.lead = lead;
  g.guided = false;
  g.steps = steps;
  g.zero = zero;
  g.asked = true;
  axisGoals[i].live = false;
  return true;
}

bool axisFollowGears(Axis* a, long low, long high, double steps) {
  return askAxisGears(a, low, high, steps, nullptr, spindleCount - spindlePos);
}

// Y still gets its steps from moveAxis().
bool stepToContinuous(Axis* a, long newPos);
bool stepAxisTo(Axis* a, long low, long high, double pos) {
  if (a->movingManually || low > high) return false;
  a->speedMax = LONG_MAX;
  return stepToContinuous(a, lround(max(double(low), min(double(high), pos))));
}

bool axisFollowCurve(Axis* a, long low, long high, double pos, double steps) {
  int i = axisOwnerIndex(a);
  if (i < 0) return stepAxisTo(a, low, high, pos);
  const HardwareGears& g = axisGears[i];
  double count = spindleCount - spindlePos + spindlePosAvg;
  bool same = g.moving && !g.lead && !g.guided && steps * g.steps > 0 && fabs((count - g.zero) * g.steps - pos) < 0.5;
  return askAxisGears(a, low, high, same ? g.steps : steps, nullptr, same ? g.zero : count - pos / steps);
}

// Where the hardware is when this axis is at 0.
long axisHardwareZero(const Axis* a) {
  return axisOwners[axisOwnerIndex(a)].offsetLocked(*a);
}

bool axisFollowAxis(Axis* a, const Axis* lead, long low, long high, double steps, double offset) {
  if (axisOwnerIndex(a) < 0) return a != lead && stepAxisTo(a, low, high, offset + lead->pos * steps);
  if (a == lead || axisOwnerIndex(lead) < 0 || steps == 0) return false;
  return askAxisGears(a, low, high, steps, lead, axisHardwareZero(lead) - offset / steps);
}

bool axisGuide(Axis* a, long end, double at, float speed, float acceleration) {
  int i = axisOwnerIndex(a);
  if (i < 0) return stepAxisTo(a, LONG_MIN, LONG_MAX, at - a->originPos);
  HardwareGears& g = axisGears[i];
  // It goes one way until it is there.
  bool moving = g.moving && g.moveGuided && axisOwners[i].active();
  end -= a->originPos;
  int way = moving ? g.moveWay : end > a->pos ? 1 : -1;
  long from = moving ? axisOwners[i].ledger.move.initial.pos.tool : a->pos;
  if (way * (end - from) < 0) return false;
  if (!askAxisGears(a, min(from, end), max(from, end), 1, nullptr, a->originPos)) return false;
  g.guided = true;
  g.guide = at;
  motion::slots[i].guide.write(at, speed, acceleration, micros());
  return true;
}

// By a mode, in this loop.
bool isAxisFollowing(const Axis* a) {
  int i = axisOwnerIndex(a);
  return i >= 0 && axisGears[i].asked;
}

// Start timing the spindle before the first move needs it.
void prepareAxisGears() {
  lastFollowUs = micros();
  motion::needSpindle(true);
}

// Room to slow down, with what is granted already.
double axisBrakingSteps(int i) {
  const auto& move = motion::slots[i].command;
  double start = move.startRate, rate = max(double(axisOwners[i].last.rate), start);
  return (rate * rate - start * start) / (2 * RMT_USABLE_ACCELERATION * move.deceleration) + 0.022 * rate + 4;
}

long gearsTarget(const HardwareGears& g) {
  double at = g.guided ? g.guide - g.zero : g.lead ? (axisHardwareZero(g.lead) + g.lead->pos - g.zero) * g.steps : (spindleCount - spindlePos + spindlePosAvg - g.zero) * g.steps;
  return lround(max(double(g.low), min(double(g.high), at)));
}

// How far what it follows can go back without the axis, in counts.
int gearsJitter(const HardwareGears& g) {
  return g.lead || g.guided ? 1 : ENCODER_BACKLASH;
}

// Whether the move that is running is still right.
AxisMoveState checkAxisMove(Axis* a, int i) {
  const HardwareGoal& goal = axisGoals[i];
  HardwareGears& g = axisGears[i];
  if (!g.moving) {
    if (g.asked) return AXIS_MOVE_END;
    if (!goal.live) return AXIS_MOVE_FINE;
    if (goal.run && !goal.asked) return AXIS_MOVE_END;
    return goal.pos != axisOwners[i].ledger.move.toolGoal || goal.speed != goal.moveSpeed || goal.keepSpeed != goal.moveKeepSpeed ? AXIS_MOVE_CHANGE : AXIS_MOVE_FINE;
  }
  if (!g.asked) return AXIS_MOVE_END;
  // Something else to follow. It can go on if that is on its way.
  bool other = g.lead != g.moveLead || g.guided != g.moveGuided;
  if (other && (gearsTarget(g) - a->pos) * g.moveWay < 0) return AXIS_MOVE_END;
  bool changed = other || g.steps != g.moveSteps || g.zero != g.moveZero;
  // A short move at rest, or on its way to a stop.
  if (!axisOwners[i].follows) return changed ? AXIS_MOVE_END : AXIS_MOVE_FINE;
  if (!other && (g.steps > 0) != (g.moveSteps > 0)) return AXIS_MOVE_END; // It has to turn around.
  if (changed || (g.moveWay > 0 ? g.high : g.low) != g.moveEnd) return AXIS_MOVE_CHANGE;
  // At rest for a while, as near as a move along the spindle gets. Without one the flash can be
  // used, to save the positions.
  if (labs(gearsTarget(g) - a->pos) > (gearsJitter(g) + 2) * fabs(g.steps) + 2 || micros() - a->stepStartUs < 200000) g.restSince = 0;
  else if (g.restSince == 0) g.restSince = max(1UL, micros());
  if (g.restSince == 0 || micros() - g.restSince < 200000) return AXIS_MOVE_FINE;
  g.resting = true;
  g.restTarget = gearsTarget(g);
  return AXIS_MOVE_END;
}

void setAxisMoveSpeeds(const Axis* a, motion::Move& move, long speed) {
  move.maxRate = min(speed > 0 ? speed : a->speedManualMove, maxAxisSpeed());
  move.startRate = min(a->speedStart, long(move.maxRate));
  move.acceleration = move.deceleration = a->acceleration;
}

// Along the spindle, for a move that starts or started at this position.
void setAxisMoveGears(const HardwareGears& g, motion::Move& move, int way, long start) {
  int countWay = g.steps > 0 ? way : -way;
  move.follow = move.resume = true;
  move.source = g.guided ? motion::Move::Guide : g.lead ? motion::Move::OtherAxis : motion::Move::Spindle;
  move.countsPerTurn = ENCODER_STEPS_INT;
  move.jitter = gearsJitter(g);
  // Backwards it stays behind by the jitter, as spindlePosAvg does.
  move.lineCount = g.zero + start / g.steps - (countWay > 0 || g.lead || g.guided ? 0 : ENCODER_BACKLASH);
  move.lineTravel = 0;
  move.stepsPerCount = countWay * fabs(g.steps);
  move.endDeceleration = motion::Move::deadStop;
}

// A jog keeps its speed while more may follow. When it is over it has to stop at the end that it was
// given, which can be close, so it may slow down harder than usual.
void setAxisMoveEnd(int i, motion::Move& move) {
  const HardwareGoal& goal = axisGoals[i];
  if (!goal.jog) return;
  move.abruptEnd = true;
  if (goal.keepSpeed) {
    move.endDeceleration = motion::Move::deadStop;
    return;
  }
  if (!axisOwners[i].active()) return;
  double rate = axisOwners[i].last.rate, start = move.startRate;
  if (rate <= start) return;
  double room = move.motor.target - axisOwners[i].last.actual - 0.007 * rate - 4;
  double needed = room > 0 ? 1.1 * (rate * rate - start * start) / (2 * RMT_USABLE_ACCELERATION * room) : INFINITY;
  if (needed > move.deceleration) move.endDeceleration = needed < 1e9 ? uint32_t(needed) : motion::Move::deadStop;
}

// Give the move that is running another end, pitch or speed, without a stop. False if it can't.
bool changeAxisMove(Axis* a, int i) {
  HardwareGoal& goal = axisGoals[i];
  HardwareGears& g = axisGears[i];
  const motion::SignedMove& old = axisOwners[i].ledger.move;
  motion::Move move;
  long end = g.moving ? (g.moveWay > 0 ? g.high : g.low) : goal.pos;
  move.motor = motion::SignedMove::build(old.initial, end, old.direction);
  if (!move.motor.valid) return false;
  move.takeUp = move.motor.target - labs(end - old.initial.pos.tool);
  setAxisMoveSpeeds(a, move, g.moving ? maxAxisSpeed() : goal.speed);
  if (g.moving) setAxisMoveGears(g, move, g.moveWay, old.initial.pos.tool);
  else setAxisMoveEnd(i, move);
  if (!axisOwners[i].reviseLocked(move)) return false;
  g.sentEnd = end;
  g.sentZero = g.zero;
  g.sentSteps = g.steps;
  g.sentLead = g.lead;
  g.sentGuided = g.guided;
  goal.sentSpeed = goal.speed;
  goal.sentKeepSpeed = goal.keepSpeed;
  motion::wakeWorker();
  return true;
}

// Every loop while a move runs that isn't a thread.
void keepAxisMoveRight(Axis* a, int i) {
  motion::AxisOwner& owner = axisOwners[i];
  HardwareGears& g = axisGears[i];
  if (owner.taken) {
    owner.taken = false;
    g.moveEnd = g.sentEnd;
    g.moveZero = g.sentZero;
    g.moveSteps = g.sentSteps;
    g.moveLead = g.sentLead;
    g.moveGuided = g.sentGuided;
    axisGoals[i].moveSpeed = axisGoals[i].sentSpeed;
    axisGoals[i].moveKeepSpeed = axisGoals[i].sentKeepSpeed;
  }
  bool refused = owner.refused;
  owner.refused = false;
  if (motion::slots[i].revision.load() != motion::CommandSlot::NoRevision || axisSlowRequested[i]) return;
  AxisMoveState state = checkAxisMove(a, i);
  if (state == AXIS_MOVE_FINE) return;
  // Too late for a change, or it has to turn around: stop first.
  if (refused || state == AXIS_MOVE_END || !changeAxisMove(a, i)) axisSlowToStop(a);
}

// The axis is free. Start the next move, if one is needed.
void nextAxisMove(Axis* a, int i) {
  HardwareGoal& goal = axisGoals[i];
  HardwareGears& g = axisGears[i];
  g.moving = false;
  if (g.asked) {
    if (!g.lead && !g.guided) prepareAxisGears();
    long target = gearsTarget(g);
    if (target == a->pos) return;
    if (g.resting && target != g.restTarget) g.resting = false;
    int way = target > a->pos ? 1 : -1;
    motion::Move move;
    // Outside of the stops it first goes to the nearest one, wherever the spindle is. At rest, the
    // last few steps are an ordinary move.
    bool follow = a->pos >= g.low && a->pos <= g.high && !g.resting;
    if (follow) setAxisMoveGears(g, move, way, a->pos);
    g.moveEnd = follow ? (way > 0 ? g.high : g.low) : target;
    // Keep up with the spindle, as far as the step pulses allow.
    if (!startAxisMove(a, g.moveEnd, way, move, follow ? maxAxisSpeed() : 0)) return;
    g.moving = true;
    g.moveWay = way;
    g.moveLead = g.lead;
    g.moveGuided = g.guided;
    g.moveZero = g.zero;
    g.moveSteps = g.steps;
    g.restSince = 0;
  } else if (goal.live) {
    if (goal.pos == a->pos && a->pendingPos == 0) {
      goal.live = false;
      return;
    }
    motion::Move move;
    setAxisMoveEnd(i, move);
    if (!startAxisMove(a, goal.pos, goal.pos > a->pos ? 1 : -1, move, goal.speed)) return;
    goal.moveSpeed = goal.speed;
    goal.moveKeepSpeed = goal.keepSpeed;
  }
}

// Nothing left to do, also not the last step that was sent.
bool isAxisAtRest(const Axis* a) {
  int i = axisOwnerIndex(a);
  return a->pendingPos == 0 && !isAxisOwned(a) && (i < 0 || (!axisRequests[i].waiting && !axisGoals[i].live));
}

// From any task, with the axis mutex: a move that loop() starts, or changes on the way.
void requestAxisMoveLocked(Axis* a, long pos, long speed, bool jog, bool keepSpeed) {
  AxisRequest& request = axisRequests[axisOwnerIndex(a)];
  request.pos = pos;
  request.speed = speed;
  request.jog = jog;
  request.keepSpeed = keepSpeed;
  request.waiting = true;
}

// Nothing more follows. It still goes to the end that it was given.
void finishAxisJog(Axis* a) {
  int i = axisOwnerIndex(a);
  if (i < 0 || xSemaphoreTake(a->mutex, 10) != pdTRUE) return;
  if (axisRequests[i].waiting) axisRequests[i].keepSpeed = false;
  else axisGoals[i].keepSpeed = false;
  xSemaphoreGive(a->mutex);
}

// Where the last request goes. False if there is none.
bool axisRequestTarget(const Axis* a, long* pos) {
  int i = axisOwnerIndex(a);
  if (i < 0) return false;
  if (axisRequests[i].waiting) *pos = axisRequests[i].pos;
  else if (axisGoals[i].live && !axisGoals[i].run) *pos = axisGoals[i].pos;
  else return false;
  return true;
}

// Motor steps to the end of the last request, also before it has started.
long axisStepsLeft(const Axis* a) {
  long target;
  if (!axisRequestTarget(a, &target)) return abs(a->pendingPos);
  return target == a->pos ? 0 : labs(target - a->motorPos - (target > a->pos ? 0 : a->backlashSteps));
}

// Steps that it makes while a new request gets to the hardware.
long axisStepsAhead(const Axis* a) {
  int i = axisOwnerIndex(a);
  return i >= 0 && axisOwners[i].active() ? axisOwners[i].last.rate / 80 : 0;
}

void takeAxisRequest(Axis* a, int i) {
  AxisRequest& request = axisRequests[i];
  if (!request.waiting || axisFollows[i].live || xSemaphoreTake(a->mutex, 1) != pdTRUE) return;
  HardwareGoal& goal = axisGoals[i];
  goal.pos = request.pos;
  goal.speed = max(1L, min(long(request.speed), a->speedManualMove));
  goal.jog = request.jog;
  goal.keepSpeed = request.keepSpeed;
  goal.run = false;
  goal.live = true;
  request.waiting = false;
  xSemaphoreGive(a->mutex);
}

// By the last axisMoveTo().
bool isAxisMovingTo(const Axis* a, long pos) {
  int i = axisOwnerIndex(a);
  return i >= 0 && axisGoals[i].live && axisGoals[i].pos == pos;
}

// While zero moves to where the axis is. With the operation on, for example for a new pitch, a mode's
// move goes on: only the numbers change. Otherwise it stops. a->pos is where zero goes meanwhile.
class KeepAxisMove {
  Axis* a;
  int i;
  bool moving;
  long pos, by;
  int pendingPos;
public:
  explicit KeepAxisMove(Axis* axis) : a(axis), i(axisOwnerIndex(axis)) {
    moving = isOn && i >= 0 && !axisFollows[i].live && axisOwners[i].active() && (axisGears[i].moving || axisGoals[i].live);
    if (!moving) {
      cancelAxisMotion(a);
      return;
    }
    pos = by = a->pos;
    pendingPos = a->pendingPos;
    const HardwareGears& g = axisGears[i];
    const auto& p = axisOwners[i].last;
    double ratio = spindleRatio(a);
    // Where it belongs when the other axis is at its new zero, if that has one already.
    if (g.moving && g.moveLead) by = lround((axisHardwareZero(g.moveLead) - g.moveZero) * g.moveSteps);
    else if (g.moving && !g.moveGuided && axisOwners[i].follows && p.following && ratio * g.moveSteps > 0) {
      // Where it is by now. The new line meets it where it has got to the new speed, so that it
      // doesn't have to hurry or wait.
      // Up to its start speed it can do that at once.
      double speed = p.feed, feed = p.feed * ratio / g.moveSteps, start = a->speedStart;
      double from = max(speed, start), to = max(feed, start), seconds = fabs(from - to) / (RMT_USABLE_ACCELERATION * a->acceleration);
      by += lround(g.moveWay * (speed * 1e-6 * (micros() - p.observedUs) + ((from + to) / 2 - feed) * seconds));
    }
    a->pos = by;
  }
  ~KeepAxisMove() {
    if (!moving) return;
    a->pos = pos - by;
    a->pendingPos = pendingPos;
    axisOwners[i].shift(by);
    HardwareGears& g = axisGears[i];
    for (long* at : {&g.low, &g.high, &g.farLow, &g.farHigh, &g.moveEnd, &g.sentEnd, &g.restTarget, &axisGoals[i].pos}) *at -= by;
  }
  KeepAxisMove(const KeepAxisMove&) = delete;
};

// The next move of a path along the spindle, if one is needed now.
bool startFollowMove(Axis* a, HardwareFollow& f) {
  int direction = f.end > f.start ? 1 : -1;
  long gone = direction * (a->pos - f.start);
  motion::Move move;
  move.follow = true;
  move.countsPerTurn = ENCODER_STEPS_INT;
  move.jitter = ENCODER_BACKLASH;
  bool forward = true;
  if (!f.launched) {
    // spindlePosGlobal and the hardware count differ by a fixed angle.
    move.launchAngle = spindleModulo(f.line.startAngle - spindlePosGlobal + spindleCount);
    move.launchAfter = spindleCount;
    move.lineTravel = -f.line.behind;
    move.stepsPerCount = f.line.stepsPerCount;
  } else {
    double wanted = (spindleCount - f.lineCount) * f.line.stepsPerCount - f.line.behind;
    if (wanted < gone - ENCODER_BACKLASH * f.line.stepsPerCount - 1) forward = false;
    else if (wanted < gone + 1) return false; // It is where it belongs.
    move.resume = true;
    // On the way back it stays behind by the jitter, as spindlePosAvg does.
    move.lineCount = f.lineCount - (forward ? 0 : ENCODER_BACKLASH);
    move.lineTravel = forward ? -f.line.behind - gone : f.line.behind + gone;
    move.stepsPerCount = forward ? f.line.stepsPerCount : -f.line.stepsPerCount;
  }
  if (forward) {
    if (isinf(f.line.endBraking)) move.endDeceleration = motion::Move::deadStop;
    else if (f.line.endBraking > a->acceleration) move.endDeceleration = min(f.line.endBraking, 1e9);
  }
  return startAxisMove(a, forward ? f.end : f.start, forward ? direction : -direction, move);
}

bool axisFollow(Axis* a, long end, const SpindleLine& line) {
  int i = axisOwnerIndex(a);
  if (i < 0 || axisFollows[i].live || a->disabled || end == a->pos || line.startAngle < 0 || line.startAngle >= ENCODER_STEPS_INT || line.stepsPerCount <= 0 || line.behind < 0) return false;
  HardwareFollow f;
  f.start = a->pos;
  f.end = end;
  f.line = line;
  if (!startFollowMove(a, f)) return false;
  f.live = true;
  axisFollows[i] = f;
  lastFollowUs = micros();
  motion::needSpindle(true);
  motion::wakeWorker();
  return true;
}

// Between two moves of a path: it is done, or needs the next one.
void nextFollowMove(Axis* a, int i) {
  HardwareFollow& f = axisFollows[i];
  if (f.slowing || a->pos == f.end) {
    f.live = false;
    return;
  }
  if (a->pos == f.start) f.launched = false; // Only the angle matters there.
  startFollowMove(a, f);
}

void requestAxisSlow(int i) {
  const auto& p = axisOwners[i].last;
  const auto& move = motion::slots[i].command;
  double boundary = p.actual + ceil(1.05 * axisBrakingSteps(i));
  if (boundary >= move.motor.target) {
    // Near the end it slows down in time by itself. But along the spindle it may never get there, if
    // that stops. So keep asking, and end it once it is slow.
    if (!axisOwners[i].follows) axisSlowRequested[i] = false;
    if (!axisOwners[i].follows || p.rate > 1.1 * move.startRate) return;
    boundary = move.motor.target;
  }
  if (motion::slots[i].requestBrake(uint32_t(boundary))) axisSlowRequested[i] = false;
}

void axisSlowToStop(Axis* a) {
  int i = axisOwnerIndex(a);
  if (i < 0) return;
  if (axisFollows[i].live) {
    axisFollows[i].slowing = true;
    if (!axisOwners[i].active()) axisFollows[i].live = false;
  }
  if (axisOwners[i].active() && motion::slots[i].brakeBoundary.load() == 0) axisSlowRequested[i] = true;
}

AxisReport axisReport(const Axis* a) {
  int i = axisOwnerIndex(a);
  if (i < 0 || !isAxisOwned(a)) return {false, false, a->pos, 0};
  const HardwareFollow& f = axisFollows[i];
  const auto& p = axisOwners[i].last;
  if (f.live && f.launched && (!axisOwners[i].active() || (!p.following && p.actual == 0))) {
    // Between two moves, or the next one hasn't made a step yet.
    double wanted = (spindleCount - f.lineCount) * f.line.stepsPerCount - f.line.behind;
    return {true, true, a->pos, float(wanted - labs(a->pos - f.start))};
  }
  bool following = p.following && micros() - p.observedUs <= RMT_REPORT_MAX_AGE_US;
  return {true, following, a->pos, following ? p.lineErrorMilli * 0.001f : 0};
}

// Called by loop() for each axis, before moveAxis(). The worker stops the axis if
// this isn't called for 4.5 ms.
void serviceAxisMotion(Axis* a) {
  int i = axisOwnerIndex(a);
  if (i < 0) return;
  HardwareFollow& f = axisFollows[i];
  if (f.live || (axisGears[i].asked && !axisGears[i].lead && !axisGears[i].guided)) lastFollowUs = micros();
  takeAxisRequest(a, i);
  // A run that isn't asked for any more ends with the move that is running.
  if (axisGoals[i].run && !axisGoals[i].asked && !axisOwners[i].active()) axisGoals[i].live = axisGoals[i].run = false;
  if (axisOwners[i].active()) {
    if (!f.live && xSemaphoreTake(a->mutex, 1) == pdTRUE) {
      keepAxisMoveRight(a, i);
      xSemaphoreGive(a->mutex);
    }
    axisGears[i].asked = axisGoals[i].asked = false;
    if (axisSlowRequested[i] && xSemaphoreTake(a->mutex, 1) == pdTRUE) {
      bool recalled = axisOwners[i].recallLocked(*a);
      xSemaphoreGive(a->mutex);
      if (recalled) {
        f.live = false;
        axisGears[i].moving = false;
        releaseAxis(i);
        return;
      }
      if (axisOwners[i].last.observedUs != 0) requestAxisSlow(i);
    }
    if (xSemaphoreTake(a->mutex, 1) != pdTRUE) return;
    bool good = axisOwners[i].pollLocked(*a, micros());
    xSemaphoreGive(a->mutex);
    if (!good) stopAxisMotion("Lost position, restart and set zero. ", motion::slots[i].reason.load());
    if (good && f.live && !f.launched && axisOwners[i].last.launched) {
      f.launched = true;
      f.lineCount = axisOwners[i].last.launchCount;
    }
    if (good && !axisOwners[i].active()) {
      axisGears[i].moving = false;
      releaseAxis(i);
      if (f.live) nextFollowMove(a, i);
    }
  } else if (f.live) {
    nextFollowMove(a, i);
  } else if (axisGears[i].asked || axisGoals[i].live) {
    nextAxisMove(a, i);
    axisGears[i].asked = axisGoals[i].asked = false;
  } else if (a == &z && micros() - lastFollowUs > RMT_CAPTURE_KEEP_US) {
    motion::needSpindle(false);
  }
}

// Positions are about to change meaning, or the operation is off. Stops both axes
// within the steps already granted and waits until the count is confirmed, about 11 ms.
void cancelAxisMotion(Axis* a) {
  int i = axisOwnerIndex(a);
  if (i < 0) return;
  axisFollows[i].live = false;
  axisRequests[i].waiting = false;
  axisGoals[i].live = false;
  axisGears[i].asked = axisGears[i].moving = false;
  if (!axisOwners[i].active()) return;
  for (int ms = 0; ms < 100; ms++) {
    if (xSemaphoreTake(a->mutex, 1) == pdTRUE) {
      bool good = axisOwners[i].recallLocked(*a);
      if (!good) {
        motion::slots[i].withdraw();
        good = axisOwners[i].pollLocked(*a, micros());
      }
      xSemaphoreGive(a->mutex);
      if (!good) break;
      if (!axisOwners[i].active()) {
        releaseAxis(i);
        return;
      }
    }
    DELAY(1);
  }
  stopAxisMotion("Lost position, restart and set zero. ", motion::slots[i].reason.load());
}

// Where a handwheel or knob count comes from. Counting real steps takes two of the
// four hardware counters, so X and Y inputs are counted with pin interrupts.
SoftEncoder softEncoders[2];

SoftEncoder* softEncoder(PulseCounter counter) {
  return counter == PULSE_COUNTER_X ? &softEncoders[0] : counter == PULSE_COUNTER_Y ? &softEncoders[1] : nullptr;
}

bool readPulseCounter(PulseCounter counter, int* count) {
  *count = 0;
  if (SoftEncoder* soft = softEncoder(counter)) {
    *count = soft->count.load(std::memory_order_relaxed);
    return pulseCountersReady;
  }
  return pulseUnits[counter] != nullptr && pcnt_unit_get_count(pulseUnits[counter], count) == ESP_OK;
}

void clearPulseCounter(PulseCounter counter) {
  if (SoftEncoder* soft = softEncoder(counter)) soft->count.store(0, std::memory_order_relaxed);
  else pcnt_unit_clear_count(pulseUnits[counter]);
}
