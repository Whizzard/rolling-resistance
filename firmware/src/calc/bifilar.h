#pragma once
// J of a wheel from the bifilar pendulum (docs/09-measurement-theory.md §9.2), 2026-11-29:
//   J = m g b^2 T^2 / (4 pi^2 L),  b = half the thread spacing, T = time / n.
// The Setup page computes the same in JS (index.html bifJ); this one serves the USB command W.
// Inputs as entered: mass kg, spacing mm, length mm, n swings, time s. NAN if incomplete or
// outside 0.01 to 2 kg m^2 (the plausibility range of the Setup form).
#include <cmath>

namespace calc {

inline float bifilarJ(float massKg, float spacingMm, float lengthMm, float n, float timeS) {
  if (!(massKg > 0 && spacingMm > 0 && lengthMm > 0 && n >= 1 && timeS > 0)) return NAN;
  const double b = spacingMm / 2000.0, T = timeS / n, L = lengthMm / 1000.0;
  const double J = massKg * 9.80665 * b * b * T * T / (4.0 * M_PI * M_PI * L);
  return J > 0.01 && J < 2.0 ? static_cast<float>(J) : NAN;
}

}  // namespace calc
