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

// Reference rate: the one measured at calibration, never below the nominal one (a calibration taken while the
// loop was slow would otherwise blind the watch).
inline float rateRef(float spsMeas, float nominal) {
  return (std::isfinite(spsMeas) && spsMeas > nominal) ? spsMeas : nominal;
}
// Values per second; NAN without time.
inline float rateOf(uint32_t n, uint32_t ms) { return ms ? n * 1000.0f / ms : NAN; }
// The lowest rate the watch accepts.
inline float rateMin(float ref, float minRel) { return ref * minRel; }
// true = values were lost (NAN is not judged).
inline bool rateLow(float sps, float ref, float minRel) {
  return std::isfinite(sps) && sps < rateMin(ref, minRel);
}

// Per run: the reference in use, the lowest point rate, how many points fell short, the longest loop round and
// the longest timed section seen in a point (not necessarily of the same round).
struct RateWatch {
  float ref = NAN, spsMin = NAN; uint16_t n = 0, lowN = 0;
  uint32_t loopMaxMs = 0, sectMaxMs = 0; const char* sect = nullptr;
  // true when this point is the first one below the limit (warn once per record)
  bool add(float sps, float refNow, float minRel, uint32_t loopMs, const char* sectNow, uint32_t sectMs) {
    if (!std::isfinite(sps)) return false;
    if (!std::isfinite(ref)) ref = refNow;   // one reference per record: the protocol judges with the same one
    n++;
    if (!std::isfinite(spsMin) || sps < spsMin) spsMin = sps;
    if (loopMs > loopMaxMs) loopMaxMs = loopMs;
    if (sectMs > sectMaxMs) { sectMaxMs = sectMs; sect = sectNow; }
    if (!rateLow(sps, ref, minRel)) return false;
    return ++lowN == 1;
  }
};

}  // namespace calc
