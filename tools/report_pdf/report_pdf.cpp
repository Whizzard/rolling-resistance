// Host tool: test report PDF from a run directory copied off the stand's SD card
// (protocol.md + points.csv), with the SAME layout code as the firmware
// (firmware/src/calc/report_pdf.h). For runs from before the stand wrote report.pdf
// itself, and to check the layout without flashing.
//
//   tools/report_pdf/build.sh
//   tools/report_pdf/report_pdf <run dir> [--id <id>] [--out <file.pdf>]
//                                     [--j-wheel <kgm2>] [--idle-one-speed <tol_kmh>] [--revision <revision.md>] [--note <text>]
//                                     [--uniform] [--hub <text>] [--rim <text>] [--tube <text>] [--temp <text>] [--drum <rev>] [--load0 <kg>]
//                                     [--photo <file.jpg>]... [--photo-caption <text>]
//
// --id overrides the run id (and with it the URL in the QR code): runs from before
// 2026-11-28 have the bare time stamp as id.
//
// --j-wheel re-evaluates a run that was computed with the ESTIMATED J_wheel with a measured
// one (2026-11-28, bifilar pendulum). The spin-down fit yields A1/J and B1/J, so the wheel-loss
// model scales with J_new/J_old; F_roll, Crr, P, the warm-up values and u follow. The stand's
// files stay untouched; --revision writes the corrected result as its own file (revision.md),
// which vmrr.de/logs shows instead of the protocol's table. Not re-evaluated: the J_wheel share
// of the per-point inertia correction (net dv/dt on the plateaus is below 0.03 km/h/s, well
// under 0.1 % of M).
//
// --idle-one-speed re-evaluates a run whose idle-loss pre-run had one speed only (one plateau,
// W12 "not determinable"): the run then subtracted no idle loss at all. The mean of the pre-run
// points is the idle loss at that speed (calc/loss.h idleOneSpeed, as the firmware does since
// 2026-11-29); F_roll, Crr and the warm-up values follow.
//
// --uniform (R3, 2026-11-30, review of vmrr.de, docs/11-review.md §8) evaluates every run the
// same way, with the constants of config.h as they are now: the measured drum inertia
// CELL_INERTIA_KGM2 for the per-point inertia correction, the idle loss at one speed when the
// pre-run had one (W12, as --idle-one-speed), the drift normalisation with the reference points
// (calc/drift.h, also for runs from before 2026-11-28 that only have the reference before and
// after the plateaus), and the full type B budget incl. UNC_REMOUNT_REL and UNC_DRIFT_FRAC, with
// nu_eff. Combine with --j-wheel for runs with the estimated J_wheel. --hub <text> corrects the
// hub entry of the protocol (a wrong parts entry on the stand), shown in the revision.
// --temp "<°C> (<origin>)" (2026-12-03) fills in the air temperature after warm-up of a run without the
// AirSpy; the protocol stays as it is, vmrr.de reads the value from the "Correction: " line.
//
// --photo (repeatable, up to calc::report::MAX_PHOTO) adds page 3 with the builder's photos of
// the tire as tested (data/photos/, baseline JPEG; 2026-12-02), --photo-caption the line above them.
//
// --load0 <kg> (2026-12-01) re-evaluates with the wheel load = load at the axle without the wheel
// (LOAD_NO_WHEEL_KG, measured with the hanging scale) + the wheel mass of the protocol. The stand
// had 49.8 kg entered for every wheel until then. F_roll, M and P are measured and stay; Crr and
// its u scale with load_old / load_new.
//
// --wheel-kg <kg> (2026-12-13) replaces the wheel mass the run was evaluated with: a run of an unknown
// wheel (the stand used UNKNOWN_WHEEL_KG) gets the mass entered on vmrr.de afterwards (tools/vmrr_api).
// The wheel load becomes load without wheel + this mass, Crr scales as with --load0; an ESTIMATED
// J_wheel (WHEEL_J_FACTOR m r^2) scales with the mass unless --j-wheel gives a measured one.
// --model-out <file> writes the wheel model as finally used, one line "a1 b1 u_wheel j_wheel bar"
// (vmrr_api stores it in the wheel's entry of the parts list).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <algorithm>
#include <vector>

#include "config.h"
#include "calc/report_pdf.h"
#include "calc/loss.h"
#include "calc/wheelmodel.h"
#include "calc/drift.h"
#include "calc/linfit.h"
#include "calc/runstats.h"

#ifndef TOOL_COMMIT
#define TOOL_COMMIT "unknown"
#endif

using calc::report::Data;

static std::vector<std::string> lines(const std::string& path) {
  std::ifstream f(path); std::vector<std::string> v; std::string l;
  while (std::getline(f, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); v.push_back(l); }
  return v;
}
static std::vector<std::string> split(const std::string& s, const std::string& sep) {
  std::vector<std::string> out; size_t a = 0, b;
  while ((b = s.find(sep, a)) != std::string::npos) { out.push_back(s.substr(a, b - a)); a = b + sep.size(); }
  out.push_back(s.substr(a)); return out;
}
static std::string trim(std::string s) {
  while (!s.empty() && (s.back() == ' ' || s.back() == '|')) s.pop_back();
  size_t i = 0; while (i < s.size() && (s[i] == ' ' || s[i] == '|')) i++;
  return s.substr(i);
}
static float num(const std::string& s) {
  std::string t; for (char c : s) if ((c >= '0' && c <= '9') || c == '.' || c == '-' || c == 'e' || c == 'E' || c == '+') t += c; else if (!t.empty()) break;
  return t.empty() ? NAN : strtof(t.c_str(), nullptr);
}
// Number right after `key` in s.
static float after(const std::string& s, const std::string& key) {
  const size_t p = s.find(key); return p == std::string::npos ? NAN : num(s.substr(p + key.size()));
}
static std::string textAfter(const std::string& s, const std::string& key, const std::string& end) {
  const size_t p = s.find(key); if (p == std::string::npos) return "";
  const size_t a = p + key.size(), b = s.find(end, a);
  return trim(s.substr(a, b == std::string::npos ? std::string::npos : b - a));
}
static void cp(char* dst, size_t n, const std::string& s) { snprintf(dst, n, "%s", s.c_str()); }
static std::vector<std::string> cells(const std::string& row) {
  auto v = split(row, "|"); std::vector<std::string> o;
  for (size_t i = 1; i + 1 < v.size(); i++) o.push_back(trim(v[i]));
  return o;
}

int main(int argc, char** argv) {
  if (argc < 2) { fprintf(stderr, "usage: report_pdf <run dir> [--id <id>] [--out <file>]\n"); return 2; }
  std::string dir = argv[1], idOver, out, revOut, noteAdd, hubFix, rimFix, tubeFix, tempFix, drumFix, jSrc; float jNew = NAN, load0 = NAN, wheelKg = NAN, wheelNew = NAN; bool jEst = false; std::string modelOut; bool idleOne = false; float idleTol = NAN;
  bool uniform = false;
  std::vector<std::string> photoFiles, photoData; std::string photoCaption;
  for (int i = 2; i < argc; i++) if (!strcmp(argv[i], "--uniform")) { uniform = true; for (int j = i; j + 1 < argc; j++) argv[j] = argv[j + 1]; argc--; i--; }
  for (int i = 2; i + 1 < argc; i += 2) {
    if (!strcmp(argv[i], "--hub")) hubFix = argv[i + 1];
    if (!strcmp(argv[i], "--rim")) rimFix = argv[i + 1];
    if (!strcmp(argv[i], "--tube")) tubeFix = argv[i + 1];   // the tube, when the stand's parts list named another (2026-12-12)
    if (!strcmp(argv[i], "--temp")) tempFix = argv[i + 1];
    if (!strcmp(argv[i], "--drum")) drumFix = argv[i + 1];   // the drum the run was on, when the stand revision named another (2026-12-08)
    if (!strcmp(argv[i], "--photo")) photoFiles.push_back(argv[i + 1]);
    if (!strcmp(argv[i], "--photo-caption")) photoCaption = argv[i + 1];
    if (!strcmp(argv[i], "--id")) idOver = argv[i + 1]; else if (!strcmp(argv[i], "--out")) out = argv[i + 1];
    else if (!strcmp(argv[i], "--load0")) load0 = static_cast<float>(atof(argv[i + 1]));
    else if (!strcmp(argv[i], "--wheel-kg")) wheelNew = static_cast<float>(atof(argv[i + 1]));
    else if (!strcmp(argv[i], "--model-out")) modelOut = argv[i + 1];
    else if (!strcmp(argv[i], "--j-wheel")) jNew = static_cast<float>(atof(argv[i + 1]));
    else if (!strcmp(argv[i], "--j-src")) jSrc = argv[i + 1];   // J taken from another wheel, not measured on this one (2026-12-12)
    else if (!strcmp(argv[i], "--revision")) revOut = argv[i + 1];
    else if (!strcmp(argv[i], "--idle-one-speed")) { idleOne = true; idleTol = static_cast<float>(atof(argv[i + 1])); }   // IDLE_ONE_SPEED_TOL_KMH
    else if (!strcmp(argv[i], "--note")) noteAdd = argv[i + 1];   // builder's note after the run (data/reports/<id>-note.md)
  }
  if (out.empty()) out = dir + "/report.pdf";
  static Data d;
  const auto md = lines(dir + "/protocol.md");
  const auto csv = lines(dir + "/points.csv");
  if (md.empty() || csv.empty()) { fprintf(stderr, "protocol.md or points.csv missing in %s\n", dir.c_str()); return 1; }

  // ---- points.csv: header comment with the constants, then the points
  std::map<std::string, std::string> kv;
  for (auto& w : split(csv[0], " ")) { auto e = w.find('='); if (e != std::string::npos) kv[w.substr(0, e)] = w.substr(e + 1); }
  auto K = [&](const char* k) { return kv.count(k) ? num(kv[k]) : NAN; };
  d.uDrum = K("U"); d.rDrum = K("r"); d.arm = K("L"); d.npc = K("N_per_count"); d.loadN = K("load_N");
  d.a0 = K("A0"); d.b0 = K("B0"); d.a1 = K("A1"); d.b1 = K("B1"); d.uWheel = K("U_wheel"); d.jWheel = K("J_wheel");
  d.jMeasured = kv["J_wheel_src"] != "est"; d.jDrum = K("J_drum"); d.uJRel = K("unc_j");
  d.uncK = K("unc_k"); d.uncArm = K("unc_arm"); d.uncN = K("unc_n"); d.uncP = K("unc_p"); d.uncBearing = K("unc_bearing"); d.uncWheel = K("unc_rad");
  d.driftLimitN = K("drift_limit_N"); cp(d.source, sizeof(d.source), kv["source"]);
  d.uncRemount = K("unc_remount"); d.uncDriftFrac = K("unc_drift_frac");
  d.haveBase = !std::isnan(d.a0); d.wheelUsed = !std::isnan(d.a1);
  // Every point with its time, for the drift normalisation (anchor_mid is not in d.pt).
  struct Row { std::string kind; int plateau; float t, v, m, mInert, sd; int revs; bool ok; };
  std::vector<Row> rows;
  d.loadKg = d.loadN / GRAVITY_MS2;
  for (size_t i = 2; i < csv.size() && d.ptN < calc::report::MAX_PT; i++) {
    auto c = split(csv[i], ","); if (c.size() < 21) continue;
    const std::string& k = c[0];
    rows.push_back({k, atoi(c[1].c_str()), num(c[3]), num(c[4]), num(c[6]), num(c[8]), num(c[9]), atoi(c[18].c_str()), c[20] == "1"});
    if (k != "baseline_pre" && k != "anchor_pre" && k != "measure" && k != "anchor_post" && k != "baseline_post") continue;   // warmup rows
    calc::report::Pt& p = d.pt[d.ptN++];
    p.kind = k == "baseline_pre" ? calc::report::PRE : k == "anchor_pre" ? calc::report::ANCHOR_PRE : k == "measure" ? calc::report::MEAS
           : k == "anchor_post" ? calc::report::ANCHOR_POST : calc::report::POST;
    p.plateau = atoi(c[1].c_str()); p.v = num(c[4]); p.vSd = num(c[5]); p.m = num(c[6]); p.mInert = num(c[8]); p.sd = num(c[9]); p.ripple = num(c[10]);
    p.bar = num(c[16]); p.tTire = num(c[17]); p.ok = c[20] == "1";
  }

  // ---- protocol.md
  std::string recon;   // "Reconstructed: <how>": tools/reconstruct_run.py made this run from the raw stream (2026-12-13)
  enum { NONE, WARM, RESULT, WARNS } sec = NONE;
  float warmKmh = NAN;
  bool loadOwn = false;   // the stand measured the load without the wheel itself ("= 33.00 kg without wheel, measured <date>")
  for (auto& l : md) {
    if (l.rfind("# Measurement run ", 0) == 0) cp(d.id, sizeof(d.id), trim(l.substr(18)));
    if (l.rfind("Tire: ", 0) == 0) {
      for (auto& part : split(l, " · ")) {
        auto t = trim(part);
        auto take = [&](const char* key, char* dst, size_t n) { if (t.rfind(key, 0) == 0) { std::string v = trim(t.substr(strlen(key))); auto br = v.find(" ("); cp(dst, n, br == std::string::npos ? v : v.substr(0, br)); } };
        take("Tire: ", d.tire, sizeof(d.tire)); take("ETRTO: ", d.etrto, sizeof(d.etrto)); take("Tube: ", d.tube, sizeof(d.tube));
        take("Rim: ", d.rim, sizeof(d.rim)); take("Hub: ", d.hub, sizeof(d.hub));
        if (t.rfind("Pressure cold:", 0) == 0) d.barCold = after(t, "cold:");
        if (t.rfind("after warm-up:", 0) == 0) d.barWarm = after(t, "warm-up:");
        if (t.rfind("Wheel mass ", 0) == 0) wheelKg = num(t.substr(11)) / 1000.0f;
        if (t.rfind("Wheel load:", 0) == 0) { d.loadMeasured = t.find("entered") != std::string::npos || t.find("measured") != std::string::npos;
                                              loadOwn = t.find("without wheel, measured") != std::string::npos; }
      }
    }
    if (l.rfind("AirSpy temperature start:", 0) == 0) {   // "tire temperature after warm-up" until 2026-11-30
      d.tTireWarm = after(l, "after warm-up:");
      d.tAirStart = after(l, "AirSpy temperature start:"); d.tAirEnd = after(l, " · end:");
      cp(d.start, sizeof(d.start), textAfter(l, " · start ", " · end"));
      d.durationMin = static_cast<int>(after(l, "duration "));
      cp(d.ctrlFw, sizeof(d.ctrlFw), textAfter(l, "controller FW ", " ·"));
    }
    if (l.rfind("Tire state: ", 0) == 0) cp(d.tireState, sizeof(d.tireState), trim(l.substr(12)));
    if (l.rfind("Note: ", 0) == 0) cp(d.note, sizeof(d.note), trim(l.substr(6)));
    if (l.rfind("Reconstructed: ", 0) == 0) recon = trim(l.substr(15));
    if (l.rfind("Raw data: ", 0) == 0) { std::string r = trim(l.substr(10)); auto br = r.find(" ("); cp(d.fileRaw, sizeof(d.fileRaw), br == std::string::npos ? r : r.substr(0, br)); }
    if (l.rfind("| Firmware |", 0) == 0) cp(d.fw, sizeof(d.fw), textAfter(l, "commit ", ","));
    if (l.rfind("| Calibration |", 0) == 0) {
      const auto c = cells(l);
      if (c.size() >= 3) { const float u = num(c[2]); if (!std::isnan(u)) d.npc = u * 1e-6f; auto p = split(c[2], " · "); if (p.size() > 1) { auto q = split(p[1], ", "); cp(d.calWhen, sizeof(d.calWhen), q[0]); if (q.size() > 1) cp(d.calMethod, sizeof(d.calMethod), q[1]); } }
    }
    if (l.rfind("| Zeroing, wheel lifted |", 0) == 0) { d.tareSigmaN = after(l, "noise σ = "); d.tarePpN = after(l, "counts ("); }
    if (l.rfind("| Zero point after the run |", 0) == 0) { const auto c = cells(l); if (c.size() >= 3) d.zeroEndN = num(c[2]); }
    if (l.rfind("| A0 / B0 |", 0) == 0) { auto o = split(textAfter(l, "before ", " |"), " / "); if (o.size() == 2) { d.a0Old = num(o[0]); d.b0Old = num(o[1]); } }
    if (l.rfind("## Warm-up ", 0) == 0) warmKmh = num(l.substr(11));   // the warm-up speed = reference (2026-12-08)
    if (l.rfind("## ", 0) == 0) sec = l.find("Warm-up") != std::string::npos ? WARM : l.find("Result per plateau") != std::string::npos ? RESULT : l.find("Warnings") != std::string::npos ? WARNS : NONE;
    if (sec == WARM && l.rfind("| ", 0) == 0 && isdigit(static_cast<unsigned char>(l[2])) && d.warmN < calc::report::MAX_WARM) {
      const auto c = cells(l); auto& w = d.warm[d.warmN++];
      w.min = static_cast<uint8_t>(num(c[0])); w.m = num(c[1]); w.p = num(c[2]); w.crr = num(c[3]); w.bar = num(c[4]); w.tTire = num(c[5]);
    }
    if (sec == WARM && l.rfind("Ended after ", 0) == 0) {
      d.warmSettledMin = static_cast<uint8_t>(after(l, "Ended after ")); d.warmStableMin = static_cast<uint8_t>(after(l, "(last ")); d.warmStableNm = after(l, "within ");
    }
    if (sec == RESULT && l.rfind("| ", 0) == 0 && isdigit(static_cast<unsigned char>(l[2])) && d.plN < calc::report::MAX_PL) {
      const auto c = cells(l); auto& p = d.pl[d.plN++];
      // | v | n/all | M | σ | F_roll | Crr raw | Crr corr. | u(Crr) | ν | u_A/M |
      p.v = p.vNom = num(c[0]); p.n = static_cast<uint8_t>(num(c[1])); p.all = static_cast<uint8_t>(after(c[1], "/"));
      p.m = num(c[2]); p.sd = num(c[3]); p.froll = num(c[4]); p.cRaw = num(c[5]); p.cCorr = num(c[6]); p.u = after(c[7], "± ");
      p.dof = static_cast<uint8_t>(num(c[8]));
      p.uA = num(c[9]) / 100.0f * p.froll * d.rDrum;   // u_A/M is relative to the loss-corrected torque
      // Since 2026-11-28: | k drift | Crr norm. | (reference brackets, calc/drift.h). The report
      // shows the normalised values; the protocol keeps both.
      if (!uniform && c.size() > 11 && std::isfinite(num(c[10])) && std::isfinite(num(c[11]))) {
        const float k = num(c[10]); d.driftNorm = true; p.froll *= k; p.cCorr = num(c[11]); p.u *= k; p.uA *= k;
      }
      // The stand's plateau v is the nominal; the mean of the readings is in the points.
      const auto m = calc::report::meanOf(d, calc::report::MEAS, d.plN - 1);
      if (m.n) p.v = m.v;
      // Parts of u as run.cpp plateauStat() forms them; the sync residual is not in points.csv.
      const float mR = p.froll * d.rDrum;
      double si = 0; int ni = 0;
      for (int i = 0; i < d.ptN; i++) if (d.pt[i].kind == calc::report::MEAS && d.pt[i].plateau == d.plN - 1 && d.pt[i].ok) { si += std::fabs(d.pt[i].mInert); ni++; }
      p.uInertRel = ni ? d.uJRel * static_cast<float>(si / ni) / mR : NAN;
      p.uIdleRel = calc::report::idleDriftN(d) * d.rDrum / mR;
      p.uSyncRel = NAN;
      // u recomputed from the parts: the table in protocol.md rounds it to 5 decimals. Without u_A/M
      // (a protocol rebuilt from the run state, tools/state_to_run.py) the stand's own u stays.
      const float wr = d.wheelUsed ? d.uncWheel : 0, ar = p.uA / mR;
      if (std::isfinite(ar)) p.u = p.cCorr * std::sqrt(ar * ar + d.uncK * d.uncK + d.uncArm * d.uncArm + d.uncN * d.uncN + d.uncP * d.uncP
                                + d.uncBearing * d.uncBearing + p.uIdleRel * p.uIdleRel + wr * wr + p.uInertRel * p.uInertRel);
    }
    if (sec == WARNS && l.rfind("- ", 0) == 0 && d.warnN < calc::report::MAX_WARN) cp(d.warn[d.warnN++], sizeof(d.warn[0]), l.substr(2));
  }
  d.refKmh = std::isnan(warmKmh) ? WARMUP_KMH : warmKmh;   // the reference point runs at the warm-up speed (run.cpp)
  { const auto a = calc::report::meanOf(d, calc::report::ANCHOR_PRE, -1); if (a.n) d.refKmh = a.v; }
  d.zeroLimitN = RUN_ZERO_LIMIT_N;
  // A reconstructed run (the stand never wrote its result, e.g. the earlier pressures of a series that was
  // cancelled, 2026-12-12): the result table holds only the plateau speeds; the result per plateau comes
  // from the points with the firmware's own calc::plateauStat.
  if (!recon.empty()) {
    std::vector<calc::Point> pre, meas, aPre, mid, post;
    int8_t seqPl[SEQ_MAX]; uint8_t seqN = 1;
    for (auto& s : seqPl) s = 0;
    for (auto& r : rows) {
      calc::Point p; p.v = r.v; p.m = r.m; p.mInert = r.mInert; p.sd = r.sd; p.revs = static_cast<uint8_t>(r.revs);
      p.plateau = static_cast<uint8_t>(r.plateau); p.ok = r.ok; p.tMs = static_cast<uint32_t>(r.t * 1000.0f);
      if (r.kind == "baseline_pre") pre.push_back(p); else if (r.kind == "baseline_post") post.push_back(p);
      else if (r.kind == "measure") meas.push_back(p); else if (r.kind == "anchor_pre") aPre.push_back(p);
      else if (r.kind == "anchor_mid" && r.plateau < SEQ_MAX) { mid.push_back(p); seqPl[r.plateau] = -1; seqN = std::max<uint8_t>(seqN, r.plateau + 1); }
    }
    std::vector<calc::Point> anc;
    for (auto& r : rows) if (r.kind == "anchor_post") { calc::Point p; p.v = r.v; p.m = r.m; p.mInert = r.mInert; p.sd = r.sd; p.ok = r.ok; p.tMs = static_cast<uint32_t>(r.t * 1000.0f); anc.push_back(p); }
    float plv[calc::report::MAX_PL];
    for (int i = 0; i < d.plN; i++) plv[i] = d.pl[i].vNom;
    auto L = [](const std::vector<calc::Point>& v) { return calc::PtList{v.data(), static_cast<uint8_t>(v.size())}; };
    calc::RunData rd;
    rd.pre = L(pre); rd.post = L(post); rd.meas = L(meas); rd.anchorPre = L(aPre); rd.anchor = L(anc); rd.mid = L(mid);
    rd.plateaus = plv; rd.plateauN = static_cast<uint8_t>(d.plN); rd.seqPl = seqPl; rd.seqN = seqN;
    rd.anchorKmh = d.refKmh; rd.startMs = 0; rd.rDrum = d.rDrum; rd.loadN = d.loadN;
    rd.a0 = d.a0; rd.b0 = d.b0; rd.a1 = d.a1; rd.b1 = d.b1; rd.wheelCircM = d.uWheel; rd.wheelUsed = d.wheelUsed; rd.jWheelMeasured = d.jMeasured;
    for (int i = 0; i < d.plN; i++) {
      const calc::PlStat s = calc::plateauStat(rd, calc::RUN_CFG, static_cast<uint8_t>(i));
      auto& p = d.pl[i];
      p.n = s.n; p.all = s.all; p.dof = s.dof;
      if (!s.n) { p.cCorr = NAN; continue; }
      p.v = s.v; p.m = s.m; p.sd = s.sd; p.froll = s.froll; p.cRaw = s.cRaw; p.cCorr = s.cCorr; p.u = s.u; p.uA = s.uA;
      p.uIdleRel = s.uIdleRel; p.uSyncRel = s.uSyncRel; p.uInertRel = s.uInertRel; p.kDrift = s.kDrift; p.nuEff = s.nuEff;
      if (!uniform && !std::isnan(s.kDrift)) { const float k = s.kDrift; d.driftNorm = true; p.froll *= k; p.cCorr = s.cNorm; p.u *= k; p.uA *= k; }
    }
  }
  if (!idOver.empty()) cp(d.id, sizeof(d.id), idOver);
  std::string revNote, revWhy;
  // --load0: wheel load = load without wheel + this wheel; Crr scales, F and P are measured.
  std::string loadFix;
  // Not for a run whose own protocol has a load measured on the stand (since stand 0.4, 2026-12-11: 33 kg,
  // the 47.72 kg of 2026-12-01 belong to the old lever and put 49 kg into the SX-R runs of 2026-12-12).
  if (!std::isnan(load0) && !loadOwn) {
    if (!(wheelKg > 0)) { fprintf(stderr, "--load0: no wheel mass in the protocol\n"); return 1; }
    const float nNew = (load0 + wheelKg) * GRAVITY_MS2, s = d.loadN / nNew;
    if (std::fabs(s - 1.0f) > 1e-4f) {
      for (int i = 0; i < d.plN; i++) { d.pl[i].cRaw *= s; d.pl[i].cCorr *= s; d.pl[i].u *= s; }
      for (int i = 0; i < d.warmN; i++) d.warm[i].crr *= s;
      char t[240];
      snprintf(t, sizeof(t), "Wheel load: %.2f kg = %.2f kg without wheel (hanging scale, 2026-12-01) + wheel %.3f kg; the run had %.1f kg entered",
               load0 + wheelKg, load0, wheelKg, d.loadKg);
      loadFix = t;
      d.loadN = nNew; d.loadKg = load0 + wheelKg; d.loadMeasured = true;
    }
  }
  if (!std::isnan(wheelNew)) {
    if (!(wheelKg > 0) || !(wheelNew > 0) || !(d.loadKg > wheelKg)) { fprintf(stderr, "--wheel-kg: no wheel mass or load in the protocol\n"); return 1; }
    const float l0 = d.loadKg - wheelKg, nNew = (l0 + wheelNew) * GRAVITY_MS2, s = d.loadN / nNew;
    for (int i = 0; i < d.plN; i++) { d.pl[i].cRaw *= s; d.pl[i].cCorr *= s; d.pl[i].u *= s; }
    for (int i = 0; i < d.warmN; i++) d.warm[i].crr *= s;
    char t[240];
    snprintf(t, sizeof(t), "Wheel load: %.2f kg = %.2f kg without wheel + wheel %.3f kg, weighed after the run (the run had %.3f kg for the unknown wheel)",
             l0 + wheelNew, l0, wheelNew, wheelKg);
    loadFix = t;
    d.loadN = nNew; d.loadKg = l0 + wheelNew; d.loadMeasured = true;
    if (!d.jMeasured && std::isnan(jNew) && d.jWheel > 0) { jNew = d.jWheel * wheelNew / wheelKg; jEst = true; }   // J = WHEEL_J_FACTOR m r^2
    wheelKg = wheelNew;
  }
  if (uniform) {
    // R3 step 1: inertia correction with the measured drum inertia, before anything uses M.
    if (d.jDrum > 0 && std::fabs(CELL_INERTIA_KGM2 / d.jDrum - 1.0f) > 1e-4f) {
      const float f = CELL_INERTIA_KGM2 / d.jDrum;
      for (auto& r : rows) if (std::isfinite(r.mInert)) { r.m -= r.mInert * (f - 1); r.mInert *= f; }
      for (int i = 0; i < d.ptN; i++) if (std::isfinite(d.pt[i].mInert)) { d.pt[i].m -= d.pt[i].mInert * (f - 1); d.pt[i].mInert *= f; }
      for (int i = 0; i < d.plN; i++) {
        auto& p = d.pl[i]; double si = 0; int ni = 0;
        for (auto& r : rows) if (r.kind == "measure" && r.plateau == i && r.ok && std::isfinite(r.mInert)) { si += r.mInert / f; ni++; }
        if (!ni || !std::isfinite(p.cCorr)) continue;
        const float dM = -static_cast<float>(si / ni) * (f - 1);
        p.m += dM; p.froll += dM / d.rDrum; p.cRaw += dM / d.rDrum / d.loadN; p.cCorr += dM / d.rDrum / d.loadN;
        if (!std::isnan(p.uInertRel)) p.uInertRel *= f;
      }
      d.jDrum = CELL_INERTIA_KGM2;
    }
    d.uJRel = UNC_J_REL;
    if (!d.haveBase) { idleOne = true; idleTol = IDLE_ONE_SPEED_TOL_KMH; }
  }
  // keep revision notes first in the warnings
  auto warnFirst = [&](const std::string& t) {
    if (d.warnN == calc::report::MAX_WARN) d.warnN--;
    for (int i = d.warnN; i > 0; i--) memcpy(d.warn[i], d.warn[i - 1], sizeof(d.warn[0]));
    cp(d.warn[0], sizeof(d.warn[0]), t); d.warnN++;
  };
  if (idleOne) {
    if (d.haveBase) { fprintf(stderr, "--idle-one-speed: run has an idle-loss model\n"); return 1; }
    float v[calc::report::MAX_PT], m[calc::report::MAX_PT], a0 = NAN, kmh = NAN; int n = 0;
    for (int i = 0; i < d.ptN; i++) if (d.pt[i].kind == calc::report::PRE && d.pt[i].ok) { v[n] = d.pt[i].v; m[n] = d.pt[i].m; n++; }
    if (!calc::idleOneSpeed(v, m, n, idleTol, a0, kmh)) { fprintf(stderr, "--idle-one-speed: pre-run not at one speed\n"); return 1; }
    const float dF = a0 / d.rDrum;
    for (int i = 0; i < d.plN; i++) {
      auto& p = d.pl[i]; if (!std::isfinite(p.cCorr)) continue;
      const float f0 = p.froll;
      p.froll -= dF; p.cCorr -= dF / d.loadN;
      p.uIdleRel *= f0 / p.froll; if (!std::isnan(p.uInertRel)) p.uInertRel *= f0 / p.froll;
    }
    // The live warm-up values subtracted the STORED model (A0/B0 before the run); now the measured one.
    const float w = d.refKmh / 3.6f / d.rDrum, old = std::isnan(d.a0Old) ? 0.0f : d.a0Old + (std::isnan(d.b0Old) ? 0.0f : d.b0Old) * w * w;
    for (int i = 0; i < d.warmN; i++) {
      auto& x = d.warm[i]; const float dM = old - a0;
      x.m += dM; x.crr += dM / d.rDrum / d.loadN; x.p += dM * w;
    }
    d.a0 = a0; d.b0 = 0.0f; d.haveBase = true;
    char t[200];
    snprintf(t, sizeof(t), "R2 Revised 2026-11-29: idle loss %.4f Nm at %.1f km/h from the one-speed pre-run subtracted (the run subtracted none, W12)", a0, kmh);
    if (!uniform) { revNote = t; warnFirst(revNote); }
    revWhy = "The idle-loss pre-run had one speed only (one plateau), so no A0/B0 model could be fitted and the stand "
             "subtracted no idle loss. The mean of the pre-run points is the idle loss at that speed (A0 = mean, B0 = 0), "
             "valid there only, which is all the run measures (calc/loss.h idleOneSpeed). The warm-up values are moved "
             "from the stored model to this one. The stand's protocol.md and points.csv are unchanged.";
  }
  if (!std::isnan(jNew)) {
    // With --j-src also a measured J: the run used the profile of another wheel (wrong hub or tube entry, 2026-12-12).
    const bool ownJ = jSrc.rfind("measured: ", 0) == 0;   // "measured: <where>": the bifilar J of this very wheel
    // A measured J is replaced only by this wheel's own (the run used another wheel's profile), never by a borrowed one.
    if (!d.wheelUsed || !(d.jWheel > 0) || (d.jMeasured && !ownJ)) { fprintf(stderr, "--j-wheel: run has no estimated J_wheel to replace\n"); return 1; }
    const std::string src = ownJ ? jSrc.substr(10) : jSrc;
    const char* was = d.jMeasured ? "of the wrong wheel's profile" : "estimated";
    const float k = jNew / d.jWheel;
    // change of F_roll with the scaled wheel model (calc/wheelmodel.h, host test test_wheel_loss_delta_run_1709)
    auto dFAt = [&](float kmh) { return calc::wheelLossDeltaN(kmh, d.rDrum, d.a1, d.b1, d.uWheel, k); };
    for (int i = 0; i < d.plN; i++) {
      auto& p = d.pl[i]; if (!std::isfinite(p.cCorr)) continue;
      const float dF = dFAt(p.v), f0 = p.froll;
      p.froll += dF; p.cCorr += dF / d.loadN;
      p.uIdleRel *= f0 / p.froll; if (!std::isnan(p.uInertRel)) p.uInertRel *= f0 / p.froll;
    }
    for (int i = 0; i < d.warmN; i++) {
      auto& w = d.warm[i]; const float dF = dFAt(d.refKmh);
      w.m += dF * d.rDrum; w.crr += dF / d.loadN; w.p += dF * d.refKmh / 3.6f;
    }
    char t[320];
    if (jEst) snprintf(t, sizeof(t), "R1 Revised: J_wheel %.4f kg·m² estimated from the weighed mass (was %.4f), wheel-loss model ×%.3f", jNew, d.jWheel, k);
    else if (jSrc.empty()) snprintf(t, sizeof(t), "R1 Revised 2026-11-28: J_wheel %.4f kg·m² bifilar (was %.4f estimated), wheel-loss model ×%.3f", jNew, d.jWheel, k);
    else if (ownJ) snprintf(t, sizeof(t), "R1 Revised: J_wheel %.4f kg·m² bifilar of this wheel, %s (was %.4f %s), wheel-loss model ×%.3f",
                            jNew, src.c_str(), d.jWheel, was, k);
    else snprintf(t, sizeof(t), "R1 Revised: J_wheel %.4f kg·m² taken from %s, not measured on this wheel (was %.4f %s), wheel-loss model ×%.3f",
                  jNew, src.c_str(), d.jWheel, was, k);
    if (!uniform) revNote = t;
    d.a1 *= k; d.b1 *= k; d.jWheel = jNew;
    if (!jEst && (jSrc.empty() || ownJ)) { d.jMeasured = true; d.uncWheel = UNC_WHEEL_REL; }   // a borrowed J keeps the run's uncertainty
    if (!uniform) warnFirst(revNote);
    char w[600];
    if (jEst) snprintf(w, sizeof(w), "J_wheel still estimated (WHEEL_J_FACTOR m r²), now from the wheel mass weighed after the run. The spin-down fit gives "
             "A1/J and B1/J, so A1 and B1 scale with J. A1 / B1 now %.6f / %.8f. The stand's points.csv is unchanged.", d.a1, d.b1);
    else if (ownJ) snprintf(w, sizeof(w), "J_wheel of this wheel measured with the bifilar pendulum (%s); the run had used %s. The spin-down fit gives "
             "A1/J and B1/J, so A1 and B1 scale with J. A1 / B1 now %.6f / %.8f. The stand's protocol.md and points.csv are unchanged.", src.c_str(),
             !strcmp(was, "estimated") ? "an estimate (WHEEL_J_FACTOR m r²)" : "the J of another wheel's profile", d.a1, d.b1);
    else if (!jSrc.empty()) snprintf(w, sizeof(w), "J_wheel not measured on this wheel yet: taken from %s. The spin-down fit gives "
             "A1/J and B1/J, so A1 and B1 scale with J. A1 / B1 now %.6f / %.8f. The stand's protocol.md and points.csv are unchanged.", src.c_str(), d.a1, d.b1);
    else snprintf(w, sizeof(w), "J_wheel measured with the bifilar pendulum on the same wheel; the spin-down fit gives A1/J and B1/J, "
             "so A1 and B1 scale with J. A1 / B1 now %.6f / %.8f. The stand's protocol.md and points.csv are unchanged. "
             "Source: data/2026-11-28-bifilar/README.md of the stand repository.", d.a1, d.b1);
    revWhy = w;
  }
  if (uniform) {
    // R3 step 3: drift normalisation (calc/drift.h) with the losses as they are now.
    calc::RefSample rs[16]; int nr = 0;
    auto group = [&](const char* kind, int key) {
      double sm = 0, sv = 0, st = 0; int k = 0;
      for (auto& r : rows) if (r.kind == kind && (key < 0 || r.plateau == key) && r.ok && std::isfinite(r.m)) { sm += r.m; sv += r.v; st += r.t; k++; }
      if (!k || nr >= 16) return;
      const float v = static_cast<float>(sv / k);
      rs[nr++] = {static_cast<float>(st / k), (static_cast<float>(sm / k) - calc::report::lossAt(d, v)) / d.rDrum};
    };
    // Reference speed only (run.cpp refOnly, since 2026-11-30): no separate references; the one
    // block's first, middle and last third are the drift samples, as on the stand.
    bool hasRef = false; for (auto& r : rows) if (r.kind == "anchor_pre" || r.kind == "anchor_post") hasRef = true;
    if (!hasRef && d.plN == 1 && std::fabs(d.pl[0].vNom - d.refKmh) < RUN_REF_MATCH_KMH) {
      std::vector<const decltype(rows)::value_type*> b; for (auto& r : rows) if (r.kind == "measure") b.push_back(&r);
      std::sort(b.begin(), b.end(), [](auto* x, auto* y) { return x->t < y->t; });
      const size_t t = b.size() / 3;
      auto part = [&](size_t i0, size_t i1) {
        double sm = 0, sv = 0, st = 0; int k = 0;
        for (size_t i = i0; i < i1; i++) if (b[i]->ok && std::isfinite(b[i]->m)) { sm += b[i]->m; sv += b[i]->v; st += b[i]->t; k++; }
        if (!k || nr >= 16) return;
        const float v = static_cast<float>(sv / k);
        rs[nr++] = {static_cast<float>(st / k), (static_cast<float>(sm / k) - calc::report::lossAt(d, v)) / d.rDrum};
      };
      if (t) { part(0, t); part(t, b.size() - t); part(b.size() - t, b.size()); }
    } else {
    group("anchor_pre", -1);
    { int mx = -1; for (auto& r : rows) if (r.kind == "anchor_mid") mx = std::max(mx, r.plateau); for (int k = 0; k <= mx; k++) group("anchor_mid", k); }
    for (int i = 0; i < d.plN; i++) if (std::fabs(d.pl[i].vNom - d.refKmh) < RUN_REF_MATCH_KMH) group("measure", i);
    group("anchor_post", -1);
    }
    calc::sortSamples(rs, nr);
    for (int i = 0; i < d.plN; i++) {
      auto& p = d.pl[i]; if (!std::isfinite(p.cCorr)) continue;
      double st = 0; int k = 0;
      for (auto& r : rows) if (r.kind == "measure" && r.plateau == i && r.ok) { st += r.t; k++; }
      if (nr < 2 || !k) continue;
      p.kDrift = calc::driftFactor(rs, nr, static_cast<float>(st / k));
      p.froll *= p.kDrift; p.cCorr *= p.kDrift; p.uA *= p.kDrift;
    }
    d.driftNorm = nr >= 2;
    // R3 step 4: the type B budget of config.h as it is now.
    d.uncK = UNC_K_REL; d.uncArm = UNC_ARM_REL; d.uncN = UNC_N_REL; d.uncP = UNC_P_REL; d.uncBearing = UNC_BEARING_REL;
    d.uncWheel = d.jMeasured ? UNC_WHEEL_REL : UNC_WHEEL_EST_REL; d.uncRemount = UNC_REMOUNT_REL; d.uncDriftFrac = UNC_DRIFT_FRAC;
    std::string steps = "measured drum inertia " + std::to_string(CELL_INERTIA_KGM2).substr(0, 4) + " kg·m²";
    if (idleOne) steps += ", idle loss at one speed";
    if (!std::isnan(jNew)) steps += ", measured J_wheel";
    if (d.driftNorm) steps += ", drift normalisation";
    steps += ", full uncertainty budget";
    if (!hubFix.empty()) steps += ", hub entry corrected";
    if (!rimFix.empty()) steps += ", rim entry corrected";
    if (!tubeFix.empty()) steps += ", tube entry corrected";
    if (!tempFix.empty()) steps += ", air temperature added";
    if (!drumFix.empty()) steps += ", drum revision corrected";
    if (!loadFix.empty()) steps += ", measured wheel load";
    // Drift criterion of config.h as it is now (RUN_DRIFT_LIMIT_N, 0.02 N until 2026-11-30):
    // a W08 of the stand whose drift lies within it is lifted, the run counts as valid.
    d.driftLimitN = RUN_DRIFT_LIMIT_N;
    std::string w08;
    for (int i = 0; i < d.warnN; i++) if (!strncmp(d.warn[i], "W08", 3)) {
      const float dr = calc::report::idleDriftN(d);
      if (dr > RUN_DRIFT_LIMIT_N) break;
      char t[200];
      snprintf(t, sizeof(t), "W08 lifted: idle-loss drift %.3f N within %.2f N (criterion raised from 0.02 N on 2026-11-30), the run counts as valid", dr, RUN_DRIFT_LIMIT_N);
      cp(d.warn[i], sizeof(d.warn[0]), t); w08 = t;
      steps += ", W08 lifted";
      break;
    }
    revNote = "R4 Revised 2026-12-01: uniform evaluation (" + steps + ")";   // R3 2026-11-30, R4 + measured wheel load
    warnFirst(revNote);
    revWhy = "Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 "
             "(review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps "
             "(CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted "
             "(W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before "
             "2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); "
             "type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); "
             "ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and "
             "forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.";
    if (!w08.empty()) revWhy += "\n\n" + w08 + ". The pre-run and post-run idle loss differ systematically (post-run lower at every "
                                "speed: the bearings run warm), not by noise; docs/09-measurement-theory.md §8.8 of the stand repository.";
    if (!loadFix.empty()) revWhy += "\n\nCorrection: " + loadFix + ".";
  }
  // Corrections of what the stand wrote (sidecar files in data/reports), with or without --uniform:
  // a run on a drum the uniform evaluation does not cover is corrected without it (2026-12-08).
  if (!uniform && (!std::isnan(load0) || !std::isnan(wheelNew)) && !loadFix.empty()) revWhy += (revWhy.empty() ? "" : "\n\n") + std::string("Correction: ") + loadFix + ".";
  if (!uniform && (!hubFix.empty() || !rimFix.empty() || !tubeFix.empty() || !tempFix.empty() || !drumFix.empty() || !loadFix.empty()) && revNote.empty()) {
    std::string what;
    if (!hubFix.empty()) what += ", hub entry";
    if (!rimFix.empty()) what += ", rim entry";
    if (!tubeFix.empty()) what += ", tube entry";
    if (!tempFix.empty()) what += ", air temperature";
    if (!drumFix.empty()) what += ", drum revision";
    if (!loadFix.empty()) what += ", measured wheel load";
    revNote = "C1 Corrected: " + what.substr(2) + " (the stand's evaluation otherwise unchanged)";
    warnFirst(revNote);
    revWhy = "The stand's own evaluation of this run is kept; only what the stand wrote wrongly is corrected below. "
             "The stand's protocol.md and points.csv are unchanged." + (revWhy.empty() ? "" : "\n\n" + revWhy);
  }
  if (!hubFix.empty()) { revWhy += "\n\nCorrection: the stand's parts list had the wrong hub entry for this wheel. Hub: " + hubFix; cp(d.hub, sizeof(d.hub), hubFix.substr(0, hubFix.find(" ("))); }
  if (!tubeFix.empty()) { revWhy += "\n\nCorrection: the stand's parts list had the wrong tube entry for this wheel. Tube: " + tubeFix; cp(d.tube, sizeof(d.tube), tubeFix.substr(0, tubeFix.find(" ("))); }
  if (!rimFix.empty()) { revWhy += "\n\nCorrection: the stand's parts list had the wrong rim entry for this wheel. Rim: " + rimFix; cp(d.rim, sizeof(d.rim), rimFix.substr(0, rimFix.find(" ("))); }
  if (!tempFix.empty()) {
    char* e; const float t = strtof(tempFix.c_str(), &e);
    if (e == tempFix.c_str() || !std::isfinite(t)) { fprintf(stderr, "--temp: no number: %s\n", tempFix.c_str()); return 2; }
    d.tTireWarm = t;
    char v[16]; snprintf(v, sizeof(v), "%.1f", t);
    revWhy += "\n\nCorrection: no air temperature in the protocol. Air temperature: " + std::string(v) + " °C" + e;
  }
  if (!drumFix.empty()) revWhy += "\n\nCorrection: the stand revision in the protocol named the wrong drum. Drum: " + drumFix;
  if (!recon.empty()) {
    const std::string t = "X1 Reconstructed from the raw stream: " + recon;
    if (revNote.empty()) revNote = t;
    warnFirst(t);
    revWhy = "The stand never wrote a result for this run: " + recon + " The points (speed, loss-corrected torque, "
             "validity as the stand judged it) are taken from the raw stream's point notes, the result per plateau is computed "
             "with the firmware's calc::plateauStat. Not in the points: the spread within a point and the synchronisation "
             "residual (their share of u is left out, small against type B), and the idle loss after the run where the "
             "series had none (its criterion stands in)." + (revWhy.empty() ? "" : "\n\n" + revWhy);
  }
  if (!revWhy.empty()) revWhy += "\n\nEvaluated with tools/report_pdf, commit " TOOL_COMMIT ".";
  // Builder's note after the run (2026-11-29): first warning, the stand's files stay untouched.
  if (!noteAdd.empty()) {
    if (d.warnN == calc::report::MAX_WARN) d.warnN--;
    for (int i = d.warnN; i > 0; i--) memcpy(d.warn[i], d.warn[i - 1], sizeof(d.warn[0]));
    cp(d.warn[0], sizeof(d.warn[0]), ("N1 " + noteAdd).c_str()); d.warnN++;
  }
  // u from the parts (also after a revision: wheel share and relative terms changed)
  for (int i = 0; i < d.plN; i++) {
    auto& p = d.pl[i]; if (!std::isfinite(p.cCorr) || !(p.froll > 0)) continue;
    const float mR = p.froll * d.rDrum, wr = d.wheelUsed ? d.uncWheel : 0, ar = p.uA / mR;
    if (!std::isfinite(ar)) continue;   // no u_A/M (tools/state_to_run.py): the stand's own u stays
    const float ui = std::isnan(p.uIdleRel) ? 0 : p.uIdleRel, uj = std::isnan(p.uInertRel) ? 0 : p.uInertRel;
    const float rm = std::isnan(d.uncRemount) ? 0 : d.uncRemount;
    const float rd = std::isnan(d.uncDriftFrac) || std::isnan(p.kDrift) ? 0 : d.uncDriftFrac * std::fabs(p.kDrift - 1.0f);
    const float rel = std::sqrt(ar * ar + d.uncK * d.uncK + d.uncArm * d.uncArm + d.uncN * d.uncN + d.uncP * d.uncP
                              + d.uncBearing * d.uncBearing + ui * ui + wr * wr + uj * uj + rm * rm + rd * rd);
    p.u = p.cCorr * rel;
    p.nuEff = calc::nuEff(rel, ar, p.dof, rm, UNC_REMOUNT_DOF);
  }
  if (!modelOut.empty()) {
    FILE* f = fopen(modelOut.c_str(), "w");
    if (!f || !d.wheelUsed) { fprintf(stderr, "--model-out: %s\n", f ? "no wheel model in the run" : "cannot write"); if (f) fclose(f); return 1; }
    fprintf(f, "%.6f %.9f %.4f %.5f %.2f\n", d.a1, d.b1, d.uWheel, d.jWheel, d.barCold);
    fclose(f);
  }
  if (!revOut.empty() && !revNote.empty()) {
    FILE* r = fopen(revOut.c_str(), "w");
    if (!r) { perror(revOut.c_str()); return 1; }
    fprintf(r, "# Revision of run %s\n\n%s.\n\n%s\n\n", d.id, revNote.substr(3).c_str(), revWhy.c_str());
    fprintf(r, "## Result per plateau\nu(Crr) with k = 1%s.\n\n", uniform ? "; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite" : "");
    if (uniform) fprintf(r, "| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |\n|---|---|---|---|---|---|---|---|---|---|---|---|---|\n");
    else fprintf(r, "| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |\n|---|---|---|---|---|---|---|---|---|---|\n");
    for (int i = 0; i < d.plN; i++) {
      const auto& p = d.pl[i];
      if (!std::isfinite(p.cCorr)) { fprintf(r, "| %.1f | %u/%u | — | — | — | — | — | ± — | %u | — %% |\n", p.vNom, p.n, p.all, p.dof); continue; }
      char sd[16]; if (std::isnan(p.sd)) snprintf(sd, sizeof(sd), "—"); else snprintf(sd, sizeof(sd), "%.4f", p.sd);
      if (uniform) {
        const float k = std::isnan(p.kDrift) ? 1.0f : p.kDrift;
        char ks[16], nus[16]; snprintf(ks, sizeof(ks), std::isnan(p.kDrift) ? "—" : "%.4f", p.kDrift);
        snprintf(nus, sizeof(nus), std::isnan(p.nuEff) ? "—" : (p.nuEff > 9999 ? ">9999" : "%.0f"), p.nuEff);
        fprintf(r, "| %.1f | %u/%u | %.4f | %s | %.3f | %.5f | %.5f | ± %.5f | %u | %.2f %% | %s | %.5f | %s |\n", p.vNom, p.n, p.all, p.m,
                sd, p.froll / k, p.cRaw, p.cCorr / k, p.u / k, p.dof, p.uA / (p.froll * d.rDrum) * 100, ks, p.cCorr, nus);
      } else
      fprintf(r, "| %.1f | %u/%u | %.4f | %s | %.3f | %.5f | %.5f | ± %.5f | %u | %.2f %% |\n", p.vNom, p.n, p.all, p.m,
              sd, p.froll, p.cRaw, p.cCorr, p.u, p.dof, p.uA / (p.froll * d.rDrum) * 100);
    }
    fclose(r);
  }
  snprintf(d.url, sizeof(d.url), "https://vmrr.de/logs/%s", d.id);
  // Paths on the card: the directory of the raw file (runs before 2026-11-28 are named by time, not id).
  std::string sdDir = std::string("/vmrr/") + d.id;
  { const std::string r = d.fileRaw; const auto k = r.rfind('/'); if (k != std::string::npos && k > 0) sdDir = r.substr(0, k); }
  snprintf(d.fileMd, sizeof(d.fileMd), "%s/protocol.md", sdDir.c_str());
  snprintf(d.fileCsv, sizeof(d.fileCsv), "%s/points.csv", sdDir.c_str());

  for (const auto& pf : photoFiles) {
    if (d.photoN == calc::report::MAX_PHOTO) break;
    std::ifstream in(pf, std::ios::binary);
    if (!in) { fprintf(stderr, "no photo %s\n", pf.c_str()); return 1; }
    photoData.emplace_back((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  }
  for (const auto& pd : photoData) { d.photo[d.photoN].jpg = reinterpret_cast<const uint8_t*>(pd.data()); d.photo[d.photoN++].n = pd.size(); }
  cp(d.photoCaption, sizeof(d.photoCaption), photoCaption);

  FILE* f = fopen(out.c_str(), "wb");
  if (!f) { perror(out.c_str()); return 1; }
  const bool ok = calc::report::write(d, [](void* ctx, const char* p, size_t n) { return fwrite(p, 1, n, static_cast<FILE*>(ctx)) == n; }, f);
  fclose(f);
  printf("%s %s (%s)\n", ok ? "wrote" : "FAILED", out.c_str(), d.id);
  return ok ? 0 : 1;
}
