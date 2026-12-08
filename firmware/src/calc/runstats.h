#pragma once
// Statistics of a guided run and its u(Crr) budget (docs/09 §3, docs/11 R9), Arduino-free for
// the host tests (test_runstats_*). Until 2026-12-06 in run.cpp, untested; the same arithmetic
// is analysis/crr.py.
//
// The run hands over a RunData: pointers to its point lists, the plateaus and the sequence, the
// loss models the points are corrected with, the wheel load and drum radius. RunCfg carries the
// type B parts and limits (config.h, RUN_CFG). Nothing here reads a clock or a setting.
//
//   plateauStat()   mean, spread, Crr raw/corrected/drift-normalised, u(Crr), nu_eff per plateau
//   pooledSd()      spread of the points within the plateaus, pooled over all plateaus
//   drift()         idle loss pre/post-run at one plateau, and its drift on F_roll
//   baselineUncN()  idle-loss uncertainty on F_roll: largest drift, otherwise the criterion
//   anchorDrift()   reference point after minus before (or last minus first third of the block)
//   refSamples()    reference F_roll over time for the drift normalisation (calc/drift.h)
//   fitAB()         idle-loss model M = A0 + B0 w^2 from the pre-run
#include <cmath>
#include <cstdint>

#include "../config.h"
#include "drift.h"
#include "linfit.h"
#include "loss.h"

namespace calc {

// One measured point of the run (state.h PointStats plus pressure and tire temperature).
struct Point {
  float v = NAN, vSd = NAN, m = NAN, mRaw = NAN, mInert = NAN, dvdtNet = NAN, sd = NAN, ripple = NAN, uSync = NAN;
  float imot = NAN, vin = NAN, tfet = NAN, tmot = NAN, dvdt = NAN, bar = NAN, tTire = NAN;
  uint8_t plateau = 0, k = 0, revs = 0; bool ok = false, realRevs = false; uint32_t tMs = 0;
};
struct PtList { const Point* p; uint8_t n; };

struct RunData {
  PtList pre = {nullptr, 0}, post = {nullptr, 0};   // idle loss before and after (plateau = plateau index)
  PtList meas = {nullptr, 0};                        // plateau points (plateau = plateau index)
  PtList anchorPre = {nullptr, 0}, anchor = {nullptr, 0}, mid = {nullptr, 0};   // reference before, after, between (mid: plateau = sequence index)
  const float* plateaus = nullptr; uint8_t plateauN = 0;
  const int8_t* seqPl = nullptr; uint8_t seqN = 0;   // per sequence index: plateau, or -1 for a reference
  float anchorKmh = NAN;
  uint32_t startMs = 0;              // run start, point times are relative to it
  float rDrum = NAN, loadN = NAN;
  float a0 = NAN, b0 = NAN; bool baseTaken = false;   // idle-loss model; taken = adopted, no pre-run
  float a1 = NAN, b1 = NAN, wheelCircM = NAN; bool wheelUsed = false;   // wheel-loss model, stored circumference
  bool jWheelMeasured = false;       // J_wheel from the bifilar pendulum, else estimated
};

struct RunCfg {
  float uK, uArm, uN, uP, uBearing;  // type B, relative
  float uWheel, uWheelEst;           // wheel model with measured / estimated J_wheel
  float uJ;                          // of the subtracted inertia torque
  float uRemount; unsigned remountDof;
  float driftFrac;                   // u of the drift normalisation as a fraction of |k - 1|
  float driftLimitN;                 // idle-loss criterion on F_roll
  float refMatchKmh;                 // a plateau this close to the reference speed is the reference
};
constexpr RunCfg RUN_CFG = {UNC_K_REL, UNC_ARM_REL, UNC_N_REL, UNC_P_REL, UNC_BEARING_REL,
                            UNC_WHEEL_REL, UNC_WHEEL_EST_REL, UNC_J_REL, UNC_REMOUNT_REL, UNC_REMOUNT_DOF,
                            UNC_DRIFT_FRAC, RUN_DRIFT_LIMIT_N, RUN_REF_MATCH_KMH};

inline float omegaOf(const RunData& d, float kmh) { return kmh * KMH_TO_MS / d.rDrum; }
// Idle loss and wheel loss at the drum shaft at this speed, Nm.
inline float lossNm(const RunData& d, float kmh) {
  return lossNm(omegaOf(d, kmh), d.rDrum, d.a0, d.b0, !std::isnan(d.a0), d.a1, d.b1, d.wheelUsed, d.wheelCircM);
}
inline float crrRaw(const RunData& d, float mNm) { return (std::isnan(mNm) || std::isnan(d.loadN)) ? NAN : mNm / d.rDrum / d.loadN; }
inline float crrCorr(const RunData& d, float kmh, float mNm) { return std::isnan(mNm) ? NAN : crrRaw(d, mNm - lossNm(d, kmh)); }
// Relative uncertainty of the wheel model as applied in this run.
inline float wheelRel(const RunData& d, const RunCfg& c) { return d.wheelUsed ? (d.jWheelMeasured ? c.uWheel : c.uWheelEst) : 0.0f; }

// Fit M = a + b w^2 over the points with a torque; false below three points.
inline bool fitAB(PtList l, float rDrum, float& a, float& b) {
  LinFit fit;
  for (uint8_t i = 0; i < l.n; i++) {
    if (std::isnan(l.p[i].m)) continue;
    const double x = l.p[i].v * KMH_TO_MS / rDrum;
    fit.add(x * x, l.p[i].m);
  }
  return fit.solve(a, b);
}

// Mean torque of the valid points, Nm; NAN without one.
inline float meanM(const Point* p, uint8_t n, uint8_t& cnt) {
  double s = 0; cnt = 0;
  for (uint8_t i = 0; i < n; i++) if (p[i].ok && !std::isnan(p[i].m)) { s += p[i].m; cnt++; }
  return cnt ? static_cast<float>(s / cnt) : NAN;
}

// Pooled standard deviation of the points within the plateaus (docs/12 W5): with three points
// per plateau a single spread is uncertain to +-50 %; pooled it has Sum(n_i - 1) degrees of freedom.
inline float pooledSd(const RunData& d, uint8_t& dof) {
  double ssq = 0; dof = 0;
  for (uint8_t pl = 0; pl < d.plateauN; pl++) {
    double s = 0, ss = 0; uint8_t n = 0;
    for (uint8_t i = 0; i < d.meas.n; i++) {
      const Point& p = d.meas.p[i];
      if (p.plateau != pl || !p.ok || std::isnan(p.m)) continue;
      s += p.m; ss += p.m * p.m; n++;
    }
    if (n > 1) { ssq += ss - s * s / n; dof += n - 1; }
  }
  return dof ? static_cast<float>(std::sqrt(ssq / dof)) : NAN;
}

// Speed range of the valid points, km/h (NAN without one).
inline void speedRange(PtList l, float& lo, float& hi) {
  lo = NAN; hi = NAN;
  for (uint8_t i = 0; i < l.n; i++) {
    const Point& p = l.p[i];
    if (!p.ok || std::isnan(p.v)) continue;
    if (std::isnan(lo) || p.v < lo) lo = p.v;
    if (std::isnan(hi) || p.v > hi) hi = p.v;
  }
}

// Mean and spread (max - min) of the torques at plateau k.
inline void meanOf(PtList l, uint8_t k, float& mean, float& spread) {
  float s = 0, lo = INFINITY, hi = -INFINITY; uint8_t c = 0;
  for (uint8_t i = 0; i < l.n; i++)
    if (l.p[i].plateau == k && !std::isnan(l.p[i].m)) { s += l.p[i].m; c++; lo = std::fmin(lo, l.p[i].m); hi = std::fmax(hi, l.p[i].m); }
  mean = c ? s / c : NAN; spread = c ? hi - lo : NAN;
}

// Idle loss pre/post at plateau k: means and spreads, and the drift post - pre on F_roll.
struct Drift { float pre = NAN, post = NAN, preSpread = NAN, postSpread = NAN, n = NAN; };
inline Drift drift(const RunData& d, uint8_t k) {
  Drift r;
  meanOf(d.pre, k, r.pre, r.preSpread);
  meanOf(d.post, k, r.post, r.postSpread);
  // Pre-run skipped (stored model adopted): the post-run is checked against the model at this
  // plateau (2026-11-30); before, drift and its uncertainty silently came out as nothing.
  if (std::isnan(r.pre) && d.baseTaken && k < d.plateauN) {
    const float w = omegaOf(d, d.plateaus[k]);
    r.pre = d.a0 + d.b0 * w * w; r.preSpread = NAN;
  }
  if (!std::isnan(r.pre) && !std::isnan(r.post)) r.n = (r.post - r.pre) / d.rDrum;
  return r;
}
// Largest |drift| over the plateaus that have one, N on F_roll (0 without any).
inline float worstDriftN(const RunData& d) {
  float worst = 0;
  for (uint8_t k = 0; k < d.plateauN; k++) { const Drift x = drift(d, k); if (!std::isnan(x.n) && std::fabs(x.n) > worst) worst = std::fabs(x.n); }
  return worst;
}
// Idle-loss uncertainty on F_roll: largest drift pre/post-run; the criterion without a post-run
// or where a plateau has no comparison.
inline float baselineUncN(const RunData& d, const RunCfg& c) {
  if (!d.post.n) return c.driftLimitN;
  float u = 0;
  for (uint8_t k = 0; k < d.plateauN; k++) {
    const Drift x = drift(d, k);
    if (std::isnan(x.n)) return c.driftLimitN;
    if (std::fabs(x.n) > u) u = std::fabs(x.n);
  }
  return u;
}

// Reference speed of a run (builder 2026-12-08: only the selected speeds are driven): the selected
// plateau closest to the preferred one (WARMUP_KMH, the published database's speed). Warm-up and
// reference points run there; a single selected speed is the reference itself (refOnly).
inline float anchorFor(const float* pl, uint8_t n, float preferred) {
  float best = NAN;
  for (uint8_t i = 0; i < n; i++)
    if (std::isnan(best) || std::fabs(pl[i] - preferred) < std::fabs(best - preferred)) best = pl[i];
  return best;
}

// Reference speed only (builder 2026-11-30): the one plateau is the reference; its block's
// first and last third stand in for the references before and after.
inline bool refOnly(const RunData& d, const RunCfg& c) {
  return d.plateauN == 1 && std::fabs(d.plateaus[0] - d.anchorKmh) < c.refMatchKmh;
}
inline uint8_t thirdN(const RunData& d) { return d.meas.n / 3; }

// Reference drift dNm (after minus before), have = both sides valid.
inline void anchorDrift(const RunData& d, const RunCfg& c, float& dNm, bool& have) {
  uint8_t n0 = 0, n1 = 0;
  float m0, m1;
  if (refOnly(d, c)) {
    const uint8_t t = thirdN(d);
    m0 = meanM(d.meas.p, t, n0); m1 = meanM(d.meas.p + d.meas.n - t, t, n1);
    have = t && n0 && n1;
  } else {
    m0 = meanM(d.anchorPre.p, d.anchorPre.n, n0); m1 = meanM(d.anchor.p, d.anchor.n, n1);
    have = n0 && n1;
  }
  dNm = have ? m1 - m0 : NAN;
}

// Reference samples (calc/drift.h): before, between, the plateau at the reference speed, after
// (reference speed only: first, middle, last third). F_roll per group, time = mean point time.
inline int refSamples(const RunData& d, const RunCfg& c, RefSample* out, int max) {
  int n = 0;
  auto group = [&](const Point* pts, uint8_t cnt, int key, bool byKey) {
    double sm = 0, sv = 0, st = 0; int k = 0;
    for (uint8_t i = 0; i < cnt; i++) {
      const Point& p = pts[i];
      if (byKey && p.plateau != key) continue;
      if (!p.ok || std::isnan(p.m)) continue;
      sm += p.m; sv += p.v; st += (p.tMs - d.startMs) / 1000.0; k++;
    }
    if (!k || n >= max) return;
    const float v = static_cast<float>(sv / k);
    out[n++] = {static_cast<float>(st / k), (static_cast<float>(sm / k) - lossNm(d, v)) / d.rDrum};
  };
  if (refOnly(d, c)) {
    const uint8_t t = thirdN(d);
    if (t) { group(d.meas.p, t, 0, false); group(d.meas.p + t, d.meas.n - 2 * t, 0, false); group(d.meas.p + d.meas.n - t, t, 0, false); }
    sortSamples(out, n);
    return n;
  }
  group(d.anchorPre.p, d.anchorPre.n, 0, false);
  for (uint8_t s = 1; s < d.seqN; s++) if (d.seqPl[s] < 0) group(d.mid.p, d.mid.n, s, true);
  for (uint8_t i = 0; i < d.plateauN; i++) if (std::fabs(d.plateaus[i] - d.anchorKmh) < c.refMatchKmh) group(d.meas.p, d.meas.n, i, true);
  group(d.anchor.p, d.anchor.n, 0, false);
  sortSamples(out, n);
  return n;
}
constexpr int REF_SAMPLES_MAX = SEQ_MAX + 2;

// Result of one plateau; the u parts relative (report.pdf).
struct PlStat {
  float v, m, sd, froll, cRaw, cCorr, u, uA, mInert, uIdleRel, uSyncRel, uInertRel, kDrift, cNorm, nuEff;
  uint8_t n, all, dof;
};
// Uncertainty (docs/11 R9, docs/12 D3), k = 1:
//   Type A   pooled spread of the points over all plateaus / sqrt(n); without pool the spread
//            within the plateau, without that the spread within the points
//   Type B   calibration factor, cell arm, wheel load, tire pressure, drum bearing
//   Idle     drift pre-/post-run, otherwise the criterion
//   Wheel    measured or estimated J_wheel
//   Sync     residual of the averaging without a real index (ripple/2/N)
//   Inertia  uJ of the subtracted apparent torque
//   Remount  reproducibility after remounting the wheel (review 2026-11-30)
//   Drift    driftFrac of the drift normalisation |k - 1|
// nu_eff after Welch-Satterthwaite (type B with infinite degrees of freedom).
inline PlStat plateauStat(const RunData& d, const RunCfg& c, uint8_t plateau) {
  PlStat s = {NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, 0, 0, 0};
  double sm = 0, smm = 0, sv = 0, sdIn = 0, sSync = 0, sIn = 0, sT = 0; uint8_t n = 0;
  for (uint8_t i = 0; i < d.meas.n; i++) {
    const Point& p = d.meas.p[i];
    if (p.plateau != plateau) continue;
    s.all++;
    if (!p.ok || std::isnan(p.m)) continue;
    sm += p.m; smm += p.m * p.m; sv += p.v; sT += (p.tMs - d.startMs) / 1000.0; n++;
    if (!std::isnan(p.sd)) sdIn += p.sd / std::sqrt(static_cast<float>(p.revs ? p.revs : 1));
    if (!std::isnan(p.uSync)) sSync += p.uSync;
    if (!std::isnan(p.mInert)) sIn += std::fabs(p.mInert);
  }
  s.n = n;
  if (!n) return s;
  s.m = static_cast<float>(sm / n); s.v = static_cast<float>(sv / n);
  s.sd = sdFromSums(sm, smm, n);
  s.mInert = static_cast<float>(sIn / n);
  const float mR = s.m - lossNm(d, s.v);
  s.froll = mR / d.rDrum;
  s.cRaw = crrRaw(d, s.m);
  s.cCorr = crrRaw(d, mR);
  RefSample rs[REF_SAMPLES_MAX]; const int nr = refSamples(d, c, rs, REF_SAMPLES_MAX);
  s.kDrift = nr >= 2 ? driftFactor(rs, nr, static_cast<float>(sT / n)) : NAN;
  s.cNorm = std::isnan(s.kDrift) ? NAN : s.cCorr * s.kDrift;
  const float uDrift = std::isnan(s.kDrift) ? 0.0f : c.driftFrac * std::fabs(s.kDrift - 1.0f);
  uint8_t dof = 0;
  const float sPool = pooledSd(d, dof);
  s.dof = dof;
  s.uA = !std::isnan(sPool) ? sPool / std::sqrt(static_cast<float>(n))
       : (n > 1 && !std::isnan(s.sd)) ? s.sd / std::sqrt(static_cast<float>(n)) : static_cast<float>(sdIn / n);
  const float uIdleNm = baselineUncN(d, c) * d.rDrum;
  const float uWheel = wheelRel(d, c);
  const float uSync = static_cast<float>(sSync / n);
  auto sq = [](float x) { return x * x; };
  const float rel = std::sqrt(sq(s.uA / mR) + sq(c.uK) + sq(c.uArm) + sq(c.uN) + sq(c.uP) + sq(c.uBearing)
                            + sq(uIdleNm / mR) + sq(uWheel) + sq(uSync / mR)
                            + sq(c.uJ * s.mInert / mR) + sq(c.uRemount) + sq(uDrift));
  s.u = std::fabs(s.cCorr) * rel;
  s.nuEff = nuEff(rel, s.uA / mR, s.dof, c.uRemount, c.remountDof);
  s.uIdleRel = uIdleNm / mR; s.uSyncRel = uSync / mR; s.uInertRel = c.uJ * s.mInert / mR;
  return s;
}

}  // namespace calc
