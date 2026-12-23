// protocol.md, points.csv and /vmrr/timing.md of the guided run (run_internal.h). Written by
// the main loop at the end of a run (run.cpp writeFiles), from the record handed in.
#include "run_internal.h"

#include "build_id.h"
#include "calib.h"
#include "revsrc.h"
#include "speed.h"
#include "storage.h"
#include "tirepressure.h"
#include "torque.h"
#include "vesc/vesc.h"
#include "wheel.h"
#include "calc/runtime.h"
#include "calc/timefmt.h"

namespace run {
namespace detail {

// ------------------------------------------------------------- Report
void pf(Print& o, float v, uint8_t d) { if (isnan(v)) o.print("—"); else o.print(v, d); }

// Stand build (2026-11-26): everything about the mechanics and electronics that may change
// with a rebuild, so that a protocol can still be placed later. Settings with their value,
// constants with the firmware commit that carries them, and the builder's free text.
void writeBuild(Print& o, const Record& r) {
  const float u = settings::drumCircumferenceM();
  o.println("## Stand build");
  o.print("Stand revision: "); o.println(settings::standRev()[0] ? settings::standRev() : "not entered (Setup)");
  o.println();
  o.println("| Item | Value |"); o.println("|---|---|");
  o.print("| Firmware | commit " FW_COMMIT ", built " FW_BUILD " |\n");
  o.print("| Drum | circumference "); o.print(u, 4); o.print(" m, Ø "); o.print(u / PI * 1000.0f, 1); o.print(" mm, J "); o.print(settings::drumJKgm2(), 3);
  if (settings::drumJLearned()) { o.print(" kg·m² (learned in "); o.print(settings::drumJRuns()); o.println(" run-ups, drum and motor rotor) |"); }
  else o.println(" kg·m² (not learned on this drum yet: CELL_INERTIA_KGM2 of drum 1.x) |");
  o.print("| Drum marks | "); o.print(speed::marksPerRev()); o.print(settings::drumMarks() ? " per revolution (learned from the motor), " : " per revolution (start value, not learned on this drum), "); o.print(speed::pulsesPerRev()); o.print(" seen, revolution from ");
  o.print(speed::revSource() == speed::REV_PATTERN ? "intermediate magnet" : "every n-th edge");
  o.print(", echo filter "); o.print(MARK_ECHO_PCT); o.println(" % |");
  o.print("| Test-wheel pulses | "); o.print(WHEEL_MARKS_PER_REV); o.print(" per revolution, echo filter "); o.print(WHEEL_ECHO_PCT); o.println(" % |");
  o.print("| Load cell | "); o.print(LOADCELL_TYPE); o.print(", capacity "); o.print(LOADCELL_CAPACITY_N, 2); o.print(" N; "); o.print(LOADCELL_AMP); o.print(", nominal ");
  o.print(HX711_RATE_SPS); o.print(" SPS, measured ");
  { const uint32_t ms = r.endMs - r.startMs, n = r.readsEnd - r.readsStart;
    if (r.endMs > r.startMs && ms > 0) { o.print(n * 1000.0f / ms, 1); o.print(" values/s over the run"); } else o.print("—"); }
  // Per point (calc/ratewatch.h, W30): the lowest rate, the points below the limit, the longest loop round.
  if (r.rate.n) {
    const float ref = calc::rateRef(settings::calRecord().spsMeas, HX711_RATE_SPS);
    o.print(", lowest point "); o.print(r.rate.spsMin, 1); o.print(" values/s ("); o.print(r.rate.lowN); o.print(" of "); o.print(r.rate.n);
    o.print(" points below "); o.print(calc::rateMin(ref, HX711_RATE_MIN_REL), 1); o.print("), longest loop round in a point "); o.print(r.rate.loopMaxMs);
    o.print(" ms ("); o.print(r.rate.loopSect ? r.rate.loopSect : "-"); o.print(")");
  }
  o.println(" |");
  o.print("| Cell arm | "); o.print(settings::torqueArmM() * 1000.0f, 1); o.println(" mm |");
  o.print("| Wheel-load lever | empty (wheel, arm, fork at the axle) "); o.print(settings::loadEmptyKg(), 2); o.print(" kg, sliding weight "); o.print(settings::loadWeightKg(), 2);
  o.print(" kg, pivot to axle "); o.print(settings::loadArmM() * 1000.0f, 1); o.print(" mm, weight at "); if (r.meta.posMm) { o.print(r.meta.posMm); o.print(" mm"); } else o.print("—"); o.println(" |");
  o.print("| Motor | "); o.print(MOTOR_POLE_PAIRS); o.print(" pole pairs, kt "); o.print(MOTOR_KT_NM_PER_A, 3); o.print(" Nm/A (from the flux linkage), controller FW ");
  o.print(vesc::fwMajor()); o.print("."); o.print(vesc::fwMinor()); o.print(", relay brake "); o.print(RELAY_BRAKE_WIRED ? "wired" : "not wired"); o.println(" |");
  o.println();
}

void writeMd(Print& o, const Record& r) {
  char t[24];
  o.print("# Measurement run "); o.println(r.id);
  o.println();
  o.print("Tire: "); o.print(r.meta.tire); o.print(" · ETRTO: "); o.print(r.meta.etrto[0] ? r.meta.etrto : "—");
  o.print(" · Tube: "); o.print(r.meta.tube[0] ? r.meta.tube : "—"); o.print(" · Rim: "); o.print(r.meta.rim[0] ? r.meta.rim : "—");
  o.print(" · Hub: "); o.print(r.meta.hub[0] ? r.meta.hub : "—");
  { profiles::Hub h;
    if (profiles::hub(r.meta.hub, h)) {
      o.print(" ("); o.print(h.spokes); o.print(" spokes, "); o.print(h.axle); o.print(", brake "); o.print(h.brake);
      o.print(h.drive == 1 ? ", drive wheel" : h.drive == 0 ? ", no drive" : ""); if (h.colour.length()) { o.print(", "); o.print(h.colour); }
      o.print(")"); } }
  { profiles::Attr a;
    // Details only: the names are already in the line above (2026-11-26: printed twice).
    if (profiles::attr(profiles::TUBE, r.meta.tube, a) && a.a[2].length()) { o.print(" · tube material "); o.print(a.a[2]); }
    if (profiles::attr(profiles::RIM, r.meta.rim, a)) { o.print(" · rim inner width "); o.print(a.a[2]); o.print(" mm, BSD "); o.print(a.a[3]); o.print(" mm"); } }
  o.print(" · Wheel mass "); pf(o, settings::wheelMassKg() * 1000.0f, 0); o.print(" g · J_wheel ");
  if (wheel::jWheelMeasured()) { pf(o, settings::wheelJKgm2(), 4); o.print(" kg·m² ("); o.print(r.meta.jSrc[0] ? r.meta.jSrc : "measured"); o.print(")"); } else o.print("estimated");
  o.print(" · Pressure cold: "); pf(o, r.meta.bar, 2); o.print(" bar · after warm-up: "); pf(o, r.barWarm, 2); o.print(" bar");
  o.print(" · Wheel load: "); pf(o, r.meta.loadKg, 1);
  o.print(" kg ("); pf(o, r.loadN, 1); o.print(" N)");
  if (!isnan(r.meta.load0Kg) && !isnan(r.meta.wheelKg)) {
    char t[24]; const uint32_t e = settings::loadNoWheelEpoch(); fmtTime(e == UINT32_MAX ? 0 : e, t, sizeof(t), false);
    o.print(" = "); pf(o, r.meta.load0Kg, 2); o.print(" kg without wheel, measured "); o.print(t);
    o.print(" + wheel "); pf(o, r.meta.wheelKg, 3);
    o.print(r.meta.massEntered ? " kg, entered in step 1" : r.profile == profiles::UNKNOWN ? " kg, unknown wheel (UNKNOWN_WHEEL_KG)" : " kg, weighed");
  } else o.print(", entered");
  if (r.meta.posMm) { o.print(" · sliding weight at "); o.print(r.meta.posMm); o.print(" mm"); }
  o.println("  ");
  if (r.meta.tireNote[0]) { o.print("Tire note: "); o.print(r.meta.tireNote); o.println("  "); }
  o.print("AirSpy temperature start: "); pf(o, r.meta.tempC, 1); o.print(" °C · end: "); pf(o, r.meta.tempEndC, 1);
  o.print(" °C · after warm-up: "); pf(o, r.tTireWarm, 1); o.print(" °C · start ");
  fmtTime(r.meta.epoch, t, sizeof(t), true); o.print(t); o.print(" · end ");
  fmtTime(r.meta.epoch && r.endMs ? r.meta.epoch + (r.endMs - r.meta.epochMs) / 1000 : epochNow(r), t, sizeof(t), true); o.print(t);
  o.print(" · duration "); o.print((r.endMs - r.startMs) / MS_PER_MIN); o.print(" min · firmware " FW_BUILD);
  o.print(" · controller FW "); o.print(vesc::fwMajor()); o.print("."); o.print(vesc::fwMinor());
  o.print(" · speed source "); o.println(revsrc::sourceName());
  o.print("Tire state: "); o.print(r.meta.tireNew == 1 ? "new" : r.meta.tireNew == 0 ? "already ridden" : "not stated");
  o.print(" · thickness "); if (isnan(r.meta.treadMm)) o.print("not measured"); else { pf(o, r.meta.treadMm, 2); o.print(" mm"); } o.println("  ");
  if (r.meta.note[0]) { o.print("Note: "); o.println(r.meta.note); }
  if (r.series) {
    o.print("Pressure series "); o.print(r.seriesId); o.print(": pressure "); o.print(r.seriesK + 1);
    o.println(" (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared;"
              " warm-up, measurement and zero check are this pressure's own. \"Pressure cold\" is the pressure set before this warm-up.  ");
    if (!isnan(r.endBar)) {
      o.print("Automatic series to "); o.print(r.endBar, 2); o.print(" bar, step "); o.print(r.stepBar, 2); o.print(" bar, window ±"); o.print(r.winBar, 2);
      o.print(" bar. This pressure: "); o.print(r.byServo ? "let out by the valve servo at " : "set by hand");
      if (r.byServo) {
        o.print(BLEED_KMH, 1); o.print(" km/h, nominal "); pf(o, r.nomBar, 2); o.print(" bar, wheel not lifted");
        // dose model (calc/bleed.h): litres and cm³ only here, at the output
        o.print(", air volume "); if (isnan(r.blVolM3)) o.print("unknown"); else { pf(o, r.blVolM3 * 1e3f, 2); o.print(" l"); }
        o.print(", valve "); if (isnan(r.blCM3)) o.print("not learned"); else { pf(o, r.blCM3 * 1e6f, 3); o.print(" cm³ per turn"); }
      }
      o.println(". Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  "); } }
  o.print("Raw data: "); o.println(r.rawFile[0] ? r.rawFile : "none (no SD card ready)");
  if (r.rawFile[0]) { o.print("Raw data dropped: "); o.print(r.rawDropEnd >= r.rawDropStart ? r.rawDropEnd - r.rawDropStart : r.rawDropEnd); o.println(" bytes (W31)  "); }
  o.print("Online: " REPORT_URL_BASE); o.print(r.id); o.println("  ");
  if (r.abortWhy[0]) { o.println(); o.print("**ABORTED: "); o.print(r.abortWhy); o.println("**"); }
  o.println();
  writeBuild(o, r);
  o.println("## Checks");
  o.println("| Check | Result | Value |"); o.println("|---|---|---|");
  for (uint8_t i = 0; i < r.checkN; i++) {
    const Check& c = r.checks[i];
    o.print("| "); o.print(c.name); o.print(" | "); o.print(c.res == 2 ? "recorded" : c.res > 0 ? "ok" : c.res == 0 ? "due, done" : "MISSING");
    o.print(" | "); o.print(c.val); o.println(" |");
  }
  o.print("| Zeroing, wheel lifted | ok | tare "); if (r.tareTaken) o.print(r.tareRaw); else o.print("—");
  o.print(" counts · peak-to-peak "); o.print(r.tarePp); o.print(" counts ("); pf(o, countsToFrollN(r.tarePp), 4); o.print(" N) · noise σ = "); pf(o, countsToFrollN(r.tareSigma), 4); o.print(" N on F_roll ("); pf(o, r.tareSigma, 0); o.println(" counts) |");
  { const float q = r.stRatio;
    o.print("| End-stop test, spin-ups | "); o.print(isnan(q) ? "not judged" : q < STOPTEST_RATIO_MIN ? "LOW" : "ok"); o.print(" | ");
    if (!isnan(q)) { o.print("cell/motor at least "); pf(o, q, 2); o.print(" (limit "); o.print(STOPTEST_RATIO_MIN, 2); o.print("), cell up to "); o.print(r.stPeakPct, 0); o.print(" % FS"); }
    o.println(" |"); }
  o.print("| Zero point after the run | "); o.print(isnan(r.zeroEndN) ? "not checked" : (fabsf(r.zeroEndN) <= RUN_ZERO_LIMIT_N ? "ok" : "DRIFT (W14)"));
  o.print(" | "); if (!isnan(r.zeroEndN)) { pf(o, r.zeroEndN, 3); o.print(" N on F_roll"); } o.println(" |");
  o.println();
  o.println("## Calibration state");
  o.println("| Quantity | Value | Origin |"); o.println("|---|---|---|");
  o.print("| U drum | "); o.print(settings::drumCircumferenceM(), 4); o.println(" m | settings |");
  o.print("| L cell arm | "); o.print(settings::torqueArmM(), 4); o.print(" m | settings, at calibration "); pf(o, settings::armAtCalM(), 4); o.println(" m |");
  { char ct[24]; fmtTime(settings::calibEpoch(), ct, sizeof(ct), true);
    o.print("| N_per_count | "); o.print(settings::loadcellNPerCount(), 8); o.print(" N/count | ");
    o.print("calibration of "); o.print(settings::calibEpoch() ? ct : "unknown date");
    o.println(" |"); }
  calib::describe(o);
  o.print("| J drum | "); o.print(settings::drumJKgm2(), 3); o.print(" kg·m² ± "); o.print(UNC_J_REL * 100, 1);
  o.println(settings::drumJLearned() ? " % | learned in the run-ups; inertia correction per point |" : " % | CELL_INERTIA_KGM2 (drum 1.x), not learned on this drum; inertia correction per point |");
  o.print("| Tare | "); o.print(torque::tareOffset()); o.print(" counts | "); o.print(r.tareTaken ? "step 4 of this run" : "taken before the run (W20)"); o.println(" |");
  o.print("| A0 / B0 | "); pf(o, r.a0, 5); o.print(" Nm / "); pf(o, r.b0, 7); o.print(" | ");
  o.print(r.baseTaken ? "adopted (W02)" : "pre-run of this run");
  if (!isnan(r.a0Old)) { o.print(", before "); pf(o, r.a0Old, 5); o.print(" / "); pf(o, r.b0Old, 7); } o.println(" |");
  o.print("| A1 / B1 / J_wheel | ");
  if (r.wheelUsed) { o.print(settings::wheelA1(), 5); o.print(" / "); o.print(settings::wheelB1(), 8); o.print(" / "); pf(o, wheel::jWheelKgm2(), 4);
    { char org[140]; originText(settings::wheelOrigin(), org, sizeof(org));
      o.print(r.wheelFresh ? " kg·m² | pre-run of this run (wheel spin-down), J " : " kg·m² | stored, same wheel ("); if (!r.wheelFresh) { o.print(org); o.print("), J "); } } if (wheel::jWheelMeasured()) { o.print("measured ("); o.print(r.meta.jSrc[0] ? r.meta.jSrc : "bifilar"); o.print(")"); } else o.print("ESTIMATED (WHEEL_J_FACTOR)"); o.println(" |"); }
  else o.println("— | not applied |");
  if (r.wheelFresh && r.prevSame && !isnan(r.a1Old)) { char org[140]; originText(r.woOld, org, sizeof(org));
    o.print("| A1 / B1 before | "); o.print(r.a1Old, 5); o.print(" / "); o.print(r.b1Old, 8); o.print(" | "); o.print(org);
    o.println(r.prevSame ? ", same wheel |" : ", other set-up |"); }
  o.print("| Wheel circumference | "); pf(o, settings::wheelCircM(), 4); o.println(" m | speed ratio |");
  o.print("| Type B relative | k "); o.print(UNC_K_REL, 4); o.print(" · L "); o.print(UNC_ARM_REL, 4); o.print(" · N "); o.print(UNC_N_REL, 4);
  o.print(" · p "); o.print(UNC_P_REL, 4); o.print(" · bearing "); o.print(UNC_BEARING_REL, 4); o.print(" · wheel ");
  o.print(r.wheelUsed ? (wheel::jWheelMeasured() ? UNC_WHEEL_REL : UNC_WHEEL_EST_REL) : 0.0f, 4);
  o.print(" · remount "); o.print(UNC_REMOUNT_REL, 4); o.print(" · drift "); o.print(UNC_DRIFT_FRAC, 2); o.println("·|k−1| | config.h |");
  o.println();
  if (r.preN) {
    o.println("## Idle loss pre-run");
    o.println("| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |"); o.println("|---|---|---|---|---|");
    for (uint8_t i = 0; i < r.preN; i++) { const Point& p = r.pre[i]; o.print("| "); pf(o, p.v, 1); o.print(" | "); pf(o, p.m, 4); o.print(" | "); pf(o, p.mRaw, 4);
      o.print(" | "); pf(o, p.mInert, 4); o.print(" | "); pf(o, p.sd, 4); o.println(" |"); }
    o.println();
  }
  if (r.warmN) {
    o.print("## Warm-up "); o.print(r.anchorKmh, 1); o.println(" km/h");
    o.println("| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |"); o.println("|---|---|---|---|---|---|");
    for (uint8_t i = 0; i < r.warmN; i++) { const Warm& w = r.warm[i]; o.print("| "); pf(o, w.min, 1); o.print(" | "); pf(o, w.m, 4); o.print(" | "); pf(o, w.p, 1);
      o.print(" | "); pf(o, w.crr, 5); o.print(" | "); pf(o, w.bar, 2); o.print(" | "); pf(o, w.tTire, 1); o.println(" |"); }
    const uint8_t sn = warmStableN(r);
    if (r.warmN > sn) { const Warm& a = r.warm[r.warmN - 1 - sn]; const Warm& b = r.warm[r.warmN - 1];
      o.println(); o.print("Change in the last "); pf(o, b.min - a.min, 1); o.print(" min: "); pf(o, (b.p / a.p - 1.0f) * 100.0f, 1); o.println(" %"); }
    if (r.warmSettledMin > 0.0f) {
      o.println(); o.print("Ended after "); pf(o, r.warmSettledMin, 1); o.print(" min: settled (last ");
      o.print(sn); o.print(" values of M, every "); o.print(warmStepMs(r) / 1000); o.print(" s, within "); o.print(WARMUP_STABLE_NM, 3);
      o.print(" Nm, AirSpy temperature rise at most "); o.print(WARMUP_TTIRE_K_PER_MIN, 1); o.println(" K/min).");
    }
    o.println();
  }
  if (r.measN || r.anchorPreN) {
    o.println("## Measurement points");
    o.println("Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.");
    o.println();
    o.println("| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |");
    o.println("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|");
    auto row = [&](const char* kind, const Point& p) {
      o.print("| "); o.print(kind); o.print(" | "); pf(o, p.v, 2); o.print(" | "); o.print(p.k + 1); o.print(" | "); pf(o, p.m, 4); o.print(" | "); pf(o, p.mRaw, 4);
      o.print(" | "); pf(o, p.mInert, 4); o.print(" | "); pf(o, p.dvdtNet, 3); o.print(" | "); pf(o, p.sd, 4); o.print(" | "); pf(o, p.ripple, 3);
      o.print(" | "); pf(o, p.imot, 2); o.print(" | "); pf(o, p.vin, 1); o.print(" | "); pf(o, p.bar, 2); o.print(" | "); pf(o, p.tTire, 1);
      o.print(" | "); o.print(p.ok ? "yes" : "no"); o.println(" |"); };
    for (uint8_t i = 0; i < r.anchorPreN; i++) row("Reference before", r.anchorPre[i]);
    for (uint8_t i = 0; i < r.measN; i++) row("Plateau", r.meas[i]);
    for (uint8_t i = 0; i < r.midN; i++) row("Reference between", r.mid[i]);
    for (uint8_t i = 0; i < r.anchorN; i++) row("Reference after", r.anchor[i]);
    o.println();
    o.println("## Result per plateau");
    o.println("u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one stand revision), forces above the largest calibration load (calibration book). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).");
    o.println();
    o.println("| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |"); o.println("|---|---|---|---|---|---|---|---|---|---|---|---|---|");
    for (uint8_t i = 0; i < r.plateauN; i++) { const PlStat s = plateauStat(r, i);
      o.print("| "); o.print(r.plateaus[i], 1); o.print(" | "); o.print(s.n); o.print("/"); o.print(s.all); o.print(" | "); pf(o, s.m, 4); o.print(" | "); pf(o, s.sd, 4);
      o.print(" | "); pf(o, s.froll, 3); o.print(" | "); pf(o, s.cRaw, 5); o.print(" | "); pf(o, s.cCorr, 5); o.print(" | ± "); pf(o, s.u, 5);
      o.print(" | "); o.print(s.dof); o.print(" | "); pf(o, isnan(s.uA) || isnan(s.m) ? NAN : s.uA / (s.m - lossNm(r, s.v)) * 100.0f, 2); o.print(" % | ");
      pf(o, s.kDrift, 4); o.print(" | "); pf(o, s.cNorm, 5); o.print(" | "); pf(o, s.nuEff, 0); o.println(" |"); }
    o.println();
  }
  if (r.anchorPreN || r.anchorN || refOnly(r)) {
    o.print("## Anchor "); o.print(r.anchorKmh, 1); o.println(" km/h");
    float d; bool have; anchorDrift(r, d, have);
    if (have) { o.print("ΔM "); pf(o, d, 4); o.print(" Nm · ΔCrr "); pf(o, crrRaw(r, d), 5); o.print(" · "); pf(o, fabsf(d) / rDrum(), 3);
      o.print(" N on F_roll (limit "); o.print(RUN_ANCHOR_WARN_N, 2); o.println(refOnly(r) ? " N), last minus first third of the block" : " N), after minus before"); }
    else o.println("no valid comparison (reference before or after missing)");
    { calc::RefSample rs[SEQ_MAX + 2]; const int nr = refSamples(r, rs, SEQ_MAX + 2);
      if (nr >= 2) { o.println(); o.println("| t s | F_roll N | k |"); o.println("|---|---|---|");
        for (int i = 0; i < nr; i++) { o.print("| "); o.print(rs[i].tS, 0); o.print(" | "); pf(o, rs[i].fN, 3); o.print(" | "); pf(o, calc::driftFactor(rs, nr, rs[i].tS), 4); o.println(" |"); } } }
    o.println();
  }
  o.println("## Idle loss pre/post");
  if (r.postN) {
    o.print("Mean of "); o.print(RUN_BASELINE_POINTS); o.println(" points per speed; spread = max − min within pre and post.");
    if (r.baseTaken) o.println("Pre-run skipped: \"pre\" is the stored idle-loss model at the plateau speed.");
    o.println(); o.println("| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |"); o.println("|---|---|---|---|---|---|");
    for (uint8_t k = 0; k < r.plateauN; k++) { const Drift d = drift(r, k); o.print("| "); pf(o, r.plateaus[k], 1); o.print(" | "); pf(o, d.pre, 4); o.print(" | "); pf(o, d.preSpread, 4);
      o.print(" | "); pf(o, d.post, 4); o.print(" | "); pf(o, d.postSpread, 4); o.print(" | "); pf(o, isnan(d.n) ? NAN : fabsf(d.n), 3); o.println(" |"); }
  } else o.println("Post-run not driven (W05).");
  o.println();
  o.println("## Warnings");
  if (!r.warnN) o.println("none");
  for (uint8_t i = 0; i < r.warnN; i++) { o.print("- "); o.println(r.warn[i]); }
  o.println();
  o.println("## Raw data");
  o.print(r.fileCsv); o.println(" · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok");
}

void csvPoint(Print& o, const Record& r, const char* kind, const Point& p) {
  o.print(kind); o.print(','); o.print(p.plateau); o.print(','); o.print(p.k); o.print(',');
  o.print((p.tMs - r.startMs) / 1000); o.print(',');
  pf(o, p.v, 2); o.print(','); pf(o, p.vSd, 3); o.print(','); pf(o, p.m, 5); o.print(','); pf(o, p.mRaw, 5); o.print(',');
  pf(o, p.mInert, 5); o.print(','); pf(o, p.sd, 5); o.print(','); pf(o, p.ripple, 4); o.print(','); pf(o, p.dvdtNet, 4); o.print(',');
  pf(o, p.imot, 2); o.print(','); pf(o, p.vin, 2); o.print(','); pf(o, p.tfet, 1); o.print(','); pf(o, p.tmot, 1); o.print(',');
  pf(o, p.bar, 2); o.print(','); pf(o, p.tTire, 1); o.print(','); o.print(p.revs); o.print(','); o.print(p.realRevs ? 1 : 0); o.print(','); o.println(p.ok ? 1 : 0);
}
void writeCsv(Print& o, const Record& r) {
  o.print("# Measurement run "); o.print(r.id); o.print("  U="); o.print(settings::drumCircumferenceM(), 4);
  o.print(" r="); o.print(rDrum(), 4); o.print(" L="); o.print(settings::torqueArmM(), 4);
  o.print(" N_per_count="); o.print(settings::loadcellNPerCount(), 8); o.print(" load_N="); pf(o, r.loadN, 1);
  o.print(" tire_new="); o.print(r.meta.tireNew); o.print(" tire_thickness_mm="); pf(o, r.meta.treadMm, 2);   // 2026-11-26
  o.print(" tare_counts="); o.print(torque::tareOffset());
  o.print(" A0="); pf(o, r.a0, 5); o.print(" B0="); pf(o, r.b0, 7);
  if (r.wheelUsed) { o.print(" A1="); o.print(settings::wheelA1(), 6); o.print(" B1="); o.print(settings::wheelB1(), 9);
    o.print(" U_wheel="); o.print(settings::wheelCircM(), 4); o.print(" J_wheel="); o.print(wheel::jWheelKgm2(), 5);
    o.print(" J_wheel_src="); o.print(wheel::jWheelMeasured() ? "meas" : "est"); }
  o.print(" J_drum="); o.print(settings::drumJKgm2(), 3); o.print(" J_drum_runs="); o.print(settings::drumJRuns());
  o.print(" unc_k="); o.print(UNC_K_REL, 4); o.print(" unc_arm="); o.print(UNC_ARM_REL, 4); o.print(" unc_n="); o.print(UNC_N_REL, 4);
  o.print(" unc_p="); o.print(UNC_P_REL, 4); o.print(" unc_bearing="); o.print(UNC_BEARING_REL, 4);
  o.print(" unc_rad="); o.print(r.wheelUsed ? (wheel::jWheelMeasured() ? UNC_WHEEL_REL : UNC_WHEEL_EST_REL) : 0.0f, 4);
  o.print(" unc_j="); o.print(UNC_J_REL, 3); o.print(" unc_remount="); o.print(UNC_REMOUNT_REL, 4); o.print(" unc_drift_frac="); o.print(UNC_DRIFT_FRAC, 2); o.print(" drift_limit_N="); o.print(RUN_DRIFT_LIMIT_N, 3);
  o.print(" source="); o.println(revsrc::sourceName());
  o.println("kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok");
  for (uint8_t i = 0; i < r.preN; i++)    csvPoint(o, r, "baseline_pre", r.pre[i]);
  for (uint8_t i = 0; i < r.warmN; i++) { const Warm& w = r.warm[i];
    o.print("warmup,0,"); pf(o, w.min, 1); o.print(','); o.print(lroundf(w.min * 60.0f)); o.print(','); o.print(r.anchorKmh, 2);
    o.print(",,"); pf(o, w.m, 5); o.print(",,,,,,,,,,"); pf(o, w.bar, 2); o.print(','); pf(o, w.tTire, 1); o.println(",,,1"); }
  for (uint8_t i = 0; i < r.anchorPreN; i++) csvPoint(o, r, "anchor_pre", r.anchorPre[i]);
  for (uint8_t i = 0; i < r.measN; i++)   csvPoint(o, r, "measure", r.meas[i]);
  for (uint8_t i = 0; i < r.midN; i++)    csvPoint(o, r, "anchor_mid", r.mid[i]);
  for (uint8_t i = 0; i < r.anchorN; i++) csvPoint(o, r, "anchor_post", r.anchor[i]);
  for (uint8_t i = 0; i < r.postN; i++)   csvPoint(o, r, "baseline_post", r.post[i]);
}

// /vmrr/timing.md: copy of the learned machine times (read only, the flash holds them).
void writeTimingMd(fs::FS& f) {
  char p[48]; snprintf(p, sizeof(p), "%s/timing.md", storage::ROOT_DIR);
  File o = f.open(p, "w");
  if (!o) return;
  const calc::Timing& t = settings::timing();
  const calc::TimeModel m = calc::timeModel(t, settings::timingStart(), RT_SAME_KMH);
  char ts[24] = "unknown"; if (t.epoch) calc::fmtTime(t.epoch, ts, sizeof(ts), true);
  o.println("# Run timing");
  o.println();
  o.println("Machine times of the guided run as the stand has learned them (firmware calc/runtime.h):");
  o.println("per key the means of the last three completed runs, the estimate is their mean; before");
  o.println("the first run the start value from config.h (RT_*). A plateau change takes settle +");
  o.println("rate * |dv|, a point POINT / v. Read only: the stand keeps these in its flash and rewrites");
  o.println("this file at the end of every run.");
  o.println();
  o.printf("Updated: %s\n\n", ts);
  o.println("| Key | Unit | Estimate | Last runs, newest first | Start value |");
  o.println("|---|---|---|---|---|");
  for (uint8_t k = 0; k < calc::TK_N; k++) {
    char last[48] = "—"; size_t n = 0;
    for (uint8_t i = 0; i < t.w[k].n && n < sizeof(last) - 12; i++) n += snprintf(last + n, sizeof(last) - n, "%s%.2f", i ? " · " : "", t.w[k].v[i]);
    o.printf("| %s | %s | %.2f | %s | %.2f |\n", calc::timeKeyName(k), calc::timeKeyUnit(k), m.s[k], last, settings::timingStart()[k]);
  }
  o.close();
}

// completed: the run ended with its report page (not aborted).

}  // namespace detail
}  // namespace run
