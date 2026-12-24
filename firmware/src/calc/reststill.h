#pragma once
// Drum really at rest, for the zero checks at standstill (builder 2026-12-24). "Drum still"
// (revsrc::standing) comes below STANDSTILL_KMH = 3 km/h; the coast-down of 2026-12-24-082551 showed
// the drum turning for 8 s after that, braked by the shorted motor, and the cell off by 0.1 to
// 0.5 Nm for 13 s (the motor's braking torque acts rotor on stator, inside the cradle). The post-run
// zero read there (W14 -0.68 N on 2026-12-23-1937, -0.58 N on 2026-12-24-0908).
//
// At rest when BOTH hold:
//   no drum mark for quietMs (a creeping drum still gives one now and then), and
//   the means of the cell over consecutive windows of winMs differ by at most stepNm,
//   steadyN times in a row (the drum creeps under one mark spacing while the cell relaxes).
// Without a calibration (nm NAN) only the marks count. Arduino-free.
#include <cmath>
#include <cstdint>

namespace calc {

struct RestStillCfg { uint32_t quietMs, winMs; float stepNm; int steadyN; };

class RestStill {
 public:
  void reset() { n_ = 0; sum_ = 0.0; t0_ = 0; started_ = false; prev_ = NAN; steady_ = 0; }

  // Every new cell value: nm = tared torque (NAN without calibration), markAgeMs = time since the
  // last drum mark (0xFFFFFFFF none yet).
  void sample(const RestStillCfg& c, uint32_t nowMs, float nm, uint32_t markAgeMs) {
    quiet_ = markAgeMs >= c.quietMs;
    if (!quiet_) { reset(); quiet_ = false; return; }
    if (std::isnan(nm)) { noCell_ = true; return; }
    noCell_ = false;
    if (!started_) { started_ = true; t0_ = nowMs; }
    sum_ += nm; n_++;
    if (nowMs - t0_ < c.winMs) return;
    const float m = static_cast<float>(sum_ / n_);
    if (!std::isnan(prev_)) steady_ = std::fabs(m - prev_) <= c.stepNm ? steady_ + 1 : 0;
    prev_ = m; sum_ = 0.0; n_ = 0; t0_ = nowMs;
  }

  bool atRest(const RestStillCfg& c) const { return quiet_ && (noCell_ || steady_ >= c.steadyN); }

 private:
  double   sum_ = 0.0;
  uint32_t n_ = 0, t0_ = 0;
  bool     started_ = false, quiet_ = false, noCell_ = false;
  float    prev_ = NAN;
  int      steady_ = 0;
};

}  // namespace calc
