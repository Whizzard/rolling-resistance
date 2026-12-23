// /api/run and the run part of /api/status (run_internal.h). Both run in the web task on core 0
// and read the record under the lock (run_internal.h Lock).
#include "lift.h"
#include "run_internal.h"

#include "bleeder.h"
#include "live.h"
#include "speedctl.h"
#include "state.h"
#include "storage.h"
#include "tirepressure.h"
#include "torque.h"
#include "wheel.h"
#include "calc/json.h"
#include "calc/runtime.h"

namespace run {
namespace detail {
size_t jnum(char* b, size_t n, float v, uint8_t d) { return !isfinite(v) ? snprintf(b, n, "null") : snprintf(b, n, "%.*f", d, v); }
size_t jstr(char* b, size_t n, const char* s) { return calc::jsonStr(b, n, s); }   // " and \ escaped
#define J(...) do { if (p < len) p += snprintf(buf + p, len - p, __VA_ARGS__); } while (0)
#define JN(v, d) do { if (p < len) p += jnum(buf + p, len - p, (v), (d)); } while (0)
#define JS(s) do { if (p < len) p += jstr(buf + p, len - p, (s)); } while (0)
// Remaining machine time of the run, seconds (calc/runtime.h); NAN outside a run. Waiting for
// buttons is not counted. Stages: zero, idle-loss + wheel model, warm-up, plateaus, reference
// after, stop, post-run; the current stage counts with what is left of it, the later ones whole.
float etaS() {
  if (g_step == S_OFF || g_step == S_REPORT || g_step == S_ABORT) return NAN;
  const calc::TimeModel m = calc::timeModel(settings::timing(), settings::timingStart(), RT_SAME_KMH);
  auto since = [](uint32_t ms) { return (millis() - ms) / 1000.0f; };
  auto left = [](float est, float el) { return est > el ? est - el : 0.0f; };
  const uint8_t ppB = RUN_BASELINE_POINTS, ppM = refOnly(g_r) ? RUN_REF_ONLY_POINTS : RUN_POINTS_PER_PLATEAU;
  const float last = g_r.plateauN ? g_r.plateaus[g_r.plateauN - 1] : 0.0f;
  const float lastSeq = g_r.seqN ? g_r.seq[g_r.seqN - 1] : g_r.anchorKmh;
  const float vNow = speedctl::kmh();
  const bool inSeq = state::seqLength() > 0 && (state::phase() == state::SPINUP || state::phase() == state::SETTLE || state::phase() == state::POINT);
  const float elPl = since(state::plateauChangeMs());
  enum { ST_TARE, ST_BASE, ST_WARM, ST_MEAS, ST_ANCHOR, ST_BLEED, ST_STOP, ST_POST, ST_N };
  float full[ST_N];
  full[ST_TARE]   = RUN_TARE_SETTLE_MS / 1000.0f + static_cast<float>(TARE_SAMPLES) / HX711_RATE_SPS;
  full[ST_BASE]   = g_r.baseTaken ? 0.0f : m.s[calc::TK_WIZUP] + calc::seqRemainS(m, WIZ_KMH, g_r.plateaus, g_r.plateauN, ppB, false, 0, NAN) + calc::stopS(m, last);
  // The first warm-up lasts at least WARMUP_MIN_MS (the learned value held series stages too until
  // 2026-12-12: 247 s estimated, 600 s run); a later stage of a series WARMUP_SERIES_MIN_MS. Before
  // the first warm-up the pre-bleed to the start pressure, if one is due.
  const float barNow = isnan(tirepressure::liveBar()) ? g_r.meta.bar : tirepressure::liveBar();
  const bool preDue = g_r.seriesK == 0 && g_step <= S_READY && bleedAuto() && !isnan(g_r.startBar) && barNow > g_r.startBar + g_r.winBar;
  full[ST_WARM]   = g_r.seriesK ? WARMUP_SERIES_MIN_MS / 1000.0f
                  : fmaxf(m.s[calc::TK_WARMUP], WARMUP_MIN_MS / 1000.0f) + (preDue ? BLEED_EST_S : 0.0f);
  full[ST_MEAS]   = calc::seqRemainS(m, g_r.anchorKmh, g_r.seq, g_r.seqN, ppM, true, 0, NAN);
  full[ST_ANCHOR] = refOnly(g_r) ? 0.0f : calc::transS(m, lastSeq, g_r.anchorKmh, true) + ppM * calc::pointS(m, g_r.anchorKmh);
  // Pressures still to come in an automatic series: change, settle, measure.
  full[ST_BLEED]  = !bleedPending() ? 0.0f : (calc::bleedStages(g_r.nomBar, g_r.endBar, g_r.stepBar, g_r.winBar) - 1)
                    * (BLEED_EST_S + WARMUP_SERIES_MIN_MS / 1000.0f + full[ST_MEAS] + full[ST_ANCHOR]);
  full[ST_STOP]   = calc::stopS(m, g_r.anchorKmh);
  full[ST_POST]   = RUN_ZERO_AVG_MS / 1000.0f + calc::seqRemainS(m, 0.0f, g_r.plateaus, g_r.plateauN, ppB, false, 0, NAN) + calc::stopS(m, last);
  int st; float cur;
  switch (g_step) {
    case S_META: case S_CHECKS: st = ST_TARE; cur = full[ST_TARE]; break;
    case S_TARE: st = ST_TARE; cur = g_sub == 0 ? full[ST_TARE] : (g_sub == 1 ? left(full[ST_TARE], since(g_subMs)) : 0.0f); break;
    case S_BASE: st = ST_BASE;
      if (g_r.stopped || g_sub <= 1) cur = full[ST_BASE];
      else if (g_sub == 2 && state::phase() == state::WIZ_SPINUP)
        cur = left(m.s[calc::TK_WIZUP], since(g_subMs)) + calc::seqRemainS(m, WIZ_KMH, g_r.plateaus, g_r.plateauN, ppB, false, 0, NAN) + calc::stopS(m, last);
      else if (g_sub == 2 && inSeq)
        cur = calc::seqRemainS(m, WIZ_KMH, g_r.plateaus, g_r.plateauN, ppB, false, state::plateauIndex(), elPl) + calc::stopS(m, last);
      else if (g_sub == 2) cur = calc::seqRemainS(m, WIZ_KMH, g_r.plateaus, g_r.plateauN, ppB, false, 0, NAN) + calc::stopS(m, last);
      else if (g_sub == 3) cur = calc::stopS(m, vNow);
      else cur = 0.0f;
      break;
    case S_WHEEL: case S_READY: st = ST_WARM; cur = full[ST_WARM]; break;
    case S_WARMUP: st = ST_WARM; cur = g_r.stopped ? full[ST_WARM] : left(full[ST_WARM], since(g_r.warmStartMs)); break;
    case S_PLATEAUS: st = ST_MEAS;
      cur = (g_r.stopped || !inSeq) ? full[ST_MEAS] : calc::seqRemainS(m, g_r.anchorKmh, g_r.seq, g_r.seqN, ppM, true, state::plateauIndex(), elPl); break;
    case S_ANCHOR: st = ST_ANCHOR; cur = (g_r.stopped || !inSeq) ? full[ST_ANCHOR] : left(full[ST_ANCHOR], elPl); break;
    case S_BLEED: st = ST_BLEED; cur = full[ST_BLEED]; break;
    case S_STOP: st = ST_STOP; cur = calc::stopS(m, vNow); break;
    case S_POST: st = ST_POST;
      if (g_r.stopped || g_sub == 0) cur = full[ST_POST];
      else if (g_sub == 1) cur = left(RUN_ZERO_AVG_MS / 1000.0f, since(g_subMs)) + calc::seqRemainS(m, 0.0f, g_r.plateaus, g_r.plateauN, ppB, false, 0, NAN) + calc::stopS(m, last);
      else if (g_sub == 2) cur = calc::seqRemainS(m, 0.0f, g_r.plateaus, g_r.plateauN, ppB, false, inSeq ? state::plateauIndex() : 0, inSeq ? elPl : NAN) + calc::stopS(m, last);
      else cur = calc::stopS(m, vNow);
      break;
    default: return NAN;
  }
  float sum = cur;
  for (int i = st + 1; i < ST_N; i++) sum += full[i];
  return sum;
}

// [v, k, M, sd, (Crr raw, Crr corr,) ok, M_inert, net dv/dt]
void jpoint(char* buf, size_t len, size_t& p, const Point& x, bool withCrr) {
  J("["); JN(x.v, 1); J(",%u,", x.k + 1); JN(x.m, 4); J(","); JN(x.sd, 4); J(",");
  if (withCrr) { JN(crrRaw(g_r, x.m), 5); J(","); JN(crrKor(g_r, x.v, x.m), 5); J(","); }
  J("%s,", x.ok ? "true" : "false"); JN(x.mInert, 4); J(","); JN(x.dvdtNet, 3);
  // Since 2026-11-30 (builder): power at the tire, pressure, valve, controller and motor
  // temperature per point, shown compactly in the run window. Indices 9..13.
  if (withCrr) { J(","); JN(crrKor(g_r, x.v, x.m) * g_r.loadN * x.v * KMH_TO_MS, 1); J(","); JN(x.bar, 2); J(","); JN(x.tTire, 1); J(","); JN(x.tfet, 0); J(","); JN(x.tmot, 0); }
  J("]");
}
// Progress where something is measured: fraction 0..1 (NAN = none) and one line of text with it.
float progress(char* ptxt, size_t n) {
  float prog = NAN;
  ptxt[0] = '\0';
  const bool seqStep = (g_step == S_BASE && g_sub == 2) || g_step == S_PLATEAUS || g_step == S_ANCHOR || (g_step == S_POST && g_sub == 2);
  if (g_step == S_TARE && g_sub == 1) {
    // The tare ends after TARE_SAMPLES values OR after TARE_TIMEOUT_MS; the bar follows
    // whichever comes first, otherwise it jumps from 25 % to done with a slow cell.
    const float byCount = static_cast<float>(torque::tareCount()) / TARE_SAMPLES, byTime = static_cast<float>(inSubMs()) / TARE_TIMEOUT_MS;
    prog = byCount > byTime ? byCount : byTime;
    snprintf(ptxt, n, "Zeroing: %u of %u values", torque::tareCount(), static_cast<unsigned>(TARE_SAMPLES)); }
  else if (g_step == S_POST && g_sub == 1) { prog = static_cast<float>(inSubMs()) / RUN_ZERO_AVG_MS; snprintf(ptxt, n, "Reading zero point, %lu s", static_cast<unsigned long>(RUN_ZERO_AVG_MS / 1000)); }
  else if (g_step == S_BASE && g_sub == 2 && state::wizardStep() < state::WS_COAST) { snprintf(ptxt, n, state::wizardStep() == state::WS_SPINUP ? "Drum running up to %.0f km/h with wheel" : "Lift wheel now (%.0f km/h)", WIZ_KMH); }
  else if (g_step == S_BLEED) {
    if (g_sub == 0) snprintf(ptxt, n, "Slowing down to %.0f km/h", BLEED_KMH);
    else if (g_sub == 1) { prog = static_cast<float>(inSubMs()) / settings::bleedWaitMs();
      snprintf(ptxt, n, "Waiting for the AirSpy, %lu s of at least %lu s", static_cast<unsigned long>(inSubMs() / 1000), static_cast<unsigned long>(settings::bleedWaitMs() / 1000)); }
    else snprintf(ptxt, n, "Letting air out: dose %u, one valve pass", g_dose.b.tries + 1);
  }
  else if (seqStep) {
    const uint8_t sn = state::seqLength(), pi = state::plateauIndex(), pp = state::pointsPerPlateau(), k = state::pointIndex();
    const state::Phase ph = state::phase();
    float within = 0.0f; const char* what = "";
    if (ph == state::SPINUP) { what = "spin-up"; within = 0.0f; }
    else if (ph == state::SETTLE) { what = "settling"; within = 0.5f * (static_cast<float>(state::settleElapsedMs()) / SETTLE_MS); if (within > 0.5f) within = 0.5f; }
    else if (ph == state::POINT) { what = "measuring"; within = 0.5f + 0.5f * ((k + static_cast<float>(state::revsInPoint()) / AVG_REVS_PER_POINT) / (pp ? pp : 1)); }
    if (sn) prog = (pi + within) / sn;
    const bool isRef = (g_step == S_PLATEAUS && pi < g_r.seqN && g_r.seqPl[pi] < 0) || g_step == S_ANCHOR;
    if (ph == state::POINT) snprintf(ptxt, n, "%s %s %.1f km/h: point %u of %u, revolution %u of %u", isRef ? "Reference" : (g_step == S_PLATEAUS ? "Plateau" : "Idle"), what, speedctl::targetKmh(), k + 1, pp, state::revsInPoint() + 1, static_cast<unsigned>(AVG_REVS_PER_POINT));
    else if (ph == state::SETTLE) snprintf(ptxt, n, "%s %.1f km/h: settling, %lu s of at least %lu s", isRef ? "Reference" : (g_step == S_PLATEAUS ? "Plateau" : "Idle"), speedctl::targetKmh(), static_cast<unsigned long>(state::settleElapsedMs() / 1000), static_cast<unsigned long>(SETTLE_MS / 1000));
    else { const bool down = speedctl::slowingDown() || speedctl::kmh() > speedctl::targetKmh() + SPEED_TOLERANCE_KMH;   // coming from above: braking
      snprintf(ptxt, n, "%s: %s to %.1f km/h (%u of %u)", g_step == S_PLATEAUS ? "Plateaus" : (g_step == S_ANCHOR ? "Reference" : "Idle"), down ? "slowing down" : "spin-up", speedctl::targetKmh(), pi + 1, sn); }
  }
  return isnan(prog) ? NAN : (prog < 0 ? 0 : (prog > 1 ? 1 : prog));
}
}  // namespace detail
using namespace detail;

// For the viewers (/api/status): where the run is, no buttons, no points.
void statusJson(char* buf, size_t len) {
  Lock l;
  size_t p = 0;
  char ptxt[PROG_TXT];
  const float prog = progress(ptxt, sizeof(ptxt)), e = etaS();
  J("{\"step\":%u,\"id\":", static_cast<unsigned>(g_step)); JS(id());
  J(",\"tire\":"); JS(g_step != S_OFF ? g_r.meta.tire : "");
  J(",\"stopped\":"); JS(g_r.stopped ? g_r.stopWhy : "");
  J(",\"eta\":"); JN(e, 0); J(",\"prog\":"); JN(prog, 3); J(",\"progTxt\":"); JS(ptxt);
  J(",\"subMs\":%lu,\"warmMs\":%lu}", static_cast<unsigned long>(inSubMs()), static_cast<unsigned long>(WARMUP_MS));
  if (p >= len) snprintf(buf, len, "null");
}

void json(char* buf, size_t len) {
  Lock l;
  size_t p = 0;
  // Buttons per step: ok = main button, alt = secondary button, redo = Again; "" = hidden.
  const char *ok = "", *alt = "", *redo = "", *title = "", *txt = "";
  const char* autoBtn = "";   // "Next pressure": the servo takes over again (pressureAuto, Ra)
  bool blipBtn = false;      // "Next pressure", drum standing: a short Bleed to try the valve (Vo)
  const char* act = "";   // what to do now, shown large right above the buttons
  // Wheel position the operator has to set or confirm now: "up" lift, "down" lower or resting,
  // "" nothing to do with the wheel. The UI shows it as a large arrow (builder 2026-11-28: the
  // hint to lift or lower was not clear enough).
  const char* wheelCue = "";
  switch (g_step) {
    case S_META:   title = "Create run"; ok = "Next";   // refused in onOk without a complete profile
      if (g_r.profile >= 0 || g_r.profile == profiles::UNKNOWN) { const String w = wheelMissing(); if (w.length()) { static char tm[120]; snprintf(tm, sizeof(tm), "Missing: %s", w.c_str()); txt = tm; } }
      break;
    case S_CHECKS: title = "System check";
      // Next always shown (builder 2026-11-29); with red it needs the Acknowledge tick in the UI,
      // which sends alt (W24 in the protocol).
      ok = "Next";
      txt = checksHard() ? "Fix what is marked red." : checksBlock() ? "Fix what is marked red, or acknowledge." : "";
      break;
    case S_TARE:   title = "Zeroing";
      if (g_sub == 0) { txt = "LIFT the wheel with the eccentric. Nudge the drum by hand and let it swing out: the rotor must fall freely into its detent position, otherwise the cogging torque ends up in the zero point."; wheelCue = "up"; ok = "Wheel free, drum still";
                        if (!isnan(torque::tareSigma())) alt = "Use stored"; }
      else if (g_sub == 1) { static char ttxt[40]; snprintf(ttxt, sizeof(ttxt), "Hands off. %u values.", static_cast<unsigned>(TARE_SAMPLES)); txt = ttxt; }
      break;
    case S_BASE:   title = "Idle-loss model";
      if (g_sub == 0) { ok = "Measure new";
        // Stored only within a series on the same wheel (same tire, tube, rim).
        const bool st = storedBaselineUsable() && storedWheelUsable();
        alt = st ? "Use stored" : "";
        static char t6[320];
        if (st) { char o[140]; profiles::Profile pp; profiles::get(g_r.profile, pp); originText(profileOrigin(pp), o, sizeof(o));
          snprintf(t6, sizeof(t6), "Spin up with the wheel resting, lift at %.0f km/h: idle loss and wheel model in one. Same wheel as the stored model (%s): stored allowed in a pressure series.", WIZ_KMH, o); }
        else snprintf(t6, sizeof(t6), "Spin up with the wheel resting, lift at %.0f km/h: idle loss and wheel model in one. Part of every run.", WIZ_KMH);
        txt = t6; }
      else if (g_sub == 1) { title = "Wheel resting?"; static char t6b[120];
        snprintf(t6b, sizeof(t6b), "Wheel rests on the drum, sliding weight in position. The drum runs up to %.0f km/h, then the wheel is lifted.", WIZ_KMH);
        txt = t6b; ok = "Spin up"; wheelCue = "down"; }
      else if (g_sub == 2) {
        const uint8_t w = state::wizardStep();
        if (w == state::WS_SPINUP) { title = "Spin-up with wheel"; static char t6c[100];
          snprintf(t6c, sizeof(t6c), "The wheel stays down until the drum has run steadily at %.0f km/h for %g s.", WIZ_KMH, WIZ_STEADY_MS / 1000.0);
          txt = t6c; }
        else if (w == state::WS_LIFT) { title = "Lift wheel now"; txt = "Lift with the eccentric. Detected from the wheel/drum speed ratio."; wheelCue = "up"; }
        else             { title = "Idle-loss pre-run"; txt = "Wheel coasts freely (wheel model), drum runs the plateaus (idle-loss model). Do not touch the wheel."; } }
      else if (g_sub == 3) { title = "Stopping"; static char t6d[100];
        snprintf(t6d, sizeof(t6d), "Wheel still coasting, do not touch -- the fit only ends below %.0f km/h at the wheel.", SPINDOWN_MIN_KMH);
        txt = wheel::spindownActive() ? t6d : ""; }
      else { title = "Lower wheel"; txt = "Drum still, wheel still. Wheel onto the drum."; ok = "Wheel lowered"; wheelCue = "down"; }
      break;
    case S_WHEEL:  title = "Wheel model";
      { static char t7[360], jEst[100];
        snprintf(jEst, sizeof(jEst), "J_wheel only estimated (%.2f m r\xc2\xb2): \xc2\xb1" "%.1f %%. Bifilar pendulum: step 1.", WHEEL_J_FACTOR, UNC_WHEEL_EST_REL * 100.0f);
        const char* jt = wheel::jWheelMeasured() ? "J_wheel measured." : jEst;
        char o[140]; originText(settings::wheelOrigin(), o, sizeof(o));
        if (g_r.wheelFresh) {
          float mNew, mOld;
          if (wheelCompare(mNew, mOld))
            snprintf(t7, sizeof(t7), "From this run. %s At %.0f km/h %.4f Nm, previous model of this wheel %.4f Nm (%+.0f %%).", jt, WHEEL_CMP_KMH, mNew, mOld, (mNew / mOld - 1.0f) * 100.0f);
          else snprintf(t7, sizeof(t7), "From this run. %s", jt);
          ok = "Next"; }
        else if (g_r.baseTaken && storedWheelUsable()) { snprintf(t7, sizeof(t7), "Stored, same wheel: %s. %s", o, jt); ok = "Next"; }
        else snprintf(t7, sizeof(t7), "No wheel model from the spin-down (W19). \xe2\x86\x90 Back and measure again.");
        txt = t7; }
      break;
    case S_READY:  title = "Wheel placed"; txt = "Sliding weight in position, beam level, wheel centred, cold pressure noted."; ok = "Start measurement"; wheelCue = "down"; break;
    case S_WARMUP: title = "Warm-up"; alt = "Skip rest"; break;
    case S_PLATEAUS: title = (state::plateauIndex() < g_r.seqN && g_r.seqPl[state::plateauIndex()] < 0) ? "Reference point" : "Plateaus"; break;
    case S_ANCHOR: title = "Reference point after"; break;
    case S_STOP:   title = "Stopping"; break;
    case S_BLEED:  title = "Letting air out"; alt = "By hand"; break;
    case S_POST:   title = "Idle-loss post-run";
      if (g_sub == 0) { txt = "Then the zero point is checked first, then the idle loss is repeated warm."; ok = "Wheel lifted"; alt = "Skip"; wheelCue = "up"; }
      else if (g_sub == 1) { title = "Zero point"; txt = "Hands off, measuring."; }
      else if (g_sub == 3) title = "Stopping";
      break;
    case S_PRESSURE: {
      static char tp[200]; const float t = seriesNext();
      title = "Next pressure";
      size_t k = 0; tp[0] = '\0';
      if (g_r.bleedWhy[0]) k = snprintf(tp, sizeof(tp), "Automatic given up: %s. ", g_r.bleedWhy);
      if (!isnan(t) && k < sizeof(tp)) snprintf(tp + k, sizeof(tp) - k, "Reduce pressure to %.2f bar. Wheel stays down.", t);
      else if (k < sizeof(tp)) snprintf(tp + k, sizeof(tp) - k, "Set the next pressure or end the series. Wheel stays down.");
      txt = tp; ok = "Pressure set, start"; alt = "End series";
      if (!isnan(g_r.endBar)) autoBtn = "Automatic";
      blipBtn = state::phase() == state::IDLE && bleeder::positionsKnown();
      break; }
    case S_REPORT: title = "Report"; ok = "Close"; break;
    case S_ABORT:  title = "Aborted"; txt = g_r.abortWhy; ok = "Close"; break;
    default: break;
  }
  // Wheel lift (lift.h, 2026-12-08): the stand lifts and lowers by itself, nothing to do by hand.
  if (settings::liftOn()) {
    wheelCue = "";
    static char tl[100];
    if (g_step == S_META && g_sub == 1) { title = "Turning wheel"; snprintf(tl, sizeof(tl), "Wheel on the drum at %.0f km/h until the AirSpy reports.", LIFT_LOWER_KMH); txt = tl; ok = ""; act = "Keep clear"; }
    else if (g_step == S_META && g_sub == 2) { title = "Lifting wheel"; txt = ""; ok = ""; }
    else if ((g_step == S_TARE || g_step == S_POST) && g_sub == 0) { txt = lift::isUp() ? "Wheel up: starts once the drum stands." : "Lifting wheel."; ok = ""; }
    else if (g_step == S_BASE && g_sub == 0) {
      txt = "The drum runs up with the wheel lowered, the lift takes it up at speed: idle loss and wheel model in one.";
      if (autoStarts()) { txt = "Starts by itself once the drum stands: the drum runs up with the wheel lowered, the lift takes it up at speed."; ok = ""; act = "Keep clear"; }
    }
    else if (g_step == S_BASE && g_sub == 2 && state::wizardStep() == state::WS_LIFT) { title = "Lifting wheel"; txt = "The spin-down begins once the lift is up and the wheel runs free."; }
    else if (g_step == S_READY && autoStarts()) { txt = "Starts by itself once the drum stands; the wheel is lowered at speed."; ok = ""; act = "Keep clear"; }
    else if (g_step == S_READY) txt = "Sliding weight in position, beam level, wheel centred. The wheel is lowered at speed.";
    else if (g_step == S_PRESSURE) txt = "Set the next pressure or end the series. The wheel is lowered at speed.";
    if (state::liftStaging() && !g_r.stopped) { snprintf(tl, sizeof(tl), "Wheel is lowered at %.0f km/h.", LIFT_LOWER_KMH); if (!txt[0]) txt = tl; }
  }
  // Stopped (STOP or FAULT, 2026-11-29): the step waits. Repeat once the drum stands and the
  // fault has cleared; the wheel cue says where the wheel must be for the repeat.
  if (g_r.stopped) {
    static char stx[160];
    const bool idle = state::phase() == state::IDLE;
    snprintf(stx, sizeof(stx), "Stopped: %s. %s", g_r.stopWhy,
             idle ? "Repeat runs the whole step again." : (state::phase() == state::FAULT ? "Wait until the drum stands and the fault clears." : "Wait until the drum stands."));
    txt = stx; ok = ""; alt = ""; redo = idle ? "Repeat" : ""; act = idle ? "" : "Keep clear";
    wheelCue = (idle && !settings::liftOn() && (g_step == S_WARMUP || g_step == S_PLATEAUS || g_step == S_ANCHOR || g_step == S_BLEED)) ? "down" : "";
    if (g_step == S_BASE && g_sub >= 2) title = "Idle-loss model";
    if (g_step == S_POST && g_sub >= 1) title = "Idle-loss post-run";
  }
  // The step name already stands in the outline item above; the title only goes out
  // when a sub-step has its own (2026-11-24).
  static const char* const BASE[] = {"", "Create run", "Visual inspection", "System check", "Zeroing", "Load cell end stop",
                                     "Idle-loss model", "Wheel model", "Wheel placed", "Warm-up", "Plateaus",
                                     "Reference point after", "Stopping", "Idle-loss post-run", "Report"};
  if (g_step >= 1 && g_step < sizeof(BASE) / sizeof(BASE[0]) && strcmp(title, BASE[g_step]) == 0) title = "";
  J("{\"step\":%u,\"sub\":%u,\"id\":", static_cast<unsigned>(g_step), static_cast<unsigned>(g_sub)); JS(g_r.id);
  J(",\"title\":"); JS(title); J(",\"txt\":"); JS(txt); J(",\"act\":"); JS(act); J(",\"wheel\":"); JS(wheelCue);
  J(",\"ok\":"); JS(ok); J(",\"alt\":"); JS(alt); J(",\"redo\":"); JS(redo); J(",\"auto\":"); JS(autoBtn); J(",\"blip\":%s", blipBtn ? "true" : "false"); J(",\"back\":%s", canBack() ? "true" : "false");
  J(",\"stopped\":%s,\"eta\":", g_r.stopped ? "true" : "false"); { const float e = etaS(); JN(e, 0); }
  J(",\"subMs\":%lu,\"warmMs\":%lu", static_cast<unsigned long>(inSubMs()), static_cast<unsigned long>(WARMUP_MS));
  // Step 1, wheel turned for the AirSpy: seconds rolling on the drum and the limit (Wake button, 2026-12-10).
  J(",\"aw\":[%lu,%lu]", static_cast<unsigned long>(airRollMs() / 1000), static_cast<unsigned long>(LIFT_AIRSPY_TIMEOUT_MS / 1000));
  // settle test of the warm-up for the graph (2026-11-29)
  J(",\"wMinMs\":%lu,\"wStMin\":%u,\"wStepS\":%lu,\"wStNm\":", static_cast<unsigned long>(warmMinMs()), static_cast<unsigned>(warmStableN(g_r)), static_cast<unsigned long>(warmStepMs(g_r) / 1000)); JN(WARMUP_STABLE_NM, 3); J(",\"wTtK\":"); JN(WARMUP_TTIRE_K_PER_MIN, 2);
  J(",\"spEndKmh\":"); JN(SPINDOWN_MIN_KMH, 1);   // wheel spin-down ends below this (graph, ETA)
  { const live::Arm a = live::arm(); J(",\"arm\":["); JN(a.ratio, 3); J(","); JN(a.sdNm, 3); J(",%s]", g_r.armBad ? "true" : "false"); }
  { LiveVals lv; const bool ok = g_live && g_live(lv);   // live values for the display, NAN while not steady
    J(",\"lvP\":"); JN(ok ? lv.pW : NAN, 1); J(",\"lvCrr\":"); JN(ok ? lv.crr : NAN, 5); J(",\"lvM\":"); JN(ok ? lv.mNm : NAN, 4);
    J(",\"lvCorr\":[%s,%s]", ok && lv.corr ? "true" : "false", ok && lv.corrW ? "true" : "false"); }
  // PROGRESS where something is measured: fraction 0..1 and one line of text with it.
  { char ptxt[PROG_TXT]; const float prog = progress(ptxt, sizeof(ptxt)); J(",\"prog\":"); JN(prog, 3); J(",\"progTxt\":"); JS(ptxt); }
  // Live raw-value trace while zeroing (step 4) and at the zero point after the run
  // (step 13, sub 1): deviations from the trace mean in counts, plus the scale to N
  // on F_roll. The UI draws it with a scale, so that fine flutter is visible.
  if (g_step == S_TARE || (g_step == S_POST && g_sub == 1)) {
    static long tr[TRACE_N];
    const uint16_t n = torque::trace(tr, TRACE_N);
    double sum = 0;
    for (uint16_t i = 0; i < n; i++) sum += tr[i];
    const long mean = n ? lround(sum / n) : 0;
    J(",\"trMean\":%ld,\"trNow\":%ld,\"trNpc\":", mean, n ? tr[n - 1] : 0L); JN(countsToFrollN(1.0f), 7);
    J(",\"trTare\":%ld,\"trace\":[", torque::tareOffset());
    for (uint16_t i = 0; i < n; i++) J("%s%ld", i ? "," : "", tr[i] - mean);
    J("]");
  }
  J(",\"tareSigma\":"); JN(g_r.tareSigma, 1); J(",\"tareSigmaN\":"); JN(countsToFrollN(g_r.tareSigma), 4);
  J(",\"zeroEnd\":"); JN(g_r.zeroEndN, 3); J(",\"zeroLim\":%.3f", RUN_ZERO_LIMIT_N);
  // How old zero point and calibration are: zero point since it was set (ESP clock, so
  // at most since boot), calibration as local time from storage.
  { const uint32_t ta = settings::tareAgeMs();
    J(",\"tareAgeS\":"); if (ta == UINT32_MAX) J("null"); else J("%lu", static_cast<unsigned long>(ta / 1000));
    J(",\"calEpoch\":%lu,\"nowEpoch\":%lu", static_cast<unsigned long>(settings::calibEpoch()), static_cast<unsigned long>(epochNow(g_r))); }
  J(",\"bar\":"); JN(tirepressure::bar(), 2); J(",\"barWarm\":"); JN(g_r.barWarm, 2); J(",\"tTire\":"); JN(tirepressure::tempC(), 1);
  J(",\"ser\":%s,\"serK\":%u,\"serN\":%u", g_r.series ? "true" : "false", static_cast<unsigned>(g_r.seriesK), static_cast<unsigned>(g_ser.n));
  // Automatic series: entries, and the pressure change under way (nominal next pressure, doses given, last dose).
  J(",\"serEnd\":"); JN(g_r.endBar, 2); J(",\"serStep\":"); JN(g_r.stepBar, 2); J(",\"serWin\":"); JN(g_r.winBar, 2);
  J(",\"serOk\":%s", bleeder::positionsKnown() ? "true" : "false");
  J(",\"serStart\":"); JN(g_r.startBar, 2); J(",\"serPre\":%s", g_r.preBleed ? "true" : "false");
  { const bool on = g_step == S_BLEED;   // dose only once given
    J(",\"blTgt\":"); JN(on && g_r.preBleed ? g_r.startBar : on || g_step == S_PRESSURE ? seriesNext() : NAN, 2);
    J(",\"blTry\":%u,\"blTurns\":%u", on && g_sub ? g_dose.b.tries : 0, on && g_sub ? g_dose.b.turns : 0); }
  J(",\"meta\":{\"t\":"); JS(g_r.meta.tire); J(",\"w\":"); JS(g_r.meta.rim); J(",\"h\":"); JS(g_r.meta.hub);
  J(",\"u\":%d,\"k\":", g_r.meta.tireNew); JN(g_r.meta.treadMm, 2);
  J(",\"q\":%d,\"qmiss\":", g_r.profile); JS(wheelMissing().c_str()); J(",\"n\":"); JS(g_r.meta.note);
  J(",\"r\":"); JS(g_r.meta.etrto); J(",\"s\":"); JS(g_r.meta.tube);
  J(",\"tn\":"); JS(g_r.meta.tireNote); J(",\"mw\":"); JN(g_r.meta.wheelKg, 3); J(",\"me\":%d,\"jw\":", g_r.meta.massEntered ? 1 : 0); JN(g_r.meta.jWheel, 5);
  J(",\"b\":"); JN(g_r.meta.bar, 2); J(",\"c\":"); JN(g_r.meta.tempC, 1); J(",\"l\":"); JN(g_r.meta.loadMeasKg, 1); J(",\"lc\":"); JN(g_r.meta.loadCalcKg, 1); J(",\"p\":%d}", g_r.meta.posMm);
  J(",\"checks\":[");
  for (uint8_t i = 0; i < g_r.checkN; i++) { J("%s[", i ? "," : ""); JS(g_r.checks[i].name); J(",%d,", g_r.checks[i].res); JS(g_r.checks[i].val); J(",%d]", g_r.checks[i].ack ? 1 : 0); }
  J("],\"pre\":[");
  for (uint8_t i = 0; i < g_r.preN; i++) { J("%s", i ? "," : ""); jpoint(buf, len, p, g_r.pre[i], false); }
  J("],\"a0\":"); JN(g_r.a0, 5); J(",\"b0\":"); JN(g_r.b0, 7); J(",\"a0Old\":"); JN(g_r.a0Old, 5);
  J(",\"post\":[");
  for (uint8_t k = 0; g_r.postN && k < g_r.plateauN; k++) { const Drift d = drift(g_r, k); J("%s[", k ? "," : ""); JN(g_r.plateaus[k], 1); J(","); JN(d.post, 4); J(",");
    JN(isnan(d.n) ? NAN : fabsf(d.n), 3); J("]"); }
  J("],\"warm\":[");
  for (uint8_t i = 0; i < g_r.warmN; i++) { J("%s[%.1f,", i ? "," : "", g_r.warm[i].min); JN(g_r.warm[i].p, 1); J(","); JN(g_r.warm[i].crr, 5); J(","); JN(g_r.warm[i].bar, 2);
    J(","); JN(g_r.warm[i].m, 4); J(","); JN(g_r.warm[i].tTire, 1); J("]"); }   // + M, tire temperature for the settle line (2026-11-30)
  J("],\"anchorPre\":[");
  for (uint8_t i = 0; i < g_r.anchorPreN; i++) { J("%s", i ? "," : ""); jpoint(buf, len, p, g_r.anchorPre[i], true); }
  J("],\"mid\":[");
  for (uint8_t i = 0; i < g_r.midN; i++) { J("%s", i ? "," : ""); jpoint(buf, len, p, g_r.mid[i], true); }
  J("],\"pts\":[");
  for (uint8_t i = 0; i < g_r.measN; i++) { J("%s", i ? "," : ""); jpoint(buf, len, p, g_r.meas[i], true); }
  J("],\"stat\":[");
  if (g_r.measN) for (uint8_t i = 0; i < g_r.plateauN; i++) { const PlStat s = plateauStat(g_r, i);
    J("%s[%.1f,%u,%u,", i ? "," : "", g_r.plateaus[i], s.n, s.all); JN(s.m, 4); J(","); JN(s.sd, 4); J(","); JN(s.cRaw, 5); J(","); JN(s.cCorr, 5); J(","); JN(s.u, 5); J(",%u,", s.dof); JN(s.cNorm, 5); J("]"); }
  J("],\"anchor\":[");
  for (uint8_t i = 0; i < g_r.anchorN; i++) { J("%s", i ? "," : ""); jpoint(buf, len, p, g_r.anchor[i], true); }
  J("],\"anchorKmh\":"); JN(g_r.anchorKmh, 1);
  { float d; bool have; anchorDrift(g_r, d, have); J(",\"anchorDN\":"); JN(have ? d / rDrum() : NAN, 3); }
  J(",\"warn\":[");
  for (uint8_t i = 0; i < g_r.warnN; i++) { J("%s", i ? "," : ""); JS(g_r.warn[i]); }
  // URLs of the file browser (webui.cpp /fs/<medium><path>), null while not written.
  { const char* mn = storage::name(static_cast<storage::Media>(g_r.fileMedia));
    char u[136];
    J("],\"md\":"); if (g_r.fileMd[0]) { snprintf(u, sizeof(u), "/fs/%s%s", mn, g_r.fileMd); JS(u); } else J("null");
    J(",\"csv\":"); if (g_r.fileCsv[0]) { snprintf(u, sizeof(u), "/fs/%s%s", mn, g_r.fileCsv); JS(u); } else J("null");
    J(",\"dir\":"); if (g_r.fileMd[0]) { snprintf(u, sizeof(u), "/fs/%s%s/%s", mn, storage::ROOT_DIR, g_r.id); JS(u); } else J("null"); }
  J(",\"plateaus\":[");
  for (uint8_t i = 0; i < g_r.plateauN; i++) J("%s%.1f", i ? "," : "", g_r.plateaus[i]);
  J("],\"plAll\":[");   // all Setup speeds, for the choice in step 1
  for (uint8_t i = 0; i < settings::plateauCount(); i++) J("%s%.1f", i ? "," : "", settings::plateauKmh(i));
  J("]}");
  // Never cut JSON (review 2026-12-06): a minimal valid object, and the console says so.
  if (p >= len) {
    snprintf(buf, len, "{\"step\":%u,\"sub\":%u,\"id\":\"\",\"err\":\"too long\"}", static_cast<unsigned>(g_step), static_cast<unsigned>(g_sub));
    Serial.printf("# run::json: %u B do not fit %u B\n", static_cast<unsigned>(p), static_cast<unsigned>(len));
  }
}
#undef J
#undef JN
#undef JS

void stepsJson(char* buf, size_t len) {
  size_t n = snprintf(buf, len, "{");
#define RUN_STEP_JSON(name, num) if (n < len) n += snprintf(buf + n, len - n, "%s\"" #name "\":%u", n > 1 ? "," : "", static_cast<unsigned>(num));
  RUN_STEPS(RUN_STEP_JSON)
#undef RUN_STEP_JSON
  if (n < len) snprintf(buf + n, len - n, "}");
}

}  // namespace run
