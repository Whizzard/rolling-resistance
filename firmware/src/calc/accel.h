#pragma once
// Acceleration along the load cell with a planned speed curve (speedctl.cpp, builder 2026-12-03):
// the reference speed rises with a jerk-limited acceleration that ends at zero on the target, and
// the acceleration limit is trimmed until the arm force or the supply voltage drop sits at its target.
#include <cmath>

namespace calc {

// Arm force for the limit: the larger of cell and motor current. An arm on its stop takes part of
// the torque past the cell; kt·I still sees it, so a stop never lets the drive pull harder.
inline float accelForceN(float cellN, float iMotA, float kt, float armM, float preloadN) {
  const float motN = std::fabs(iMotA) * kt / armM + preloadN;
  return std::isnan(cellN) ? motN : std::fmax(cellN, motN);
}

// Supply headroom (builder 2026-12-04, fixed voltages as for a 10S battery): 0 at softV, -1 at
// holdV, > 0 above softV. A lab supply in constant current and a battery both show it in vin.
inline float supplyHeadroom(float vinV, float softV, float holdV) {
  return (vinV - softV) / (softV - holdV);
}

// Relative headroom to the nearer target: > 0 below the force target and above the soft voltage,
// < 0 past one of them.
inline float accelHeadroom(float fN, float fTargetN, float hSupply) {
  return std::fmin((fTargetN - fN) / fTargetN, hSupply);
}

// A value trimmed along the headroom: grows only while it actually limits (no windup), shrinks
// faster than it grows. Here the acceleration limit, km/h/s.
struct LimCtl {
  float val = 0.0f;
  void  reset(float x) { val = x; }
  float step(float headroom, bool limiting, float dt, float upPerS, float downPerS, float maxVal) {
    if (headroom < 0.0f) val += downPerS * maxVal * headroom * dt;
    else if (limiting)   val += upPerS * maxVal * headroom * dt;
    if (val < 0.0f)   val = 0.0f;
    if (val > maxVal) val = maxVal;
    return val;
  }
};

// Reference speed with jerk-limited acceleration, upwards only: a rises by at most jerk·dt, is
// held below aLim, and below sqrt(2·jerk·rest) so that it reaches zero just at the target.
struct Planner {
  float v = 0.0f, a = 0.0f;
  void reset(float v0) { v = v0; a = 0.0f; }
  void step(float target, float dt, float aLim, float jerk) {
    const float rest = target - v;
    if (rest <= 0.0f) { a = 0.0f; return; }
    const float aWant = std::fmin(aLim, std::sqrt(2.0f * jerk * rest));
    a = std::fmin(a + jerk * dt, aWant);
    if (a < 0.0f) a = 0.0f;
    v += a * dt;
    if (v >= target || rest < jerk * dt * dt) { v = target; a = 0.0f; }
  }
};

// Duty that drives the accelerating current through the winding: R · (J·α / kt) / Vin.
inline float accelDuty(float aMs2, float jKgm2, float drumRadiusM, float rOhm, float kt, float vin) {
  const float alpha = aMs2 / drumRadiusM;
  return rOhm * (jKgm2 * alpha / kt) / vin;
}

}  // namespace calc
