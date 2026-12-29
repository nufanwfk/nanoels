// Moves the axes together along a path of straight pieces, without stopping where the
// pieces join smoothly. Arcs are many short pieces. Every piece ends exactly at its point.
//
// A mode or the G-code task adds pieces while the axes move. The path always keeps room to
// stop at the end of the last piece, so it is safe to be late with the next one: the axes
// just stop there and go on when it comes.
//
// One task adds, and loop() moves. Positions don't change when an axis is zeroed. Turning the
// operation off drops the path.
//
// The speed changes with the accelerations of the axes. Where the direction changes, no axis
// changes its speed by more than its start speed, which it can do at once.
//
// This version works out where the path is by now, and the hardware moves Z and X along with that, see
// axisGuide(). Y still gets its steps from moveAxis().
#pragma once
#include <atomic>

const int PATH_AXES = 3; // Z, X, Y
struct PathPoint {
  long pos[PATH_AXES]; // Axis::pos + Axis::originPos, in steps
};

// Where the path ends, which is where the axes are if there is none. Start here.
PathPoint pathEnd();
// Speed is along the path, in deci-microns per second. Returns false if there is no room, try
// again. The id is for pathPending(), and only has to change from one command to the next.
bool pathAdd(const PathPoint& point, float speed, uint32_t id);
bool pathBusy();
// How many ids aren't finished yet.
int pathPending();
// Slow down and wait, for example while the spindle stands still.
void pathHold(bool hold);

// ---------------------------------------------------------------- hardware version

bool stepToContinuous(Axis* a, long newPos);
bool stepToFinal(Axis* a, long newPos);

const int PATH_SIZE = 64;
const float PATH_ACCELERATION = 0.5;        // Part of the acceleration for changing the speed.
const float PATH_CORNER_ACCELERATION = 0.4; // Part of it for changing the direction.

const float PATH_TURN_SPEED = 100;          // Steps per second of an axis that turns around. It needs a moment for that.

const float PATH_LAG = 4;     // Steps that an axis may be behind before the path waits for it,
const float PATH_LAG_STOP = 12; // more and more up to here.

struct PathPiece {
  PathPoint start, end;
  float length;          // Deci-microns.
  float part[PATH_AXES]; // Steps per deci-micron, with sign.
  float speedSq;         // Highest speed, squared. In deci-microns per second, like all of these.
  float acceleration;
  float cornerSq;        // Highest speed into this piece from the one before. 0 to stop first.
  uint32_t id;
  std::atomic<float> exitSq; // Highest speed at its end that leaves room to stop.
};

struct PathMotion {
  PathPiece pieces[PATH_SIZE];
  std::atomic<uint32_t> head{0}; // Next to add. Only changed by the task that adds.
  std::atomic<uint32_t> tail{0}; // Moving now. Only changed by loop().
  int direction[PATH_AXES] = {}; // Of the last piece that moved this axis.
  std::atomic<bool> hold{false};
  // Of the piece that is moving.
  bool started = false, takingUp = false;
  float at = 0, speed = 0, acceleration = 0;
  float pace = 1; // Part of the speed that it really goes at, while it waits for an axis.
  // How far each axis goes in one direction, as Axis::pos + Axis::originPos, and which. Without a stop and
  // from the piece that is moving now.
  long runEnd[PATH_AXES];
  int runWay[PATH_AXES] = {}; // 0 is not at all.
  uint32_t runHead, runTail;  // For which it was found.
  unsigned long lastUs = 0;
};
PathMotion path;

Axis* pathAxis(int i) {
  return i == 0 ? &z : i == 1 ? &x : &y;
}

bool pathBusy() {
  return path.head.load() != path.tail.load();
}

PathPoint pathEnd() {
  uint32_t head = path.head.load();
  if (head != path.tail.load()) return path.pieces[(head - 1) % PATH_SIZE].end;
  PathPoint p;
  for (int i = 0; i < PATH_AXES; i++) p.pos[i] = pathAxis(i)->pos + pathAxis(i)->originPos;
  return p;
}

int pathPending() {
  int count = 0;
  uint32_t head = path.head.load();
  for (uint32_t i = path.tail.load(); i != head; i++) {
    if (i + 1 == head || path.pieces[i % PATH_SIZE].id != path.pieces[(i + 1) % PATH_SIZE].id) count++;
  }
  return count;
}

void pathHold(bool hold) {
  path.hold = hold;
}

// Speed that every axis can start and stop with at once.
float pathStartSpeed(const PathPiece& p) {
  float speed = INFINITY;
  for (int i = 0; i < PATH_AXES; i++) {
    if (p.part[i] != 0) speed = min(speed, pathAxis(i)->speedStart / fabsf(p.part[i]));
  }
  return speed;
}

// Highest speed from piece a into piece b. 0 if an axis turns around and has backlash.
float pathCornerSpeed(const PathPiece& a, const PathPiece& b) {
  float speed = INFINITY;
  float shorter = min(a.length, b.length);
  for (int i = 0; i < PATH_AXES; i++) {
    const Axis* axis = pathAxis(i);
    int direction = b.part[i] > 0 ? 1 : b.part[i] < 0 ? -1 : 0;
    if (axis->backlashSteps > 0 && direction != 0 && direction != path.direction[i]) return 0;
    if (axisOwnerIndex(axis) >= 0 && direction != 0 && direction != path.direction[i]) speed = min(speed, PATH_TURN_SPEED / max(fabsf(a.part[i]), fabsf(b.part[i])));
    float change = fabsf(b.part[i] - a.part[i]);
    if (change < 1e-9f) continue;
    speed = min(speed, axis->speedStart / change);
    // Many small changes in a row, as in an arc, are an acceleration.
    speed = min(speed, sqrtf(PATH_CORNER_ACCELERATION * axis->acceleration * shorter / change));
  }
  return speed;
}

bool pathAdd(const PathPoint& point, float speed, uint32_t id) {
  uint32_t head = path.head.load();
  uint32_t tail = path.tail.load();
  if (head - tail >= PATH_SIZE - 1) return false;
  PathPiece& p = path.pieces[head % PATH_SIZE];
  p.start = pathEnd();
  p.end = point;
  p.id = id;
  float squares = 0;
  for (int i = 0; i < PATH_AXES; i++) {
    const Axis* axis = pathAxis(i);
    float du = (point.pos[i] - p.start.pos[i]) * (axis->screwPitch / axis->motorSteps);
    squares += du * du;
  }
  if (squares == 0) return true;
  p.length = sqrtf(squares);
  p.acceleration = INFINITY;
  for (int i = 0; i < PATH_AXES; i++) {
    const Axis* axis = pathAxis(i);
    p.part[i] = (point.pos[i] - p.start.pos[i]) / p.length;
    if (p.part[i] == 0) continue;
    speed = min(speed, axis->speedManualMove / fabsf(p.part[i]));
    p.acceleration = min(p.acceleration, PATH_ACCELERATION * axis->acceleration / fabsf(p.part[i]));
  }
  p.speedSq = speed * speed;
  float startSq = min(p.speedSq, pathStartSpeed(p) * pathStartSpeed(p));
  p.exitSq = startSq;
  p.cornerSq = 0;
  if (head == tail) {
    // It may have been moved in another way since. See on which side the backlash is.
    for (int i = 0; i < PATH_AXES; i++) {
      const Axis* axis = pathAxis(i);
      path.direction[i] = axis->motorPos >= axis->pos ? 1 : axis->motorPos <= axis->pos - axis->backlashSteps ? -1 : 0;
    }
  } else {
    const PathPiece& before = path.pieces[(head - 1) % PATH_SIZE];
    float corner = pathCornerSpeed(before, p);
    p.cornerSq = min(corner * corner, min(before.speedSq, p.speedSq));
  }
  for (int i = 0; i < PATH_AXES; i++) {
    if (p.part[i] != 0) path.direction[i] = p.part[i] > 0 ? 1 : -1;
  }
  path.head = head + 1;
  // Now the pieces before it may end faster. From the last to the first, so that loop() never
  // sees a speed that the pieces after it aren't ready for.
  for (uint32_t i = head; i != tail; i--) {
    const PathPiece& after = path.pieces[i % PATH_SIZE];
    PathPiece& piece = path.pieces[(i - 1) % PATH_SIZE];
    float exitSq = min(after.cornerSq, after.exitSq + 2 * after.acceleration * after.length);
    if (after.cornerSq == 0) exitSq = min(piece.speedSq, pathStartSpeed(piece) * pathStartSpeed(piece)); // It stops there.
    if (exitSq <= piece.exitSq) break;
    piece.exitSq = exitSq;
  }
  return true;
}

// Not running, or positions are about to change. Only called by loop().
void cancelPath() {
  path.tail = path.head.load();
  path.started = path.takingUp = false;
  path.speed = 0;
  for (int& way : path.runWay) way = 0;
}

// An axis that has got to the end of its run still has to stop before it can turn around, which takes the
// hardware some 15 ms. Until then its run stays.
void findPathRuns(uint32_t tail) {
  uint32_t head = path.head.load();
  for (int i = 0; i < PATH_AXES; i++) {
    const Axis* a = pathAxis(i);
    if (path.runWay[i] != 0 && a->pos + a->originPos == path.runEnd[i] && isAxisAtRest(a)) path.runWay[i] = 0;
    else if (path.runWay[i] != 0 && path.runHead == head && path.runTail == tail) continue;
    for (uint32_t k = tail; k != head; k++) {
      const PathPiece& p = path.pieces[k % PATH_SIZE];
      if (k != tail && p.cornerSq == 0) break;
      int way = p.part[i] > 0 ? 1 : p.part[i] < 0 ? -1 : 0;
      if (path.runWay[i] == 0) {
        if (way == 0 || a->pos + a->originPos == p.end.pos[i]) break; // Nothing to do in this piece.
        path.runWay[i] = way;
      }
      if (way == 0) continue;
      if (way != path.runWay[i]) break;
      path.runEnd[i] = p.end.pos[i];
    }
  }
  path.runHead = head;
  path.runTail = tail;
}

// Whether the axes have made all the steps.
bool pathArrived(const PathPoint& point) {
  for (int i = 0; i < PATH_AXES; i++) {
    const Axis* axis = pathAxis(i);
    if (axis->pendingPos != 0 || axis->pos + axis->originPos != point.pos[i]) return false;
  }
  return true;
}

// Before a piece that starts from a stop: each axis that turns around takes up its backlash and
// makes its first step. Returns true when that is done.
bool pathTakeUp(const PathPiece& p) {
  bool done = true;
  for (int i = 0; i < PATH_AXES; i++) {
    if (p.part[i] == 0) continue;
    Axis* axis = pathAxis(i);
    bool forward = p.part[i] > 0;
    long first = p.start.pos[i] - axis->originPos + (forward ? 1 : -1);
    if (axis->pos == first && axis->pendingPos == 0) continue;
    if (!path.takingUp && (forward ? axis->motorPos >= axis->pos : axis->motorPos <= axis->pos - axis->backlashSteps)) continue;
    axis->speedMax = axis->speedManualMove;
    stepToFinal(axis, first);
    done = false;
  }
  path.takingUp = !done;
  return done;
}

// Go along with this piece.
void pathGuide(int i, const PathPiece& p) {
  if (path.runWay[i] == 0) return;
  Axis* a = pathAxis(i);
  if (p.part[i] * path.runWay[i] < 0) {
    // The path has turned around already.
    axisGuide(a, path.runEnd[i], path.runEnd[i], 0, 0);
    return;
  }
  axisGuide(a, path.runEnd[i], p.start.pos[i] + double(p.part[i]) * path.at, p.part[i] * path.speed * path.pace, p.part[i] * path.acceleration * path.pace);
}

// The path has the limits of speed and acceleration. With its own ramp, moveAxis() would fall
// behind after a corner. So set its speed, with a little more to catch up.
void pathStep(Axis* a, long pos, float part) {
  a->speedMax = LONG_MAX;
  a->speed = 1.25f * fabsf(part) * path.speed + a->speedStart;
  stepToContinuous(a, pos);
}

// Called by loop() before moveAxis().
void servicePath() {
  if (!isOn) {
    if (pathBusy() || path.started) cancelPath();
    return;
  }
  uint32_t tail = path.tail.load();
  unsigned long now = micros();
  if (tail == path.head.load()) return;
  PathPiece* p = &path.pieces[tail % PATH_SIZE];
  if (!path.started) {
    if (path.hold && path.speed == 0) return;
    // From a stop. The axes have to be there, and the backlash taken up.
    if (path.speed == 0) {
      if (!path.takingUp && !pathArrived(p->start)) return;
      if (!pathTakeUp(*p)) return;
      for (int& way : path.runWay) way = 0;
      path.at = 0;
      path.lastUs = now;
    }
    path.started = true;
  }
  findPathRuns(tail);
  float seconds = min((unsigned long)5000, now - path.lastUs) * 1e-6f;
  path.lastUs = now;

  // Speed up, unless it has to slow down for the end of the piece.
  float left = max(0.0f, p->length - path.at);
  float startSpeed = pathStartSpeed(*p);
  float most = sqrtf(min(p->speedSq, p->exitSq.load() + 2 * p->acceleration * left));
  if (path.hold) most = 0;
  float change = p->acceleration * seconds, before = path.speed;
  if (path.speed == 0 && most > 0) path.speed = min(most, startSpeed);
  else if (path.speed < most) path.speed = min(most, path.speed + change);
  else if (path.hold) path.speed = path.speed <= startSpeed ? 0 : path.speed - change;
  else path.speed = most;
  path.acceleration = path.speed == before || before == 0 ? 0 : path.speed > before ? p->acceleration : -p->acceleration;
  // Steps can't always be made in time at high speeds. The other axes then have to wait too.
  long lag = 0;
  for (int i = 0; i < PATH_AXES; i++) {
    AxisReport report = axisReport(pathAxis(i));
    // An axis that still has to stop before it turns around is late too.
    if (report.busy && p->part[i] * path.runWay[i] >= 0) {
      if (report.following) lag = max(lag, long(report.error)); // Not if it is ahead.
      continue;
    }
    if (p->part[i] == 0) continue;
    long target = p->start.pos[i] + lroundf(p->part[i] * path.at) - pathAxis(i)->originPos;
    lag = max(lag, (target - pathAxis(i)->pos) * (p->part[i] > 0 ? 1 : -1));
  }
  path.pace = min(1.0f, max(0.0f, (PATH_LAG_STOP - lag) / (PATH_LAG_STOP - PATH_LAG)));
  path.at += path.speed * path.pace * seconds;

  while (path.at >= p->length) {
    uint32_t next = tail + 1;
    bool last = next == path.head.load();
    bool stop = last || path.pieces[next % PATH_SIZE].cornerSq == 0;
    if (stop) {
      path.at = p->length;
      path.acceleration = 0;
      for (int i = 0; i < PATH_AXES; i++) {
        if (axisOwnerIndex(pathAxis(i)) >= 0) {
          // It only gets here at its start speed, so it can stop at once.
          if (path.runWay[i] != 0) axisGuide(pathAxis(i), path.runEnd[i], p->end.pos[i], 0, 0);
          continue;
        }
        if (p->part[i] == 0) continue;
        pathStep(pathAxis(i), p->end.pos[i] - pathAxis(i)->originPos, p->part[i]);
      }
      if (!pathArrived(p->end)) return;
      for (int i = 0; i < PATH_AXES; i++) pathAxis(i)->speedMax = pathAxis(i)->speedManualMove;
      path.speed = 0;
      path.started = false;
      path.tail = next;
      return;
    }
    path.at -= p->length;
    path.tail = tail = next;
    p = &path.pieces[tail % PATH_SIZE];
    findPathRuns(tail);
  }
  for (int i = 0; i < PATH_AXES; i++) {
    if (axisOwnerIndex(pathAxis(i)) >= 0) {
      pathGuide(i, *p);
      continue;
    }
    if (p->part[i] == 0 && p->start.pos[i] - pathAxis(i)->originPos == pathAxis(i)->pos) continue;
    Axis* axis = pathAxis(i);
    long target = p->start.pos[i] + lroundf(p->part[i] * path.at) - axis->originPos;
    // The first step was made while it took up the backlash. Never go back for it.
    if ((target - axis->pos) * p->part[i] < 0) continue;
    pathStep(axis, target, p->part[i]);
  }
}
