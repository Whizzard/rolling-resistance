#pragma once
// Missed wheel pulses (builder 2026-12-11): with the wheel lifted the magnet passes the Hall sensor
// farther away and now and then a pulse is lost. The interval then spans k marks, the speed drops to
// 1/k for one interval and is back on its line with the next one (run 1543: up to 38 s without a pulse
// with the wheel turning). An interval close to a whole multiple (k >= 2) of the one before counts as k
// intervals; anything else as one (a real slowing-down is a few percent per interval).
#include <cmath>
#include <cstdint>

namespace calc {

// dt: this interval, prevDt: the one before (same unit; 0 = none). tol: allowed deviation of dt / k
// from prevDt as a fraction. Returns k >= 1.
inline uint32_t missedMarks(double dt, double prevDt, double tol) {
  if (!(prevDt > 0.0) || !(dt > 0.0)) return 1;
  const double r = dt / prevDt;
  const long k = std::lround(r);
  if (k < 2) return 1;
  return std::fabs(r / static_cast<double>(k) - 1.0) <= tol ? static_cast<uint32_t>(k) : 1;
}

}  // namespace calc
