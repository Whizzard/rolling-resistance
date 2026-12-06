#pragma once
// Automatic pressure series (builder 2026-12-03): the valve bleeder (docs/04-hardware.md §16)
// lets air out between two pressures while the wheel turns slowly. Arduino-free, host tests
// test_bleed_*. run.cpp (S_BLEED) drives servo and drum, this decides.
//
// Dose = whole wheel turns with the slider pressed (one push of the valve per turn), starting and
// ending on a wheel pulse: the servo's travel time is the same at both ends and cancels out.
// First one turn, then wait for the AirSpy (at least waitMinMs, until the value stands still), then
// from the measured drop per turn the next dose: only `gain` of what is missing, at most `grow`
// times the last dose. A dose without effect is followed by a `grow` times longer one, until
// noDropMax of them in a row.
#include <cmath>
#include <cstdint>

#include "../config.h"

namespace calc {

// ------------------------------------------------------------- plan of the series
// Nominal pressure after `bar`: one step lower, the last one is the end pressure. A remainder
// within two windows of the end is not worth a stage of its own.
inline float bleedNext(float bar, float endBar, float stepBar, float winBar) {
  const float n = bar - stepBar;
  return n <= endBar + 2.0f * winBar ? endBar : n;
}
inline bool bleedMore(float bar, float endBar, float winBar) { return bar > endBar + winBar; }

struct BleedLim { float minEndBar, minWinBar, maxWinBar; uint8_t maxStages; };
// Pressures of the whole series, the first included; capped at 255.
inline uint8_t bleedStages(float bar, float endBar, float stepBar, float winBar) {
  uint8_t n = 1;
  while (bleedMore(bar, endBar, winBar) && n < 255) { bar = bleedNext(bar, endBar, stepBar, winBar); n++; }
  return n;
}
// Entries of step 1: nullptr = fine, else what is wrong.
inline const char* bleedPlanError(float bar, float endBar, float stepBar, float winBar, const BleedLim& l) {
  if (!(winBar >= l.minWinBar && winBar <= l.maxWinBar)) return "Pressure window out of range";
  if (!(stepBar > 2.0f * winBar))                        return "Pressure step smaller than its window";
  if (!(endBar >= l.minEndBar))                          return "End pressure too low";
  if (!bleedMore(bar, endBar, winBar))                   return "End pressure not below the start";
  if (bleedStages(bar, endBar, stepBar, winBar) > l.maxStages) return "Too many pressures: larger step";
  return nullptr;
}

// ------------------------------------------------------------- one pressure change
struct BleedCfg {
  float    floorBar;    // stop at once this far below the target, whatever the reading does
  float    minDropBar;  // a smaller drop counts as none
  float    gain, grow;  // share of the missing drop per dose; largest growth of the dose
  uint16_t turnsMax;    // longest dose
  uint8_t  triesMax, noDropMax;
  uint32_t waitMinMs, waitMaxMs, stableMs;
  float    stableBar;   // the value stands still: within this for stableMs
};
enum BleedOut : uint8_t { BLEED_WAIT, BLEED_PRESS, BLEED_DONE,   // the rest: give up
                          BLEED_TOO_MUCH, BLEED_NO_AIR, BLEED_TRIES, BLEED_UNSTEADY, BLEED_NO_SENSOR };
struct Bleed {
  float    target = NAN, win = NAN;
  float    before = NAN;              // settled value before the last dose
  float    ref = NAN;                 // centre of the standstill test
  uint32_t refMs = 0, waitMs = 0;
  uint16_t turns = 0;                 // last dose, after BLEED_PRESS the one to give
  uint8_t  tries = 0, dry = 0;        // doses given; without effect in a row
};
inline void bleedArm(Bleed& b, float target, float win, uint32_t now) {
  b = Bleed(); b.target = target; b.win = win; b.waitMs = b.refMs = now;
}
// The dose has been given, the slider is back at zero: the wait for the AirSpy begins.
inline void bleedReleased(Bleed& b, uint32_t now) { b.tries++; b.ref = NAN; b.waitMs = b.refMs = now; }

// Below the floor: more air went out than any dose should let out (also while pressed).
inline bool bleedFloor(const Bleed& b, const BleedCfg& c, float bar) { return bar < b.target - c.floorBar; }

// While waiting. bar: NAN unless a fresh AirSpy value.
inline BleedOut bleedStep(Bleed& b, const BleedCfg& c, uint32_t now, float bar) {
  if (bleedFloor(b, c, bar)) return BLEED_TOO_MUCH;
  if (std::isnan(bar)) b.ref = NAN;
  else if (std::isnan(b.ref) || std::fabs(bar - b.ref) > c.stableBar) { b.ref = bar; b.refMs = now; }
  const uint32_t el = now - b.waitMs;
  if (el < c.waitMinMs) return BLEED_WAIT;
  if (std::isnan(b.ref) || now - b.refMs < c.stableMs)
    return el < c.waitMaxMs ? BLEED_WAIT : std::isnan(b.ref) ? BLEED_NO_SENSOR : BLEED_UNSTEADY;

  const float drop = b.tries ? b.before - bar : 0.0f;
  const bool dry = b.tries && drop < c.minDropBar;
  b.dry = dry ? b.dry + 1 : 0;
  if (bar < b.target - b.win)  return BLEED_TOO_MUCH;
  if (bar <= b.target + b.win) return BLEED_DONE;
  if (b.dry >= c.noDropMax)    return BLEED_NO_AIR;
  if (b.tries >= c.triesMax)   return BLEED_TRIES;
  float n = 1.0f;
  if (b.tries) {
    const float most = b.turns * c.grow;
    n = dry ? most : std::fmin(most, std::floor(c.gain * (bar - b.target) / (drop / b.turns)));
  }
  b.turns = static_cast<uint16_t>(std::fmax(1.0f, std::fmin(n, c.turnsMax)));
  b.before = bar;
  return BLEED_PRESS;
}

// The firmware's settings (config.h BLEED_*), for run.cpp and the host tests alike.
constexpr BleedCfg BLEED_CFG = {TIRE_DROP_BAR, BLEED_MIN_DROP_BAR, BLEED_GAIN, BLEED_GROW, BLEED_TURNS_MAX, BLEED_TRIES_MAX,
                                BLEED_NO_DROP_MAX, BLEED_WAIT_MIN_MS, BLEED_WAIT_MAX_MS, BLEED_STABLE_MS, BLEED_STABLE_BAR};
// Window at most half the floor: "too much" must be told from the floor.
constexpr BleedLim BLEED_LIM = {BLEED_MIN_END_BAR, BLEED_MIN_DROP_BAR, TIRE_DROP_BAR / 2.0f, RUN_SERIES_MAX};

inline const char* bleedWhy(BleedOut o) {
  switch (o) {
    case BLEED_TOO_MUCH:  return "too much air let out";
    case BLEED_NO_AIR:    return "no air let out";
    case BLEED_TRIES:     return "target pressure not reached";
    case BLEED_UNSTEADY:  return "pressure does not settle";
    case BLEED_NO_SENSOR: return "no AirSpy value";
    default:              return "";
  }
}

}  // namespace calc
