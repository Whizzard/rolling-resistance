#pragma once
// Wheel-loss model and J_wheel (2026-11-28), Arduino-free for the host tests.
//
// The spin-down fit (calc/spindown.h) yields A1/J and B1/J: A1 and B1 are only valid with the
// J_wheel they were fitted with. Lessons, each one a host test (test_calc.cpp, test_wheel_*):
//  - the bifilar pendulum gave 0.0400 kg·m² where the estimate 0.85 m r² gave 0.0693; the
//    model fitted with the estimate was too large by 1/0.577. Re-evaluation: scale A1, B1 by
//    J_new / J_old (wheelLossDeltaN gives the change of F_roll).
//  - a profile whose J (or, without measured J, its mass) changes must drop its model, but
//    the web UI recomputes J on every save and the flash keeps 5 decimals: only a change of
//    more than WHEEL_MODEL_STALE_REL counts.
#include <cmath>

#include "../config.h"
#include "loss.h"

namespace calc {

// True if a and b differ by more than rel (relative to a); NaN against a number differs.
inline bool differsRel(float a, float b, float rel) {
  if (std::isnan(a) || std::isnan(b)) return std::isnan(a) != std::isnan(b);
  return std::fabs(a - b) > rel * std::fabs(a);
}

// Does a stored wheel-loss model still fit after a profile edit? J measured (not NaN) is what
// the fit used; without it the stand estimated J from the mass.
inline bool wheelModelStale(float jOld, float jNew, float mOld, float mNew) {
  if (differsRel(jOld, jNew, WHEEL_MODEL_STALE_REL)) return true;
  return std::isnan(jNew) && differsRel(mOld, mNew, WHEEL_MODEL_STALE_REL);
}

// Change of F_roll (N) at the drum when a wheel model fitted with J_old is replaced by the
// scaled one for J_new = k·J_old: the subtracted wheel loss shrinks by (1 - k).
inline float wheelLossDeltaN(float kmh, float rDrum, float a1, float b1, float uWheel, float k) {
  const float w = kmh * KMH_TO_MS / rDrum;
  const float lossOld = lossNm(w, rDrum, NAN, NAN, false, a1, b1, true, uWheel);
  return (1.0f - k) * lossOld / rDrum;
}

// Plausible wheel circumference, m (settings, measurement while rolling).
inline bool wheelCircPlausible(float circM) { return circM > WHEEL_CIRC_MIN_M && circM < WHEEL_CIRC_MAX_M; }

// May the circumference just measured (drum revolutions per wheel revolution) be stored?
// Lesson 2026-11-28, run schwalbe-sx-r-42-406-2026-11-28-1806: at the end of the wheel spin-down
// the lifted wheel turns faster than the coasting drum, the ratio gave 0.8485 m instead of
// 1.524 m, passed the WHEEL_CIRC_MIN_M..MAX_M plausibility and went into the profile with the wheel model.
// Now only while the drum is driven (the wheel rests on it), not during a spin-down, at steady
// speed, and within maxRelChange of a stored value (a new wheel starts without one: the profile
// clears it). The 1 mm / 10 s throttle of the NVS stays with the caller.
inline bool wheelCircStorable(bool driven, bool spindown, float dvdtKmhS, float steadyKmhS,
                              float circM, float storedM, float maxRelChange) {
  if (!driven || spindown) return false;
  if (!wheelCircPlausible(circM)) return false;
  if (std::isnan(dvdtKmhS) || std::fabs(dvdtKmhS) >= steadyKmhS) return false;
  if (!std::isnan(storedM) && std::fabs(circM - storedM) > maxRelChange * storedM) return false;
  return true;
}

}  // namespace calc
