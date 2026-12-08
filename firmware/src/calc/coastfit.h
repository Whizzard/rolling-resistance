#pragma once
// Idle loss of the drum learned from every free coast-down (2026-12-08, builder: no fixed drum
// values). The drive released, the wheel lifted: what slows the drum is its own loss,
//     M(w) = J * (w_start - w_end) / T   per block,
// fitted as M = a0 + b0 * w^2, the shape of the measured baseline (DRUM_LOSS_*, settings A0/B0).
// J is the learned drum inertia. Only the fallback where no baseline was measured: the coast time
// of the descent decision (speedctl.cpp coastTimeS). Arduino-free.
#include <cmath>

namespace calc {

struct CoastFit {
  double n = 0, sx = 0, sy = 0, sxx = 0, sxy = 0;   // x = w^2 (rad/s)^2, y = M (N m)
  float t = 0.0f, w0 = NAN;

  void reset() { n = sx = sy = sxx = sxy = 0; t = 0.0f; w0 = NAN; }

  // Every round while the drum coasts freely; w in rad/s (NAN: no usable speed, the block starts
  // again). One block of blockS gives one point.
  void step(float w, float dt, float jKgm2, float blockS) {
    if (std::isnan(w)) { t = 0.0f; w0 = NAN; return; }
    if (std::isnan(w0)) { w0 = w; t = 0.0f; return; }
    t += dt;
    if (t < blockS) return;
    const double m = jKgm2 * (w0 - w) / t, wm = 0.5 * (w0 + w), x = wm * wm;
    n += 1; sx += x; sy += m; sxx += x * x; sxy += x * m;
    w0 = w; t = 0.0f;
  }

  // a0, b0 when the points spread over at least minSpreadW2 in w^2 (standard deviation) and give a
  // physical curve (both >= 0); false otherwise, a0 and b0 untouched.
  bool fit(float& a0, float& b0, int minPoints, float minSpreadW2) const {
    if (n < minPoints) return false;
    const double var = sxx / n - (sx / n) * (sx / n);
    if (!(var >= static_cast<double>(minSpreadW2) * minSpreadW2)) return false;
    const double b = (sxy / n - (sx / n) * (sy / n)) / var, a = sy / n - b * sx / n;
    if (!(a >= 0.0 && b >= 0.0)) return false;
    a0 = static_cast<float>(a); b0 = static_cast<float>(b);
    return true;
  }
};

}  // namespace calc
