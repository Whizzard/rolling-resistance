#pragma once
// Starting from standstill (speedctl.cpp, 2026-12-02).
#include <stdint.h>

namespace calc {

// Upper limit of the duty: while the drum stands and is meant to turn, up to startDuty. Judged by
// the TARGET: the ramp may run only SPEEDCTL_LEAD_KMH ahead of the drum and so never got past
// the standstill limit, the window stayed shut and the drum stood under current for good.
inline float startClamp(float clamp, float actualKmh, float targetKmh, float stillKmh, float startDuty) {
  return (actualKmh < stillKmh && targetKmh > stillKmh && clamp < startDuty) ? startDuty : clamp;
}

// How long the drum has stood although it is driven; 0 as soon as it turns or is not driven.
struct StillTimer {
  bool     on = false;
  uint32_t since = 0;
  uint32_t step(uint32_t now, bool driven, float kmh, float stillKmh) {
    if (!driven || kmh >= stillKmh) { on = false; return 0; }
    if (!on) { on = true; since = now; }
    return now - since;
  }
};

}  // namespace calc
