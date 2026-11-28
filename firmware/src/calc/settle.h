#pragma once
// Settling after a plateau change (2026-11-28), Arduino-free so the host tests cover it.
// Used by state.cpp in the phase SETTLE; constants from config.h are passed in.
//
// Lessons from the runs, each one a host test (test_calc.cpp, test_settle_*):
//  - run 2026-11-28-1709: "steady" was judged against the RAMP. The drum followed the
//    0.5 km/h/s ramp within the tolerance and the points at 60 and 100 km/h were taken
//    while it was still accelerating. Steady now means: ramp at the target AND drum at the
//    target.
//  - the ramp runs only SPEEDCTL_LEAD_KMH ahead of the drum (speedctl.cpp): a target the
//    drum cannot reach is never reached by the ramp either. Without an absolute limit the
//    run would wait forever; giveUpMs ends it. It counts from the PLATEAU CHANGE and also
//    runs in SPINUP: with the ramp 2.3 km/h ahead, SETTLE falls back to SPINUP (off the ramp
//    by more than respinKmh) and SPINUP waits for |v - ramp| < 0.5 km/h, which never comes
//    (found by the host test test_settle_unreachable_target_gives_up).
#include <cmath>
#include <cstdint>

namespace calc {

struct SettleCfg {
  uint32_t minMs;      // SETTLE_MS: at least this long after the plateau change
  uint32_t steadyMs;   // SETTLE_STEADY_MS: this long within tolKmh of the target
  uint32_t maxMs;      // SETTLE_MAX_MS: counted from the moment the ramp stands at the target
  uint32_t giveUpMs;   // SETTLE_GIVEUP_MS: absolute, from the plateau change
  float    tolKmh;     // SETTLE_TOL_KMH
  float    respinKmh;  // off the ramp by more than this: back to spin-up (2 * SPEED_TOLERANCE_KMH)
};

struct Settle {
  uint32_t plateauMs = 0;                      // plateau change: giveUpMs counts from here
  uint32_t startMs = 0, rampDoneMs = 0, steadyMs = 0;   // this pass through SETTLE
  bool rampDone = false, steady = false;
};

enum SettleOut : uint8_t { SETTLE_WAIT, SETTLE_POINT, SETTLE_POINT_UNSTEADY, SETTLE_RESPIN };

// At the plateau change (new target), before SPINUP.
inline void settlePlateau(Settle& s, uint32_t now) { s = Settle(); s.plateauMs = now; s.startMs = now; }
// SPINUP -> SETTLE (also again after a fall-back to SPINUP); keeps the plateau clock.
inline void settleBegin(Settle& s, uint32_t now) {
  const uint32_t p = s.plateauMs; s = Settle(); s.plateauMs = p; s.startMs = now;
}
// In SPINUP: true once the plateau has taken giveUpMs; then measure anyway (judged by dv/dt).
inline bool spinupGiveUp(const Settle& s, const SettleCfg& c, uint32_t now) { return now - s.plateauMs >= c.giveUpMs; }

inline SettleOut settleStep(Settle& s, const SettleCfg& c, uint32_t now, float kmh, float rampKmh, float targetKmh) {
  const bool rampAt = std::fabs(rampKmh - targetKmh) < 0.05f;
  if (!rampAt) s.rampDone = false;
  else if (!s.rampDone) { s.rampDone = true; s.rampDoneMs = now; }
  const bool inBand = rampAt && !std::isnan(kmh) && std::fabs(kmh - targetKmh) < c.tolKmh;
  if (!inBand) s.steady = false;
  else if (!s.steady) { s.steady = true; s.steadyMs = now; }
  const bool steadyLong = s.steady && now - s.steadyMs >= c.steadyMs;
  if (now - s.startMs >= c.minMs && steadyLong) return SETTLE_POINT;
  const bool overdue = (s.rampDone && now - s.rampDoneMs >= c.maxMs) || now - s.plateauMs >= c.giveUpMs;
  if (overdue) return steadyLong ? SETTLE_POINT : SETTLE_POINT_UNSTEADY;
  if (!std::isnan(kmh) && std::fabs(kmh - rampKmh) > c.respinKmh) return SETTLE_RESPIN;
  return SETTLE_WAIT;
}

}  // namespace calc
