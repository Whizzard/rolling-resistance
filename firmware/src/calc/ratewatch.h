#pragma once
// Load-cell rate and main-loop watch (builder 2026-12-23: an SD fault once went by while the
// measuring rate fell, and nobody noticed). config.h HX711_RATE_MIN_REL.
//
// The HX711 keeps only its latest conversion: the main loop has to fetch each one within a
// conversion period. Values per point below the reference rate are values lost to a slow loop;
// the longest loop round of the point says which section held it up.
// Pure, host-tested (test/test_calc).
#include <cmath>
#include <cstdint>

namespace calc {

// Reference rate: as measured at calibration when known, else the nominal rate.
inline float rateRef(float spsMeas, float nominal) {
  return (std::isfinite(spsMeas) && spsMeas > 0.0f) ? spsMeas : nominal;
}
// Values per second; NAN without time.
inline float rateOf(uint32_t n, uint32_t ms) { return ms ? n * 1000.0f / ms : NAN; }
// The lowest rate the watch accepts.
inline float rateMin(float ref, float minRel) { return ref * minRel; }
// true = values were lost (NAN is not judged).
inline bool rateLow(float sps, float ref, float minRel) {
  return std::isfinite(sps) && sps < rateMin(ref, minRel);
}
// A loop round longer than one conversion period loses at least one value.
inline bool loopLoses(uint32_t roundMs, float ref) {
  return ref > 0.0f && roundMs > 1000.0f / ref;
}

// Per run: the lowest point rate, how many points fell short, the longest loop round in a point.
struct RateWatch {
  float spsMin = NAN; uint8_t n = 0, lowN = 0;
  uint32_t loopMaxMs = 0; const char* loopSect = nullptr;
  // true when this point is the first one below the limit (warn once per run)
  bool add(float sps, float ref, float minRel, uint32_t loopMs, const char* sect) {
    if (!std::isfinite(sps)) return false;
    n++;
    if (!std::isfinite(spsMin) || sps < spsMin) spsMin = sps;
    if (loopMs > loopMaxMs) { loopMaxMs = loopMs; loopSect = sect; }
    if (!rateLow(sps, ref, minRel)) return false;
    return ++lowN == 1;
  }
};

}  // namespace calc
