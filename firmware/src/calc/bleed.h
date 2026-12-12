#pragma once
// Automatic pressure series (builder 2026-12-03): the valve bleeder (docs/04-hardware.md §16)
// lets air out between two pressures while the wheel turns slowly. Arduino-free, host tests
// test_bleed_*. run.cpp (S_BLEED) drives servo and drum, this decides.
//
// Dose = whole wheel turns with the slider pressed (one push of the valve per turn), starting and
// ending on a wheel pulse: the servo's travel time is the same at both ends and cancels out.
// After every dose wait for the AirSpy (at least waitMinMs, until the value stands still), then plan
// the next dose: a probe of probeTurns first, then the first planned one removes `gainFirst` of what is
// missing (builder 2026-12-10: 50 % in one go, its passes one after the other), the second `gainSecond`
// (80 %), every later one `gain` (the rest), rounded down to whole turns. Below the window by at most
// `under` (part of the step, set at arming) counts as reached. A later stage of a series starts at gainSecond from the series' c, learned from whole doses;: air cannot be put back, the run measures at the
// pressure there is. A dose without effect is followed by a `grow` times longer one, until noDropMax of them in a row.
//
// PRESSURE MODEL (2026-12-07, docs/10-firmware.md §16). The end pressure is at least
// BLEED_MIN_END_BAR gauge, so the flow through the pushed valve is always choked: the mass let out
// per push is proportional to the absolute pressure. With the air volume V of the tire and a valve
// constant c [m³ per turn] (valve + bleeder, not the tire) one turn gives dp = -c p_abs / V, so over
// n turns  p_abs(n) = p_abs0 exp(-n c / V)  and the dose for an aimed absolute pressure is
//   n = (V / c) ln(p_abs_now / p_abs_aim),  p_abs_aim = p_abs_now - gain (bar - target).
// c is measured from every dose with a drop:  c = (V / turns) ln(p_abs_before / p_abs_after), and
// blended into the series' c with weight learnW (bleedLearn). c is learned PER SERIES only (builder
// 2026-12-07): valves and set-ups differ, and the slider is re-adjusted at every attempt, so a c
// from an earlier series says nothing. The series starts with a probe dose of probeTurns; stage 2, 3,
// ... start from the series' c (run.cpp keeps it in the run record). V comes from the ETRTO size as
// a torus (bleedVolumeM3). Without V or c the dose falls back to the measured drop per turn of the
// last dose, scaled with p_abs_now / p_abs_before. A dose after a measured one is capped at `ramp`
// times its passes (builder 2026-12-11: cautious, 1, 2, 4, ...), after one without effect at `grow`
// times, every dose at turnsMax; the floor check stays whatever c says.
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>

#include "../config.h"

namespace calc {

// ------------------------------------------------------------- air volume from the ETRTO size
// "w-bsd" in mm (e.g. "40-622"): width and bead seat diameter in m, false on anything else.
inline bool etrtoParse(const char* s, float& wM, float& bsdM) {
  wM = bsdM = NAN;
  if (!s) return false;
  while (*s == ' ') s++;
  if (!std::isdigit(static_cast<unsigned char>(*s))) return false;
  char* e = nullptr;
  const long w = std::strtol(s, &e, 10);
  if (*e != '-' || !std::isdigit(static_cast<unsigned char>(e[1]))) return false;
  const long d = std::strtol(e + 1, &e, 10);
  while (*e == ' ') e++;
  if (*e || w <= 0 || d <= w) return false;
  wM = w * 1e-3f; bsdM = d * 1e-3f;
  return true;
}
// Torus over the rim: V = 2 pi^2 R r^2, r = w/2, R = BSD/2 + w/2 [m³]. NAN on garbage or outside
// vMin..vMax. A tire is no full torus (the rim takes the inner part); only V/c matters within a
// tire, the torus just carries c from one tire size to another.
inline float bleedVolumeM3(const char* etrto, float vMin = BLEED_VOL_MIN_M3, float vMax = BLEED_VOL_MAX_M3) {
  float w, bsd;
  if (!etrtoParse(etrto, w, bsd)) return NAN;
  const float r = w / 2.0f, R = bsd / 2.0f + r, v = 2.0f * PI_F * PI_F * R * r * r;
  return v >= vMin && v <= vMax ? v : NAN;
}
// The series' valve constant after a measured dose: exponential blend with weight w; NAN = none yet.
inline float bleedLearn(float stored, float cDose, float w) {
  if (std::isnan(cDose)) return stored;
  return std::isnan(stored) ? cDose : stored + w * (cDose - stored);
}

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
  uint16_t probeTurns;  // the first dose without a valve constant
  float    gainFirst;   // share of the missing drop for the first planned dose
  float    gainSecond;  // for the second
  float    gain, grow;  // share for the later ones; largest growth of a dose after one without effect
  float    ramp;        // largest growth of a dose after a measured one (the stage's first dose is not capped)
  uint16_t turnsMax;    // longest dose
  uint8_t  triesMax, noDropMax;
  uint32_t waitMinMs, waitMaxMs, stableMs;
  float    stableBar;   // the value stands still: within this for stableMs
  float    atmBar;      // absolute = gauge + this
  float    cMin, cMax;  // plausible valve constant [m³ per turn]; outside: not learned
  float    learnW;      // weight of a dose's c in the series' c
  float    nearWins;    // within this many windows above the target ...
  float    gainNear;    // ... a dose aims at no more than this share of what is left (smaller steps near the target)
};
enum BleedOut : uint8_t { BLEED_WAIT, BLEED_PRESS, BLEED_DONE,   // the rest: give up
                          BLEED_TOO_MUCH, BLEED_NO_AIR, BLEED_TRIES, BLEED_UNSTEADY, BLEED_NO_SENSOR };
struct Bleed {
  float    target = NAN, win = NAN;
  float    under = 0.0f;              // below target - win by at most this: reached all the same
  float    before = NAN;              // settled value before the last dose
  float    ref = NAN;                 // centre of the standstill test
  uint32_t refMs = 0, waitMs = 0;
  uint16_t turns = 0;                 // last dose, after BLEED_PRESS the one to give
  uint8_t  tries = 0, dry = 0;        // doses given; without effect in a row
  uint8_t  planned = 0;               // doses planned from a measured drop or the model (the probe is not)
  float    vol = NAN;                 // air volume [m³], NAN = unknown (no model)
  float    c = NAN;                   // the series' valve constant the next dose is planned with [m³ per turn]
  float    cDose = NAN;               // measured from the last dose, NAN = not measurable
  uint32_t settleMs = 0;              // at the last judgement: from the dose's end to the start of the steady value (AirSpy lag)
};
// vol, c: air volume and the series' valve constant so far, NAN = unknown.
inline void bleedArm(Bleed& b, float target, float win, uint32_t now, float vol = NAN, float c = NAN, float under = 0.0f) {
  b = Bleed(); b.target = target; b.win = win; b.under = under;
  b.waitMs = b.refMs = now; b.vol = vol; b.c = c;
  b.planned = !std::isnan(vol) && !std::isnan(c) ? 1 : 0;   // a later stage plans from the series' c: no 50 % dose (that guards against the probe)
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
  // Before the first dose nothing has moved the pressure: no wait for the AirSpy lag (builder 2026-12-12),
  // only a value steady for stableMs since arming (not one left from the descent: review 2026-12-12).
  if (b.tries && el < c.waitMinMs) return BLEED_WAIT;
  if (std::isnan(b.ref) || now - b.refMs < c.stableMs)
    return el < c.waitMaxMs ? BLEED_WAIT : std::isnan(b.ref) ? BLEED_NO_SENSOR : BLEED_UNSTEADY;

  b.settleMs = b.refMs - b.waitMs;
  const float drop = b.tries ? b.before - bar : 0.0f;
  const bool dry = b.tries && drop < c.minDropBar;
  b.dry = dry ? b.dry + 1 : 0;
  const float pa = bar + c.atmBar, paBefore = b.before + c.atmBar;
  b.cDose = NAN;
  if (b.tries && !dry && !std::isnan(b.vol)) {
    const float cd = b.vol / b.turns * std::log(paBefore / pa);
    if (cd >= c.cMin && cd <= c.cMax) { b.cDose = cd; b.c = bleedLearn(b.c, cd, c.learnW); }
  }
  if (bar < b.target - std::fmax(b.win, b.under)) return BLEED_TOO_MUCH;
  if (bar < b.target - b.win)  return BLEED_DONE;           // under, but within `under`
  if (bar <= b.target + b.win) return BLEED_DONE;
  if (b.dry >= c.noDropMax)    return BLEED_NO_AIR;
  if (b.tries >= c.triesMax)   return BLEED_TRIES;
  const float most = static_cast<float>(c.turnsMax);
  float g = b.planned == 0 ? c.gainFirst : b.planned == 1 ? c.gainSecond : c.gain;
  // Near the target smaller steps (builder 2026-12-12: 3 to 4 passes at 0.2 bar above it were too bold).
  if (bar - b.target <= c.nearWins * b.win) g = std::fmin(g, c.gainNear);
  float n = b.tries ? 1.0f : static_cast<float>(c.probeTurns);
  if (dry) n = std::fmin(most, b.turns * c.grow);
  else if (!std::isnan(b.vol) && !std::isnan(b.c)) {         // model
    const float aim = pa - g * (bar - b.target);
    n = std::fmin(most, aim > 0.0f ? std::floor(b.vol / b.c * std::log(pa / aim)) : most);
    b.planned++;
  } else if (b.tries) {                                       // drop per turn, at today's pressure
    n = std::fmin(most, std::floor(g * (bar - b.target) / (drop / b.turns * pa / paBefore)));
    b.planned++;
  }
  if (b.tries && !dry) n = std::fmin(n, b.turns * c.ramp);  // cautious: the dose grows step by step with what was measured
  b.turns = static_cast<uint16_t>(std::fmax(1.0f, std::fmin(n, c.turnsMax)));
  b.before = bar;
  return BLEED_PRESS;
}

// The firmware's settings (config.h BLEED_*), for run.cpp and the host tests alike.
constexpr BleedCfg BLEED_CFG = {TIRE_DROP_BAR, BLEED_MIN_DROP_BAR, BLEED_PROBE_TURNS, BLEED_GAIN_FIRST, BLEED_GAIN_SECOND, BLEED_GAIN, BLEED_GROW, BLEED_RAMP, BLEED_TURNS_MAX, BLEED_TRIES_MAX,
                                BLEED_NO_DROP_MAX, BLEED_WAIT_MIN_MS, BLEED_WAIT_MAX_MS, BLEED_STABLE_MS, BLEED_STABLE_BAR,
                                ATM_BAR, BLEED_C_MIN_M3, BLEED_C_MAX_M3, BLEED_C_LEARN_W,
                                BLEED_NEAR_WINS, BLEED_GAIN_NEAR};
// One valve pass (builder 2026-12-09): the window the servo pushes in, in wheel degrees after the magnet
// pulse that starts it. offDeg: valve angle after the magnet (NAN = unknown: one whole turn from the
// pulse, the valve passes once wherever it is); the push starts leadMs earlier (servo latency, turned
// into degrees with this turn's period, so it scales with wheel size and speed) and halfDeg before the
// valve, and ends halfDeg after it. Start in [0, 360), end = start + width.
struct BleedPassWin { float sDeg, eDeg; };
inline BleedPassWin bleedPassWin(float offDeg, float leadMs, float periodMs, float halfDeg) {
  if (std::isnan(offDeg) || !(periodMs > 0.0f)) return {0.0f, 360.0f};
  const float lead = 360.0f * leadMs / periodMs;
  const float s = std::fmod(std::fmod(offDeg - halfDeg - lead, 360.0f) + 360.0f, 360.0f);
  return {s, s + std::fmin(2.0f * halfDeg + lead, 359.0f)};
}
// The same with the wait after a dose set in Setup (settings::bleedWaitMs): the give-up moves alike.
inline BleedCfg bleedCfgWait(uint32_t waitMs) {
  BleedCfg c = BLEED_CFG;
  c.waitMinMs = waitMs; c.waitMaxMs = waitMs + (BLEED_WAIT_MAX_MS - BLEED_WAIT_MIN_MS);
  return c;
}
// Window at most half the floor: "too much" must be told from the floor.
constexpr BleedLim BLEED_LIM = {BLEED_MIN_END_BAR, BLEED_MIN_DROP_BAR, TIRE_DROP_BAR / 2.0f, RUN_SERIES_MAX};

// ------------------------------------------------------------- servo commands (console.cpp)
// After the "V": "<us>" moves (0 = signal off), "z<us>" / "p<us>" store the rest / press position
// (0 = not taught). Only V0 while the drum is driven or turns, or a run is busy: a pushed valve on
// a turning wheel lets air out (docs/07-safety.md). nullptr = fine, else why not.
struct BleedServoCmd { char kind = 'm'; uint16_t us = 0; };   // 'm' move, 'z' rest, 'p' press
inline const char* bleedServoParse(const char* a, BleedServoCmd& o,
                                   uint16_t usMin = BLEED_US_MIN, uint16_t usMax = BLEED_US_MAX) {
  o = BleedServoCmd();
  if (!a) return "Servo pulse out of range";
  if (*a == 'z' || *a == 'p') o.kind = *a++;
  if (!std::isdigit(static_cast<unsigned char>(*a))) return "Servo pulse out of range";
  char* e = nullptr;
  const long us = std::strtol(a, &e, 10);
  if (*e || (us != 0 && (us < usMin || us > usMax))) return "Servo pulse out of range";
  o.us = static_cast<uint16_t>(us);
  return nullptr;
}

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
