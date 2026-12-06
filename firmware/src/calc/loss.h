#pragma once
// Loss torque at the drum shaft from the two models (docs/09 §3, §9):
//   baseline    M_idle(w)  = A0 + B0 w^2               at the drum
//   test wheel  M_wheel(w) = A1 + B1 w_wheel^2         at the WHEEL axle,
//               converted with r_drum / r_wheel (same surface speed).
// A model that is missing contributes 0. Same code for live display (main.cpp)
// and report (run.cpp); analysis/crr.py computes the same in Python.
#include <cmath>

#include "../config.h"

namespace calc {

// Plausible wheel circumference, m (settings, measurement while rolling, loss model).
inline bool wheelCircPlausible(float circM) { return circM > WHEEL_CIRC_MIN_M && circM < WHEEL_CIRC_MAX_M; }

inline float lossNm(float omegaDrum, float rDrum,
                    float a0, float b0, bool haveBase,
                    float a1, float b1, bool haveWheel, float uWheel) {
  float m = 0.0f;
  if (haveBase && !std::isnan(a0) && !std::isnan(b0)) m += a0 + b0 * omegaDrum * omegaDrum;
  if (haveWheel && wheelCircPlausible(uWheel) && rDrum > 0.0f) {
    const float rWheel = uWheel / (2.0f * PI_F);
    const float wWheel = omegaDrum * rDrum / rWheel;
    m += (a1 + b1 * wWheel * wWheel) * rDrum / rWheel;
  }
  return m;
}

// Idle loss from a pre-run at ONE speed (2026-11-29): the A0/B0 fit needs two speeds; a run with
// one plateau only has one. Then the mean of the valid points is the idle loss at that speed
// (A0 = mean, B0 = 0) -- valid only there, which is all the run measures. false if the points
// span more than tolKmh or none is valid. v, m: km/h and Nm; NAN entries are skipped.
inline bool idleOneSpeed(const float* v, const float* m, int n, float tolKmh, float& a0, float& kmh) {
  double s = 0, sv = 0; int c = 0; float lo = 1e9f, hi = -1e9f;
  for (int i = 0; i < n; i++) {
    if (std::isnan(v[i]) || std::isnan(m[i])) continue;
    s += m[i]; sv += v[i]; c++; if (v[i] < lo) lo = v[i]; if (v[i] > hi) hi = v[i];
  }
  if (!c || hi - lo > tolKmh) return false;
  a0 = static_cast<float>(s / c); kmh = static_cast<float>(sv / c);
  return true;
}

}  // namespace calc
