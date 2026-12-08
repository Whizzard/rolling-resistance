#pragma once
// Drum marks against the motor, from the controller's tachometer (2026-12-08, builder: the motor
// Hall tap at the ESP32 was never built, no soldering). The tachometer counts the motor Halls,
// VESC_TACHO_PER_REV steps per motor revolution, also by hand; the controller sends it every
// VESC_POLL_MS. Compared over a window, not per edge: at each packet the drum's position in marks
// (marks counted + missed ones + the fraction since the last mark by the last interval) against the
// counter. A window closes at minSteps steps (quantisation 1/minSteps); slower than maxMs, a packet
// gap, a drum below minRps or no drive (coasting, the controller's estimate wanders: replay of the
// drum 2.0 runs 2026-12-07/08) start it again without a verdict. badWindows bad windows in a row
// make the verdict (a missed mark lands in the next window: replay of run 2026-12-08-1219).
#include <cmath>
#include <cstdlib>
#include <stdint.h>

namespace calc {

struct TachoSlip {
  bool     open = false;
  uint32_t t0Ms = 0, lastMs = 0;
  int32_t  tacho0 = 0;
  double   pos0 = 0.0;
  uint8_t  badRun = 0;
  float    lastRatio = NAN;   // drum revolutions over motor revolutions / BELT_RATIO, last window
};

enum SlipVerdict : int8_t { SLIP_NONE = -1, SLIP_OK = 0, SLIP_BAD = 1 };

inline void tachoSlipRestart(TachoSlip& s, uint32_t ms, int32_t tacho, double pos) {
  s.open = true; s.t0Ms = s.lastMs = ms; s.tacho0 = tacho; s.pos0 = pos;
}

// Drum position in marks at time tUs: marks + missed + time since the last mark over the last
// interval, at most maxExtra marks ahead (a missing mark is counted only when the next one comes).
inline double drumMarkPos(uint32_t marks, uint32_t missed, uint32_t lastUs, uint32_t dtUs, uint32_t tUs, float maxExtra) {
  double f = dtUs ? static_cast<double>(static_cast<int32_t>(tUs - lastUs)) / dtUs : 0.0;
  if (f > maxExtra) f = maxExtra;
  if (f < -1.0) f = -1.0;
  return static_cast<double>(marks) + missed + f;
}

// One controller packet. valid = driven and the drum fast enough to judge.
inline SlipVerdict tachoSlipStep(TachoSlip& s, bool valid, uint32_t ms, int32_t tacho, double drumPos,
                                 uint8_t marksPerRev, uint16_t tachoPerRev, float beltRatio, uint32_t minSteps,
                                 uint32_t maxMs, uint32_t maxGapMs, float tol, uint8_t badWindows) {
  if (!valid || (s.open && ms - s.lastMs > maxGapMs)) { s.open = false; s.badRun = 0; }
  if (!s.open) {
    if (valid) tachoSlipRestart(s, ms, tacho, drumPos);
    return SLIP_NONE;
  }
  s.lastMs = ms;
  const uint32_t steps = static_cast<uint32_t>(std::labs(static_cast<long>(tacho - s.tacho0)));
  if (steps < minSteps) {
    if (ms - s.t0Ms > maxMs) tachoSlipRestart(s, ms, tacho, drumPos);
    return SLIP_NONE;
  }
  const double expected = static_cast<double>(steps) / tachoPerRev / beltRatio;   // drum revolutions from the motor
  const double drum = std::fabs(drumPos - s.pos0) / marksPerRev;
  s.lastRatio = static_cast<float>(drum / expected);
  const bool bad = std::fabs(drum - expected) / expected > tol;
  s.badRun = bad ? (s.badRun < 255 ? s.badRun + 1 : 255) : 0;
  tachoSlipRestart(s, ms, tacho, drumPos);
  return s.badRun >= badWindows ? SLIP_BAD : SLIP_OK;
}

}  // namespace calc
