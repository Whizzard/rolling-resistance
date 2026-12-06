#pragma once
// Load arm on its stop? Cell torque against the motor current (2026-11-29).
//
// The motor's reaction torque reaches the cell only while the load arm swings freely. On its
// stop the arm hands part of the torque to the stop: the cell reads less than the motor
// drives. Run michelin-radial-40-406-2026-11-29-1615, warm-up, 20 s windows: M_cell / (kt·I)
// 0.81 on the stop, 0.96-0.98 after the builder freed it; good runs 0.98-1.12, each within
// about +-3 % (points.csv of 2026-11-28/29, I > 2 A). The cell scatter doubled on the stop
// (sigma 0.15-0.17 Nm against 0.085 Nm) -- reported, not judged (it depends on speed and tire).
//
// ArmBlock gathers one window of samples (cell torque raw, Nm, not loss-corrected; motor
// current, A); ratio() and sd() evaluate it. armRatioOk() judges a ratio against the band.
// Pure, host-tested (test/test_calc).
#include <cmath>
#include <cstdint>

#include "linfit.h"

namespace calc {

// M_cell / (kt·I), signed: torque and current carry the same sign while the motor drives or
// brakes. NAN below minA (cogging and no-load scatter) or with a NAN input.
inline float armRatio(float mNm, float iA, float kt, float minA) {
  if (std::isnan(mNm) || std::isnan(iA) || std::fabs(iA) < minA || kt <= 0) return NAN;
  return mNm / (kt * iA);
}

struct ArmBlock {
  double sm = 0, smm = 0, si = 0; uint32_t n = 0;
  void reset() { sm = smm = si = 0; n = 0; }
  void add(float mNm, float iA) {
    if (std::isnan(mNm) || std::isnan(iA)) return;
    sm += mNm; smm += static_cast<double>(mNm) * mNm; si += iA; n++;
  }
  float meanM() const { return n ? static_cast<float>(sm / n) : NAN; }
  float meanI() const { return n ? static_cast<float>(si / n) : NAN; }
  // armRatio() of the means; NAN without samples.
  float ratio(float kt, float minA) const { return armRatio(meanM(), meanI(), kt, minA); }
  float sd() const { return sdFromSums(sm, smm, n); }
};

// true = plausible (or not judgeable: NAN), false = outside [lo, hi]
inline bool armRatioOk(float ratio, float lo, float hi) {
  return std::isnan(ratio) || (ratio >= lo && ratio <= hi);
}

// End-stop test in every spin-up, manual too (builder 2026-12-03): the cell must follow the current. Blocks of blockMs with the current above minA;
// badN blocks in a row below `lim` = the arm leans on its stop. Recorded run-ups replayed: good ones
// 0.98 to 1.14, run 1615 (arm on its stop) 0.97, 0.85, 0.84 ... 0.68 and 0.74 ... 0.65.
// Only while accelerating: at steady speed good runs read 0.96 to 0.98.
struct StopTest {
  ArmBlock b; uint32_t t0 = 0; bool on = false, bad = false; uint16_t blocks = 0; uint8_t low = 0;
  float last = NAN, worst = NAN;
  void start() { *this = StopTest(); on = true; }
  // true once: a block came out bad
  bool step(uint32_t now, float mNm, float iA, float kt, float minA, uint32_t blockMs, float lim, uint8_t badN) {
    if (!on || bad || std::isnan(mNm) || !(std::fabs(iA) >= minA)) return false;
    if (!b.n) t0 = now;
    b.add(mNm, std::fabs(iA));
    if (now - t0 < blockMs) return false;
    last = b.ratio(kt, minA); b.reset(); blocks++;
    if (std::isnan(worst) || last < worst) worst = last;
    low = last < lim ? low + 1 : 0;
    bad = low >= badN;
    return bad;
  }
};

}  // namespace calc
