#pragma once
// Bifilar pendulum measured with an IMU on the wheel (2026-12-02).
//
// The XIAO on the hub (pendulum/xiao) streams raw gyro and accelerometer samples (packet format:
// encode/decode below). The stand (src/pendulum.cpp) turns them into the rate of turn about the
// vertical, takes the gyro offset at rest (StillTracker), finds every swing with Detector and
// fits the swings with fitT0(): the period of a bifilar
// pendulum grows with the amplitude (computed 2026-12-02 for 22 cm spacing / 59 cm length:
// +0.17 % at 20 deg end to end, +1.6 % at 60 deg), so T is fitted as a line over theta0^2 and
// taken at zero amplitude. J then follows from calc/bifilar.h as before.
//
// Arduino-free: host tests in test/test_calc, and both devices include it.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "../config.h"

namespace calc { namespace pend {

// end of the swing [s], period [s], amplitude end to end [deg]; sway: rms rate about horizontal axes over
// the swing / rms rate about the vertical (0 = a clean bifilar turn, NAN = not known); why: Fault of the swing
// in the measurement from step 1 (0 = clean or not judged)
struct Cycle { float t, T, pp, sway = NAN; uint8_t why = 0; };

// ---- raw packet (PEND_PKT_HDR + n * PEND_SAMPLE_BYTES, little endian)
struct Raw { uint32_t us; int16_t g[3], a[3]; };   // micros() of the XIAO, raw counts
inline void put16(uint8_t* p, uint16_t v) { p[0] = v & 0xFF; p[1] = v >> 8; }
inline uint16_t get16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }
// Packet of n samples s[0..n-1]; returns its length.
inline size_t encode(uint8_t* p, uint16_t seq, const Raw* s, int n) {
  const uint32_t t0 = s[0].us;
  p[0] = t0 & 0xFF; p[1] = (t0 >> 8) & 0xFF; p[2] = (t0 >> 16) & 0xFF; p[3] = t0 >> 24;
  put16(p + 4, seq); p[6] = static_cast<uint8_t>(n); p[7] = 0;
  uint8_t* q = p + PEND_PKT_HDR; uint32_t prev = t0;
  for (int i = 0; i < n; i++, q += PEND_SAMPLE_BYTES) {
    const uint32_t d = s[i].us - prev; prev = s[i].us;
    put16(q, static_cast<uint16_t>(d > 0xFFFF ? 0xFFFF : d));
    for (int k = 0; k < 3; k++) { put16(q + 2 + 2 * k, static_cast<uint16_t>(s[i].g[k])); put16(q + 8 + 2 * k, static_cast<uint16_t>(s[i].a[k])); }
  }
  return PEND_PKT_HDR + static_cast<size_t>(n) * PEND_SAMPLE_BYTES;
}
// Samples of a packet into out[0..max-1]; returns their number, -1 if the packet is malformed.
inline int decode(const uint8_t* p, size_t len, uint16_t& seq, Raw* out, int max) {
  if (len < PEND_PKT_HDR) return -1;
  const int n = p[6];
  if (len != PEND_PKT_HDR + static_cast<size_t>(n) * PEND_SAMPLE_BYTES || n > max) return -1;
  uint32_t t = static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) | (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
  seq = get16(p + 4);
  const uint8_t* q = p + PEND_PKT_HDR;
  for (int i = 0; i < n; i++, q += PEND_SAMPLE_BYTES) {
    t += get16(q); out[i].us = t;
    for (int k = 0; k < 3; k++) { out[i].g[k] = static_cast<int16_t>(get16(q + 2 + 2 * k)); out[i].a[k] = static_cast<int16_t>(get16(q + 8 + 2 * k)); }
  }
  return n;
}
// Raw counts to SI: rad/s and m/s^2.
inline void toSI(const Raw& r, float g[3], float a[3]) {
  for (int k = 0; k < 3; k++) {
    g[k] = r.g[k] * PEND_GYRO_MDPS_LSB * 1e-3f * PI_F / 180.0f;
    a[k] = r.a[k] * PEND_ACC_MG_LSB * 1e-3f * GRAVITY_MS2;
  }
}

// At rest: the rate stays within +-PEND_STILL_RAD_S of its running mean for PEND_STILL_MS.
// feed() returns true when such a window is complete; mean() is then the gyro offset.
class StillTracker {
 public:
  bool feed(double t, float w) {
    if (n_ && (std::fabs(w - sum_ / n_) > PEND_STILL_RAD_S)) { n_ = 0; still_ = false; }
    if (!n_) { t0_ = t; sum_ = 0; }
    sum_ += w; n_++;
    if (t - t0_ >= PEND_STILL_MS * 1e-3) { mean_ = static_cast<float>(sum_ / n_); n_ = 0; still_ = true; return true; }
    return false;
  }
  float mean() const { return mean_; }
  bool still() const { return still_; }
 private:
  double t0_ = 0, sum_ = 0; unsigned n_ = 0; float mean_ = 0; bool still_ = false;
};   // end of the swing [s], period [s], amplitude end to end [deg]

// Rate about the vertical: the gyro vector projected on gravity, so it does not matter how the
// board sits on the hub. g in rad/s, a in any unit (only its direction counts). NAN without a.
inline float verticalRate(const float g[3], const float a[3]) {
  const float n = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
  if (!(n > 0)) return NAN;
  return (g[0] * a[0] + g[1] * a[1] + g[2] * a[2]) / n;
}

// Swing finder. Zero crossings of the rate (= the turning points of the swing) with hysteresis
// PEND_HYST_RAD_S, interpolated between samples. The period of a swing is the mean of the
// up-to-up and the down-to-down interval: a gyro offset shifts the two kinds of crossing in
// opposite directions, and as the amplitude decays that shift changes -- the mean cancels it to
// first order. The amplitude is the angle swept between two crossings (the rate integrated),
// mean of the forward and the backward sweep. The offset itself is taken at rest (setBias).
class Detector {
 public:
  void setBias(float b) { bias_ = b; }
  float bias() const { return bias_; }
  void reset() { state_ = 0; nUp_ = nDown_ = 0; have_ = false; }
  // One sample: time [s], rate [rad/s] about the vertical (offset not removed). true and c filled
  // when a swing is complete.
  bool feed(double t, float wRaw, Cycle& c) {
    const float w = wRaw - bias_;
    bool done = false;
    if (have_) {
      if (t - (lastCross_ > 0 ? lastCross_ : t0_) > PEND_GAP_S) { state_ = 0; nUp_ = nDown_ = 0; t0_ = t; }
      const double dt = t - tPrev_;
      // a sign change between the samples: candidate crossing, angle swept up to it
      if ((wPrev_ < 0) != (w < 0) && w != wPrev_) {
        const double f = wPrev_ / (wPrev_ - w);
        candT_ = tPrev_ + f * dt;
        candA_ = acc_ + 0.5 * wPrev_ * f * dt;
      }
      acc_ += 0.5 * (wPrev_ + w) * dt;
      if (state_ <= 0 && w > PEND_HYST_RAD_S) {          // confirmed upward crossing
        if (state_ < 0) done = cross(true, c);
        else { mark(true); }
        state_ = 1;
      } else if (state_ >= 0 && w < -PEND_HYST_RAD_S) {  // confirmed downward crossing
        if (state_ > 0) cross(false, c);
        else { mark(false); }
        state_ = -1;
      }
    } else { t0_ = t; acc_ = 0; }
    have_ = true; tPrev_ = t; wPrev_ = w;
    return done;
  }

 private:
  float bias_ = 0;
  int state_ = 0;                       // +1 rate positive, -1 negative, 0 not yet known
  bool have_ = false;
  double t0_ = 0, tPrev_ = 0, acc_ = 0, candT_ = 0, candA_ = 0, lastCross_ = 0;
  float wPrev_ = 0;
  double up_[2] = {}, down_[2] = {}, upA_ = 0, downA_ = 0, sweepFwd_ = 0, sweepBack_ = 0;
  int nUp_ = 0, nDown_ = 0;

  void mark(bool up) {   // first crossing of a swing: only remember where it was
    lastCross_ = candT_;
    if (up) { up_[1] = candT_; upA_ = candA_; nUp_ = 1; } else { down_[1] = candT_; downA_ = candA_; nDown_ = 1; }
  }
  bool cross(bool up, Cycle& c) {
    lastCross_ = candT_;
    if (!up) {           // down crossing ends a forward sweep (rate was positive)
      if (nUp_) sweepFwd_ = candA_ - upA_;
      down_[0] = down_[1]; down_[1] = candT_; downA_ = candA_; if (nDown_ < 2) nDown_++;
      return false;
    }
    if (nDown_) sweepBack_ = downA_ - candA_;
    up_[0] = up_[1]; up_[1] = candT_; upA_ = candA_;
    if (nUp_ < 2) nUp_++;
    if (nUp_ < 2 || nDown_ < 2) return false;
    const double Tu = up_[1] - up_[0], Td = down_[1] - down_[0];
    c.t = static_cast<float>(up_[1] - t0_);
    c.T = static_cast<float>(0.5 * (Tu + Td));
    c.pp = static_cast<float>(0.5 * (std::fabs(sweepFwd_) + std::fabs(sweepBack_)) * 180.0 / M_PI);
    return true;
  }
};

// What counts for one kind of pendulum (2026-12-16: the bifilar one and the arm pendulum, calc/armpend.h, share
// the fit and the measurement). pp is the amplitude end to end in the pendulum's own unit (bifilar: degrees;
// arm: Hall zone half-widths), only its square and its ratios matter. ppMin/ppMax: swings used by the fit,
// below ppMin the swing has died out; extrapRatio: widest / narrowest at least this, else the mean period;
// noExtrapPp: without extrapolation only swings up to this count as certain; sway: judge the sway.
// acceptU: the swing died out first, still a result up to this (standard error / T0).
struct Limits { float ppMin, ppMax, extrapRatio, noExtrapPp, tMin, tMax; bool sway; float acceptU; };
constexpr Limits BIFILAR = {PEND_FIT_PP_MIN_DEG, PEND_FIT_PP_MAX_DEG, PEND_EXTRAP_PP_RATIO, PEND_NOEXTRAP_PP_DEG,
                            BIFILAR_T_MIN_S, BIFILAR_T_MAX_S, true, PEND_ACCEPT_REL_U};

// Period at zero amplitude from the swings: T = T0 + k * theta0^2, theta0 = pp / 2 (taken as degrees).
// Uses swings PEND_SKIP_CYCLES on with ppMin <= pp <= ppMax, not marked unclean (why).
// Too little spread in amplitude (max/min < extrapRatio): the mean period, extrap false.
struct T0Fit { float T0 = NAN, u = NAN, k = NAN, ppMin = NAN, ppMax = NAN; int n = 0; bool extrap = false; };

inline T0Fit fitT0(const Cycle* cy, int nc, const Limits& L = BIFILAR) {
  T0Fit r;
  double sx = 0, sy = 0, sxx = 0, sxy = 0, syy = 0; int n = 0;
  float lo = INFINITY, hi = 0;
  for (int i = PEND_SKIP_CYCLES; i < nc; i++) {
    const Cycle& c = cy[i];
    if (!(c.pp >= L.ppMin && c.pp <= L.ppMax && c.T > 0) || c.why) continue;
    const double th = c.pp * 0.5 * M_PI / 180.0, x = th * th, y = c.T;
    sx += x; sy += y; sxx += x * x; sxy += x * y; syy += y * y; n++;
    lo = std::fmin(lo, c.pp); hi = std::fmax(hi, c.pp);
  }
  r.n = n;
  if (n < PEND_FIT_MIN_N) return r;
  r.ppMin = lo; r.ppMax = hi;
  const double den = n * sxx - sx * sx;
  if (hi >= L.extrapRatio * lo && den > 0 && n >= 3) {
    const double k = (n * sxy - sx * sy) / den, a = (sy - k * sx) / n;
    const double ss = syy - a * sy - k * sxy;                       // residual sum of squares
    const double s2 = (ss > 0 ? ss : 0) / (n - 2);
    r.T0 = static_cast<float>(a); r.k = static_cast<float>(k);
    r.u = static_cast<float>(std::sqrt(s2 * sxx / den));            // standard error of the intercept
    r.extrap = true;
  } else {
    const double m = sy / n, var = (syy - n * m * m) / (n - 1);
    r.T0 = static_cast<float>(m);
    r.u = static_cast<float>(std::sqrt((var > 0 ? var : 0) / n));
  }
  return r;
}

// Gyro over one swing (2026-12-15): a whole swing averages the motion out, so the mean of each axis is
// its offset -- no rest needed (short, damped threads hardly come to rest). sway(): rms of the rate about
// horizontal axes / rms about the vertical, both with the means removed; meanVertical(): offset of the
// rate about the vertical (w as verticalRate gives it, offset in).
class SwingStats {
 public:
  void add(const float g[3], float w) {
    for (int k = 0; k < 3; k++) { s1_[k] += g[k]; s2_[k] += static_cast<double>(g[k]) * g[k]; }
    w1_ += w; w2_ += static_cast<double>(w) * w; n_++;
  }
  void reset() { *this = SwingStats(); }
  unsigned n() const { return n_; }
  float meanVertical() const { return n_ ? static_cast<float>(w1_ / n_) : NAN; }
  float sway() const {
    if (n_ < 2) return NAN;
    double all = 0;
    for (int k = 0; k < 3; k++) all += s2_[k] - s1_[k] * s1_[k] / n_;
    const double v = w2_ - w1_ * w1_ / n_, h = all - v;
    return v > 0 ? static_cast<float>(std::sqrt((h > 0 ? h : 0) / v)) : NAN;
  }
 private:
  double s1_[3] = {}, s2_[3] = {}, w1_ = 0, w2_ = 0; unsigned n_ = 0;
};

// ---- Measurement from step 1 (builder 2026-12-15) ----
// Clean bifilar swing: turns about the vertical without swaying, not wider than the fit takes, period
// plausible and steady, and no wider than the swing before (a free swing never gains: a push by hand,
// builder 2026-12-15). prevT: period of the last clean swing, prevPp: amplitude of the swing before, NAN =
// none. The first reason it is not, 0 = clean.
enum class Fault : uint8_t { Ok = 0, Sway, Wide, Period, Unsteady, Pushed };
inline Fault fault(const Cycle& c, float prevT, float prevPp = NAN, const Limits& L = BIFILAR) {
  if (!std::isnan(prevPp) && c.pp > prevPp * (1.0f + PEND_PP_GROW_REL)) return Fault::Pushed;
  if (L.sway && !(c.sway <= PEND_SWAY_MAX)) return Fault::Sway;
  if (!(c.pp <= L.ppMax)) return Fault::Wide;
  if (!(c.T >= L.tMin && c.T <= L.tMax)) return Fault::Period;
  if (!std::isnan(prevT) && !(std::fabs(c.T - prevT) <= PEND_T_STEP_REL * c.T)) return Fault::Unsteady;
  return Fault::Ok;
}
inline bool clean(const Cycle& c, float prevT) { return fault(c, prevT) == Fault::Ok; }
// T0 certain enough: enough swings, standard error within rel of T0, and either extrapolated to zero
// amplitude or all swings small (noExtrapPp).
inline bool certain(const T0Fit& f, float rel, const Limits& L = BIFILAR) {
  return f.n >= PEND_FIT_MIN_N && !std::isnan(f.T0) && !std::isnan(f.u) && f.u <= rel * f.T0
      && f.T0 >= L.tMin && f.T0 <= L.tMax && (f.extrap || f.ppMax <= L.noExtrapPp);
}

enum Phase : uint8_t { P_IDLE = 0, P_WAIT, P_MEAS, P_DONE, P_FAIL };

// Waits for PEND_OK_START clean swings in a row, then fits the clean swings from the first of them on. Done
// when T0 is certain (PEND_DONE_REL_U); when the swing dies out (narrower than Limits::ppMin) or
// after PEND_MEAS_MAX_CYCLES it ends with what it has (PEND_ACCEPT_REL_U, else P_FAIL). ready(): already
// certain to PEND_ACCEPT_REL_U while it goes on (the UI offers the result, builder 2026-12-15).
// A swing that is not clean while measuring is only left out (a push by hand keeps the swing going,
// builder 2026-12-15); PEND_BAD_RESTART unclean ones in a row throw the measurement away.
class Auto {
 public:
  explicit Auto(const Limits& l = BIFILAR) : L_(l) {}
  void start(int n) { phase_ = P_WAIT; ok_ = bad_ = 0; first_ = n; prevT_ = prevPp_ = NAN; fit_ = T0Fit(); }
  bool ready() const { return phase_ == P_DONE || (phase_ == P_MEAS && certain(fit_, L_.acceptU, L_)); }
  void stop() { phase_ = P_IDLE; }
  Phase phase() const { return phase_; }
  int first() const { return first_; }
  int okRun() const { return ok_; }
  const T0Fit& fit() const { return fit_; }
  // A new swing: cy[0..n-1] are all swings so far, cy[n-1] the new one; its why is set here. Returns why it
  // was not clean (Fault::Ok: it was).
  Fault feed(Cycle* cy, int n) {
    if (n <= 0) return Fault::Ok;
    Cycle& c = cy[n - 1];
    if (phase_ != P_WAIT && phase_ != P_MEAS) return Fault::Ok;
    const Fault why = fault(c, prevT_, prevPp_, L_);
    const bool ok = why == Fault::Ok;
    c.why = static_cast<uint8_t>(why);
    prevPp_ = c.pp;
    if (phase_ == P_WAIT) {
      prevT_ = c.T;
      ok_ = ok ? ok_ + 1 : 0;
      if (ok_ >= PEND_OK_START) { phase_ = P_MEAS; bad_ = 0; first_ = n - ok_; fit_ = fitT0(cy + first_, n - first_, L_); }
    } else {
      if (c.pp < L_.ppMin) { finish(fitT0(cy + first_, n - 1 - first_, L_), L_.acceptU); return why; }
      if (!ok) {
        if (++bad_ >= PEND_BAD_RESTART) { phase_ = P_WAIT; ok_ = 0; prevT_ = c.T; fit_ = T0Fit(); }
        return why;
      }
      bad_ = 0; prevT_ = c.T;
      fit_ = fitT0(cy + first_, n - first_, L_);
      if (certain(fit_, PEND_DONE_REL_U, L_)) phase_ = P_DONE;
      else if (n - first_ >= PEND_MEAS_MAX_CYCLES) finish(fit_, L_.acceptU);
    }
    return why;
  }

 private:
  Limits L_;
  Phase phase_ = P_IDLE;
  int ok_ = 0, bad_ = 0, first_ = 0;
  float prevT_ = NAN, prevPp_ = NAN;
  T0Fit fit_;
  void finish(const T0Fit& f, float rel) { fit_ = f; phase_ = certain(f, rel, L_) ? P_DONE : P_FAIL; }
};

}  }  // namespace calc::pend
