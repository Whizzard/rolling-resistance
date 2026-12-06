#pragma once
// Has the warm-up settled? (run.cpp, since 2026-11-26)
//
// Input: the last n minute values of the corrected torque M (Nm) and, if the pressure
// sensor sends it, the tire temperature (degC), oldest first. Settled when max - min of
// the n torques is at most tol (absolute: M is the small remainder after the losses, a
// relative band would scale with it) and the tire temperature has risen by at most
// kPerMin per minute over the window. NaN temperatures (no sensor) skip the temperature
// test; a NaN torque means "not settled".
// Pure function, host-tested (test/test_calc).
#include <cmath>
#include <cstdint>

namespace calc {

inline bool warmupSettled(const float* p, const float* tTire, uint8_t n, float tol, float kPerMin) {
  if (n < 2) return false;
  float lo = p[0], hi = p[0];
  for (uint8_t i = 0; i < n; i++) {
    if (std::isnan(p[i])) return false;
    lo = p[i] < lo ? p[i] : lo; hi = p[i] > hi ? p[i] : hi;
  }
  if (hi - lo > tol) return false;
  if (tTire && !std::isnan(tTire[0]) && !std::isnan(tTire[n - 1])
      && (tTire[n - 1] - tTire[0]) / static_cast<float>(n - 1) > kPerMin) return false;
  return true;
}

// Mean of the live values of one warm-up minute (run.cpp, since 2026-11-26: a single snapshot
// scattered by +-0.012 Nm). A value counts with finite torque and power; Crr has its own count,
// it is NAN without a wheel load (review 2026-12-06: such samples counted as Crr 0).
struct WarmAvg {
  double sm = 0, sp = 0, sc = 0; uint32_t n = 0, nc = 0;
  void reset() { *this = WarmAvg(); }
  void add(float m, float p, float crr) {
    if (!std::isfinite(m) || !std::isfinite(p)) return;
    sm += m; sp += p; n++;
    if (std::isfinite(crr)) { sc += crr; nc++; }
  }
  // Means into m, p, crr (crr NAN without a finite one); false without any value.
  bool mean(float& m, float& p, float& crr) const {
    if (!n) return false;
    m = static_cast<float>(sm / n); p = static_cast<float>(sp / n);
    crr = nc ? static_cast<float>(sc / nc) : NAN;
    return true;
  }
};

}  // namespace calc
