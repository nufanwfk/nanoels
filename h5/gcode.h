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
bool G32(const String& command);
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

PathPoint gcodeTarget(const GcodeState& g, const String& command) {
  const char names[PATH_AXES] = {z.name, x.name, y.name};
  PathPoint point = gcodeStart(g);
  for (int i = 0; i < PATH_AXES; i++) {
    if (!hasWord(command, names[i]) || (i == 2 && !ACTIVE_Y)) continue;
    long steps = axisSteps(i, getFloat(command, names[i]) * gcodeUnitDu(g));
    point.pos[i] = g.absolute ? steps : point.pos[i] + steps;
  }
  return point;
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

// Only checks. G32() does it.
bool gcodeCheckThread(GcodeState& g, const String& command) {
  float lead = getFloat(command, 'F');
  if (lead <= 0) return gcodeFail(g, "G32 requires positive F pitch", command);
  if (lead * gcodeUnitDu(g) > DUPR_MAX || lead * gcodeUnitDu(g) < 1) return gcodeFail(g, "G32 F pitch out of range", command);
  PathPoint point = gcodeTarget(g, command);
  if (point.pos[0] == g.pos.pos[0] && point.pos[1] == g.pos.pos[1] && point.pos[2] == g.pos.pos[2]) {
    return gcodeFail(g, "G32 requires an axis move", command);
  }
  gcodeMoveTo(g, point);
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
      if (g.check) return gcodeCheckThread(g, command);
      return !gcodeWaitPath() || G32(command);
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
  z.gcodeRelativePos = gcodeState.absolute ? -z.originPos : z.pos;
  x.gcodeRelativePos = gcodeState.absolute ? -x.originPos : x.pos;
  y.gcodeRelativePos = gcodeState.absolute ? -y.originPos : y.pos;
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
