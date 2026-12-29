// G-code moves and modes. The same code runs a program, scans a saved one before it starts,
// and does the dry run for a sender, so that they can't disagree.
//
// Moves go to the path queue and join without a stop where the speed allows it. The program
// is responsible for a safe path. Only taskGcode runs commands, one after the other.
#pragma once

struct GcodeState {
  // Program state.
  bool absolute = true;
  bool inch = false;
  int motion = 1;      // Last of G0 to G3, for lines with only axis words.
  bool slowed = false; // The last command was a G32 with DITE, which ends the thread.
  float feed = GCODE_FEED_DEFAULT_DU_SEC;
  // Checking only: nothing moves, and pos is where the program would be.
  bool check = false;
  PathPoint pos;
  int line = 0;
  int errors = 0;
  int errorLine = 0;
  String error;        // The first one.
  bool pastStop = false;
  int stopLine = 0;    // First line that goes past a stop.
  long past[4] = {};   // Farthest past the left and right stop of Z, and of X, in steps.
};
GcodeState gcodeState;
GcodeState gcodeDryState;
uint32_t gcodeMoveId = 0;

const float GCODE_ARC_TOLERANCE_DU = 20; // Arcs are lines that are this close to it, 0.002 mm.

bool gcodeError(const String& message, const String& command);
void handleGcodeRealtime();
bool G32(GcodeState& g, const String& command);
long gcodeWaitForThreadPhase(Axis* lead, long pitchDu);
bool gcodeMarkThreadOrigin(long spindleAtOrigin);
void setMeasure(int value);

bool hasWord(const String& command, char letter) {
  return command.indexOf(letter) >= 0;
}

bool gcodeFail(GcodeState& g, const String& message, const String& command) {
  if (!g.check) return gcodeError(message, command);
  if (g.errors++ == 0) {
    g.errorLine = g.line;
    g.error = message + " " + command;
  }
  return false;
}

double gcodeUnitDu(const GcodeState& g) {
  return g.inch ? 254000.0 : 10000.0;
}

double axisDu(int i, long steps) {
  return double(steps) * pathAxis(i)->screwPitch / pathAxis(i)->motorSteps;
}

long axisSteps(int i, double du) {
  return lround(du * pathAxis(i)->motorSteps / pathAxis(i)->screwPitch);
}

void gcodeCheckStops(GcodeState& g) {
  for (int i = 0; i < 2; i++) {
    const Axis* a = pathAxis(i);
    long pos = g.pos.pos[i] - a->originPos;
    long left = a->leftStop == LONG_MAX ? 0 : max(0L, pos - a->leftStop);
    long right = a->rightStop == LONG_MIN ? 0 : max(0L, a->rightStop - pos);
    if ((left > 0 || right > 0) && !g.pastStop) {
      g.pastStop = true;
      g.stopLine = g.line;
    }
    g.past[2 * i] = max(g.past[2 * i], left);
    g.past[2 * i + 1] = max(g.past[2 * i + 1], right);
  }
}

// Waits for room in the path. False if it was turned off meanwhile.
bool gcodeMoveTo(GcodeState& g, const PathPoint& point) {
  if (g.check) {
    g.pos = point;
    gcodeCheckStops(g);
    return true;
  }
  while (isOn) {
    if (pathAdd(point, max(g.feed, GCODE_FEED_MIN_DU_SEC), gcodeMoveId)) return true;
    handleGcodeRealtime();
    taskYIELD();
  }
  return false;
}

// Until all moves so far are done. False if it was turned off meanwhile.
bool gcodeWaitPath() {
  while (isOn && pathBusy()) {
    handleGcodeRealtime();
    taskYIELD();
  }
  return isOn;
}

PathPoint gcodeStart(const GcodeState& g) {
  return g.check ? g.pos : pathEnd();
}

PathPoint gcodeTarget(const GcodeState& g, const String& command, PathPoint point) {
  const char names[PATH_AXES] = {z.name, x.name, y.name};
  for (int i = 0; i < PATH_AXES; i++) {
    if (!hasWord(command, names[i]) || (i == 2 && !ACTIVE_Y)) continue;
    long steps = axisSteps(i, getFloat(command, names[i]) * gcodeUnitDu(g));
    point.pos[i] = g.absolute ? steps : point.pos[i] + steps;
  }
  return point;
}

PathPoint gcodeTarget(const GcodeState& g, const String& command) {
  return gcodeTarget(g, command, gcodeStart(g));
}

bool gcodeLine(GcodeState& g, const String& command) {
  gcodeMoveId++;
  gcodeMoveTo(g, gcodeTarget(g, command));
  return true;
}

// G3 turns from +Z to +X, which is counterclockwise with +X up and +Z to the right. The
// center is I in X and K in Z from the start, or comes from the radius R. A negative R is the
// longer way around. X is a radius, as in all other moves.
bool gcodeArc(GcodeState& g, const String& command, bool counterclockwise) {
  PathPoint start = gcodeStart(g);
  PathPoint end = gcodeTarget(g, command);
  if (end.pos[2] != start.pos[2]) return gcodeFail(g, "Arc with Y:", command);
  double z0 = axisDu(0, start.pos[0]), x0 = axisDu(1, start.pos[1]);
  double z1 = axisDu(0, end.pos[0]), x1 = axisDu(1, end.pos[1]);
  double cz, cx;
  bool full = end.pos[0] == start.pos[0] && end.pos[1] == start.pos[1];
  if (hasWord(command, 'R')) {
    double r = getFloat(command, 'R') * gcodeUnitDu(g);
    double dz = z1 - z0, dx = x1 - x0;
    double chord = sqrt(dz * dz + dx * dx);
    if (r == 0 || full) return gcodeFail(g, "Arc needs another end or radius:", command);
    // Rounding can make a half circle a little too wide.
    if (chord > 2 * fabs(r) + 100) return gcodeFail(g, "Arc radius too small:", command);
    double height = sqrt(max(0.0, r * r - chord * chord / 4));
    // To the left of the way from start to end for the short way counterclockwise.
    if (counterclockwise == (r < 0)) height = -height;
    cz = (z0 + z1) / 2 - dx / chord * height;
    cx = (x0 + x1) / 2 + dz / chord * height;
  } else if (hasWord(command, 'I') || hasWord(command, 'K')) {
    cz = z0 + (hasWord(command, 'K') ? getFloat(command, 'K') : 0) * gcodeUnitDu(g);
    cx = x0 + (hasWord(command, 'I') ? getFloat(command, 'I') : 0) * gcodeUnitDu(g);
  } else {
    return gcodeFail(g, "Arc needs I, K or R:", command);
  }
  double r0 = sqrt((z0 - cz) * (z0 - cz) + (x0 - cx) * (x0 - cx));
  double r1 = sqrt((z1 - cz) * (z1 - cz) + (x1 - cx) * (x1 - cx));
  if (r0 == 0) return gcodeFail(g, "Arc needs another center:", command);
  // Programs round their numbers.
  if (fabs(r1 - r0) > max(100.0, r0 / 1000)) return gcodeFail(g, "Arc end isn't on the arc:", command);
  double a0 = atan2(x0 - cx, z0 - cz);
  double sweep = atan2(x1 - cx, z1 - cz) - a0;
  if (full) sweep = 0;
  if (counterclockwise && sweep <= 1e-9) sweep += 2 * M_PI;
  if (!counterclockwise && sweep >= -1e-9) sweep -= 2 * M_PI;
  double most = 2 * acos(1 - min(1.0, GCODE_ARC_TOLERANCE_DU / r0));
  long pieces = ceil(fabs(sweep) / min(most, M_PI / 4));
  gcodeMoveId++;
  for (long i = 1; i <= pieces; i++) {
    PathPoint point = end;
    if (i < pieces) {
      double part = double(i) / pieces;
      double a = a0 + sweep * part, r = r0 + (r1 - r0) * part;
      point.pos[0] = axisSteps(0, cz + r * cos(a));
      point.pos[1] = axisSteps(1, cx + r * sin(a));
    }
    if (!gcodeMoveTo(g, point)) return true;
  }
  return true;
}

bool gcodeMotion(GcodeState& g, const String& command) {
  if (g.motion >= 2) return gcodeArc(g, command, g.motion == 3);
  return gcodeLine(g, command);
}

// One G32 line. Positions are in steps from where the thread started.
struct ThreadLine {
  long start[PATH_AXES], end[PATH_AXES];
  int lead;       // The axis that F is for: Z, or X if Z doesn't move.
  long pitchDu;   // With the sign of the lead.
  double counts;  // Encoder counts it takes.
  double slowing; // DITE, as a part of the line. 0 stops hard at the end.
};

// F is the lead in units per turn. DITE= is the distance before the end over which it slows down.
bool gcodeThreadLine(GcodeState& g, const String& command, const PathPoint& from, const PathPoint& to, ThreadLine& t) {
  double pitch = getFloat(command, 'F') * gcodeUnitDu(g);
  if (pitch <= 0) return gcodeFail(g, "G32 requires positive F pitch", command);
  if (pitch < 1 || pitch > DUPR_MAX) return gcodeFail(g, "G32 F pitch out of range", command);
  if (g.slowed) return gcodeFail(g, "DITE is only for the last G32", command);
  t.lead = -1;
  for (int i = PATH_AXES - 1; i >= 0; i--) {
    t.start[i] = from.pos[i];
    t.end[i] = to.pos[i];
    if (to.pos[i] != from.pos[i]) t.lead = i;
  }
  if (t.lead < 0) return gcodeFail(g, "G32 requires an axis move", command);
  double du = axisDu(t.lead, to.pos[t.lead] - from.pos[t.lead]);
  t.pitchDu = lround(du > 0 ? pitch : -pitch);
  t.counts = fabs(du) / pitch * ENCODER_STEPS_FLOAT;
  if (t.counts < 1) return gcodeFail(g, "G32 move too short for pitch", command);
  t.slowing = 0;
  int word = command.indexOf("DITE=");
  if (word >= 0) {
    double distance = command.substring(word + 5).toFloat() * gcodeUnitDu(g);
    if (distance <= 0) return gcodeFail(g, "DITE requires a distance", command);
    t.slowing = min(1.0, distance / fabs(du));
    g.slowed = true;
  }
  return true;
}

// Takes the next line if it is a G32 and all of it has arrived. Otherwise leaves it alone.
bool gcodeNextThread(String& command) {
  bool saved = mode == MODE_GCODE && gcodeProgramCharIndex > 0 && gcodeProgramCharIndex < gcodeProgram.length();
  int size = saved ? gcodeProgram.length() - gcodeProgramCharIndex : (inBuffer.head + inBuffer.size - inBuffer.tail) % inBuffer.size;
  bool inBrace = false, inSemicolon = false;
  int empty = 0; // Lines without a command. They get an ok too.
  command = "";
  for (int i = 0; i < size; i++) {
    char c = saved ? gcodeProgram.charAt(gcodeProgramCharIndex + i) : inBuffer.buffer[(inBuffer.tail + i) % inBuffer.size];
    if (inBrace) {
      inBrace = c != ')';
    } else if (c == '(') {
      inBrace = true;
    } else if (c == ';' || (inSemicolon && c >= 32)) {
      inSemicolon = true;
    } else if (c > 0 && c < 32) {
      inSemicolon = false;
      if (command.length() == 0) {
        empty++;
        continue;
      }
      if (command.charAt(0) != 'G' || getInt(command, 'G') != 32) return false;
      if (saved) gcodeProgramCharIndex += i + 1;
      else inBuffer.tail = (inBuffer.tail + i + 1) % inBuffer.size;
      if (!saved) {
        for (; empty > 0; empty--) writeBuffer(&outBuffer, "ok\n");
      }
      gcodeNeedsOk = !saved;
      return true;
    } else if (c == 'G' && command.charAt(0) == 'N') {
      command = "G"; // After the line number.
    } else if (c == 'G' || c == 'M' ? command.length() > 0 : strchr("!?~%\"$=", c) != nullptr && c != 0 && !(c == '=' && command.charAt(0) == 'G')) {
      return false; // Two commands in a line, or not a command.
    } else if (c > 32 || (c == 32 && command.length() > 0)) {
      command += c;
    }
  }
  return false;
}

// The line is accepted, so that the sender can send the next one.
void gcodeAccept() {
  if (!gcodeNeedsOk || GCODE_LINES_AHEAD == 0) return;
  writeBuffer(&outBuffer, "ok\n");
  gcodeNeedsOk = false;
}

// The thread that is being cut. G32() adds the lines, and loop() moves the axes along them. Like the modes, it
// doesn't know what makes the steps.
struct GcodeThread {
  std::atomic<bool> running{false};
  ThreadLine line;
  double countsAtStart; // Encoder counts at the start of this line.
  std::atomic<bool> hasNext{false};
  ThreadLine next;
  bool slowing;         // For DITE.
  unsigned long slowUs; // When that began,
  double slowSpeed;     // and how fast it was, in parts of the line per second.
};
GcodeThread gcodeThread;

// All axes to where they belong when this part of the line is done.
void gcodeThreadTo(const GcodeThread& thread, double part) {
  const ThreadLine& t = thread.line;
  Axis* lead = pathAxis(t.lead);
  long travel = t.end[t.lead] - t.start[t.lead];
  bool joins = thread.hasNext;
  for (int i = 0; i < (ACTIVE_Y ? 3 : 2); i++) {
    Axis* a = pathAxis(i);
    long steps = t.end[i] - t.start[i];
    if (steps == 0) {
      // It can still be on its way to the end of the line before.
      if (a->pos != t.end[i]) axisGuide(a, t.end[i] + a->originPos, t.end[i] + a->originPos, 0, 0);
      continue;
    }
    // It doesn't have to stop between two lines.
    long end = joins && (thread.next.end[i] - t.end[i]) * (steps > 0 ? 1 : -1) > 0 ? thread.next.end[i] : t.end[i];
    long low = min(t.start[i], end), high = max(t.start[i], end);
    if (i == t.lead || labs(steps) > labs(travel)) {
      axisFollowCurve(a, low, high, t.start[i] + steps * part, steps / t.counts);
    } else {
      // By where the lead really is, so that a taper stays right when it is late. Not if there are more steps
      // than the lead has, because then it would jump.
      double ratio = double(steps) / travel;
      axisFollowAxis(a, lead, low, high, ratio, t.start[i] - t.start[t.lead] * ratio);
    }
  }
}

// From the speed of the spindle to a stop, evenly over the distance. False when that is over.
bool gcodeThreadSlow(const GcodeThread& thread) {
  const ThreadLine& t = thread.line;
  double seconds = 2 * t.slowing / thread.slowSpeed;
  double at = min(seconds, (micros() - thread.slowUs) / 1e6);
  double speed = thread.slowSpeed * (1 - at / seconds);
  double part = 1 - t.slowing + (thread.slowSpeed + speed) / 2 * at;
  for (int i = 0; i < (ACTIVE_Y ? 3 : 2); i++) {
    Axis* a = pathAxis(i);
    long steps = t.end[i] - t.start[i];
    if (a->pos == t.end[i]) continue;
    double pos = at < seconds ? t.start[i] + steps * part : t.end[i];
    axisGuide(a, t.end[i] + a->originPos, pos + a->originPos, steps * speed, at < seconds ? -steps * thread.slowSpeed / seconds : 0);
  }
  return at < seconds;
}

// Called by loop().
void serviceGcodeThread() {
  GcodeThread& thread = gcodeThread;
  if (!thread.running) return;
  if (!isOn) {
    thread.running = false;
    return;
  }
  double part = (spindlePosAvg - thread.countsAtStart) / thread.line.counts;
  while (part >= 1 && !thread.slowing && thread.hasNext) {
    thread.countsAtStart += thread.line.counts;
    thread.line = thread.next;
    thread.hasNext = false;
    part = (spindlePosAvg - thread.countsAtStart) / thread.line.counts;
  }
  if (!thread.slowing && thread.line.slowing > 0 && part >= 1 - thread.line.slowing) {
    thread.slowing = true;
    thread.slowUs = micros();
    thread.slowSpeed = max(1, getApproxRpm()) / 60.0 * ENCODER_STEPS_FLOAT / thread.line.counts;
  }
  if (thread.slowing) {
    if (gcodeThreadSlow(thread)) return;
  } else {
    gcodeThreadTo(thread, part);
    if (part < 1) return;
  }
  for (int i = 0; i < PATH_AXES; i++) {
    if (pathAxis(i)->pos != thread.line.end[i] || pathAxis(i)->pendingPos != 0) return;
  }
  thread.running = false;
}

// A thread. G32 lines in a row are one thread, without a stop between them.
bool G32(GcodeState& g, const String& first) {
  PathPoint origin = pathEnd();
  ThreadLine t;
  if (!gcodeThreadLine(g, first, origin, gcodeTarget(g, first), t)) return false;
  gcodeAccept();
  long spindleAtOrigin = gcodeWaitForThreadPhase(pathAxis(t.lead), t.pitchDu);
  if (spindleAtOrigin < 0) return true;
  if (!gcodeMarkThreadOrigin(spindleAtOrigin)) return false;
  for (int i = 0; i < PATH_AXES; i++) {
    t.start[i] -= origin.pos[i];
    t.end[i] -= origin.pos[i];
  }
  GcodeThread& thread = gcodeThread;
  thread.line = t;
  thread.countsAtStart = 0;
  thread.slowing = thread.hasNext = false;
  thread.running = true;

  // Get the next line ready while this one is cut, if it is a G32.
  String next;
  PathPoint from;
  bool wrong = false;
  while (isOn && thread.running) {
    if (!thread.hasNext && !wrong && t.slowing == 0 && gcodeNextThread(next)) {
      from = origin;
      for (int i = 0; i < PATH_AXES; i++) from.pos[i] += t.end[i];
      // A mistake in it only counts at the end of this line.
      GcodeState check = g;
      check.check = true;
      if (gcodeThreadLine(check, next, from, gcodeTarget(g, next, from), t)) {
        gcodeAccept();
        g.slowed = check.slowed;
        for (int i = 0; i < PATH_AXES; i++) {
          t.start[i] -= origin.pos[i];
          t.end[i] -= origin.pos[i];
        }
        thread.next = t;
        thread.hasNext = true;
      } else {
        wrong = true;
      }
    }
    handleGcodeRealtime();
    taskYIELD();
  }
  if (!isOn) return true;
  if (wrong) return gcodeThreadLine(g, next, from, gcodeTarget(g, next, from), t);
  if (thread.hasNext) {
    // It came too late to go on without a stop.
    thread.hasNext = false;
    g.slowed = false;
    return G32(g, next);
  }
  return true;
}

// One command. Returns false on an error.
bool gcodeRun(GcodeState& g, String command) {
  command.trim();
  if (command.length() == 0) return !g.check;
  char code = command.charAt(0);
  if (code == 'N') { // Line number.
    int i = 1;
    while (isDigit(command.charAt(i))) i++;
    command = command.substring(i);
    command.trim();
    if (command.length() == 0) return true;
    code = command.charAt(0);
  }
  if (code == 'O' || code == 'S' || code == 'T') return true; // Program number, spindle speed, tool.
  int op = code == 'G' || code == 'M' ? getInt(command, code) : -1;
  bool thread = code == 'G' && op == 32;
  if (!thread) g.slowed = false;
  if (!thread) {
    float feed = getFloat(command, 'F');
    if (feed > 0) g.feed = feed * gcodeUnitDu(g) / 60;
  }
  if (code == 'F') return true;
  if (code == 'M') {
    // Spindle and coolant. The controller has neither, and moves wait while the spindle stands still.
    if ((op >= 3 && op <= 5) || (op >= 7 && op <= 9)) return true;
    if (op != 0 && op != 1 && op != 2 && op != 30) return gcodeFail(g, "unsupported command", command);
    if (g.check) return true;
    if (gcodeWaitPath()) setIsOnFromTask(false);
    return true;
  }
  bool axes = hasWord(command, z.name) || hasWord(command, x.name) || hasWord(command, y.name);
  if (code == 'G') {
    if (getValueString(command, 'G').indexOf('.') >= 0) return gcodeFail(g, "unsupported command", command); // Such as G92.1.
    if (thread) {
      if (!g.check) return !gcodeWaitPath() || G32(g, command);
      ThreadLine t;
      PathPoint end = gcodeTarget(g, command);
      if (!gcodeThreadLine(g, command, g.pos, end, t)) return false;
      gcodeMoveTo(g, end);
      return true;
    } else if (op >= 0 && op <= 3) {
      g.motion = op;
      // An arc with only its center is a full circle.
      if (!axes && (op < 2 || !(hasWord(command, 'I') || hasWord(command, 'K')))) return true;
      return gcodeMotion(g, command);
    } else if (op == 20 || op == 21) {
      g.inch = op == 20;
      if (!g.check) setMeasure(g.inch ? MEASURE_INCH : MEASURE_METRIC);
    } else if (op == 90 || op == 91) {
      g.absolute = op == 90;
    } else if (op == 18 || op == 40 || op == 49 || op == 54 || op == 64 || op == 80 || op == 94 || op == 97) {
      // What the controller does anyway: XZ plane, no tool compensation, the only work offset,
      // moves that join, no canned cycle, feed per minute, no constant surface speed.
    } else {
      return gcodeFail(g, "unsupported command", command);
    }
    return axes ? gcodeMotion(g, command) : true;
  }
  if (!axes || (code != z.name && code != x.name && code != y.name)) return gcodeFail(g, "unsupported command", command);
  return gcodeMotion(g, command);
}

void resetGcodeProgramState() {
  gcodeState = GcodeState();
}

// Runs a command for real.
bool handleGcodeCommand(const String& command) {
  gcodeState.inch = measure != MEASURE_METRIC;
  bool ok = gcodeRun(gcodeState, command);
  gcodeFeedDuPerSec = lround(gcodeState.feed);
  return ok;
}

// ---------------------------------------------------------------- scan and dry run

void startGcodeCheck(GcodeState& g, bool fromReset) {
  g = GcodeState();
  g.check = true;
  g.line = 1;
  g.pos = pathEnd();
  if (!fromReset) {
    g.absolute = gcodeState.absolute;
    g.motion = gcodeState.motion;
    g.inch = measure != MEASURE_METRIC;
  }
}

// Goes through a saved program, with the same rules for comments and lines as taskGcode.
void scanGcodeProgram(GcodeState& g, const String& program) {
  startGcodeCheck(g, true);
  String command = "";
  bool inBrace = false, inSemicolon = false;
  for (int i = 0; i <= program.length(); i++) {
    char c = i < program.length() ? program.charAt(i) : '\n';
    if (inBrace) {
      if (c == ')') inBrace = false;
    } else if (c == '(') {
      inBrace = true;
    } else if (c == ';') {
      inSemicolon = true;
    } else if (inSemicolon && c >= 32) {
      // Comment.
    } else if (c == '%') {
      int line = g.line;
      if (command.length() == 0 && g.errors == 0 && !g.pastStop) startGcodeCheck(g, true);
      g.line = line;
      command = "";
    } else if (c < 32 || c == 'G' || c == 'M') {
      if (command.length() > 0) gcodeRun(g, command);
      command = "";
      if (c < 32) inSemicolon = false;
      else command += c;
    } else {
      command += c;
    }
    if (c == '\n') g.line++;
    if (i % 256 == 255) taskYIELD();
  }
  if (inBrace) gcodeFail(g, "comment not closed", "");
}

// The farthest that a program goes past a stop, such as "Z 1.25 past stop".
String gcodePastStop(const GcodeState& g) {
  int most = 0;
  double du = 0;
  for (int i = 0; i < 4; i++) {
    if (axisDu(i / 2, g.past[i]) > du) {
      du = axisDu(i / 2, g.past[i]);
      most = i;
    }
  }
  return String(pathAxis(most / 2)->name) + " " + printDeciMicrons(lround(du), 3) + " past stop";
}

void setGcodeNote(const String& note) {
  gcodeNote = note;
  lcdHashLine3 = LCD_HASH_INITIAL;
}

// At ON. False if it can't start, or if it has to be pressed again.
bool allowGcodeProgram(const String& name, const String& program) {
  GcodeState g;
  scanGcodeProgram(g, program);
  if (g.errors > 0) {
    gcodeAllowed = "";
    setGcodeNote("Line " + String(g.errorLine) + ": " + g.error);
    writeBuffer(&outBuffer, "error: line " + String(g.errorLine) + ": " + g.error + "\n");
    return false;
  }
  // Another program, or other stops or another place, give another text.
  String question = gcodePastStop(g) + ", OK?";
  if (g.pastStop && gcodeAllowed != name + question) {
    gcodeAllowed = name + question;
    setGcodeNote(question);
    writeBuffer(&outBuffer, "[MSG:Line " + String(g.stopLine) + ": " + gcodePastStop(g) + "]\n");
    return false;
  }
  gcodeAllowed = "";
  setGcodeNote("");
  return true;
}

// $C, as in GRBL. The sender sends the whole program, and gets ok or an error for each line.
void toggleGcodeDryRun() {
  if (!gcodeDryRun) {
    if (isOn || pathBusy()) {
      writeBuffer(&outBuffer, "error: stop before the dry run\n");
      return;
    }
    startGcodeCheck(gcodeDryState, false);
    gcodeDryState.line = 0; // The rest of this line comes first.
    gcodeDryRun = true;
    writeBuffer(&outBuffer, "[MSG:Dry run on]\n");
  } else {
    gcodeDryRun = false;
    String result = String(gcodeDryState.errors) + " errors";
    if (gcodeDryState.pastStop) result = result + ", " + gcodePastStop(gcodeDryState) + " from line " + String(gcodeDryState.stopLine);
    writeBuffer(&outBuffer, "[MSG:Dry run off, " + result + "]\nok\n");
  }
}

bool dryRunGcodeCommand(const String& command) {
  int errors = gcodeDryState.errors;
  bool pastStop = gcodeDryState.pastStop;
  String first = gcodeDryState.error;
  gcodeDryState.errors = 0;
  gcodeRun(gcodeDryState, command);
  bool ok = gcodeDryState.errors == 0;
  if (!ok) writeBuffer(&outBuffer, "error: line " + String(gcodeDryState.line) + ": " + gcodeDryState.error + "\n");
  if (errors > 0) gcodeDryState.error = first;
  gcodeDryState.errors += errors;
  if (gcodeDryState.pastStop && !pastStop) {
    writeBuffer(&outBuffer, "[MSG:Line " + String(gcodeDryState.line) + ": " + gcodePastStop(gcodeDryState) + "]\n");
  }
  return ok;
}
