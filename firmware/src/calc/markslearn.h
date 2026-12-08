#pragma once
// Drum marks per revolution learned from the motor (2026-12-08, builder: no fixed drum values).
// The motor drives the drum directly (MOTOR_POLE_PAIRS ERPM per drum rpm), so marks counted over a
// number of motor revolutions give the marks per revolution. A whole number within tolRel, else 0
// (missed or extra pulses, or the speed changed: try again).
#include <cmath>
#include <stdint.h>

namespace calc {

inline uint8_t marksPerRevFromMotor(double marks, double motorRevs, float tolRel, uint8_t minN, uint8_t maxN) {
  if (!(motorRevs > 0.0)) return 0;
  const double r = marks / motorRevs;
  const double n = std::round(r);
  if (n < minN || n > maxN || std::fabs(r - n) > tolRel * n) return 0;
  return static_cast<uint8_t>(n);
}

}  // namespace calc
