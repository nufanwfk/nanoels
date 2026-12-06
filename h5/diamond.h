#pragma once
#include <math.h>
#include <stdint.h>

// Distances/speeds are axial motor steps. No Arduino dependencies: the same
// planner is exercised by host tests. The controller supplies the limiting
// participating-axis acceleration and speed, including taper's X motion.
namespace diamond {
struct Limits {
  double span = 0, lead = 0, acceleration = 0, speed = 0;
  int encoderSteps = 0;
  bool valid() const {
    return isfinite(span) && span > 0 && isfinite(lead) && lead > 0 &&
      isfinite(acceleration) && acceleration > 0 && isfinite(speed) &&
      speed > 0 && encoderSteps > 0;
  }
};
inline double allowance(const Limits& p) { return 1 + 2*p.lead/p.encoderSteps; }
inline double minimumEnd(const Limits& p, double rpm) {
  if (!p.valid() || !isfinite(rpm) || rpm <= 0) return INFINITY;
  double v = p.lead*rpm/60;
  return v*v/(2*p.acceleration) + allowance(p);
}
inline int maximumRpm(const Limits& p, double endDistance) {
  if (!p.valid() || !isfinite(endDistance) || endDistance <= allowance(p)) return 0;
  double v = fmin(p.speed, sqrt(2*p.acceleration*(endDistance-allowance(p))));
  return int(fmin(1000000.0, floor(60*v/p.lead)));
}
inline bool usable(double span, double in, double out) {
  return isfinite(span) && isfinite(in) && isfinite(out) && in > 0 && out > 0 && span > in+out;
}
// u is spindle revolutions times lead. Each parabolic ramp takes twice its
// physical axial distance in u; the middle is the unmodified constant-lead
// threading trajectory. Distances are kept separate for future asymmetric UI.
inline double position(double u, double span, double in, double out) {
  if (u <= 0 || span <= 0) return 0;
  if (in > 0 && u < 2*in) return fmin(span, u*u/(4*in));
  if (u <= span+in-out) return fmin(span, u-in);
  double remaining = span+in+out-u;
  if (remaining <= 0 || out <= 0) return span;
  return fmax(0, span-remaining*remaining/(4*out));
}
inline int phase(int start, int starts, int encoderSteps, double offsetDegrees) {
  double turns = double(start)/starts + offsetDegrees/360;
  int result = int(lround(fmod(turns, 1.0)*encoderSteps)) % encoderSteps;
  return result < 0 ? result+encoderSteps : result;
}
inline int64_t nextPhase(int64_t ticks, int current, int target, int encoderSteps) {
  int distance = (target-current)%encoderSteps;
  if (distance < 0) distance += encoderSteps;
  return ticks+distance;
}
} // namespace diamond
