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
bool startAxisMove(Axis* a, long pos, int direction, motion::Move& move) {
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
  move.startRate = a->speedStart;
  move.maxRate = min(a->speedManualMove, maxAxisSpeed());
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
  if (i >= 0 && axisFollows[i].live) return false;
  if (i >= 0 && axisOwners[i].active()) {
    const auto& move = axisOwners[i].ledger.move;
    return !axisSlowRequested[i] && motion::slots[i].brakeBoundary.load() == 0 && move.toolGoal == pos;
  }
  if (a->pos == pos && a->pendingPos == 0) return true;
  motion::Move move;
  return startAxisMove(a, pos, pos > a->pos ? 1 : -1, move);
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
  double rate = max(p.rate, move.startRate);
  double start = move.startRate;
  double steps = (rate * rate - start * start) / (2 * RMT_USABLE_ACCELERATION * move.deceleration) + 0.022 * rate + 4;
  double boundary = p.actual + ceil(1.05 * steps);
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
  if (f.live) lastFollowUs = micros();
  if (axisOwners[i].active()) {
    if (axisSlowRequested[i] && xSemaphoreTake(a->mutex, 1) == pdTRUE) {
      bool recalled = axisOwners[i].recallLocked(*a);
      xSemaphoreGive(a->mutex);
      if (recalled) {
        f.live = false;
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
      releaseAxis(i);
      if (f.live) nextFollowMove(a, i);
    }
  } else if (f.live) {
    nextFollowMove(a, i);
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
