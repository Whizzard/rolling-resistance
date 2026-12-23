#include "videosync.h"
#include "bleeder.h"
#include "bleedtest.h"
#include "lift.h"
#include "net.h"
#include "upload.h"
#include "ota.h"
#include "calib.h"
#include "uifile.h"
#include "build_id.h"
#include "statejson.h"
#include "psram.h"


#include "config.h"
#include "calc/linfit.h"
#include "calc/loss.h"
#include "calc/json.h"
#include "settings.h"
#include "drumlearn.h"
#include "tune.h"
#include "webui.h"
#include "console.h"
#include "live.h"
#include "brake.h"
#include "statusled.h"
#include "torque.h"
#include "speedctl.h"
#include "revsrc.h"
#include "speed.h"
#include "state.h"
#include "logger.h"
#include "tirepressure.h"
#include "airspybook.h"
#include "vesc/vesc.h"
#include "vesc/packet.h"
#include "wheel.h"
#include "run.h"
#include "storage.h"
#include "rawlog.h"

namespace statejson {
namespace {
constexpr size_t STEPS_JSON_MAX = 256;   // run::stepsJson, 18 steps of up to 13 bytes

// Target and trend as every page shows them, decided once here (builder 2026-12-06: the viewer
// had no trend; all displays the same). mot: "drive" (target shown), "stop" (0: STOP brakes, or
// e-stop, open motor, FAULT), "coast" (dash). trend while the drum turns: "brk" (controller or
// relays brake), "down" (coasting), else "eq" within SETTLE_TOL_KMH of the target or "up"/"down";
// "" at standstill or without the controller.
struct Motion { const char* mot; const char* trend; };
Motion motion() {
  const bool  brk = vesc::braking() || brake::active();
  const bool  drv = speedctl::running();
  const bool  stopped = brk || speedctl::motorOpen() || state::phase() == state::FAULT;
  const float v = revsrc::kmh(), t = speedctl::targetKmh();
  Motion m{drv ? "drive" : stopped ? "stop" : "coast", ""};
  if (vesc::connected() && !isnan(v) && v >= STANDSTILL_KMH)
    m.trend = brk ? "brk" : !drv ? "down" : fabsf(t - v) < SETTLE_TOL_KMH ? "eq" : t > v ? "up" : "down";
  return m;
}
}

namespace {

// A number or null. No invented values — what is not measured is null, and the
// user interface shows a dash for it.
void num(char* out, size_t n, float v, uint8_t nk) {
  if (!isfinite(v)) snprintf(out, n, "null");   // inf too: JSON does not know it, JSON.parse fails
  else          snprintf(out, n, "%.*f", nk, v);
}

// Tire pressure and temperature (tirepressure.h), for state and status alike: the viewer page
// shows a silent sensor as such too (paintTire). BLE before manual entry, age in ms.
// Wheel lift as the state JSON's "lift" array, for the operator and the viewer alike (lift.h):
// [chosen, position, travel s, reversed, contact, lowering for a drive, relay on-time s].
static void liftFields(char* buf, size_t len) {
  char t[12]; num(t, sizeof(t), settings::liftTravelS(), 1);
  snprintf(buf, len, "[%d,%d,%s,%d,%d,%d,%.1f]", settings::liftChosen() ? 1 : 0, static_cast<int>(lift::pos()), t,
           0 /* was: reversed, until 2026-12-13 */, static_cast<int>(lift::contact()), state::liftStaging() ? 1 : 0, lift::runS());
}

// Bleeding (bleeder.h), operator and viewer alike: [mode, target bar]. mode 0 none, 1 dosing loop judging
// (the AirSpy settles: the measurement that evaluates a dose), 2 dosing loop waiting for the wheel pulse,
// 3 valve pushed (a pass of the loop, Manual Bleed, or held pressed). Target only while a dosing loop runs
// (the run's S_BLEED or the Setup test).
static void bleedFields(char* buf, size_t len) {
  const bleeder::Doser* d = bleedtest::phase() == bleedtest::DOSE ? &bleedtest::doser() : run::doser();
  if (d && !d->ph) d = nullptr;
  const int mode = bleeder::shooting() || bleeder::pressed() ? 3 : d ? d->ph : 0;
  char t[12], s0[12]; num(t, sizeof(t), d ? d->b.target : NAN, 2); num(s0, sizeof(s0), d ? d->start : NAN, 2);
  snprintf(buf, len, "[%d,%s,%s]", mode, t, s0);   // mode, target, start (the scale in the AirSpy tile, 2026-12-10)
}

// End-stop test of the last spin-up (live.h): [state, lowest cell/motor, highest cell load %].
static void spinFields(char* buf, size_t len) {
  char r_[16], p_[16];
  num(r_, sizeof(r_), live::spin().ratio, 2); num(p_, sizeof(p_), live::spin().peakPct, 0);
  snprintf(buf, len, "[%u,%s,%s]", static_cast<unsigned>(live::spin().st), r_, p_);
}

// Manual sequence (state.h): [kind 0 none / 1 idle loss / 2 test run, plateau index, plateau count, its km/h].
static void seqFields(char* buf, size_t len) {
  const uint8_t k = state::plateauIndex();
  snprintf(buf, len, "[%u,%u,%u,%.1f]", static_cast<unsigned>(state::runMode()), static_cast<unsigned>(k),
           static_cast<unsigned>(settings::plateauCount()), k < settings::plateauCount() ? settings::plateauKmh(k) : 0.0f);
}

static void tireFields(char* buf, size_t len) {
  char bar[16], tt[16], batt[16], age[16], name[80];
  num(bar, sizeof(bar), tirepressure::bar(), 2);
  num(tt, sizeof(tt), tirepressure::tempC(), 1);
  num(batt, sizeof(batt), tirepressure::battery(), 0);
  if (tirepressure::ageMs() == UINT32_MAX) snprintf(age, sizeof(age), "null");
  else snprintf(age, sizeof(age), "%lu", static_cast<unsigned long>(tirepressure::ageMs()));
  calc::jsonStr(name, sizeof(name), tirepressure::name());
  snprintf(buf, len, "\"bar\":%s,\"tTire\":%s,\"pSrc\":\"%s\",\"pName\":%s,\"pBatt\":%s,\"pAge\":%s,\"pFresh\":%s",
           bar, tt, tirepressure::sourceName(), name, batt, age, tirepressure::fresh() ? "true" : "false");
}

}  // namespace

void build(char* buf, size_t len) {
  const vesc::Values& v = vesc::values();
  const bool ok = vesc::connected();

  long mean = 0, ripple = 0;
  torque::displayStats(mean, ripple);
  const long counts = mean - torque::tareOffset();

  const float fN   = torque::newtons();
  const float pct  = isnan(fN) ? NAN : fabsf(fN) / LOADCELL_CAPACITY_N * 100.0f;
  const float kg   = isnan(fN) ? NAN : fN / GRAVITY_MS2;
  const float mNm  = torque::momentNm();
  const float roll = torque::rollForceN();

  // An open terminal is not a temperature. The value goes out as null so the user
  // interface shows a dash, and the reason as a separate flag.
  const bool tmotOpen = ok && v.tempMotor < MOTOR_TEMP_OPEN_C;
  char sTmot[16];
  num(sTmot, sizeof(sTmot), (!ok || tmotOpen) ? NAN : v.tempMotor, 1);

  // Wiring test of the sensors: per channel [pulses, ms since the last one, low].
  // ms is null as long as no pulse has come yet.
  char sSensors[128];   // 3 x at most 30 characters
  size_t gp = 0;
  for (uint8_t i = 0; i < speed::CH_N; i++) {
    const speed::ChannelState c = speed::channel(static_cast<speed::Channel>(i));
    char sMs[12];
    if (c.count) snprintf(sMs, sizeof(sMs), "%lu", static_cast<unsigned long>(c.sinceMs));
    else         snprintf(sMs, sizeof(sMs), "null");
    gp += snprintf(sSensors + gp, sizeof(sSensors) - gp, "%s[%lu,%s,%s]",
                   i ? "," : "", static_cast<unsigned long>(c.count), sMs,
                   c.low ? "true" : "false");
  }

  // Wheel: speeds and integrated circumference (wheel.h). Internally m and 1/s;
  // 1/min and mm only arise here, at the output boundary.
  const float nDrum  = revsrc::revPerSec();
  const float nWheel = speed::wheelRevPerSec();
  char sUWheel[16], sUWheelMem[16];
  num(sUWheel, sizeof(sUWheel), wheel::circumferenceM() * 1000.0f, 0);
  num(sUWheelMem, sizeof(sUWheelMem), settings::wheelCircM() * 1000.0f, 0);

  // Measurement speeds as a JSON list, ordered as in the settings.
  char sPlat[PLATEAU_MAX * 7 + 2];
  size_t pp = 0;
  for (uint8_t i = 0; i < settings::plateauCount(); i++)
    pp += snprintf(sPlat + pp, sizeof(sPlat) - pp, "%s%.1f", i ? "," : "",
                   settings::plateauKmh(i));
  if (pp == 0) sPlat[0] = '\0';
  char sLoad[16];
  num(sLoad, sizeof(sLoad), state::loadN(), 1);

  // Live only at steady speed, averaged (liveResult). Without idle-loss model "raw".
  const live::Result lv = live::result();
  char sPW[16], sCrr[16];
  num(sPW,  sizeof(sPW),  lv.pW,  1);
  num(sCrr, sizeof(sCrr), lv.crr, 5);
  char sA0[16], sB0[16], sA1[16], sB1[16], sMWheel[16], sJ[16];
  num(sA0, sizeof(sA0), settings::baselineA0(), 4);
  num(sB0, sizeof(sB0), settings::baselineB0(), 7);
  num(sA1, sizeof(sA1), settings::wheelA1(), 5);
  num(sB1, sizeof(sB1), settings::wheelB1(), 8);
  num(sMWheel, sizeof(sMWheel), settings::wheelMassKg(), 3);
  num(sJ, sizeof(sJ), wheel::jWheelKgm2(), 4);

  char sTire[200];
  tireFields(sTire, sizeof(sTire));
  char sJMeas[16];
  num(sJMeas, sizeof(sJMeas), settings::wheelJKgm2(), 4);
  float li[7]; speedctl::loopInner(li);
  char sJDrive[16];
  num(sJDrive, sizeof(sJDrive), speedctl::driveJKgm2(), 3);
  int dlPh, dlRun, dlRuns; const char* dlWhy; drumlearn::status(dlPh, dlRun, dlRuns, dlWhy);
  char sJDrum[16];
  char sLift[48]; liftFields(sLift, sizeof(sLift));
  num(sJDrum, sizeof(sJDrum), settings::drumJLearned() ? settings::drumJKgm2() : NAN, 3);
  char sLd[128], sLd0[16];
  num(sLd0, sizeof(sLd0), settings::loadNoWheelKg(), 2);
  snprintf(sLd, sizeof(sLd), "\"ldEmpty\":%.3f,\"ldWeight\":%.3f,\"ldArm\":%.4f,\"ld0\":%s", settings::loadEmptyKg(), settings::loadWeightKg(), settings::loadArmM(), sLd0);
  // Drum marks: where the revolution comes from (speed.h RevSource) and counters of the evaluation.
  char sMark[160];
  snprintf(sMark, sizeof(sMark), "\"vsync\":[%lu,%lu],\"mSrc\":%u,\"mPpr\":%u,\"mRes\":%lu,\"mMiss\":%lu,\"mGl\":%lu,\"hallF\":[%d,%g]",
           static_cast<unsigned long>(videosync::count()), static_cast<unsigned long>(videosync::atMs()),
           static_cast<unsigned>(speed::revSource()), static_cast<unsigned>(speed::pulsesPerRev()),
           static_cast<unsigned long>(speed::patternResyncs()), static_cast<unsigned long>(speed::missedPulses()),
           static_cast<unsigned long>(speed::glitchPulses()), speed::glitchFilter() ? 1 : 0, HALL_PCNT_FILTER_US);

  char sN[16], sPct[16], sKg[16], sM[16], sRoll[16];
  num(sN,   sizeof(sN),   fN,   2);
  num(sPct, sizeof(sPct), pct,  1);
  num(sKg,  sizeof(sKg),  kg,   3);
  num(sM,   sizeof(sM),   mNm,  3);
  num(sRoll,sizeof(sRoll),roll, 3);

  // Strings escaped (calc/json.h): a " in a message or in the BLE name of the
  // pressure sensor would otherwise break the JSON and freeze the user interface.
  // Speeds via num(): since 2026-11-25 they can be NAN (controller gone), and %.1f
  // would write "nan", which JSON.parse rejects.
  char sNote[200], sErr[200], sFault[120], sKmh[16], sNDrum[16], sNWheel[16];
  calc::jsonStr(sNote, sizeof(sNote), console::lastNote());
  calc::jsonStr(sErr, sizeof(sErr), console::currentError());
  // AirSpys in range and the choice (2026-11-29): the UI warns with pMulti and offers the list.
  char sPList[AIRSPY_LIST_MAX * (2 * AIRSPY_NAME_LEN + 48) + 8], sPPick[2 * AIRSPY_NAME_LEN + 4];
  tirepressure::listJson(sPList, sizeof(sPList));
  calc::jsonStr(sPPick, sizeof(sPPick), tirepressure::pick());
  // Scan in Setup (2026-12-23): [probe i, of n] while it runs (i = 0: listening), else null; pBook counts
  // the changes of the book of sensors ever connected (the page fetches /api/airspy again).
  char sPScan[16] = "null";
  if (tirepressure::scanning()) { uint8_t i, n; tirepressure::scanProgress(i, n); snprintf(sPScan, sizeof(sPScan), "[%u,%u]", i, n); }
  calc::jsonStr(sFault, sizeof(sFault), state::faultReason());
  char sSpin[48], sSeq[40], sBleed[24];
  spinFields(sSpin, sizeof(sSpin)); seqFields(sSeq, sizeof(sSeq)); bleedFields(sBleed, sizeof(sBleed));
  num(sKmh, sizeof(sKmh), revsrc::kmh(), 1);
  const Motion mo = motion();
  num(sNDrum, sizeof(sNDrum), nDrum * 60.0f, 1);
  num(sNWheel, sizeof(sNWheel), nWheel * 60.0f, 1);
  snprintf(buf, len,
    "{\"build\":\"%s\","
    "\"link\":%s,\"fault\":%u,\"faultTxt\":\"%s\",\"status\":%u,\"age\":%lu,"
    "\"fw\":\"%s\",\"note\":%s,\"noteBad\":%s,\"braking\":%s,"
    "\"kmh\":%s,\"target\":%.1f,\"ramp\":%.1f,\"duty\":%.3f,\"driving\":%s,"
    "\"erpm\":%ld,\"rpm\":%.1f,"
    "\"vin\":%.1f,\"imot\":%.2f,\"iin\":%.2f,\"watt\":%.0f,"
    "\"tfet\":%.1f,\"tmot\":%s,\"tmotOpen\":%s,"
    "\"counts\":%ld,\"raw\":%ld,\"rawNow\":%ld,\"tare\":%ld,\"ripple\":%ld,\"n\":%s,\"pct\":%s,\"kg\":%s,"
    "\"nm\":%s,\"roll\":%s,\"pw\":%s,\"crr\":%s,\"corr\":%s,\"corrW\":%s,\"steady\":%s,"
    "\"a0\":%s,\"b0\":%s,\"a1\":%s,\"b1\":%s,\"mWheel\":%s,\"jWheel\":%s,\"jMeas\":%s,\"jDrive\":%s,\"jDrum\":%s,\"jRuns\":%u,\"dMarks\":%u,\"dLoss\":%s,\"dLearn\":[%d,%d,%d,\"%s\"],\"lift\":%s,\"loop\":[%.4f,%.2f,%.4f,%.2f,%.3f,%.2f,%.2f],\"spindown\":%s,\"spindownN\":%lu,"
    "%s,\"pConn\":%s,\"pList\":%s,\"pPick\":%s,\"pMulti\":%s,\"pScan\":%s,\"pBook\":%u,\"revSrc\":\"%s\","
    "\"relayBrake\":\"%s\",\"mot\":\"%s\",\"trend\":\"%s\",\"wiz\":%u,\"wizKmh\":%.0f,\"taring\":%s,\"descending\":%s,\"uWheelMem\":%s,"
    "\"err\":%s,"
    "\"cal\":%s,\"saturated\":%s,\"cellOk\":%s,"
    "\"dir\":%d,\"learning\":%s,\"brk\":%s,\"brkDuty\":%.4f,\"brkAmps\":%.1f,\"dirDet\":%s,\"dirRes\":%d,\"dirDN\":%.3f,"
    "\"up\":%lu,\"sensors\":[%s],%s,%s,"
    "\"nDrum\":%s,\"nWheel\":%s,\"uWheel\":%s,\"uWheelN\":%lu,\"uWheelMin\":%lu,"
    "\"plateaus\":[%s],\"phase\":\"%s\",\"run\":%u,\"plateau\":%u,"
    "\"sfault\":%s,\"load\":%s,\"motorOpen\":%s,"
    "\"drumU\":%.4f,\"arm\":%.4f,\"npc\":%.8f,"
    "\"vmax\":%.0f,\"vmin\":%.0f,\"still\":%.1f,\"step\":%.0f,\"fsN\":%.1f,\"maxN\":%.1f,\"mMin\":%.2f,\"mMax\":%.2f,\"stopMin\":%.0f,\"stopMax\":%.0f,\"stopBar\":%.0f,\"rs\":%u,\"spin\":%s,\"seq\":%s,\"bleed\":%s}",
    uifile::buildId(), ok ? "true" : "false",
    static_cast<unsigned>(v.fault), vesc::faultText(v.fault),
    static_cast<unsigned>(v.status), static_cast<unsigned long>(v.ageMs),
    vesc::fwKnown() ? String(String(vesc::fwMajor()) + "." + String(vesc::fwMinor())).c_str() : "",
    sNote, console::lastNoteBad() ? "true" : "false", vesc::braking() ? "true" : "false",
    sKmh, speedctl::targetKmh(), speedctl::rampKmh(),
    speedctl::duty(), speedctl::running() ? "true" : "false",
    static_cast<long>(ok ? v.erpm : 0),
    ok ? fabsf(static_cast<float>(v.erpm)) / MOTOR_POLE_PAIRS : 0.0f,
    ok ? v.vIn : 0.0f, ok ? v.currentMotor : 0.0f, ok ? v.currentIn : 0.0f,
    ok ? v.vIn * v.currentIn : 0.0f,
    ok ? v.tempFet : 0.0f, sTmot, tmotOpen ? "true" : "false",
    counts, mean, torque::lastRaw(), torque::tareOffset(), ripple, sN, sPct, sKg, sM, sRoll, sPW, sCrr,
    lv.corrected ? "true" : "false", lv.wheelCorrected ? "true" : "false", live::steady() ? "true" : "false",
    sA0, sB0, sA1, sB1, sMWheel, sJ, sJMeas, sJDrive, sJDrum, static_cast<unsigned>(settings::drumJRuns()), static_cast<unsigned>(settings::drumMarks()),
    settings::idleLossLearned() ? "true" : "false", dlPh, dlRun, dlRuns, dlWhy, sLift,
    li[0], li[1], li[2], li[3], li[4], li[5], li[6], wheel::spindownActive() ? "true" : "false",
    static_cast<unsigned long>(wheel::spindownRevs()),
    sTire, tirepressure::connected() ? "true" : "false", sPList, sPPick, tirepressure::ambiguous() ? "true" : "false", sPScan, static_cast<unsigned>(airspybook::version()), revsrc::sourceName(),
    brake::stateName(), mo.mot, mo.trend, static_cast<unsigned>(state::wizardStep()), WIZ_KMH, torque::tareBusy() ? "true" : "false",
    speedctl::slowingDown() ? "true" : "false", sUWheelMem,
    sErr,
    settings::calibrated() ? "true" : "false",
    torque::isSaturated() ? "true" : "false",
    torque::isResponding() ? "true" : "false",
    static_cast<int>(settings::directionSign()),
    speedctl::learning() ? "true" : "false",
    speedctl::breakingAway() ? "true" : "false",
    speedctl::breakawayDuty(), speedctl::breakawayAmps(),
    speedctl::detectingDirection() ? "true" : "false", speedctl::directionResult(),
    isnan(speedctl::directionDeltaN()) ? 0.0 : static_cast<double>(speedctl::directionDeltaN()),
    static_cast<unsigned long>(millis()), sSensors, sMark, sLd,
    sNDrum, sNWheel, sUWheel,
    static_cast<unsigned long>(wheel::revsUsed()),
    static_cast<unsigned long>(WHEEL_CIRC_WINDOW_REVS),
    sPlat, state::name(), static_cast<unsigned>(state::runMode()),
    static_cast<unsigned>(state::plateauIndex()), sFault, sLoad,
    speedctl::motorOpen() ? "true" : "false",
    settings::drumCircumferenceM(), settings::torqueArmM(),
    settings::loadcellNPerCount(),
    V_MAX_KMH, V_MIN_KMH, STANDSTILL_KMH, SPEED_STEP_KMH, LOADCELL_CAPACITY_N, MAX_FORCE_N, MEAS_TORQUE_MIN_NM, MEAS_TORQUE_MAX_NM, RUN_STOP_MIN_PCT, RUN_STOP_MAX_PCT, RUN_STOP_BAR_PCT,
    static_cast<unsigned>(run::step()), sSpin, sSeq, sBleed);

  // Storage and raw data (storage.h, rawlog.h), since 2026-11-25. Appended instead of in
  // the big call above: there every argument counts, here not. With it the constants the UI
  // needs (2026-11-30): g, J_wheel and bifilar-period plausibility, J estimate uncertainty.
  // sd/fl: 0 missing, 1 ready, 2 read-only, 3 unreadable; Pct null = unknown.
  const size_t used = strlen(buf);
  if (used < 2 || buf[used - 1] != '}') return;
  const storage::Info sd = storage::info(storage::SD_CARD), fl = storage::info(storage::FLASH);
  char sTune[tune::N * 48 + 4];
  tune::json(sTune, sizeof(sTune));
  char sdPct[8], flPct[8];
  if (sd.pct >= 0) snprintf(sdPct, sizeof(sdPct), "%d", sd.pct); else snprintf(sdPct, sizeof(sdPct), "null");
  if (fl.pct >= 0) snprintf(flPct, sizeof(flPct), "%d", fl.pct); else snprintf(flPct, sizeof(flPct), "null");
  snprintf(buf + used - 1, len - used + 1,
    ",\"tune\":%s,\"preN\":%.2f,\"g\":%.5f,\"jMin\":%g,\"jMax\":%g,\"bifTMin\":%g,\"bifTMax\":%g,\"uncWEst\":%g,\"tared\":%s,\"sto\":{\"sd\":%u,\"sdPct\":%s,\"sdMB\":%lu,\"sdFmt\":%s,\"sdFs\":\"%s\",\"sdFmtRes\":\"%s\",\"sdFmtN\":%u,\"sdFmtPct\":%u,\"sdFmtSec\":%lu,\"fl\":%u,\"flPct\":%s,\"flMB\":%lu,\"flFmt\":%s,\"flFs\":\"%s\","
    "\"rec\":%s,\"recMan\":%s,\"recOn\":\"%s\",\"recKB\":%lu,\"recPend\":%lu,\"recDrop\":%lu}}",
    sTune, CELL_PRELOAD_N, GRAVITY_MS2, WHEEL_J_MIN_KGM2, WHEEL_J_MAX_KGM2, BIFILAR_T_MIN_S, BIFILAR_T_MAX_S, UNC_WHEEL_EST_REL,
    isnan(torque::tareSigma()) ? "false" : "true", static_cast<unsigned>(sd.state), sdPct, static_cast<unsigned long>(sd.total >> 20), sd.formatting ? "true" : "false", sd.fsType, storage::formatResult(storage::SD_CARD), static_cast<unsigned>(storage::formatsDone(storage::SD_CARD)),
    static_cast<unsigned>(storage::formatPct()), static_cast<unsigned long>(storage::formatSec()),
    static_cast<unsigned>(fl.state), flPct, static_cast<unsigned long>(fl.total >> 20), fl.formatting ? "true" : "false", fl.fsType,
    rawlog::active() ? "true" : "false", rawlog::manual() ? "true" : "false",
    rawlog::active() ? storage::name(rawlog::media()) : "",
    static_cast<unsigned long>(rawlog::bytesWritten() / 1024), static_cast<unsigned long>(rawlog::bytesPending() / 1024),
    static_cast<unsigned long>(rawlog::bytesDropped()));

  // Constants the web UI needs (2026-11-30): config.h is the only place, the page has no copy.
  {
    constexpr size_t NM = sizeof(CAL_MASSES_G) / sizeof(CAL_MASSES_G[0]);
    char ms[NM * 7 + 1] = ""; size_t mp = 0;
    for (size_t i = 0; i < NM; i++) mp += snprintf(ms + mp, sizeof(ms) - mp, "%s%u", i ? "," : "", static_cast<unsigned>(CAL_MASSES_G[i]));
    constexpr size_t ND = sizeof(CAL_DRUM_MASSES_G) / sizeof(CAL_DRUM_MASSES_G[0]);
    char md[ND * 7 + 1] = ""; size_t dp = 0;
    for (size_t i = 0; i < ND; i++) dp += snprintf(md + dp, sizeof(md) - dp, "%s%u", i ? "," : "", static_cast<unsigned>(CAL_DRUM_MASSES_G[i]));
    char steps[STEPS_JSON_MAX]; run::stepsJson(steps, sizeof(steps));
    const size_t u = strlen(buf);
    if (u < 2 || buf[u - 1] != '}') return;
    const int w = snprintf(buf + u - 1, len - u + 1,
      ",\"ui\":{\"linkMs\":%lu,\"pollMs\":%lu,\"battLow\":%g,\"airOldMs\":%lu,\"tmotWarn\":%g,\"tfetWarn\":%g,\"sensMs\":%lu,\"pendKB\":%lu,\"bifN\":%u,"
      "\"otaRestartMs\":%lu,\"otaRebootMs\":%lu,\"otaConfirmMs\":%lu,\"calMasses\":[%s],\"calDrum\":[%s],\"calDet\":%g,\"calMax\":%u,\"calWaitMs\":%lu,\"uncK\":%g,"
      "\"spin\":{\"dt\":%g,\"n\":%u,\"s\":%g,\"half\":%g,\"loc\":%u,\"fit\":%u},"
      "\"reqMs\":%lu,\"slowMs\":%lu,\"stateMs\":%lu,\"runPollMs\":%lu,\"runMs\":%lu,\"runStuckMs\":%lu,\"cmdRepollMs\":%lu,"
      "\"busyMs\":%lu,\"clockKeepMs\":%lu,\"stopStaleMs\":%lu,\"stopTickMs\":%lu,\"reopenMs\":%lu,\"filesMs\":%lu,\"fmtMs\":%lu,\"noteMs\":%lu,\"vsyncFlashMs\":%lu,\"vsyncShowMs\":%lu,"
      "\"atTgt\":%g,\"settleTol\":%g,\"kmhMin\":%g,\"minEpoch\":%lu,\"cs\":{\"min\":%g,\"beta\":%g,\"d\":%g,\"hyst\":%g,\"reset\":%g},\"steps\":%s}}",
      static_cast<unsigned long>(LINK_TIMEOUT_MS), static_cast<unsigned long>(WEBUI_POLL_MS), AIRSPY_BATT_LOW_PCT, static_cast<unsigned long>(AIRSPY_BOOK_VALUES_MS), MOTOR_TEMP_WARN_C, FET_TEMP_WARN_C,
      static_cast<unsigned long>(SENSOR_ACTIVE_MS), static_cast<unsigned long>(RAWLOG_PEND_WARN_KB), static_cast<unsigned>(BIFILAR_N_DEFAULT),
      static_cast<unsigned long>(OTA_RESTART_MS), static_cast<unsigned long>(OTA_REBOOT_MS), static_cast<unsigned long>(OTA_CONFIRM_MS),
      ms, md, CAL_DETECT_FRAC, static_cast<unsigned>(CAL_MAX_POINTS), static_cast<unsigned long>(CAL_READ_TIMEOUT_MS), UNC_K_REL,
      SPIN_ETA_SAMPLE_S, static_cast<unsigned>(SPIN_ETA_MIN_PTS), SPIN_ETA_MIN_S, SPIN_ETA_HALF_S,
      static_cast<unsigned>(SPIN_ETA_LOCAL_N), static_cast<unsigned>(SPIN_ETA_FIT_N),
      static_cast<unsigned long>(WEBUI_REQ_TIMEOUT_MS), static_cast<unsigned long>(WEBUI_SLOW_TIMEOUT_MS),
      static_cast<unsigned long>(WEBUI_STATE_TIMEOUT_MS), static_cast<unsigned long>(WEBUI_RUN_POLL_MS),
      static_cast<unsigned long>(WEBUI_RUN_TIMEOUT_MS), static_cast<unsigned long>(WEBUI_RUN_POLL_STUCK_MS),
      static_cast<unsigned long>(WEBUI_CMD_REPOLL_MS), static_cast<unsigned long>(WEBUI_BTN_BUSY_MAX_MS),
      static_cast<unsigned long>(WEBUI_CLOCK_KEEP_MS),
      static_cast<unsigned long>(WEBUI_STOP_STALE_MS), static_cast<unsigned long>(WEBUI_STOP_TICK_MS),
      static_cast<unsigned long>(WEBUI_RUN_REOPEN_MS), static_cast<unsigned long>(WEBUI_FILES_REFRESH_MS),
      static_cast<unsigned long>(WEBUI_FORMAT_START_MS), static_cast<unsigned long>(NOTE_SHOW_MS),
      static_cast<unsigned long>(VSYNC_FLASH_MS), static_cast<unsigned long>(VSYNC_SHOW_MS),
      RAMP_AT_TARGET_KMH, SETTLE_TOL_KMH, WEBUI_KMH_SHOW_MIN, static_cast<unsigned long>(WALLCLOCK_MIN_EPOCH),
      WEBUI_CS_MIN_HZ, WEBUI_CS_BETA, WEBUI_CS_D_HZ, WEBUI_CS_HYST_KG, WEBUI_CS_RESET_S, steps);
    if (w <= 0 || static_cast<size_t>(w) >= len - u + 1) { buf[u - 1] = '}'; buf[u] = '\0'; return; }
  }

  // Time of the last change per setting (settings::stampsJson), since 2026-11-26.
  const size_t u2 = strlen(buf);
  if (u2 < 2 || buf[u2 - 1] != '}' || len - u2 < 8) return;
  int k = snprintf(buf + u2 - 1, len - u2 + 1, ",\"chg\":");
  if (k <= 0) return;
  const size_t at = u2 - 1 + k;
  const size_t w = settings::stampsJson(buf + at, len - at);
  if (at + w + 2 <= len) { buf[at + w] = '}'; buf[at + w + 1] = '\0'; }
  else { buf[u2 - 1] = '}'; buf[u2] = '\0'; return; }   // does not fit: better without than broken JSON

  // Stand revision and firmware commit (Setup), since 2026-11-26.
  char rev[2 * STAND_REV_LEN + 8];
  calc::jsonStr(rev, sizeof(rev), settings::standRev());
  const size_t u3 = strlen(buf);
  const int r = snprintf(buf + u3 - 1, len - u3 + 1, ",\"rev\":%s,\"commit\":\"" FW_COMMIT "\"}", rev);
  if (r <= 0 || static_cast<size_t>(r) >= len - u3 + 1) { buf[u3 - 1] = '}'; buf[u3] = '\0'; return; }

  // Valve servo (bleeder.h, Setup buttons), since 2026-12-07: range and steps of the buttons, the pulse last driven and the
  // taught positions (0 = not taught).
  {
    const size_t uv = strlen(buf);
    // bt: bleed test [phase, doser phase, target bar, default step, km/h, default window, end bar, stages done, to the start pressure]; bc: [wait s, last AirSpy lag s, wait range s]
    char btT[12], btE[12]; num(btT, sizeof(btT), bleedtest::target(), 2); num(btE, sizeof(btE), bleedtest::endBar(), 2);
    // sh: 1 = Manual Bleed under way (bleeder::blip); pa: valve pass [valve angle deg, latency ms, max ms, half window deg, last from deg, to deg, latency deg];
    // bs: bleed test status [start bar, doses, last drop bar, s since the last dose or phase start]
    const calc::BleedPassWin pw = bleeder::lastPassWin();
    char paOff[12], paS[12], paE[12], paL[12], bsStart[12], bsDrop[12];
    num(paOff, sizeof(paOff), settings::bleedOffsetDeg(), 0); num(paS, sizeof(paS), pw.sDeg, 0);
    num(paE, sizeof(paE), isnan(pw.eDeg) ? NAN : fmodf(pw.eDeg, 360.0f), 0); num(paL, sizeof(paL), bleeder::lastPassLeadDeg(), 0);
    num(bsStart, sizeof(bsStart), bleedtest::startBar(), 2); num(bsDrop, sizeof(bsDrop), bleedtest::doser().lastDrop, 3);
    const int wv = snprintf(buf + uv - 1, len - uv + 1, ",\"valve\":{\"usMin\":%u,\"usMax\":%u,\"usStep\":%u,\"usCoarse\":%u,\"at\":%u,\"bt\":[%d,%d,%s,%.2f,%.0f,%.2f,%s,%u,%d],\"bc\":[%.0f,%.0f,%.0f,%.0f],\"zero\":%u,\"press\":%u,\"sh\":%d,\"pa\":[%s,%.0f,%.0f,%.0f,%s,%s,%s],\"bs\":[%s,%u,%s,%lu]}}",
      static_cast<unsigned>(BLEED_US_MIN), static_cast<unsigned>(BLEED_US_MAX), static_cast<unsigned>(BLEED_US_STEP),
      static_cast<unsigned>(BLEED_US_COARSE), static_cast<unsigned>(bleeder::atUs()),
      static_cast<int>(bleedtest::phase()), static_cast<int>(bleedtest::doserPhase()), btT, BLEED_STEP_BAR, BLEED_KMH, BLEED_WIN_BAR, btE, static_cast<unsigned>(bleedtest::stage()), bleedtest::pre() ? 1 : 0, settings::bleedWaitMs() / 1000.0f, bleeder::lastSettleMs() / 1000.0f,
      BLEED_WAIT_SET_MIN_MS / 1000.0f, BLEED_WAIT_SET_MAX_MS / 1000.0f, static_cast<unsigned>(settings::bleedZeroUs()),
      static_cast<unsigned>(settings::bleedPressUs()), bleeder::manualOpen() ? 1 : 0,
      paOff, settings::bleedLeadMs(), BLEED_LEAD_MAX_MS, BLEED_PASS_HALF_DEG, paS, paE, paL,
      bsStart, static_cast<unsigned>(bleedtest::doser().b.tries), bsDrop, static_cast<unsigned long>(bleedtest::phaseS()));
    if (wv <= 0 || static_cast<size_t>(wv) >= len - uv + 1) { buf[uv - 1] = '}'; buf[uv] = '\0'; return; }
  }

  // Calibration (calib.h), since 2026-11-26: validity of the stored factor always, the
  // procedure while it is open.
  char why[160], whyJ[200];
  const int8_t cv = calib::validity(why, sizeof(why));
  calc::jsonStr(whyJ, sizeof(whyJ), why);
  const size_t u4 = strlen(buf);
  const int q = snprintf(buf + u4 - 1, len - u4 + 1, ",\"calV\":%d,\"calWhy\":%s}", cv, whyJ);
  if (q <= 0 || static_cast<size_t>(q) >= len - u4 + 1) { buf[u4 - 1] = '}'; buf[u4] = '\0'; return; }
  const size_t u5 = strlen(buf);
  const size_t c = calib::json(buf + u5 - 1, len - u5 - 1);
  if (c > 0 && u5 - 1 + c + 2 <= len) { buf[u5 - 1 + c] = '}'; buf[u5 + c] = '\0'; }
  else { buf[u5 - 1] = '}'; buf[u5] = '\0'; }   // no calibration open: nothing to add

  // Network and upload (net.h, upload.h), since 2026-11-30: "net":{..., "up":{...}}.
  static char nj[900], up[240];   // static: the web task's stack is tight (2026-11-30)
  const size_t nn = net::json(nj, sizeof(nj));
  if (!nn || !upload::json(up, sizeof(up))) return;
  const size_t u6 = strlen(buf);
  const int w6 = snprintf(buf + u6 - 1, len - u6 + 1, ",\"net\":%.*s,\"up\":%s}}", static_cast<int>(nn - 1), nj, up);
  if (w6 <= 0 || static_cast<size_t>(w6) >= len - u6 + 1) { buf[u6 - 1] = '}'; buf[u6] = '\0'; }

  // Firmware update over WLAN (ota.h): the page's "Updating" overlay.
  char oj[40];
  const size_t u7 = strlen(buf);
  if (!ota::json(oj, sizeof(oj))) return;
  const int w7 = snprintf(buf + u7 - 1, len - u7 + 1, ",\"ota\":%s}", oj);
  if (w7 <= 0 || static_cast<size_t>(w7) >= len - u7 + 1) { buf[u7 - 1] = '}'; buf[u7] = '\0'; }
}

// Load cell and controller for the viewers (builder 2026-12-03: "as with control"): the same keys as
// in build(), so the page paints both with one function.
static void liveFields(char* buf, size_t len) {
  const vesc::Values& v = vesc::values();
  const bool ok = vesc::connected();
  long mean = 0, ripple = 0;
  torque::displayStats(mean, ripple);
  const float fN = torque::newtons();
  char sPct[16], sKg[16], sTmot[16];
  num(sPct, sizeof(sPct), isnan(fN) ? NAN : fabsf(fN) / LOADCELL_CAPACITY_N * 100.0f, 1);
  num(sKg,  sizeof(sKg),  isnan(fN) ? NAN : fN / GRAVITY_MS2, 3);
  num(sTmot, sizeof(sTmot), (!ok || v.tempMotor < MOTOR_TEMP_OPEN_C) ? NAN : v.tempMotor, 1);
  snprintf(buf, len,
    "\"cal\":%s,\"taring\":%s,\"pct\":%s,\"kg\":%s,\"ripple\":%ld,\"counts\":%ld,\"npc\":%.8f,\"arm\":%.4f,"
    "\"fsN\":%.1f,\"maxN\":%.1f,\"preN\":%.2f,\"g\":%.5f,\"mMin\":%.2f,\"mMax\":%.2f,\"stopMin\":%.0f,\"stopMax\":%.0f,\"stopBar\":%.0f,"
    "\"link\":%s,\"imot\":%.2f,\"iin\":%.2f,\"watt\":%.0f,\"vin\":%.1f,\"tmot\":%s,\"tfet\":%.1f",
    settings::calibrated() ? "true" : "false", torque::tareBusy() ? "true" : "false", sPct, sKg, ripple,
    mean - torque::tareOffset(), settings::loadcellNPerCount(), settings::torqueArmM(),
    LOADCELL_CAPACITY_N, MAX_FORCE_N, CELL_PRELOAD_N, GRAVITY_MS2, MEAS_TORQUE_MIN_NM, MEAS_TORQUE_MAX_NM,
    RUN_STOP_MIN_PCT, RUN_STOP_MAX_PCT, RUN_STOP_BAR_PCT,
    ok ? "true" : "false", ok ? v.currentMotor : 0.0f, ok ? v.currentIn : 0.0f, ok ? v.vIn * v.currentIn : 0.0f,
    ok ? v.vIn : 0.0f, sTmot, ok ? v.tempFet : 0.0f);
}

void status(char* buf, size_t len) {
  char kmh[16], tgt[16], tire[200], nw[16], nd[16], uw[16], um[16], oj[40], lift[48], bl[24], sp[48], sq[40];
  static auto& err = psram<char[200]>();   // web task only, its stack and the internal RAM are tight
  static auto& rj  = psram<char[560]>();
  static auto& up  = psram<char[240]>();
  static auto& lf  = psram<char[480]>();
  char steps[STEPS_JSON_MAX]; run::stepsJson(steps, sizeof(steps));
  liveFields(lf, sizeof(lf));
  num(kmh, sizeof(kmh), revsrc::kmh(), 1);
  const Motion mo = motion();
  num(tgt, sizeof(tgt), speedctl::targetKmh(), 1);
  tireFields(tire, sizeof(tire));
  liftFields(lift, sizeof(lift)); bleedFields(bl, sizeof(bl)); spinFields(sp, sizeof(sp)); seqFields(sq, sizeof(sq));
  num(nd,  sizeof(nd),  revsrc::revPerSec() * 60.0f, 1);
  num(nw,  sizeof(nw),  speed::wheelRevPerSec() * 60.0f, 1);
  num(uw,  sizeof(uw),  wheel::circumferenceM() * 1000.0f, 0);
  num(um,  sizeof(um),  settings::wheelCircM() * 1000.0f, 0);
  calc::jsonStr(err, sizeof(err), console::currentError());
  run::statusJson(rj, sizeof(rj));
  if (!upload::json(up, sizeof(up))) snprintf(up, sizeof(up), "null");
  if (!ota::json(oj, sizeof(oj))) snprintf(oj, sizeof(oj), "null");
  const int n = snprintf(buf, len,
    "{\"build\":\"%s\",\"commit\":\"%s\",\"pollMs\":%lu,\"linkMs\":%lu,\"reqMs\":%lu,\"steps\":%s,\"cs\":{\"min\":%g,\"beta\":%g,\"d\":%g,\"hyst\":%g,\"reset\":%g},\"ws\":{\"port\":%u,\"aliveMs\":%lu,\"staleMs\":%lu,\"retryMs\":%lu},\"ms\":%lu,\"otaRestartMs\":%lu,\"otaRebootMs\":%lu,\"otaConfirmMs\":%lu,\"kmh\":%s,\"target\":%s,\"driving\":%s,\"mot\":\"%s\",\"trend\":\"%s\",\"phase\":\"%s\","
    "%s,\"nDrum\":%s,\"nWheel\":%s,\"uWheel\":%s,\"uWheelMem\":%s,\"lift\":%s,\"bleed\":%s,\"spin\":%s,\"seq\":%s,\"still\":%.1f,"
    "\"tWarn\":[%g,%g],\"rec\":[%d,%lu,%d],\"err\":%s,\"run\":%s,\"up\":%s,\"ota\":%s,\"vsync\":[%lu,%lu],\"vsyncMs\":[%lu,%lu],%s}",
    uifile::buildId(), FW_COMMIT, static_cast<unsigned long>(WEBUI_VIEW_POLL_MS), static_cast<unsigned long>(LINK_TIMEOUT_MS),
    static_cast<unsigned long>(WEBUI_REQ_TIMEOUT_MS), steps, WEBUI_CS_MIN_HZ, WEBUI_CS_BETA, WEBUI_CS_D_HZ, WEBUI_CS_HYST_KG, WEBUI_CS_RESET_S,
    static_cast<unsigned>(WEBUI_WS_PORT), static_cast<unsigned long>(WEBUI_WS_ALIVE_MS), static_cast<unsigned long>(WEBUI_WS_STALE_MS),
    static_cast<unsigned long>(WEBUI_WS_RETRY_MS),
    static_cast<unsigned long>(millis()), static_cast<unsigned long>(OTA_RESTART_MS), static_cast<unsigned long>(OTA_REBOOT_MS),
    static_cast<unsigned long>(OTA_CONFIRM_MS),
    kmh, tgt, vesc::driving() ? "true" : "false", mo.mot, mo.trend, state::name(), tire, nd, nw, uw, um, lift, bl, sp, sq, STANDSTILL_KMH,
    MOTOR_TEMP_WARN_C, FET_TEMP_WARN_C, rawlog::active() ? 1 : 0, static_cast<unsigned long>(rawlog::bytesWritten() / 1024), rawlog::manual() ? 1 : 0, err, rj, up, oj,
    static_cast<unsigned long>(videosync::count()), static_cast<unsigned long>(videosync::atMs()),
    static_cast<unsigned long>(VSYNC_FLASH_MS), static_cast<unsigned long>(VSYNC_SHOW_MS), lf);
  if (n <= 0 || static_cast<size_t>(n) >= len) snprintf(buf, len, "{}");
}

}  // namespace statejson
