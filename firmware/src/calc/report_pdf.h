#pragma once
// Test report as PDF (2026-11-28, builder): two A4 pages, data only -- statistics,
// uncertainty, noise and fluctuation of this run, no interpretation. Power at the tire
// and Crr always side by side. A QR code links the online copy vmrr.de/logs/<id>.
//
// Arduino-free: run.cpp fills Data from the run record, the host tool tools/report_pdf
// fills it from protocol.md + points.csv of a run copied off the SD. Both call write().
// Layout and content: docs/10-firmware.md §12.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../config.h"
#include "loss.h"
#include "pdfw.h"
#include "qrcodegen.h"

namespace calc { namespace report {

enum Kind : uint8_t { PRE = 0, ANCHOR_PRE, MEAS, ANCHOR_POST, POST };
struct Pt { uint8_t kind, plateau; float v, vSd, m, mInert, sd, ripple, bar, tTire; bool ok; };
// One measured plateau as run.cpp's plateauStat() returns it (m before loss subtraction);
// v is the mean of the readings, vNom the set speed (labels).
// uIdleRel, uSyncRel, uInertRel: those parts of u relative to Crr (NAN = not known, the host tool
// has no sync residual).
struct Pl { float v, vNom, m, sd, froll, cRaw, cCorr, u, uA, uIdleRel, uSyncRel, uInertRel; uint8_t n, all, dof;
            float kDrift = NAN, nuEff = NAN; };   // drift factor (calc/drift.h), Welch-Satterthwaite nu (2026-11-30)
struct Warm { uint8_t min; float m, p, crr, bar, tTire; };

constexpr int MAX_PL = 8, MAX_PT = 96, MAX_WARM = 32, MAX_WARN = 8, MAX_PHOTO = 4;
// A warning in the report: long enough for a revision note (R4, 2026-12-05); the stand's own are 120.
constexpr int WARN_LEN = 240;
// Photo of the wheel as tested (baseline JPEG, not owned; only the host tool sets it, 2026-12-02).
struct Photo { const uint8_t* jpg = nullptr; size_t n = 0; };

struct Data {
  bool driftNorm = false;   // plateau Crr normalised with reference brackets (calc/drift.h), 2026-11-28
  char id[64] = "", url[112] = "";
  char tire[40] = "", etrto[16] = "", tube[32] = "", rim[32] = "", hub[32] = "", note[64] = "";
  char start[24] = "", tireState[48] = "", fw[48] = "", ctrlFw[12] = "", source[24] = "";
  char calWhen[24] = "", calMethod[24] = "";
  char fileMd[112] = "", fileCsv[112] = "", fileRaw[160] = "";
  float barCold = NAN, barWarm = NAN, loadKg = NAN, loadN = NAN, tTireWarm = NAN, tAirStart = NAN, tAirEnd = NAN;
  bool loadMeasured = false;
  int durationMin = 0;
  float refKmh = NAN, rDrum = NAN, uDrum = NAN, jDrum = NAN, uJRel = NAN, arm = NAN, npc = NAN;
  float a0 = NAN, b0 = NAN, a0Old = NAN, b0Old = NAN, a1 = NAN, b1 = NAN, uWheel = NAN, jWheel = NAN;
  bool haveBase = false, wheelUsed = false, jMeasured = false;
  float tareSigmaN = NAN, tarePpN = NAN, zeroEndN = NAN, zeroLimitN = NAN, driftLimitN = NAN;
  float uncK = NAN, uncArm = NAN, uncN = NAN, uncP = NAN, uncBearing = NAN, uncWheel = NAN;
  float uncRemount = NAN, uncDriftFrac = NAN;   // review 2026-11-30
  uint8_t warmSettledMin = 0, warmStableMin = 0; float warmStableNm = NAN;
  Pl pl[MAX_PL]; uint8_t plN = 0;
  Pt pt[MAX_PT]; uint8_t ptN = 0;
  Warm warm[MAX_WARM]; uint8_t warmN = 0;
  char warn[MAX_WARN][WARN_LEN]; uint8_t warnN = 0;
  Photo photo[MAX_PHOTO]; uint8_t photoN = 0; char photoCaption[160] = "";   // page 3 if any
};

// ---------------------------------------------------------------- derived values
inline float lossAt(const Data& d, float kmh) {
  const float w = kmh * KMH_TO_MS / d.rDrum;
  return calc::lossNm(w, d.rDrum, d.a0, d.b0, d.haveBase, d.a1, d.b1, d.wheelUsed, d.uWheel);
}
inline float powerW(float frollN, float kmh) { return frollN * kmh * KMH_TO_MS; }
// Relative u of the power: that of Crr without the wheel-load term (P does not divide by N).
inline float uPowerRel(const Pl& p, const Data& d) {
  const float r = p.u / p.cCorr;
  return std::sqrt(std::fmax(0.0f, r * r - d.uncN * d.uncN));
}
struct Mean { float v = NAN, m = NAN, sd = NAN, vSd = NAN, ripple = NAN, sdIn = NAN, barLo = NAN, barHi = NAN; int n = 0; };
inline Mean meanOf(const Data& d, uint8_t kind, int plateau) {
  Mean r; double sv = 0, sm = 0, smm = 0, svs = 0, srp = 0, ssd = 0; int nvs = 0, nrp = 0, nsd = 0;
  for (int i = 0; i < d.ptN; i++) {
    const Pt& p = d.pt[i];
    if (p.kind != kind || (plateau >= 0 && p.plateau != plateau) || !p.ok || std::isnan(p.m)) continue;
    r.n++; sv += p.v; sm += p.m; smm += static_cast<double>(p.m) * p.m;
    if (!std::isnan(p.vSd)) { svs += p.vSd; nvs++; }
    if (!std::isnan(p.ripple)) { srp += p.ripple; nrp++; }
    if (!std::isnan(p.sd)) { ssd += p.sd; nsd++; }
    if (!std::isnan(p.bar)) { r.barLo = std::isnan(r.barLo) ? p.bar : std::fmin(r.barLo, p.bar); r.barHi = std::isnan(r.barHi) ? p.bar : std::fmax(r.barHi, p.bar); }
  }
  if (!r.n) return r;
  r.v = sv / r.n; r.m = sm / r.n;
  if (r.n > 1) r.sd = std::sqrt(std::fmax(0.0, (smm - sm * sm / r.n) / (r.n - 1)));
  if (nvs) r.vSd = svs / nvs;
  if (nrp) r.ripple = srp / nrp;
  if (nsd) r.sdIn = ssd / nsd;
  return r;
}
inline float crrOf(const Data& d, float kmh, float m) { return (m - lossAt(d, kmh)) / d.rDrum / d.loadN; }
inline int refIndex(const Data& d) {
  int best = -1;
  for (int i = 0; i < d.plN; i++) if (std::fabs(d.pl[i].vNom - d.refKmh) < RUN_REF_MATCH_KMH) best = i;
  return best;
}
// Largest idle-loss drift between pre- and post-run, on F_roll (N); the criterion without a post-run.
inline float idleDriftN(const Data& d) {
  float u = 0; bool any = false;
  for (int k = 0; k < d.plN; k++) {
    const Mean a = meanOf(d, PRE, k), b = meanOf(d, POST, k);
    if (a.n && b.n) { u = std::fmax(u, std::fabs(b.m - a.m) / d.rDrum); any = true; }
  }
  return any ? u : d.driftLimitN;
}

// ---------------------------------------------------------------- drawing helpers
namespace detail {
using pdf::Color; using pdf::Doc;
static const Color INK = pdf::rgb(0x16202a), ACC = pdf::rgb(0x2f6f99), MUT = pdf::rgb(0x5b6b78),
                   RULE = pdf::rgb(0xd5dce2), TINT = pdf::rgb(0xeef4f8), ACC2 = pdf::rgb(0x9fbdd2),
                   GRID = pdf::rgb(0xe6ebef), AXIS = pdf::rgb(0x9aa7b2), WHITE = pdf::rgb(0xffffff);
constexpr float kML = 40, kMR = pdf::A4_W - 40, kCW = kMR - kML;

inline std::string f(float v, int dec) {
  if (!std::isfinite(v)) return "—";   // NaN and ±inf (host test test_pdf_all_nan_does_not_crash)
  char b[32]; snprintf(b, sizeof(b), "%.*f", dec, v);
  if (b[0] == '-') { std::string s = "−"; s += b + 1; return s; }   // a real minus
  return b;
}
inline std::string fs(float v, int dec) { return (v >= 0 ? "+" : "") + f(v, dec); }
// Text broken into lines of at most maxW after any character of brk, spaces dropped at the break
// (2026-12-05: warnings and file paths were cut off). A piece wider than maxW keeps its own line.
inline std::vector<std::string> wrap(const Doc& c, const std::string& s, float size, bool bold, float maxW,
                                     const char* brk = " ") {
  std::vector<std::string> out; std::string line;
  auto trim = [](std::string t) { while (!t.empty() && t.back() == ' ') t.pop_back(); return t; };
  for (size_t i = 0; i < s.size();) {
    size_t j = i; while (j < s.size() && !strchr(brk, s[j])) j++;
    const std::string piece = s.substr(i, j < s.size() ? j + 1 - i : j - i), t = line + piece;
    if (!trim(line).empty() && c.width(trim(t).c_str(), size, bold) > maxW) { out.push_back(trim(line)); line = piece; } else line = t;
    i = j + 1;
  }
  if (!trim(line).empty()) out.push_back(trim(line));
  return out;
}
inline void h2(Doc& c, float x, float y, const char* s) {
  std::string u(s); for (auto& ch : u) if (ch >= 'a' && ch <= 'z') ch -= 32;
  c.text(x, y, u.c_str(), 7.2f, true, ACC);
}
inline void logo(Doc& c, float x, float y, float sz) {
  // vmrr mark E3 (logo/vmrr-mark.svg), viewBox 0 -2 64 64, y down.
  const float k = sz / 64.0f;
  auto X = [&](float u) { return x + u * k; };
  auto Y = [&](float v) { return y + sz - (v + 2) * k; };
  c.fillColor(ACC);
  c.moveTo(X(38), Y(28));
  for (int i = 0; i <= 18; i++) { const float a = (-90.0f + 5.0f * i) * static_cast<float>(M_PI) / 180.0f; c.lineTo(X(38 + 14 * std::cos(a)), Y(28 + 14 * std::sin(a))); }
  c.fillPath();
  c.roundCaps(); c.strokeColor(INK);
  c.lineWidth(4 * k); c.circle(X(38), Y(28), 20 * k, false, true);
  c.lineWidth(3 * k); c.line(X(4), Y(20), X(11), Y(20)); c.line(X(2), Y(30), X(9), Y(30)); c.line(X(5), Y(40), X(12), Y(40));
  c.lineWidth(4 * k); c.line(X(14), Y(52), X(60), Y(52));
  c.fillColor(INK); c.circle(X(38), Y(28), 3 * k, true, false);
  c.buttCaps();
}
inline void qr(Doc& c, const char* text, float x, float y, float sz) {
  static uint8_t q[qrcodegen_BUFFER_LEN_FOR_VERSION(10)], tmp[qrcodegen_BUFFER_LEN_FOR_VERSION(10)];
  if (!qrcodegen_encodeText(text, tmp, q, qrcodegen_Ecc_MEDIUM, 1, 10, qrcodegen_Mask_AUTO, true)) return;
  const int n = qrcodegen_getSize(q);
  const float m = sz / (n + 2);   // one module of quiet zone each side, white is the page
  c.fillColor(INK);
  for (int r = 0; r < n; r++)
    for (int col = 0; col < n;) {
      if (!qrcodegen_getModule(q, col, r)) { col++; continue; }
      int e = col; while (e < n && qrcodegen_getModule(q, e, r)) e++;
      c.rect(x + (col + 1) * m, y + sz - (r + 2) * m, (e - col) * m + 0.05f, m + 0.05f, true, false);
      col = e;
    }
}
inline int pages(const Data& d) { return d.photoN ? 3 : 2; }
inline void header(Doc& c, const Data& d, const char* title, const char* sub, int page) {
  const float H = pdf::A4_H;
  logo(c, kML, H - 74, 36);
  c.text(kML + 46, H - 50, title, 15, true, INK);
  c.text(kML + 46, H - 62, sub, 8, false, MUT);
  // The run id in a line of its own under the subtitle (2026-12-05: right of the title it ran into long titles).
  c.text(kML + 46, H - 74, "Run", 7.5f, false, MUT);
  c.text(kML + 46 + c.width("Run ", 7.5f, false), H - 74, d.id, 8.5f, true, INK);
  char p[16]; snprintf(p, sizeof(p), "page %d / %d", page, pages(d));
  c.text(kMR, H - 50, p, 7.5f, false, MUT, 'r');
  c.strokeColor(INK); c.lineWidth(1.6f); c.line(kML, H - 82, kMR, H - 82);
}
// Data and reports are CC BY 4.0, code MIT (builder, 2026-11-29); printed on every page.
constexpr const char* kLicense = "Data and report: CC BY 4.0, vmrr.de";
inline void footer(Doc& c, const std::string& l, const std::string& r) {
  c.strokeColor(RULE); c.lineWidth(0.6f); c.line(kML, 34, kMR, 34);
  c.text(kML, 24, l.c_str(), 6.8f, false, MUT);
  c.text(kMR, 24, r.c_str(), 6.8f, false, MUT, 'r');
  c.text(kML, 15, kLicense, 6.8f, false, MUT);
}
// Table: header at y, rows below; widths with the last one 0 = the rest of w. Returns the bottom.
inline float table(Doc& c, float x, float y, float w, const char* const* cols, const float* widths, int nc,
                   const std::string* cells, int nr, const char* align, int boldMask = 0) {
  float xs[16]; xs[0] = x;
  for (int i = 0; i < nc; i++) xs[i + 1] = xs[i] + (widths[i] > 0 ? widths[i] : x + w - xs[i]);
  auto tx = [&](int i) { return align[i] == 'l' ? xs[i] + 3 : xs[i + 1] - 3; };
  for (int i = 0; i < nc; i++) c.text(tx(i), y, cols[i], 6.6f, true, MUT, align[i] == 'l' ? 'l' : 'r');
  c.strokeColor(INK); c.lineWidth(0.8f); c.line(x, y - 4, xs[nc], y - 4);
  float yy = y - 4;
  for (int r = 0; r < nr; r++) {
    yy -= 12.5f;
    for (int i = 0; i < nc; i++)
      c.text(tx(i), yy + 3.6f, cells[r * nc + i].c_str(), 7.8f, (boldMask >> i) & 1, INK, align[i] == 'l' ? 'l' : 'r');
    c.strokeColor(RULE); c.lineWidth(0.5f); c.line(x, yy, xs[nc], yy);
  }
  return yy;
}
inline float niceStep(float range, int n) {
  const float raw = range / n, p = std::pow(10.0f, std::floor(std::log10(raw))), r = raw / p;
  return (r <= 1 ? 1 : r <= 2 ? 2 : r <= 2.5f ? 2.5f : r <= 5 ? 5 : 10) * p;
}
struct Mark { float v, y, u; bool hollow; };
// Chart with one series: marks with error bars, a line through `line`, value labels.
inline void chart(Doc& c, float x, float y, float w, float h, float xmax, float lo, float hi, float step, int ydec,
                  const Mark* mk, int nm, const float* lx, const float* ly, int nl, const char* ylab, const char* const* lab) {
  const float px = x + 36, py = y + 20, pw = w - 36 - 6, ph = h - 20 - 12;
  auto X = [&](float v) { return px + v / xmax * pw; };
  auto Y = [&](float v) { return py + (v - lo) / (hi - lo) * ph; };
  c.lineWidth(0.6f);
  for (float t = lo; t <= hi + step * 0.01f; t += step) {
    c.strokeColor(GRID); c.line(px, Y(t), px + pw, Y(t));
    c.text(px - 4, Y(t) - 2.5f, f(t, ydec).c_str(), 6.6f, false, MUT, 'r');
  }
  c.strokeColor(AXIS); c.line(px, py, px + pw, py);
  for (float t = 0; t <= xmax; t += 10) {
    c.line(X(t), py, X(t), py - 3);
    c.text(X(t), py - 11, f(t, 0).c_str(), 6.6f, false, MUT, 'c');
  }
  c.text(px + pw, y + 1, "v / km/h", 6.6f, false, MUT, 'r');
  c.text(px, y + h - 6, ylab, 6.6f, true, INK);
  if (nl > 1) {
    c.strokeColor(ACC); c.lineWidth(1.6f); c.roundCaps();
    c.moveTo(X(lx[0]), Y(ly[0])); for (int i = 1; i < nl; i++) c.lineTo(X(lx[i]), Y(ly[i])); c.strokePath();
    c.buttCaps();
  }
  for (int i = 0; i < nm; i++) {
    const Mark& m = mk[i];
    if (!std::isnan(m.u) && m.u > 0) {
      c.strokeColor(INK); c.lineWidth(0.8f);
      c.line(X(m.v), Y(m.y - m.u), X(m.v), Y(m.y + m.u));
      c.line(X(m.v) - 2.5f, Y(m.y - m.u), X(m.v) + 2.5f, Y(m.y - m.u));
      c.line(X(m.v) - 2.5f, Y(m.y + m.u), X(m.v) + 2.5f, Y(m.y + m.u));
    }
    c.fillColor(m.hollow ? WHITE : ACC); c.strokeColor(ACC); c.lineWidth(1.4f);
    c.circle(X(m.v), Y(m.y), 2.8f, true, true);
  }
  for (int i = 0; i < nl; i++) if (lab && lab[i]) c.text(X(lx[i]) + 6, Y(ly[i]) - 2.5f, lab[i], 6.8f, true, INK);
}
inline void range(const float* v, int n, float pad, float& lo, float& hi) {
  lo = INFINITY; hi = -INFINITY;
  for (int i = 0; i < n; i++) if (!std::isnan(v[i])) { lo = std::fmin(lo, v[i]); hi = std::fmax(hi, v[i]); }
  if (!std::isfinite(lo)) { lo = 0; hi = 1; }
  const float span = std::fmax(hi - lo, std::fabs(hi) * 0.05f + 1e-9f);
  lo -= span * pad; hi += span * pad;
}
}  // namespace detail

// ---------------------------------------------------------------- the report
inline bool write(const Data& d, pdf::Sink sink, void* ctx) {
  using namespace detail;
  pdf::Doc c(sink, ctx);
  std::string tireLine = d.tire; if (d.etrto[0] && !strstr(d.tire, d.etrto)) { tireLine += " "; tireLine += d.etrto; }
  c.begin(("Test report " + std::string(d.id)).c_str(), tireLine.c_str());
  const int ri = refIndex(d);
  const Pl* ref = ri >= 0 ? &d.pl[ri] : nullptr;
  const float H = pdf::A4_H;

  // ================= page 1
  c.newPage();
  { char sub[96]; snprintf(sub, sizeof(sub), "Drum stand vmrr · drum Ø %s mm · torque at the drum", f(d.uDrum / static_cast<float>(M_PI) * 1000.0f, 1).c_str());
    header(c, d, "Rolling resistance test report", sub, 1); }
  float y = H - 108;
  c.text(kML, y, tireLine.c_str(), 21, true, INK);
  // Test conditions next to the tire, temperature first (builder 2026-11-28): Crr only
  // compares at the same temperature, and the stand's temperature is the room's.
  // A line of its own under a long tire name (2026-12-05: they ran into each other); the page below moves down.
  { const std::string cond = f(d.tTireWarm, 1) + " °C  ·  " + f(d.barCold, 2) + " bar  ·  " + f(d.loadKg, 1) + " kg";
    if (c.width(tireLine.c_str(), 21, true) + 16 + c.width(cond.c_str(), 13, true) > kCW) y -= 18;
    c.text(kMR, y + 2, cond.c_str(), 13, true, INK, 'r'); }
  c.text(kMR, y - 13, d.tireState, 8, false, MUT, 'r');
  { std::string parts;
    auto add = [&](const char* k, const char* v) { if (!v[0]) return; if (!parts.empty()) parts += "  ·  "; parts += k; parts += " "; parts += v; };
    add("Tube", d.tube); add("Rim", d.rim); add("Hub", d.hub);
    c.text(kML, y - 13, parts.c_str(), 8, false, MUT); }
  // Conditions
  std::string speeds;
  for (int i = 0; i < d.plN; i++) { if (i) speeds += " · "; speeds += f(d.pl[i].vNom, 1); }
  speeds += " km/h";
  float bLo = NAN, bHi = NAN;
  for (int i = 0; i < d.ptN; i++) if (!std::isnan(d.pt[i].bar)) { bLo = std::isnan(bLo) ? d.pt[i].bar : std::fmin(bLo, d.pt[i].bar); bHi = std::isnan(bHi) ? d.pt[i].bar : std::fmax(bHi, d.pt[i].bar); }
  int nMeas = 0, nIdle = 0;
  for (int i = 0; i < d.ptN; i++) (d.pt[i].kind == PRE || d.pt[i].kind == POST ? nIdle : nMeas)++;
  const std::string meta[8][2] = {
    {"Pressure", f(d.barCold, 2) + " bar cold · " + f(bLo, 2) + "–" + f(bHi, 2) + " in run"},
    {"Wheel load", f(d.loadKg, 1) + " kg · " + f(d.loadN, 1) + " N" + (d.loadMeasured ? " (hanging scale)" : " (lever)")},
    {"Air temperature", f(d.tAirStart, 1) + " → " + f(d.tAirEnd, 1) + " °C (AirSpy)"},
    {"Speeds", speeds},
    {"Start", d.start},
    {"Duration", std::to_string(d.durationMin) + " min, warm-up " + std::to_string(d.warmN) + " min"},
    {"Readings", std::to_string(nMeas) + " measuring, " + std::to_string(nIdle) + " idle loss"},
    {"Note", d.note[0] ? d.note : "—"}};
  for (int i = 0; i < 8; i++) {
    const float xx = kML + (i % 4) * kCW / 4, yy = y - 38 - (i / 4) * 24;
    std::string k = meta[i][0]; for (auto& ch : k) if (ch >= 'a' && ch <= 'z') ch -= 32;
    c.text(xx, yy, k.c_str(), 6, true, MUT);
    c.text(xx, yy - 10, meta[i][1].c_str(), 8.2f, false, INK);
  }
  // Result band with QR code
  const float hy = y - 138, hh = 58;
  c.fillColor(TINT); c.rect(kML, hy, kCW, hh, true, false);
  if (ref) {
    const float P = powerW(ref->froll, ref->v), uP = P * uPowerRel(*ref, d);
    char k1[48]; snprintf(k1, sizeof(k1), "POWER AT %s KM/H", f(ref->vNom, 1).c_str());
    char k2[48]; snprintf(k2, sizeof(k2), "CRR AT %s KM/H", f(ref->vNom, 1).c_str());
    c.text(kML + 12, hy + hh - 15, k1, 6.4f, true, MUT);
    c.text(kML + 12, hy + 14, (f(P, 1) + " W").c_str(), 24, true, INK);
    c.text(kML + 98, hy + 24, ("± " + f(uP, 1) + " W  (k = 1)").c_str(), 8.5f, false, INK);
    c.text(kML + 98, hy + 13, ("± " + f(2 * uP, 1) + " W  (k = 2)").c_str(), 8.5f, false, MUT);
    const float x2 = kML + 176;
    c.text(x2, hy + hh - 15, k2, 6.4f, true, MUT);
    c.text(x2, hy + 14, f(ref->cCorr, 5).c_str(), 24, true, INK);
    c.text(x2 + 98, hy + 24, ("± " + f(ref->u, 5) + "  (k = 1)").c_str(), 8.5f, false, INK);
    c.text(x2 + 98, hy + 13, ("± " + f(2 * ref->u, 5) + "  (k = 2)").c_str(), 8.5f, false, MUT);
  }
  // Temperature, prominent (builder 2026-11-28). The AirSpy sits on the valve outside the tire, so
  // it reads about the air temperature, not the tread's (builder 2026-11-30).
  { const float x3 = kML + 358;
    c.text(x3, hy + hh - 15, "AIR TEMPERATURE", 6.4f, true, MUT);
    c.text(x3, hy + 14, (f(d.tTireWarm, 1) + " °C").c_str(), 24, true, INK);
    c.text(x3, hy + 4, ("AirSpy on the valve, after warm-up · start " + f(d.tAirStart, 1) + " °C").c_str(), 6.4f, false, MUT); }
  if (d.url[0]) {
    qr(c, d.url, kMR - hh + 2, hy + 2, hh - 4);
  }
  if (ref) {
    char s[200];
    snprintf(s, sizeof(s), "Plateau mean of %u readings at the wheel load. Relative u (k = 1): %s %% (W), %s %% (Crr). P = F_roll · v, the power the tire takes from the drum.",
             ref->n, f(uPowerRel(*ref, d) * 100, 2).c_str(), f(ref->u / ref->cCorr * 100, 2).c_str());
    c.text(kML, hy - 10, s, 6.8f, false, MUT);
  }
  // Charts
  const float cy = hy - 202, cw = (kCW - 18) / 2;
  Mark mp[MAX_PL + 2], mc[MAX_PL + 2]; int nm = 0;
  float lx[MAX_PL], lyp[MAX_PL], lyc[MAX_PL]; std::string labP[MAX_PL], labC[MAX_PL]; const char* lp[MAX_PL]; const char* lc[MAX_PL];
  float allP[MAX_PL + 2], allC[MAX_PL + 2];
  // Only plateaus with a result (2026-11-28: a plateau without a valid point, 100 km/h in run
  // 2026-11-28-1709, put NaN into the path and broke the rest of the page).
  int nl = 0;
  for (int i = 0; i < d.plN; i++) {
    const Pl& p = d.pl[i]; const float P = powerW(p.froll, p.v);
    if (!std::isfinite(P) || !std::isfinite(p.cCorr)) continue;
    mp[nm] = {p.v, P, P * uPowerRel(p, d), false}; mc[nm] = {p.v, p.cCorr, p.u, false};
    allP[nm] = P + P * uPowerRel(p, d); allC[nm] = p.cCorr; nm++;
    lx[nl] = p.v; lyp[nl] = P; lyc[nl] = p.cCorr;
    labP[nl] = f(P, 1) + " W"; labC[nl] = f(p.cCorr, 5); lp[nl] = labP[nl].c_str(); lc[nl] = labC[nl].c_str(); nl++;
  }
  for (uint8_t kind : {ANCHOR_PRE, ANCHOR_POST}) {
    const Mean a = meanOf(d, kind, -1);
    if (!a.n) continue;
    const float cr = crrOf(d, a.v, a.m), P = cr * d.loadN * a.v * KMH_TO_MS;
    const float off = kind == ANCHOR_PRE ? -1.4f : 1.4f;
    mp[nm] = {a.v + off, P, NAN, true}; mc[nm] = {a.v + off, cr, NAN, true}; allP[nm] = P; allC[nm] = cr; nm++;
  }
  float xmax = 10; for (int i = 0; i < nl; i++) xmax = std::fmax(xmax, std::ceil((lx[i] + 4) / 10) * 10);
  { float lo, hi; range(allP, nm, 0.1f, lo, hi); lo = 0; const float st = niceStep(hi, 3); hi = std::ceil(hi / st) * st;
    h2(c, kML, cy + 172, "Power at the tire over speed");
    chart(c, kML, cy, cw, 166, xmax, lo, hi, st, st < 1 ? 1 : 0, mp, nm, lx, lyp, nl, "P / W", lp); }
  { float lo, hi; range(allC, nm, 0.6f, lo, hi); const float st = niceStep(hi - lo, 4); lo = std::floor(lo / st) * st; hi = std::ceil(hi / st) * st;
    h2(c, kML + cw + 18, cy + 172, "Crr over speed");
    chart(c, kML + cw + 18, cy, cw, 166, xmax, lo, hi, st, st < 0.0001f ? 6 : st < 0.001f ? 5 : 4, mc, nm, lx, lyc, nl, "Crr", lc); }
  c.text(kML, cy - 12, "Filled: plateau means with combined standard uncertainty (k = 1). Hollow: reference speed before and after the plateaus.", 6.8f, false, MUT);
  // Plateau table
  float ty = cy - 34;
  h2(c, kML, ty + 8, "Result per plateau");
  { const char* cols[] = {"v km/h", "n", "σv km/h", "F_roll N", "P W", "u(P) W", "Crr", "u(Crr)", "σ %", "ν", "p bar"};
    const float W[] = {46, 30, 44, 50, 46, 46, 54, 50, 40, 30, 0};
    std::string cells[MAX_PL * 11];
    for (int i = 0; i < d.plN; i++) {
      const Pl& p = d.pl[i]; const Mean m = meanOf(d, MEAS, i); const float P = powerW(p.froll, p.v);
      std::string* r = &cells[i * 11];
      r[0] = f(p.v, 1); r[1] = std::to_string(p.n) + "/" + std::to_string(p.all); r[2] = f(m.vSd, 3); r[3] = f(p.froll, 3);
      r[4] = f(P, 1); r[5] = f(P * uPowerRel(p, d), 2); r[6] = f(p.cCorr, 5); r[7] = f(p.u, 5);
      r[8] = f(p.sd / p.m * 100, 2); r[9] = std::to_string(p.dof); r[10] = f(m.barLo, 2) + (m.barHi > m.barLo ? "–" + f(m.barHi, 2) : "");
    }
    ty = table(c, kML, ty - 8, kCW, cols, W, 11, cells, d.plN, "rrrrrrrrrrr", (1 << 4) | (1 << 6)); }
  c.text(kML, ty - 10, "F_roll at the drum surface, corrected for idle loss, wheel loss and inertia; Crr = F_roll / wheel load. Drum values: above flat road.", 6.8f, false, MUT);
  c.text(kML, ty - 19, d.driftNorm ? "Crr normalised to the tire state after warm-up with the reference points between the plateaus. σ: spread relative to M; u: k = 1, page 2." : "σ: spread of the n readings relative to M. u: combined standard uncertainty (k = 1), budget on page 2; ν: degrees of freedom of type A.", 6.8f, false, MUT);
  // Repeatability + warm-up
  const float by = ty - 44;
  h2(c, kML, by, "Repeatability at the reference speed");
  float yb = by - 14;
  { const char* cols[] = {"Pass", "v km/h", "n", "P W", "Crr", "dev. %"};
    const float W[] = {70, 40, 22, 40, 50, 0};
    std::string cells[5 * 6]; int nr = 0; float cs[3]; int nc = 0;
    struct Row { const char* name; Mean m; float crr; };
    Row rows[3]; int n = 0;
    { const Mean a = meanOf(d, ANCHOR_PRE, -1); if (a.n) rows[n++] = {"before plateaus", a, crrOf(d, a.v, a.m)}; }
    if (ref) { Mean m; m.v = ref->v; m.n = ref->n; rows[n++] = {"plateau", m, ref->cCorr}; }
    { const Mean a = meanOf(d, ANCHOR_POST, -1); if (a.n) rows[n++] = {"after plateaus", a, crrOf(d, a.v, a.m)}; }
    float mean = 0; for (int i = 0; i < n; i++) mean += rows[i].crr; mean = n ? mean / n : NAN;
    for (int i = 0; i < n; i++) {
      std::string* r = &cells[nr++ * 6];
      r[0] = rows[i].name; r[1] = f(rows[i].m.v, 2); r[2] = std::to_string(rows[i].m.n);
      r[3] = f(rows[i].crr * d.loadN * rows[i].m.v * KMH_TO_MS, 2); r[4] = f(rows[i].crr, 5); r[5] = fs((rows[i].crr / mean - 1) * 100, 2);
      cs[nc++] = rows[i].crr;
    }
    float sd = NAN;
    if (nc > 1) { float s = 0; for (int i = 0; i < nc; i++) s += (cs[i] - mean) * (cs[i] - mean); sd = std::sqrt(s / (nc - 1)); }
    { std::string* r = &cells[nr++ * 6]; r[0] = "mean"; r[1] = ""; r[2] = ""; r[3] = f(mean * d.loadN * d.refKmh * KMH_TO_MS, 2); r[4] = f(mean, 5); r[5] = ""; }
    { std::string* r = &cells[nr++ * 6]; r[0] = "σ between passes"; r[1] = ""; r[2] = ""; r[3] = f(sd * d.loadN * d.refKmh * KMH_TO_MS, 2); r[4] = f(sd, 5); r[5] = f(sd / mean * 100, 2); }
    yb = table(c, kML, yb, cw, cols, W, 6, cells, nr, "lrrrrr");
    char s[120]; snprintf(s, sizeof(s), "Crr from the same loss models as the plateaus. σ between passes %s %%.", f(sd / mean * 100, 2).c_str());
    c.text(kML, yb - 10, s, 6.8f, false, MUT); }
  // Warm-up: power per minute
  { const float wx = kML + cw + 18, wy = yb - 14 < by - 120 ? yb - 14 : by - 120, ww = cw, wh = by - 6 - wy;
    h2(c, wx, by, "Warm-up at the reference speed");
    if (d.warmN > 1) {
      const float px = wx + 34, py = wy + 18, pw = ww - 34 - 6, ph = wh - 18 - 14;
      float vals[MAX_WARM]; for (int i = 0; i < d.warmN; i++) vals[i] = d.warm[i].p;
      float lo, hi; range(vals, d.warmN, 0.15f, lo, hi); const float st = niceStep(hi - lo, 4); lo = std::floor(lo / st) * st; hi = std::ceil(hi / st) * st;
      const float m0 = d.warm[0].min, m1 = d.warm[d.warmN - 1].min;
      auto X = [&](float m) { return px + (m - m0) / std::fmax(1.0f, m1 - m0) * pw; };
      auto Y = [&](float v) { return py + (v - lo) / (hi - lo) * ph; };
      if (d.warmSettledMin && d.warmStableMin && d.warmN >= d.warmStableMin) {
        const float a = d.warm[d.warmN - d.warmStableMin].min;
        c.fillColor(TINT); c.rect(X(a), py, X(m1) - X(a), ph, true, false);
        char s[64]; snprintf(s, sizeof(s), "settled: last %u min within %s Nm", d.warmStableMin, f(d.warmStableNm, 3).c_str());
        c.text((X(a) + X(m1)) / 2, py + ph - 9, s, 6.2f, false, MUT, 'c');
      }
      c.lineWidth(0.6f);
      for (float t = lo; t <= hi + st * 0.01f; t += st) { c.strokeColor(GRID); c.line(px, Y(t), px + pw, Y(t)); c.text(px - 4, Y(t) - 2.5f, f(t, st < 1 ? 1 : 0).c_str(), 6.6f, false, MUT, 'r'); }
      c.strokeColor(AXIS); c.line(px, py, px + pw, py);
      for (int i = 0; i < d.warmN; i++) if (d.warmN <= 12 || i % 2 == 0 || i == d.warmN - 1) c.text(X(d.warm[i].min), py - 10, std::to_string(d.warm[i].min).c_str(), 6.6f, false, MUT, 'c');
      c.text(px + pw, wy - 1, "t / min", 6.6f, false, MUT, 'r');
      c.text(px - 30, py + ph + 4, "P / W, minute means", 6.6f, true, INK);
      c.strokeColor(ACC); c.lineWidth(1.6f); c.roundCaps();
      c.moveTo(X(d.warm[0].min), Y(d.warm[0].p)); for (int i = 1; i < d.warmN; i++) c.lineTo(X(d.warm[i].min), Y(d.warm[i].p)); c.strokePath(); c.buttCaps();
      c.fillColor(ACC); for (int i = 0; i < d.warmN; i++) c.circle(X(d.warm[i].min), Y(d.warm[i].p), 2.2f, true, false);
      const Warm& l = d.warm[d.warmN - 1];
      c.text(X(l.min), Y(l.p) - 11, (f(l.p, 1) + " W · Crr " + f(l.crr, 5)).c_str(), 6.8f, true, INK, 'r');
    } else c.text(wx, by - 16, "not recorded", 7.6f, false, MUT);
  }
  footer(c, std::string("vmrr · firmware ") + d.fw + " · controller FW " + d.ctrlFw, d.url);
  c.endPage();

  // ================= page 2
  c.newPage();
  header(c, d, "Uncertainty and measurement data", "Statistics of this run; type B components from docs/03-parameters.md", 2);
  y = H - 108;
  if (ref) {
    char t[64]; snprintf(t, sizeof(t), "Uncertainty budget at %s km/h (relative, k = 1)", f(ref->vNom, 1).c_str());
    h2(c, kML, y, t);
    const float mR = ref->froll * d.rDrum;
    struct B { const char* name; float v; bool crrOnly; };
    B b[12]; int n = 0;
    if (d.wheelUsed) b[n++] = {d.jMeasured ? "Wheel losses (J_wheel measured)" : "Wheel losses (J_wheel estimated)", d.uncWheel, false};
    b[n++] = {"Tire pressure", d.uncP, false};
    b[n++] = {"Drum bearing, load share", d.uncBearing, false};
    b[n++] = {"Wheel load", d.uncN, true};
    b[n++] = {"Idle-loss drift, this run", ref->uIdleRel, false};
    b[n++] = {"Calibration factor", d.uncK, false};
    b[n++] = {"Type A, pooled spread", ref->uA / mR, false};
    b[n++] = {"Cell arm", d.uncArm, false};
    b[n++] = {"Inertia correction (J drum)", ref->uInertRel, false};
    b[n++] = {"Sync residual of the averaging", ref->uSyncRel, false};
    b[n++] = {"Remounting the wheel", d.uncRemount, false};
    b[n++] = {"Drift normalisation", std::isnan(ref->kDrift) || std::isnan(d.uncDriftFrac) ? NAN : d.uncDriftFrac * std::fabs(ref->kDrift - 1.0f), false};
    float sum = 0; for (int i = 0; i < n; i++) if (!std::isnan(b[i].v)) sum += b[i].v * b[i].v;
    const float tot = std::sqrt(sum);   // the same terms as run.cpp plateauStat()
    float vmax = 0; for (int i = 0; i < n; i++) if (!std::isnan(b[i].v)) vmax = std::fmax(vmax, b[i].v);
    float yy = y - 18;
    for (int i = 0; i < n; i++) {
      c.text(kML, yy, b[i].name, 7.8f, false, INK);
      const float bw = std::isnan(b[i].v) ? 0 : b[i].v / vmax * 200;
      if (std::isnan(b[i].v)) { c.text(kML + 150, yy, "— (not in points.csv)", 7.4f, false, MUT); c.text(kML + 420, yy, "Crr, W", 7.2f, false, MUT); yy -= 13; continue; }
      c.fillColor(b[i].v == vmax ? ACC : ACC2); c.rect(kML + 150, yy - 1.5f, std::fmax(bw, 1.5f), 8, true, false);
      c.text(kML + 150 + bw + 5, yy, std::isnan(b[i].v) ? "— (not in points.csv)" : (f(b[i].v * 100, 2) + " %").c_str(), 7.4f, true, INK);
      c.text(kML + 420, yy, b[i].crrOnly ? "Crr" : "Crr, W", 7.2f, false, MUT);
      yy -= 13;
    }
    c.strokeColor(INK); c.lineWidth(0.8f); c.line(kML, yy + 8, kMR, yy + 8);
    c.text(kML, yy - 3, "Combined (root sum of squares)", 7.8f, true, INK);
    c.text(kML + 150, yy - 3, ("Crr " + f(tot * 100, 2) + " %  ·  P " + f(uPowerRel(*ref, d) * 100, 2) + " %").c_str(), 7.8f, true, INK);
    c.text(kMR, yy - 3, "not included: drum surface, force above the calibration", 7.2f, false, MUT, 'r');
    if (d.wheelUsed && !d.jMeasured) {
      const float alt = std::sqrt(std::fmax(0.0f, tot * tot - d.uncWheel * d.uncWheel + 0.0052f * 0.0052f));
      char s[160]; snprintf(s, sizeof(s), "With J_wheel measured (bifilar, 0.52 %%) the combined Crr uncertainty would be %s %%.", f(alt * 100, 2).c_str());
      c.text(kML, yy - 15, s, 6.8f, false, MUT);
    }
    y = yy - 44;
  }
  // Noise and fluctuation
  h2(c, kML, y, "Noise and fluctuation");
  { const char* cols[] = {"Plateau", "σ between readings mNm", "σ %", "σ within reading mNm", "ripple p-p mNm", "σv km/h", "p bar"};
    const float W[] = {80, 92, 40, 92, 72, 50, 0};
    std::string cells[MAX_PL * 7];
    for (int i = 0; i < d.plN; i++) {
      const Pl& p = d.pl[i]; const Mean m = meanOf(d, MEAS, i); std::string* r = &cells[i * 7];
      r[0] = f(p.vNom, 1) + " km/h"; r[1] = f(p.sd * 1000, 1); r[2] = f(p.sd / p.m * 100, 2); r[3] = f(m.sdIn * 1000, 1);
      r[4] = f(m.ripple * 1000, 0); r[5] = f(m.vSd, 3); r[6] = f(m.barLo, 2) + (m.barHi > m.barLo ? "–" + f(m.barHi, 2) : "");
    }
    const float yb2 = table(c, kML, y - 14, kCW, cols, W, 7, cells, d.plN, "lrrrrrr");
    char s[220];
    snprintf(s, sizeof(s), "Torque M at the drum. Within a reading: spread over its revolutions. Ripple: peak-to-peak within one drum revolution, it averages out over whole revolutions.");
    c.text(kML, yb2 - 10, s, 6.8f, false, MUT);
    snprintf(s, sizeof(s), "Zero, wheel lifted: noise σ %s mN, peak-to-peak %s mN on F_roll. Zero after the run: %s mN on F_roll (limit %s mN).",
             f(d.tareSigmaN * 1000, 1).c_str(), f(d.tarePpN * 1000, 1).c_str(), f(d.zeroEndN * 1000, 0).c_str(), f(d.zeroLimitN * 1000, 0).c_str());
    c.text(kML, yb2 - 19, s, 6.8f, false, MUT);
    y = yb2 - 46; }
  // Idle loss
  h2(c, kML, y, "Idle loss, wheel lifted, before and after the measurement");
  { const char* cols[] = {"v km/h", "before Nm", "W", "after Nm", "W", "drift Nm", "drift %", "on F_roll N", "of F_roll %"};
    const float W[] = {50, 60, 44, 60, 44, 60, 50, 64, 0};
    std::string cells[MAX_PL * 9]; int nr = 0;
    for (int k = 0; k < d.plN; k++) {
      const Mean a = meanOf(d, PRE, k), b = meanOf(d, POST, k); if (!a.n && !b.n) continue;
      const float w = d.pl[k].v * KMH_TO_MS / d.rDrum, dm = a.n && b.n ? b.m - a.m : NAN;
      std::string* r = &cells[nr++ * 9];
      r[0] = f(a.n ? a.v : b.v, 1); r[1] = a.n ? f(a.m, 4) : "—"; r[2] = a.n ? f(a.m * w, 2) : "—";
      r[3] = b.n ? f(b.m, 4) : "—"; r[4] = b.n ? f(b.m * w, 2) : "—";
      r[5] = std::isnan(dm) ? "—" : fs(dm, 4); r[6] = std::isnan(dm) ? "—" : fs(dm / a.m * 100, 1);
      r[7] = std::isnan(dm) ? "—" : fs(dm / d.rDrum, 3); r[8] = std::isnan(dm) ? "—" : fs(dm / d.rDrum / d.pl[k].froll * 100, 2);
    }
    const float yb2 = table(c, kML, y - 14, kCW, cols, W, 9, cells, nr, "rrrrrrrrr");
    char s[200]; snprintf(s, sizeof(s), "Idle-loss model of this run: A0 %s Nm, B0 %s Nm/(rad/s)²; previous run %s Nm, %s. The largest drift on F_roll enters the budget.",
                          f(d.a0, 5).c_str(), f(d.b0, 7).c_str(), f(d.a0Old, 5).c_str(), f(d.b0Old, 7).c_str());
    c.text(kML, yb2 - 10, s, 6.8f, false, MUT);
    y = yb2 - 40; }
  // Chain and files
  h2(c, kML, y, "Measurement chain"); h2(c, kML + kCW / 2 + 9, y, "Files of this run");
  { std::string chain[][2] = {
      {"Drum", "U " + f(d.uDrum, 4) + " m · R " + f(d.rDrum, 4) + " m · J " + f(d.jDrum, 2) + " kg·m² ± " + f(d.uJRel * 100, 0) + " %"},
      {"Cell arm", f(d.arm * 1000, 1) + " mm"},
      {"Calibration", f(d.npc * 1e6f, 3) + " µN/count, " + d.calMethod + ", " + d.calWhen},
      {"Wheel losses", "A1 " + f(d.a1, 5) + " Nm · B1 " + f(d.b1, 8) + " Nm/(rad/s)²"},
      {"J_wheel", f(d.jWheel, 4) + " kg·m², " + (d.jMeasured ? "measured (bifilar)" : "estimated (WHEEL_J_FACTOR)")},
      {"Wheel", "circumference " + f(d.uWheel, 4) + " m (speed ratio)"},
      {"Speed", std::string("source ") + d.source}};
    float yy = y - 14;
    for (auto& r : chain) { c.text(kML, yy, r[0].c_str(), 7.6f, false, MUT); c.text(kML + 62, yy, r[1].c_str(), 7.6f, false, INK); yy -= 11; }
    const std::string files[][2] = {{"Report", d.fileMd}, {"Points", d.fileCsv}, {"Raw stream", d.fileRaw[0] ? d.fileRaw : "none"}, {"Online", d.url}};
    float yf = y - 14;
    for (auto& r : files) {
      c.text(kML + kCW / 2 + 9, yf, r[0].c_str(), 7.6f, false, MUT);
      const auto ls = wrap(c, r[1], 7.2f, false, kMR - (kML + kCW / 2 + 62), "/-_");
      for (size_t k = 0; k < ls.size(); k++) { c.text(kML + kCW / 2 + 62, yf, ls[k].c_str(), 7.2f, false, INK); yf -= k + 1 < ls.size() ? 9 : 11; }
    }
    yf -= 14;
    h2(c, kML + kCW / 2 + 9, yf, "Warnings");
    yf -= 14;
    if (!d.warnN) c.text(kML + kCW / 2 + 9, yf, "none", 7.6f, false, INK);
    // Wrapped, continuation lines indented past the code (W12, R4, ...).
    const float wx = kML + kCW / 2 + 9, ind = c.width("W00 ", 7.2f, false);
    for (int i = 0; i < d.warnN; i++) {
      const auto ls = wrap(c, d.warn[i], 7.2f, false, kMR - wx - ind);
      for (size_t k = 0; k < ls.size(); k++) { c.text(k ? wx + ind : wx, yf, ls[k].c_str(), 7.2f, false, INK); yf -= k + 1 < ls.size() ? 9 : 10.5f; }
    }
  }
  footer(c, "Method: docs/09-measurement-theory.md · parameters: docs/03-parameters.md", std::string("vmrr · ") + d.start);
  c.endPage();

  // ================= page 3: the tire as tested (photos, 2026-12-02)
  if (d.photoN) {
    int im[MAX_PHOTO]; int n = 0;
    for (int i = 0; i < d.photoN; i++) { const int k = c.jpeg(d.photo[i].jpg, d.photo[i].n); if (k >= 0) im[n++] = k; }
    c.newPage();
    header(c, d, "The tire", "Documentation photo of the tire as tested", 3);
    y = H - 108;
    h2(c, kML, y, "Tire");
    c.text(kML, y - 13, d.photoCaption[0] ? d.photoCaption : tireLine.c_str(), 8, false, INK);
    const float top = y - 26, bottom = 50, gap = 12;
    const int cols = n > 1 ? 2 : 1, rows = (n + cols - 1) / cols;
    const float cw = (kCW - gap * (cols - 1)) / cols, ch = (top - bottom - gap * (rows - 1)) / rows;
    for (int i = 0; i < n; i++) {
      const float a = c.imageAspect(im[i]);
      float w = cw, h = cw / a; if (h > ch) { h = ch; w = ch * a; }
      const float x0 = kML + (i % cols) * (cw + gap) + (cw - w) / 2, y0 = top - (i / cols) * (ch + gap) - h;
      c.drawImage(im[i], x0, y0, w, h);
    }
    footer(c, "Photos: builder", std::string("vmrr · ") + d.start);
    c.endPage();
  }
  return c.finish();
}

}  }  // namespace calc::report
