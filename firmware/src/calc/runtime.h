#pragma once
// Remaining machine time of the guided run (builder 2026-11-29), Arduino-free so the host
// tests cover it. Machine time only: waiting for the operator's buttons is not counted.
//
// Model, fitted to the console logs of 2026-11-28 (analysis/run_timing.py):
//   plateau change   settle + rate * |dv|, rate by direction and whether the wheel is on
//                    the drum (up, upload, down), seconds per km/h
//   measuring point  POINT / v  (a point is a fixed number of drum revolutions)
//   braking to rest  stop * v
//   warm-up          warmup (spin-up from rest included), wizard spin-up wizup
// Every key keeps the per-run means of the last TIME_WIN completed runs (sliding window);
// the estimate is their mean, before the first run the start value from config.h.
#include <cmath>
#include <cstdint>

namespace calc {

enum TimeKey : uint8_t { TK_SETTLE, TK_UP, TK_UPLOAD, TK_DOWN, TK_STOP, TK_POINT, TK_WARMUP, TK_WIZUP, TK_N };
constexpr uint8_t TIME_WIN = 3;
constexpr uint8_t TIME_TRANS_MAX = 48;   // plateau changes recorded per run

inline const char* timeKeyName(uint8_t k) {
  static const char* const N[TK_N] = {"settle", "up", "upload", "down", "stop", "point", "warmup", "wizup"};
  return k < TK_N ? N[k] : "";
}
inline const char* timeKeyUnit(uint8_t k) {
  static const char* const U[TK_N] = {"s", "s/(km/h)", "s/(km/h)", "s/(km/h)", "s/(km/h)", "km/h s", "s", "s"};
  return k < TK_N ? U[k] : "";
}

struct TimeWin { float v[TIME_WIN] = {}; uint8_t n = 0; };   // v[0] newest
struct Timing { uint8_t ver = 1; TimeWin w[TK_N]; uint32_t epoch = 0; };   // stored in NVS as bytes

struct Trans { float s, dv; bool loaded; };
// Samples of the run in progress.
struct RunTimes {
  double sum[TK_N] = {}; uint16_t n[TK_N] = {};
  Trans tr[TIME_TRANS_MAX]; uint8_t trN = 0;
};

inline void timeAdd(RunTimes& r, TimeKey k, float v) {
  if (k < TK_N && std::isfinite(v) && v >= 0.0f) { r.sum[k] += v; r.n[k]++; }
}
// A plateau change: seconds from the end of the last point (or the start of the sequence)
// to the first point at the new speed; dv = new - old speed.
inline void timeTrans(RunTimes& r, float s, float dv, bool loaded) {
  if (r.trN < TIME_TRANS_MAX && std::isfinite(s) && s >= 0.0f && std::isfinite(dv)) r.tr[r.trN++] = {s, dv, loaded};
}

inline void timePush(TimeWin& w, float v) {
  for (uint8_t i = TIME_WIN - 1; i > 0; i--) w.v[i] = w.v[i - 1];
  w.v[0] = v;
  if (w.n < TIME_WIN) w.n++;
}
inline float timeMean(const TimeWin& w, float start) {
  if (!w.n) return start;
  double s = 0; for (uint8_t i = 0; i < w.n; i++) s += w.v[i];
  return static_cast<float>(s / w.n);
}

// same: |dv| below this is a plateau change without a speed change (settle only), and the floor
// for v in POINT / v (config.h RT_SAME_KMH; calc/ stays free of config.h).
struct TimeModel { float s[TK_N]; float same; };
inline TimeModel timeModel(const Timing& t, const float* start, float same) {
  TimeModel m; m.same = same;
  for (uint8_t k = 0; k < TK_N; k++) m.s[k] = timeMean(t.w[k], start[k]);
  return m;
}

// End of a completed run: per key the mean of this run's samples into the window. The
// transitions are split here: those without a speed change give settle, the rest a rate
// on top of the settle of this run (or of the model, if this run had none).
inline void timeCommit(Timing& t, const RunTimes& r, const float* start, uint32_t epoch, float same) {
  RunTimes x = r;
  double ss = 0; uint16_t sn = 0;
  for (uint8_t i = 0; i < r.trN; i++) if (std::fabs(r.tr[i].dv) < same) { ss += r.tr[i].s; sn++; }
  if (sn) { x.sum[TK_SETTLE] += ss; x.n[TK_SETTLE] += sn; }
  const float settle = x.n[TK_SETTLE] ? static_cast<float>(x.sum[TK_SETTLE] / x.n[TK_SETTLE]) : timeMean(t.w[TK_SETTLE], start[TK_SETTLE]);
  for (uint8_t i = 0; i < r.trN; i++) {
    const Trans& q = r.tr[i];
    if (std::fabs(q.dv) < same) continue;
    const TimeKey k = q.dv < 0 ? TK_DOWN : (q.loaded ? TK_UPLOAD : TK_UP);
    const float rest = q.s - settle;
    timeAdd(x, k, (rest > 0.0f ? rest : 0.0f) / std::fabs(q.dv));
  }
  for (uint8_t k = 0; k < TK_N; k++) if (x.n[k]) timePush(t.w[k], static_cast<float>(x.sum[k] / x.n[k]));
  t.epoch = epoch;
}

// ---- Estimates, seconds
inline float transS(const TimeModel& m, float from, float to, bool loaded) {
  if (!std::isfinite(from) || !std::isfinite(to)) return m.s[TK_SETTLE];
  const float dv = to - from;
  if (std::fabs(dv) < m.same) return m.s[TK_SETTLE];
  const float rate = dv < 0 ? m.s[TK_DOWN] : (loaded ? m.s[TK_UPLOAD] : m.s[TK_UP]);
  return m.s[TK_SETTLE] + rate * std::fabs(dv);
}
inline float pointS(const TimeModel& m, float kmh) { return kmh > m.same ? m.s[TK_POINT] / kmh : 0.0f; }
inline float stopS(const TimeModel& m, float kmh) { return kmh > 0.0f ? m.s[TK_STOP] * kmh : 0.0f; }

// Rest of a sequence over v[0..n-1] that started at speed v0, now at index idx with
// elapsedS seconds spent since its plateau change (the current item is counted as what is
// left of it, never below zero). idx >= n: nothing left.
inline float seqRemainS(const TimeModel& m, float v0, const float* v, uint8_t n, uint8_t pointsPer,
                        bool loaded, uint8_t idx, float elapsedS) {
  float sum = 0.0f;
  for (uint8_t i = idx; i < n; i++) {
    const float prev = i == 0 ? v0 : v[i - 1];
    float t = transS(m, prev, v[i], loaded) + pointsPer * pointS(m, v[i]);
    if (i == idx && std::isfinite(elapsedS)) { t -= elapsedS; if (t < 0.0f) t = 0.0f; }
    sum += t;
  }
  return sum;
}

}  // namespace calc
