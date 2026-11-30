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

namespace calc {

struct ArmBlock {
  double sm = 0, smm = 0, si = 0; uint32_t n = 0;
  void reset() { sm = smm = si = 0; n = 0; }
  void add(float mNm, float iA) {
    if (std::isnan(mNm) || std::isnan(iA)) return;
    sm += mNm; smm += static_cast<double>(mNm) * mNm; si += iA; n++;
  }
  float meanM() const { return n ? static_cast<float>(sm / n) : NAN; }
  float meanI() const { return n ? static_cast<float>(si / n) : NAN; }
  // M_cell / (kt·I); NAN below minA (cogging and no-load scatter) or without samples.
  float ratio(float kt, float minA) const {
    const float i = meanI();
    if (std::isnan(i) || std::fabs(i) < minA || kt <= 0) return NAN;
    return meanM() / (kt * i);
  }
  float sd() const {
    if (n < 2) return NAN;
    const double m = sm / n, v = (smm - n * m * m) / (n - 1);
    return static_cast<float>(v > 0 ? std::sqrt(v) : 0.0);
  }
};

// true = plausible (or not judgeable: NAN), false = outside [lo, hi]
inline bool armRatioOk(float ratio, float lo, float hi) {
  return std::isnan(ratio) || (ratio >= lo && ratio <= hi);
}

}  // namespace calc
