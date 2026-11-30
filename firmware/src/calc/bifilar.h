#pragma once
// J of a wheel from the bifilar pendulum (docs/09-measurement-theory.md §9.2), 2026-11-29:
//   J = m g b^2 T^2 / (4 pi^2 L),  b = half the thread spacing, T = time / n.
// The Setup page computes the same in JS (index.html bifJ); this one serves the USB command W.
// Inputs as entered: mass kg, spacing mm, length mm, n swings, time s. NAN if incomplete or
// outside WHEEL_J_MIN_KGM2 to WHEEL_J_MAX_KGM2 (the plausibility range of the Setup form).
#include <cmath>

#include "../config.h"

namespace calc {

inline float bifilarJ(float massKg, float spacingMm, float lengthMm, float n, float timeS) {
  if (!(massKg > 0 && spacingMm > 0 && lengthMm > 0 && n >= 1 && timeS > 0)) return NAN;
  const double b = spacingMm / 2000.0, T = timeS / n, L = lengthMm / 1000.0;
  const double J = massKg * GRAVITY_MS2 * b * b * T * T / (4.0 * M_PI * M_PI * L);
  return J > WHEEL_J_MIN_KGM2 && J < WHEEL_J_MAX_KGM2 ? static_cast<float>(J) : NAN;
}

}  // namespace calc
