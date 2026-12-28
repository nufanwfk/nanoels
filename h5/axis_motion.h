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
// This is the stock version. It moves the target and lets moveAxis() step.
#pragma once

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

// ---------------------------------------------------------------- stock version

long spindleModulo(long value);
bool stepToContinuous(Axis* a, long newPos);

enum AxisRequest { AXIS_NONE, AXIS_GO_TO, AXIS_FOLLOW, AXIS_SLOW };

struct AxisMotion {
  AxisRequest request;
  long start, end;
  SpindleLine line;
  int angle;    // Last spindle angle seen.
  long counts;  // Encoder counts since the start angle, negative before it.
  long countsAvg; // The same without the jitter of the encoder when it turns around.
  long reached; // Last target, in steps from start.
  double error;
  double endBraking; // 0 for the acceleration setting.
  // The speed that it really moves at, while following.
  long speedPos;
  unsigned long speedUs;
  double speed; // Negative until it is known.
};
const unsigned long AXIS_SPEED_US = 4000; // Measured over this time.
AxisMotion axisMotions[3];

AxisMotion* axisMotion(const Axis* a) {
  return &axisMotions[a == &z ? 0 : a == &x ? 1 : 2];
}

void finishAxisMotion(Axis* a) {
  a->speedMax = a->speedManualMove;
  axisMotion(a)->request = AXIS_NONE;
  axisMotion(a)->endBraking = 0;
}

// Positions are about to change meaning, or the operation is off.
void cancelAxisMotion(Axis* a) {
  if (axisMotion(a)->request != AXIS_NONE) finishAxisMotion(a);
}

void measureAxisSpeed(Axis* a) {
  AxisMotion* m = axisMotion(a);
  unsigned long us = micros() - m->speedUs;
  if (us < AXIS_SPEED_US) return;
  m->speed = labs(a->pos - m->speedPos) * 1000000.0 / us;
  m->speedPos = a->pos;
  m->speedUs += us;
}

// moveAxis() keeps its own speed. While following, that is only a limit, which can be far
// above how fast the axis moves. While it catches up, the axis does move that fast.
long axisSpeedNow(const Axis* a) {
  const AxisMotion* m = axisMotion(a);
  if (m->request != AXIS_FOLLOW || m->speed < 0) return long(a->speed);
  // It can be a step off, and have sped up since.
  double most = m->speed + 1000000.0 / AXIS_SPEED_US + a->acceleration * 2 * (AXIS_SPEED_US / 1000000.0);
  return min(long(a->speed), long(most));
}

double axisBraking(const Axis* a) {
  const AxisMotion* m = axisMotion(a);
  return m->endBraking ? m->endBraking : a->acceleration;
}

long stepsToStop(const Axis* a, long speed) {
  if (speed <= a->speedStart) return 1;
  return ceil((double(speed) * speed - double(a->speedStart) * a->speedStart) / (2.0 * axisBraking(a))) + 1;
}

// Fastest speed that can still stop in this many steps.
long speedToStopIn(const Axis* a, long steps) {
  if (isinf(axisBraking(a))) return LONG_MAX;
  return min(1e9, sqrt(double(a->speedStart) * a->speedStart + 2.0 * axisBraking(a) * steps));
}

void brakeAxis(Axis* a, long stop, long speed) {
  AxisMotion* m = axisMotion(a);
  if (!stepToContinuous(a, stop)) return;
  a->speedMax = max(speed, a->speedStart); // moveAxis() drops to this on its next step.
  m->request = AXIS_SLOW;
  m->end = stop;
}

bool axisGoTo(Axis* a, long pos) {
  AxisMotion* m = axisMotion(a);
  if (m->request == AXIS_GO_TO && m->end == pos) return true;
  if (m->request != AXIS_NONE || a->movingManually || a->disabled) return false;
  if (a->pos == pos && a->pendingPos == 0) return true;
  // stepToFinal() would crawl: moveAxis() only speeds up while it is further away
  // than it needs to stop from full speed.
  a->speedMax = min(a->speedManualMove, speedToStopIn(a, labs(pos - a->pos)));
  if (!stepToContinuous(a, pos)) return false;
  m->request = AXIS_GO_TO;
  m->end = pos;
  return true;
}

bool axisFollow(Axis* a, long end, const SpindleLine& line) {
  AxisMotion* m = axisMotion(a);
  if (m->request != AXIS_NONE || a->movingManually || a->disabled || a->pendingPos != 0 || end == a->pos ||
      line.startAngle < 0 || line.startAngle >= ENCODER_STEPS_INT || line.stepsPerCount <= 0 || line.behind < 0) return false;
  m->start = a->pos;
  m->end = end;
  m->line = line;
  m->angle = spindleModulo(spindlePosGlobal);
  m->counts = -spindleModulo(line.startAngle - m->angle);
  if (m->counts == 0) m->counts = -ENCODER_STEPS_INT; // This pass may be partly over, take the next one.
  m->countsAvg = m->counts;
  m->reached = 0;
  m->error = 0;
  m->endBraking = line.endBraking;
  m->speedPos = a->pos;
  m->speedUs = micros();
  m->speed = -1;
  m->request = AXIS_FOLLOW;
  return true;
}

void axisSlowToStop(Axis* a) {
  AxisMotion* m = axisMotion(a);
  if (m->request == AXIS_FOLLOW && m->countsAvg < 0 && a->pendingPos == 0) {
    finishAxisMotion(a); // Hasn't started, or is back at the start.
    return;
  }
  if (m->request != AXIS_FOLLOW && m->request != AXIS_GO_TO) return;
  long speed = axisSpeedNow(a);
  if (m->request == AXIS_FOLLOW && a->pendingPos != 0 && (a->pendingPos > 0) != (m->end > m->start)) {
    // On its way back.
    long back = labs(a->pos - m->start), steps = min(stepsToStop(a, speed), back);
    m->endBraking = steps == back ? INFINITY : 0;
    brakeAxis(a, a->pos + (m->end > m->start ? -steps : steps), speed);
    return;
  }
  long left = m->end - a->pos;
  // Only brake harder if the end is too near.
  double endBraking = m->endBraking;
  m->endBraking = 0;
  if (stepsToStop(a, speed) > labs(left)) m->endBraking = endBraking;
  long steps = min(stepsToStop(a, speed), labs(left));
  brakeAxis(a, a->pos + (left > 0 ? steps : -steps), speed);
}

AxisReport axisReport(const Axis* a) {
  const AxisMotion* m = axisMotion(a);
  bool following = m->request == AXIS_FOLLOW && m->countsAvg >= 0;
  return {m->request != AXIS_NONE, following, a->pos, following ? float(m->error) : 0};
}

// Steady acceleration by spindle angle that meets the path at the path's own pace.
double pathTravel(const SpindleLine& line, long counts) {
  double travel = counts * line.stepsPerCount;
  if (travel >= 2 * line.behind) return travel - line.behind;
  return travel * travel / (4 * line.behind);
}

// Called by loop() for each axis, before moveAxis().
void serviceAxisMotion(Axis* a) {
  AxisMotion* m = axisMotion(a);
  if (m->request == AXIS_NONE) return;
  if (m->request == AXIS_FOLLOW) {
    measureAxisSpeed(a);
    int angle = spindleModulo(spindlePosGlobal);
    int delta = angle - m->angle;
    if (delta > ENCODER_STEPS_INT / 2) delta -= ENCODER_STEPS_INT;
    if (delta < -ENCODER_STEPS_INT / 2) delta += ENCODER_STEPS_INT;
    m->angle = angle;
    m->counts += delta;
    if (m->counts > m->countsAvg) m->countsAvg = m->counts;
    else if (m->counts < m->countsAvg - ENCODER_BACKLASH) m->countsAvg = m->counts + ENCODER_BACKLASH;
    // Before the start only the angle matters.
    if (m->countsAvg < -ENCODER_STEPS_INT) {
      m->counts += ENCODER_STEPS_INT;
      m->countsAvg += ENCODER_STEPS_INT;
    }
    if (m->countsAvg >= 0 || m->reached > 0) {
      int direction = m->end > m->start ? 1 : -1;
      double travel = m->countsAvg * m->line.stepsPerCount - m->line.behind;
      m->error = travel - direction * (a->pos - m->start);
      // Never pass the start or the end.
      long target = m->countsAvg <= 0 ? 0 : min(long(floor(pathTravel(m->line, m->countsAvg))), labs(m->end - m->start));
      bool forward = target >= m->reached;
      if (target != m->reached) {
        a->speedMax = LONG_MAX; // Keep up with the spindle, as in ordinary threading.
        if (stepToContinuous(a, m->start + direction * target)) m->reached = target;
      }
      long speed = axisSpeedNow(a);
      // Without braking it follows up to the end, where the target stays.
      bool brakes = !isinf(axisBraking(a));
      if (brakes && forward && m->reached > 0 && labs(m->end - a->pos) <= stepsToStop(a, speed)) brakeAxis(a, m->end, speed);
    }
  } else if (m->request == AXIS_SLOW) {
    a->speedMax = min(a->speedMax, speedToStopIn(a, labs(m->end - a->pos)));
  } else {
    a->speedMax = min(a->speedManualMove, speedToStopIn(a, abs(a->pendingPos)));
  }
  if (a->pos == m->end && a->pendingPos == 0) finishAxisMotion(a);
}
