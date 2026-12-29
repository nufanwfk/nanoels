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
// Like the gears of a lathe, both ways: at steps for each count of spindlePosAvg, from low to
// high. Ask in every loop, with whatever is right then. It ends when the asking stops.
bool axisFollowGears(Axis* a, long low, long high, double steps);
// Follows until it has to slow down to stop at end.
bool axisFollow(Axis* a, long end, const SpindleLine& line);
// Slow down as fast as the axis can and stop, at the latest at the end of the request.
void axisSlowToStop(Axis* a);
AxisReport axisReport(const Axis* a);

// ---------------------------------------------------------------- hardware version

long spindleModulo(long value);
void setDir(Axis* a, bool dir);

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
  long moveSpeed; // Of the move that is running.
};
HardwareGoal axisGoals[2];
// The last axisFollowGears(), and what the move that is running was made for.
struct HardwareGears {
  bool asked = false;  // Since the last service.
  bool moving = false; // The move that is running, or the last one, is for gears.
  long low, high;
  double steps;
  long zero;           // Encoder count at which pos is 0.
  int moveWay;
  long moveEnd, moveZero;
  double moveSteps;
  unsigned long restSince; // In micros(), 0 is not at rest.
  bool resting = false;    // The spindle stands still, and the last target was restTarget.
  long restTarget;
};
HardwareGears axisGears[2];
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
bool startAxisMove(Axis* a, long pos, int direction, motion::Move& move, long speed = 0) {
  int i = axisOwnerIndex(a);
  if (i < 0 || axisOwners[i].active() || a->movingManually || a->disabled || a->pendingPos != 0) return false;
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
  move.maxRate = min(speed > 0 ? speed : a->speedManualMove, maxAxisSpeed());
  move.startRate = min(a->speedStart, long(move.maxRate));
  move.acceleration = a->acceleration;
  move.deceleration = a->acceleration;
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
  motion::Move move;
  return startAxisMove(a, pos, pos > a->pos ? 1 : -1, move);
}

bool axisMoveTo(Axis* a, long pos, long speed) {
  int i = axisOwnerIndex(a);
  if (i < 0 || axisFollows[i].live || a->movingManually || a->disabled) return false;
  axisGoals[i].pos = pos;
  axisGoals[i].speed = speed > 0 ? min(speed, a->speedManualMove) : a->speedManualMove;
  axisGoals[i].live = true;
  return true;
}

bool axisFollowGears(Axis* a, long low, long high, double steps) {
  int i = axisOwnerIndex(a);
  if (i < 0 || axisFollows[i].live || a->movingManually || a->disabled || steps == 0 || low > high) return false;
  // Without a stop there is always enough room left.
  const long far = 500000000;
  HardwareGears& g = axisGears[i];
  g.low = max(low, a->pos - far);
  g.high = min(high, a->pos + far);
  g.steps = steps;
  g.zero = spindleCount - spindlePos;
  g.asked = true;
  axisGoals[i].live = false;
  return true;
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
  return lround(max(double(g.low), min(double(g.high), spindlePosAvg * g.steps)));
}

// The move that is running isn't right any more.
bool isAxisMoveOutdated(Axis* a, int i) {
  const HardwareGoal& goal = axisGoals[i];
  HardwareGears& g = axisGears[i];
  if (!g.moving) return g.asked || (goal.live && (goal.pos != axisOwners[i].ledger.move.toolGoal || goal.speed != goal.moveSpeed));
  if (!g.asked || g.steps != g.moveSteps || g.zero != g.moveZero) return true;
  if (!motion::slots[i].command.follow) return false; // A short move, or on its way to a stop.
  // A stop that was moved only matters close to it.
  long end = g.moveWay > 0 ? g.high : g.low;
  if (end != g.moveEnd && g.moveWay * (g.moveWay > 0 ? min(end, g.moveEnd) - a->pos : max(end, g.moveEnd) - a->pos) < 1.05 * axisBrakingSteps(i)) return true;
  // At rest for a while, as near as a move along the spindle gets. Without one the flash can be
  // used, to save the positions.
  if (labs(gearsTarget(g) - a->pos) > ENCODER_BACKLASH * fabs(g.steps) + 2 || micros() - a->stepStartUs < 200000) g.restSince = 0;
  else if (g.restSince == 0) g.restSince = max(1UL, micros());
  if (g.restSince == 0 || micros() - g.restSince < 200000) return false;
  g.resting = true;
  g.restTarget = gearsTarget(g);
  return true;
}

// The axis is free. Start the next move, if one is needed.
void nextAxisMove(Axis* a, int i) {
  HardwareGoal& goal = axisGoals[i];
  HardwareGears& g = axisGears[i];
  g.moving = false;
  if (g.asked) {
    prepareAxisGears();
    long target = gearsTarget(g);
    if (target == a->pos) return;
    if (g.resting && target != g.restTarget) g.resting = false;
    int way = target > a->pos ? 1 : -1, countWay = g.steps > 0 ? way : -way;
    motion::Move move;
    // Outside of the stops it first goes to the nearest one, wherever the spindle is.
    bool outside = a->pos < g.low || a->pos > g.high;
    bool follow = !outside && !g.resting; // At rest, the last few steps are an ordinary move.
    move.follow = move.resume = follow;
    move.countsPerTurn = ENCODER_STEPS_INT;
    move.jitter = ENCODER_BACKLASH;
    // Backwards it stays behind by the jitter, as spindlePosAvg does.
    move.lineCount = g.zero + a->pos / g.steps - (countWay > 0 ? 0 : ENCODER_BACKLASH);
    move.lineTravel = 0;
    move.stepsPerCount = countWay * fabs(g.steps);
    if (follow) move.endDeceleration = motion::Move::deadStop;
    g.moveEnd = follow ? (way > 0 ? g.high : g.low) : target;
    // Keep up with the spindle, as far as the step pulses allow.
    if (!startAxisMove(a, g.moveEnd, way, move, follow ? maxAxisSpeed() : 0)) return;
    g.moving = true;
    g.moveWay = way;
    g.moveZero = g.zero;
    g.moveSteps = g.steps;
    g.restSince = 0;
  } else if (goal.live) {
    if (goal.pos == a->pos && a->pendingPos == 0) {
      goal.live = false;
      return;
    }
    motion::Move move;
    if (startAxisMove(a, goal.pos, goal.pos > a->pos ? 1 : -1, move, goal.speed)) goal.moveSpeed = goal.speed;
  }
}

// Nothing left to do, also not the last step that was sent.
bool isAxisAtRest(const Axis* a) {
  int i = axisOwnerIndex(a);
  return a->pendingPos == 0 && !isAxisOwned(a) && (i < 0 || !axisGoals[i].live);
}

// By the last axisMoveTo().
bool isAxisMovingTo(const Axis* a, long pos) {
  int i = axisOwnerIndex(a);
  return i >= 0 && axisGoals[i].live && axisGoals[i].pos == pos;
}

// For a new pitch: slow down first. False until both axes have left the gears.
bool restAxisGears() {
  bool rest = true;
  for (Axis* a : {&z, &x}) {
    int i = axisOwnerIndex(a);
    if (!axisGears[i].moving || !axisOwners[i].active()) continue;
    axisSlowToStop(a);
    rest = false;
  }
  return rest;
}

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
  if (i < 0 || axisFollows[i].live || end == a->pos || line.startAngle < 0 || line.startAngle >= ENCODER_STEPS_INT || line.stepsPerCount <= 0 || line.behind < 0) return false;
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
  // Near the end it already slows down in time by itself.
  if (boundary >= move.motor.target || motion::slots[i].requestBrake(uint32_t(boundary))) axisSlowRequested[i] = false;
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
  if (f.live || axisGears[i].asked) lastFollowUs = micros();
  if (axisOwners[i].active()) {
    if (!f.live && isAxisMoveOutdated(a, i)) axisSlowToStop(a);
    axisGears[i].asked = false;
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
    axisGears[i].asked = false;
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
