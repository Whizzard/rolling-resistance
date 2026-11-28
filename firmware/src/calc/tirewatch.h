#pragma once
// Tire watch during the guided run (2026-11-28, builder before the first 6 bar run: "what if the
// tire bursts?"). Arduino-free so the host tests cover it (test_calc.cpp, test_tire_*).
//
// Armed by run.cpp only while the wheel rests on the driven drum (warm-up, reference point,
// plateaus, anchor). Three criteria, each a FAULT in state.cpp (brake as on STOP):
//  - pressure: the AirSpy value falls more than dropBar below the first fresh value of the run
//    (warming RAISES the pressure, about +0.05 bar in the 4 bar run 1854);
//  - circumference: the circumference of single wheel revolutions deviates from the run's
//    reference (window mean at the first steady moment) by more than circRel, at steady speed
//    for holdMs. A flat tire rolls on the rim: about 13 % smaller. During ramps the drum
//    integral lags (1428 instead of 1540 mm, 2026-11-23), hence only at steady speed;
//  - wheel still: no wheel revolution for stillMs while the drum turns above minKmh (tire off
//    the rim, wheel blocked). Only after the first revolution of the run, so a missing wheel
//    sensor does not stop a run that never had one.
// The load-cell force limit (MAX_FORCE_N) stays the first line against a sudden drag rise.
#include <cmath>
#include <cstdint>

namespace calc {

struct TireCfg {
  float    dropBar;    // TIRE_DROP_BAR
  float    circRel;    // TIRE_CIRC_REL
  float    minKmh;     // TIRE_MIN_KMH: below this no circumference and no still check
  uint32_t holdMs;     // TIRE_HOLD_MS: a criterion must hold this long
  uint32_t stillMs;    // TIRE_STILL_MS
};

struct TireWatch {
  float    refBar = NAN, refCirc = NAN;
  bool     barBad = false, circBad = false, seenRev = false;
  uint32_t barBadMs = 0, circBadMs = 0, revMs = 0, revCount = 0;
};

enum TireTrip : uint8_t { TIRE_OK, TIRE_PRESSURE, TIRE_CIRC, TIRE_STILL };

inline void tireArm(TireWatch& w, uint32_t now, uint32_t revCount) {
  w = TireWatch(); w.revMs = now; w.revCount = revCount;
}

// bar: NAN unless a FRESH AirSpy value; revCount/revCircM: wheel revolutions and the
// circumference of the newest single one; windowCircM: the window mean (NAN if not valid);
// steady: |dv/dt| below STEADY_DVDT_KMH_S and the ramp at its target.
inline TireTrip tireStep(TireWatch& w, const TireCfg& c, uint32_t now, float bar,
                         uint32_t revCount, float revCircM, float windowCircM, float kmh, bool steady) {
  if (!std::isnan(bar)) {
    if (std::isnan(w.refBar)) w.refBar = bar;
    if (bar < w.refBar - c.dropBar) { if (!w.barBad) { w.barBad = true; w.barBadMs = now; } }
    else w.barBad = false;
    if (w.barBad && now - w.barBadMs >= c.holdMs) return TIRE_PRESSURE;
  }
  const bool fast = !std::isnan(kmh) && kmh >= c.minKmh;
  if (std::isnan(w.refCirc) && fast && steady && !std::isnan(windowCircM)) w.refCirc = windowCircM;
  if (revCount != w.revCount) {
    w.revCount = revCount; w.revMs = now; w.seenRev = true;
    if (fast && steady && !std::isnan(w.refCirc) && !std::isnan(revCircM)) {
      if (std::fabs(revCircM / w.refCirc - 1.0f) > c.circRel) { if (!w.circBad) { w.circBad = true; w.circBadMs = now; } }
      else w.circBad = false;
    }
  }
  if (!steady) w.circBad = false;
  if (w.circBad && now - w.circBadMs >= c.holdMs) return TIRE_CIRC;
  if (!fast || !w.seenRev) w.revMs = now;
  else if (now - w.revMs >= c.stillMs) return TIRE_STILL;
  return TIRE_OK;
}

}  // namespace calc
