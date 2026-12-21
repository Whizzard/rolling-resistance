#include "settings.h"
#include <stddef.h>
#include "config.h"
#include "calc/wheelmodel.h"
#include <Preferences.h>
#include <atomic>
#include "storage.h"
#include "speed.h"
#include "wallclock.h"

namespace settings {
namespace {

Preferences g_nvs;

// Keys are limited to 15 characters (NVS).
// Renamed from "pruefstand" on 2026-11-25; the values stored under it are gone with that
// (development, loss acceptable per the builder): redetermine calibration, circumference, models.
constexpr char NS[]      = "teststand";
constexpr char K_DRUM[]  = "drum_u";
constexpr char K_ARM[]   = "arm";
constexpr char K_NPC[]   = "n_per_count";
constexpr char K_NPC_T[] = "npc_epoch";   // local time of the calibration, 0 = unknown
uint32_t g_npcEpoch = 0;
constexpr char K_DIR[]   = "dir_sign";
constexpr char K_PLAT[]  = "plateaus";
constexpr char K_TARE[]  = "tare";
constexpr char K_LOAD[]  = "load_n";
constexpr char K_A0[] = "a0"; constexpr char K_B0[] = "b0";
// Where the idle-loss model is valid (2026-11-30): speed range of its pre-run and the stand
// revision it was measured on. Missing = not adoptable (models from before).
constexpr char K_B_VMIN[] = "b_vmin"; constexpr char K_B_VMAX[] = "b_vmax"; constexpr char K_B_REV[] = "b_rev";
constexpr char K_A1[] = "a1"; constexpr char K_B1[] = "b1";
constexpr char K_MWHEEL[] = "m_wheel";
constexpr char K_UWHEEL[] = "u_wheel";
constexpr char K_JWHEEL[] = "j_wheel";   // measured J_wheel, bifilar pendulum
constexpr char K_LD0[] = "ld_nowheel";   // wheel load at the axle WITHOUT the wheel, measured (2026-11-30)
constexpr char K_LD_EMPTY[] = "ld_empty"; constexpr char K_LD_WEIGHT[] = "ld_weight"; constexpr char K_LD_ARM[] = "ld_arm";
constexpr char K_RM_TIRE[] = "rm_tire"; constexpr char K_RM_WHEEL[] = "rm_wheel";   // holds the rim
constexpr char K_RM_HUB[] = "rm_hub"; constexpr char K_RM_NOTE[] = "rm_note";
constexpr char K_RM_ETRTO[] = "rm_etrto"; constexpr char K_RM_TUBE[] = "rm_tube";
constexpr char K_RM_BAR[] = "rm_bar"; constexpr char K_RM_TEMP[] = "rm_temp"; constexpr char K_RM_LOAD[] = "rm_load"; constexpr char K_RM_POS[] = "rm_pos";
constexpr char K_ARMCAL[] = "arm_at_cal"; // cell arm at calibration
constexpr char K_REV[] = "stand_rev";       // stand revision, free text (2026-11-26)
constexpr char K_AIRSPY[] = "airspy";       // chosen AirSpy name (2026-11-29); hardware, survives a reset
constexpr char K_PEND_L[] = "pend_len";      // bifilar pendulum: thread length, m (builder 2026-12-15: the last one is kept)
constexpr char K_PEND_D[] = "pend_span";     // bifilar pendulum: thread spacing, m
// arm pendulum (2026-12-16): scale reading g and its distance from the axis m, T0 and its standard error of the empty arm s
constexpr char K_PARM_G[] = "parm_g"; constexpr char K_PARM_R[] = "parm_r"; constexpr char K_PARM_T0[] = "parm_t0"; constexpr char K_PARM_U[] = "parm_u";
constexpr char K_HALLF[] = "hall_pcnt";      // Hall glitch filter on the pulse counters (speed.h, 2026-12-10); survives a reset
constexpr char K_NET[] = "net_mode";        // network mode (net.h, 2026-11-30); survives a reset
constexpr char K_CALREC[] = "cal_rec";      // CalRecord as bytes (2026-11-26)
constexpr char K_TIMING[] = "run_timing";  // calc::Timing as bytes (2026-11-29)
// Drum inertia learned in the run-ups (drum and motor rotor, without the wheel), the drum circumference
// it belongs to, and how many run-ups it is made of (2026-12-08; "j_drive" of 2026-12-07 is no longer read).
constexpr char K_MARKS[] = "marks"; constexpr char K_MARKS_U[] = "marks_u";   // drum marks learned from the motor, on which drum (2026-12-08)
constexpr char K_LOSS_A0[] = "loss_a0"; constexpr char K_LOSS_B0[] = "loss_b0"; constexpr char K_LOSS_U[] = "loss_u";   // idle loss learned from coast-downs, on which drum (2026-12-08)
// Since the afternoon of 2026-12-08 from the load cell: "j_cell*"; the "j_drum*" learned from the
// motor current the same morning is no longer read (7.5 % lower, kt calculated).
constexpr char K_JDRUM[] = "j_cell"; constexpr char K_JDRUM_U[] = "j_cell_u"; constexpr char K_JDRUM_N[] = "j_cell_n";
constexpr char K_BL_ZERO[] = "bl_zero"; constexpr char K_BL_PRESS[] = "bl_press";   // taught servo positions, us (2026-12-07)
constexpr char K_BLEED[] = "bleed";        // wait after a dose for the AirSpy, valve angle, servo latency (2026-12-09)
constexpr char K_LIFT[] = "lift";          // wheel lift (lift.h): on, reversed, travel s, old buffer s as bytes (2026-12-08); hardware, survives a reset
constexpr char K_WORG[] = "wm_org";        // origin of the wheel model (WheelOrigin as bytes, 2026-11-26)
constexpr uint8_t WORG_VER = 2;            // first byte of the blob; a different layout is ignored

// TIMESTAMP PER VALUE (since 2026-11-26): when it was last changed, local time of the
// browser in s (wallclock.h), in NVS under "t_<key>". For display in the
// setup. UINT32_MAX = never set, the default from config.h applies; 0 = set,
// but without a clock (console only, or saved before 2026-11-26).
// "calib_arm" and "ctrl_kg" (calibration arm, check weight) were dropped on 2026-11-28 with
// the direct calibration; old NVS entries under these keys are simply no longer read.
const char* const STAMPED[] = {K_DRUM, K_ARM, K_NPC, K_DIR, K_PLAT, K_TARE, K_LOAD,
                               K_A0, K_A1, K_MWHEEL, K_UWHEEL, K_JWHEEL, K_ARMCAL,
                               K_LD_EMPTY, K_LD_WEIGHT, K_LD_ARM, K_REV, K_LD0, K_BL_ZERO, K_BL_PRESS};
constexpr size_t STAMP_N = sizeof(STAMPED) / sizeof(STAMPED[0]);
uint32_t g_stamp[STAMP_N];

int stampIndex(const char* k) {
  for (size_t i = 0; i < STAMP_N; i++) if (strcmp(STAMPED[i], k) == 0) return static_cast<int>(i);
  return -1;
}
constexpr size_t KEY_BYTES = 16;   // NVS: keys of at most 15 characters
void stampKey(char* out, const char* k) { snprintf(out, KEY_BYTES, "t_%s", k); }
// The time of a change, taken when the value changes (in RAM; service() writes it with the value).
void touch(const char* k) { const int i = stampIndex(k); if (i >= 0) g_stamp[i] = wallclock::now(); }
void unset(const char* k) { const int i = stampIndex(k); if (i >= 0) g_stamp[i] = UINT32_MAX; }
bool isUnset(const char* k) { const int i = stampIndex(k); return i >= 0 && g_stamp[i] == UINT32_MAX; }
// Call only with NVS open (for writing).
void writeStamp(const char* k) {
  const int i = stampIndex(k);
  if (i < 0) return;
  char tk[KEY_BYTES]; stampKey(tk, k);
  g_nvs.putUInt(tk, g_stamp[i]);
}

// DEFERRED NVS WRITES (since 2026-12-06). A setter changes the value in RAM at once and marks
// its item; service() writes the marked items once the drum stands (storage::flashWritable(),
// 10-firmware §11.1: every flash write locks the cache and with it the non-IRAM Hall ISRs).
// Until then wheel.cpp stored the wheel circumference every WHEEL_CIRC_STORE_MS while driving.
enum Item : uint8_t { I_DRUM, I_ARM, I_NPC, I_DIR, I_PLAT, I_TARE, I_LOAD, I_BASE, I_WMODEL,
                      I_MWHEEL, I_UWHEEL, I_JWHEEL, I_LD_EMPTY, I_LD_WEIGHT, I_LD_ARM, I_LD0,
                      I_REV, I_AIR, I_NET, I_CALREC, I_TIMING, I_WORG, I_RUNMETA, I_BL_ZERO, I_BL_PRESS, I_JDRUM, I_LOSS, I_MARKS, I_LIFT, I_BLEED, I_HALLF, I_PEND, I_N };
static_assert(I_N <= 32, "one bit per item in g_dirty");
const char* const ITEM_NAME[I_N] = {"drum circumference", "cell arm", "calibration factor", "direction",
  "measuring speeds", "tare", "load", "no-load model", "wheel model", "wheel mass", "wheel circumference",
  "J_wheel", "lever scale empty", "lever scale weight", "lever scale arm", "load without wheel",
  "stand revision", "AirSpy choice", "network mode", "calibration record", "run timing",
  "wheel model origin", "run inputs", "servo rest", "servo press", "drum inertia", "coast-down loss", "drum marks", "wheel lift", "valve timing", "Hall glitch filter", "pendulum"};
std::atomic<uint32_t> g_dirty{0};
std::atomic<bool>     g_clearReq{false};   // reset(): clear the namespace before the next writes
void mark(Item i) { g_dirty.fetch_or(1UL << i); }

// AirSpy choice: written by the main loop or web task, copied by the BLE task (airspyPickCopy).
portMUX_TYPE g_airMux = portMUX_INITIALIZER_UNLOCKED;

float g_drum  = DRUM_CIRCUMFERENCE_M;
float g_arm   = TORQUE_ARM_M;
float g_npc   = LOADCELL_N_PER_COUNT;
int8_t g_dir  = static_cast<int8_t>(VESC_DIRECTION_SIGN);

long    g_tare  = 0;
float   g_load  = LOAD_DEFAULT_N;
float   g_a0 = NAN, g_b0 = NAN, g_a1 = NAN, g_b1 = NAN, g_mWheel = WHEEL_MASS_DEFAULT_KG;
float   g_bVmin = NAN, g_bVmax = NAN; char g_bRev[STAND_REV_LEN + 1] = "";
float   g_uWheel = NAN;
float   g_jWheel = NAN;
float   g_armCal = NAN;
char    g_rev[STAND_REV_LEN + 1] = "";
char    g_air[AIRSPY_NAME_LEN + 1] = "";
uint8_t g_net = NET_MODE_DEFAULT;
uint8_t g_hallF = HALL_PCNT_DEFAULT ? 1 : 0;
float   g_pendL = NAN, g_pendD = NAN;   // bifilar pendulum length and spacing, m; NAN = not entered
float   g_armG = NAN, g_armR = NAN, g_armT0 = NAN, g_armU = NAN;   // arm pendulum; NAN = not entered / measured
CalRecord g_calRec = {};
calc::Timing g_timing;           // learned run times (calc/runtime.h), start values while empty
RunMeta g_rm = {"", "", "", "", "", "", NAN, NAN, NAN, 0};
WheelOrigin g_wo = {};
float   g_ldEmpty = LOAD_EMPTY_KG, g_ldWeight = LOAD_WEIGHT_KG, g_ldArm = LOAD_ARM_A_M;
float   g_ld0 = LOAD_NO_WHEEL_KG;   // load without wheel, measured (loadNoWheelKg)
// rev sits in what was padding before 2026-12-09 (zero then); bufferS is only read to fold an old
// buffer into the travel time (builder 2026-12-09: one time), same size so the record still loads.
struct LiftCfg { uint8_t on, rev; float travelS, bufferS; };   // rev unused since 2026-12-13 (direction fixed in config.h), kept for the stored layout
LiftCfg g_lift = {0, 0, NAN, 0.0f};   // travel TBD until set in Setup (no datasheet speed)
struct BleedCfgN { uint32_t waitMs; float offDeg, leadMs; };
BleedCfgN g_bleed = {BLEED_WAIT_MIN_MS, NAN, BLEED_LEAD_MS};
float g_jDrum = NAN, g_jDrumU = NAN;   // learned drum inertia, the drum circumference it was learned on
uint16_t g_jDrumN = 0;
uint8_t g_marksN = 0; float g_marksU = NAN;   // drum marks learned from the motor, the drum they are on
float g_lossA0 = NAN, g_lossB0 = NAN, g_lossU = NAN;   // idle loss learned from coast-downs, the drum it is of
uint16_t g_blZero = BLEED_ZERO_US, g_blPress = BLEED_PRESS_US;   // servo positions, 0 = not taught
float   g_plat[PLATEAU_MAX];
uint8_t g_platN = 0;

// Two speeds count as the same if they differ by less than
// PLATEAU_SAME_KMH -- 28.8 should not stand next to 28.80001.
inline bool samePlateau(float a, float b) { return fabsf(a - b) < PLATEAU_SAME_KMH; }
inline bool okPlateau(float v) { return v >= V_MIN_KMH && v <= V_MAX_KMH; }

void defaultPlateaus() {
  g_platN = 0;
  for (uint8_t i = 0; i < PLATEAU_COUNT && i < PLATEAU_MAX; i++) g_plat[g_platN++] = PLATEAUS_KMH[i];
}

// Sort and remove duplicates; insertion sort, the list is short.
void tidyPlateaus() {
  for (uint8_t i = 1; i < g_platN; i++) {
    const float v = g_plat[i];
    int8_t j = i - 1;
    while (j >= 0 && g_plat[j] > v) { g_plat[j + 1] = g_plat[j]; j--; }
    g_plat[j + 1] = v;
  }
  uint8_t n = 0;
  for (uint8_t i = 0; i < g_platN; i++) {
    if (!okPlateau(g_plat[i])) continue;
    if (n > 0 && samePlateau(g_plat[n - 1], g_plat[i])) continue;
    g_plat[n++] = g_plat[i];
  }
  g_platN = n;
}

bool storePlateaus() { touch(K_PLAT); mark(I_PLAT); return true; }

// Plausibility limits (config.h). Deliberately wide: they are meant to catch typos by
// powers of ten, not to patronise the design.
inline bool okDrum(float m)  { return m > DRUM_CIRC_MIN_M && m < DRUM_CIRC_MAX_M; }
inline bool okArm(float m)   { return m > TORQUE_ARM_MIN_M && m < TORQUE_ARM_MAX_M; }
inline bool okNpc(float x)   { return x > 0.0f && x < LOADCELL_NPC_MAX; }
inline bool okServoUs(uint16_t us) { return us == 0 || (us >= BLEED_US_MIN && us <= BLEED_US_MAX); }

}  // namespace

void begin() {
  for (size_t i = 0; i < STAMP_N; i++) g_stamp[i] = UINT32_MAX;
  // On the very first start the namespace does not exist yet, and a read-only
  // open then reports "nvs_open failed: NOT_FOUND" as an ERROR on the console.
  // It is caught, but a red error line at start that is no error at all costs
  // time searching next time. So open once for writing: that creates the
  // namespace without writing anything into it.
  if (g_nvs.begin(NS, false)) g_nvs.end();

  // Open read-only and close again at once -- the NVS handle should not stay
  // open for the whole runtime.
  // Check every key for existence first: a getFloat on a missing key logs
  // "nvs_get_blob len fail ... NOT_FOUND" as an ERROR on the console -- the same
  // false red line as above.
  if (g_nvs.begin(NS, true)) {
    if (g_nvs.isKey(K_DRUM))  g_drum = g_nvs.getFloat(K_DRUM,  DRUM_CIRCUMFERENCE_M);
    if (g_nvs.isKey(K_ARM))   g_arm  = g_nvs.getFloat(K_ARM,   TORQUE_ARM_M);
    if (g_nvs.isKey(K_NPC))   g_npc  = g_nvs.getFloat(K_NPC,   LOADCELL_N_PER_COUNT);
    g_npcEpoch = g_nvs.getUInt(K_NPC_T, 0);
    if (g_nvs.isKey(K_DIR))   g_dir  = g_nvs.getChar(K_DIR, static_cast<int8_t>(VESC_DIRECTION_SIGN));
    if (g_nvs.isKey(K_TARE))  g_tare = g_nvs.getLong(K_TARE, 0);
    if (g_nvs.isKey(K_LOAD))  g_load = g_nvs.getFloat(K_LOAD, LOAD_DEFAULT_N);
    if (g_nvs.isKey(K_A0)) g_a0 = g_nvs.getFloat(K_A0, NAN);
    if (g_nvs.isKey(K_B_VMIN)) g_bVmin = g_nvs.getFloat(K_B_VMIN, NAN);
    if (g_nvs.isKey(K_B_VMAX)) g_bVmax = g_nvs.getFloat(K_B_VMAX, NAN);
    if (g_nvs.isKey(K_B_REV)) g_nvs.getString(K_B_REV, g_bRev, sizeof(g_bRev));
    if (g_nvs.isKey(K_B0)) g_b0 = g_nvs.getFloat(K_B0, NAN);
    if (g_nvs.isKey(K_A1)) g_a1 = g_nvs.getFloat(K_A1, NAN);
    if (g_nvs.isKey(K_B1)) g_b1 = g_nvs.getFloat(K_B1, NAN);
    if (g_nvs.isKey(K_MWHEEL)) g_mWheel = g_nvs.getFloat(K_MWHEEL, NAN);
    if (g_nvs.isKey(K_UWHEEL)) g_uWheel = g_nvs.getFloat(K_UWHEEL, NAN);
    if (g_nvs.isKey(K_JWHEEL)) g_jWheel = g_nvs.getFloat(K_JWHEEL, NAN);
    if (g_nvs.isKey(K_ARMCAL)) g_armCal = g_nvs.getFloat(K_ARMCAL, NAN);
    if (g_nvs.isKey(K_REV))    g_nvs.getString(K_REV, g_rev, sizeof(g_rev));
    if (g_nvs.isKey(K_AIRSPY)) g_nvs.getString(K_AIRSPY, g_air, sizeof(g_air));
    if (g_nvs.isKey(K_NET)) g_net = g_nvs.getUChar(K_NET, NET_MODE_DEFAULT);
    if (g_nvs.isKey(K_PEND_L)) g_pendL = g_nvs.getFloat(K_PEND_L, NAN);
    if (g_nvs.isKey(K_PEND_D)) g_pendD = g_nvs.getFloat(K_PEND_D, NAN);
    if (g_nvs.isKey(K_PARM_G)) g_armG = g_nvs.getFloat(K_PARM_G, NAN);
    if (g_nvs.isKey(K_PARM_R)) g_armR = g_nvs.getFloat(K_PARM_R, NAN);
    if (g_nvs.isKey(K_PARM_T0)) g_armT0 = g_nvs.getFloat(K_PARM_T0, NAN);
    if (g_nvs.isKey(K_PARM_U)) g_armU = g_nvs.getFloat(K_PARM_U, NAN);
    if (g_nvs.isKey(K_HALLF)) g_hallF = g_nvs.getUChar(K_HALLF, HALL_PCNT_DEFAULT ? 1 : 0) ? 1 : 0;
    if (g_nvs.isKey(K_CALREC)) {
      // Older records end before linPctLoad (before 2026-11-28) or before leverM (before
      // 2026-12-21); read them as far as they go.
      const size_t len = g_nvs.getBytesLength(K_CALREC);
      if (len == sizeof(CalRecord) || len == offsetof(CalRecord, leverM) || len == offsetof(CalRecord, linPctLoad)) {
        g_nvs.getBytes(K_CALREC, &g_calRec, len);
        if (len <= offsetof(CalRecord, linPctLoad)) g_calRec.linPctLoad = NAN;
        if (len <= offsetof(CalRecord, leverM)) { g_calRec.leverM = NAN; g_calRec.stringM = NAN; }
        if (g_calRec.ver != 1 && g_calRec.ver != 2) g_calRec = CalRecord();
      }
    }
    if (g_nvs.isKey(K_BL_ZERO))   g_blZero  = static_cast<uint16_t>(g_nvs.getFloat(K_BL_ZERO, BLEED_ZERO_US));
    if (g_nvs.isKey(K_BLEED) && g_nvs.getBytesLength(K_BLEED) == sizeof(BleedCfgN)) g_nvs.getBytes(K_BLEED, &g_bleed, sizeof(BleedCfgN));
    if (g_nvs.isKey(K_LIFT) && g_nvs.getBytesLength(K_LIFT) == sizeof(LiftCfg)) {
      g_nvs.getBytes(K_LIFT, &g_lift, sizeof(LiftCfg));
      if (g_lift.rev > 1) g_lift.rev = 0;
      if (g_lift.bufferS > 0.0f) {   // before 2026-12-09: travel + buffer, now one time
        if (g_lift.travelS > 0.0f) g_lift.travelS = fminf(g_lift.travelS + g_lift.bufferS, LIFT_TRAVEL_MAX_S);
        g_lift.bufferS = 0.0f;
        g_nvs.putBytes(K_LIFT, &g_lift, sizeof(LiftCfg));
      }
    }
    if (g_nvs.isKey(K_MARKS_U)) { g_marksN = g_nvs.getUChar(K_MARKS, 0); g_marksU = g_nvs.getFloat(K_MARKS_U, NAN); }
    if (g_nvs.isKey(K_LOSS_U)) { g_lossA0 = g_nvs.getFloat(K_LOSS_A0, NAN); g_lossB0 = g_nvs.getFloat(K_LOSS_B0, NAN); g_lossU = g_nvs.getFloat(K_LOSS_U, NAN); }
    if (g_nvs.isKey(K_JDRUM) && g_nvs.isKey(K_JDRUM_U)) {
      g_jDrum = g_nvs.getFloat(K_JDRUM, NAN); g_jDrumU = g_nvs.getFloat(K_JDRUM_U, NAN); g_jDrumN = g_nvs.getUShort(K_JDRUM_N, 1);
    }
    if (g_nvs.isKey(K_BL_PRESS))  g_blPress = static_cast<uint16_t>(g_nvs.getFloat(K_BL_PRESS, BLEED_PRESS_US));
    if (g_nvs.isKey(K_LD_EMPTY))  g_ldEmpty  = g_nvs.getFloat(K_LD_EMPTY,  LOAD_EMPTY_KG);
    if (g_nvs.isKey(K_LD0))       g_ld0      = g_nvs.getFloat(K_LD0, LOAD_NO_WHEEL_KG);
    if (g_nvs.isKey(K_LD_WEIGHT)) g_ldWeight = g_nvs.getFloat(K_LD_WEIGHT, LOAD_WEIGHT_KG);
    if (g_nvs.isKey(K_LD_ARM))    g_ldArm    = g_nvs.getFloat(K_LD_ARM,    LOAD_ARM_A_M);
    if (g_nvs.isKey(K_RM_TIRE))  g_nvs.getString(K_RM_TIRE, g_rm.tire, sizeof(g_rm.tire));
    if (g_nvs.isKey(K_RM_WHEEL)) g_nvs.getString(K_RM_WHEEL, g_rm.rim, sizeof(g_rm.rim));
    if (g_nvs.isKey(K_RM_HUB))   g_nvs.getString(K_RM_HUB, g_rm.hub, sizeof(g_rm.hub));
    if (g_nvs.isKey(K_RM_NOTE))  g_nvs.getString(K_RM_NOTE, g_rm.note, sizeof(g_rm.note));
    if (g_nvs.isKey(K_RM_ETRTO)) g_nvs.getString(K_RM_ETRTO, g_rm.etrto, sizeof(g_rm.etrto));
    if (g_nvs.isKey(K_RM_TUBE))  g_nvs.getString(K_RM_TUBE, g_rm.tube, sizeof(g_rm.tube));
    if (g_nvs.isKey(K_RM_BAR))   g_rm.bar = g_nvs.getFloat(K_RM_BAR, NAN);
    if (g_nvs.isKey(K_RM_TEMP))  g_rm.tempC = g_nvs.getFloat(K_RM_TEMP, NAN);
    if (g_nvs.isKey(K_RM_LOAD))  g_rm.loadKg = g_nvs.getFloat(K_RM_LOAD, NAN);
    if (g_nvs.isKey(K_RM_POS))   g_rm.posMm = g_nvs.getInt(K_RM_POS, 0);
    for (size_t i = 0; i < STAMP_N; i++) {
      char tk[KEY_BYTES]; stampKey(tk, STAMPED[i]);
      g_stamp[i] = !g_nvs.isKey(STAMPED[i]) ? UINT32_MAX : (g_nvs.isKey(tk) ? g_nvs.getUInt(tk, 0) : 0);
    }
    if (g_nvs.isKey(K_TIMING) && g_nvs.getBytesLength(K_TIMING) == sizeof(calc::Timing)) {
      calc::Timing t; g_nvs.getBytes(K_TIMING, &t, sizeof(t));
      if (t.ver == 1) g_timing = t;   // another layout is ignored: start values again
    }
    if (g_nvs.isKey(K_WORG) && g_nvs.getBytesLength(K_WORG) == 1 + sizeof(WheelOrigin)) {
      uint8_t buf[1 + sizeof(WheelOrigin)];
      g_nvs.getBytes(K_WORG, buf, sizeof(buf));
      if (buf[0] == WORG_VER) memcpy(&g_wo, buf + 1, sizeof(g_wo));
    }
    const size_t bytes = g_nvs.isKey(K_PLAT) ? g_nvs.getBytesLength(K_PLAT) : 0;
    if (bytes > 0 && bytes % sizeof(float) == 0 && bytes <= sizeof(g_plat)) {
      g_nvs.getBytes(K_PLAT, g_plat, bytes);
      g_platN = bytes / sizeof(float);
      tidyPlateaus();
    }
    g_nvs.end();
  }
  if (g_platN == 0) defaultPlateaus();
  // A nonsense value that ended up in NVS must not poison the stand.
  if (!okDrum(g_drum)) g_drum = DRUM_CIRCUMFERENCE_M;
  if (!okArm(g_arm))   g_arm  = TORQUE_ARM_M;
  if (g_npc != 0.0f && !okNpc(g_npc)) g_npc = LOADCELL_N_PER_COUNT;
  if (g_dir != 1 && g_dir != -1) g_dir = static_cast<int8_t>(VESC_DIRECTION_SIGN);
  if (!okServoUs(g_blZero))  g_blZero  = BLEED_ZERO_US;
  if (!okServoUs(g_blPress)) g_blPress = BLEED_PRESS_US;

  Serial.print("# Settings: drum "); Serial.print(g_drum, 4);
  Serial.print(" m, cell arm ");        Serial.print(g_arm, 4);
  Serial.print(" m, direction ");       Serial.print(g_dir);
  Serial.print(", calibration factor ");
  if (g_npc > 0.0f) Serial.println(g_npc, 8);
  else              Serial.println("NOT CALIBRATED");
  Serial.print("# Measuring speeds:");
  for (uint8_t i = 0; i < g_platN; i++) { Serial.print(' '); Serial.print(g_plat[i], 1); }
  Serial.println(" km/h");
}

namespace {
// An NVS failure is a message of its own, not "implausible": the value applies in this
// session, it just does not survive a restart (finding B12, 2026-11-25).
void nvsFailed(const char* what) { Serial.print("# NVS: "); Serial.print(what); Serial.println(" not saved -- valid only until restart"); }

// Float value with its time stamp; a value whose stamp is UINT32_MAX was cleared (back to the
// default of config.h): key and stamp go. Call only with NVS open.
bool putStamped(const char* k, float v) {
  if (isUnset(k)) {
    char tk[KEY_BYTES]; stampKey(tk, k);
    if (g_nvs.isKey(k)) g_nvs.remove(k);
    if (g_nvs.isKey(tk)) g_nvs.remove(tk);
    return true;
  }
  if (!g_nvs.putFloat(k, v)) return false;
  writeStamp(k);
  return true;
}

// One item into the open NVS. false = not (completely) written.
bool writeItem(Item i) {
  switch (i) {
    case I_DRUM:      return putStamped(K_DRUM, g_drum);
    case I_ARM:       return putStamped(K_ARM, g_arm);
    case I_NPC:       // the factor applies to the cell arm it was taken at (g_armCal)
      return g_nvs.putUInt(K_NPC_T, g_npcEpoch) && putStamped(K_ARMCAL, g_armCal) && putStamped(K_NPC, g_npc);
    case I_DIR:       if (!g_nvs.putChar(K_DIR, g_dir)) return false; writeStamp(K_DIR); return true;
    case I_PLAT:
      if (g_nvs.putBytes(K_PLAT, g_plat, g_platN * sizeof(float)) != g_platN * sizeof(float)) return false;
      writeStamp(K_PLAT); return true;
    case I_TARE:      if (!g_nvs.putLong(K_TARE, g_tare)) return false; writeStamp(K_TARE); return true;
    case I_LOAD:      return putStamped(K_LOAD, g_load);
    case I_BASE: {
      if (!g_nvs.putFloat(K_A0, g_a0) || !g_nvs.putFloat(K_B0, g_b0)) return false;
      writeStamp(K_A0);
      if (isnan(g_bVmin) || isnan(g_bVmax)) { g_nvs.remove(K_B_VMIN); g_nvs.remove(K_B_VMAX); }
      else { g_nvs.putFloat(K_B_VMIN, g_bVmin); g_nvs.putFloat(K_B_VMAX, g_bVmax); }
      g_nvs.putString(K_B_REV, g_bRev);
      return true;
    }
    case I_WMODEL:
      if (!g_nvs.putFloat(K_A1, g_a1) || !g_nvs.putFloat(K_B1, g_b1)) return false;
      writeStamp(K_A1); return true;
    case I_MWHEEL:    return putStamped(K_MWHEEL, g_mWheel);
    case I_UWHEEL:    return putStamped(K_UWHEEL, g_uWheel);
    case I_JWHEEL:    return putStamped(K_JWHEEL, g_jWheel);
    case I_LD_EMPTY:  return putStamped(K_LD_EMPTY, g_ldEmpty);
    case I_LD_WEIGHT: return putStamped(K_LD_WEIGHT, g_ldWeight);
    case I_LD_ARM:    return putStamped(K_LD_ARM, g_ldArm);
    case I_LD0:       return putStamped(K_LD0, g_ld0);
    case I_BL_ZERO:   return putStamped(K_BL_ZERO, g_blZero);
    case I_BL_PRESS:  return putStamped(K_BL_PRESS, g_blPress);
    case I_LIFT:      return g_nvs.putBytes(K_LIFT, &g_lift, sizeof(LiftCfg)) == sizeof(LiftCfg);
    case I_BLEED:     return g_nvs.putBytes(K_BLEED, &g_bleed, sizeof(BleedCfgN)) == sizeof(BleedCfgN);
    case I_MARKS:     return g_nvs.putUChar(K_MARKS, g_marksN) && g_nvs.putFloat(K_MARKS_U, g_marksU);
    case I_LOSS:      return g_nvs.putFloat(K_LOSS_A0, g_lossA0) && g_nvs.putFloat(K_LOSS_B0, g_lossB0) && g_nvs.putFloat(K_LOSS_U, g_lossU);
    case I_JDRUM:     return g_nvs.putFloat(K_JDRUM_U, g_jDrumU) && g_nvs.putFloat(K_JDRUM, g_jDrum) && g_nvs.putUShort(K_JDRUM_N, g_jDrumN);
    case I_REV:       // an empty text is stored as such (putString returns 0 for it)
      if (!g_nvs.putString(K_REV, g_rev) && g_rev[0]) return false;
      writeStamp(K_REV); return true;
    case I_AIR: {
      char a[AIRSPY_NAME_LEN + 1]; airspyPickCopy(a, sizeof(a));
      if (a[0]) return g_nvs.putString(K_AIRSPY, a) > 0;
      if (g_nvs.isKey(K_AIRSPY)) g_nvs.remove(K_AIRSPY);
      return true;
    }
    case I_NET:       return g_nvs.putUChar(K_NET, g_net) > 0;
    case I_HALLF:     return g_nvs.putUChar(K_HALLF, g_hallF) > 0;
    case I_PEND: {    // the bifilar geometry and the arm pendulum
      auto put = [](const char* k, float v) { return isnan(v) || g_nvs.putFloat(k, v) > 0; };
      return put(K_PEND_L, g_pendL) && put(K_PEND_D, g_pendD) && put(K_PARM_G, g_armG) && put(K_PARM_R, g_armR)
          && put(K_PARM_T0, g_armT0) && put(K_PARM_U, g_armU);
    }
    case I_CALREC:    return g_nvs.putBytes(K_CALREC, &g_calRec, sizeof(CalRecord)) == sizeof(CalRecord);
    case I_TIMING:    return g_nvs.putBytes(K_TIMING, &g_timing, sizeof(calc::Timing)) == sizeof(calc::Timing);
    case I_WORG: {
      uint8_t buf[1 + sizeof(WheelOrigin)];
      buf[0] = WORG_VER; memcpy(buf + 1, &g_wo, sizeof(g_wo));
      return g_nvs.putBytes(K_WORG, buf, sizeof(buf)) == sizeof(buf);
    }
    case I_RUNMETA:
      g_nvs.putString(K_RM_TIRE, g_rm.tire); g_nvs.putString(K_RM_WHEEL, g_rm.rim); g_nvs.putString(K_RM_HUB, g_rm.hub);
      g_nvs.putString(K_RM_NOTE, g_rm.note); g_nvs.putString(K_RM_ETRTO, g_rm.etrto); g_nvs.putString(K_RM_TUBE, g_rm.tube);
      g_nvs.putFloat(K_RM_BAR, g_rm.bar); g_nvs.putFloat(K_RM_TEMP, g_rm.tempC); g_nvs.putFloat(K_RM_LOAD, g_rm.loadKg);
      g_nvs.putInt(K_RM_POS, g_rm.posMm);
      return true;   // inputs being typed: best effort, as before
    default:          return true;
  }
}
}  // namespace

void service(bool force) {
  if (!force && !storage::flashWritable()) return;
  if (!g_clearReq.load() && !g_dirty.load()) return;
  const bool clear = g_clearReq.exchange(false);
  const uint32_t d = g_dirty.exchange(0);
  // No retry on a broken NVS: the values apply until the restart (nvsFailed).
  if (!g_nvs.begin(NS, false)) { nvsFailed("settings"); return; }
  if (clear) g_nvs.clear();
  for (uint8_t i = 0; i < I_N; i++)
    if ((d & (1UL << i)) && !writeItem(static_cast<Item>(i))) nvsFailed(ITEM_NAME[i]);
  g_nvs.end();
}
bool pending() { return g_clearReq.load() || g_dirty.load(); }

// 0 = never set in this session (settings.h: age unknown then).
uint32_t g_a0SetMs = 0, g_a1SetMs = 0, g_tareSetMs = 0;
static uint32_t ageOf(uint32_t t) { return t ? millis() - t : UINT32_MAX; }
uint32_t baselineAgeMs()   { return ageOf(g_a0SetMs); }
uint32_t wheelModelAgeMs() { return ageOf(g_a1SetMs); }
uint32_t tareAgeMs()       { return ageOf(g_tareSetMs); }
float baselineA0() { return g_a0; }
float baselineB0() { return g_b0; }
bool  haveBaseline() { return !isnan(g_a0) && !isnan(g_b0); }
bool  setBaseline(float a0, float b0, float vMinKmh, float vMaxKmh) {
  if (isnan(a0) || isnan(b0) || fabsf(a0) > IDLE_A0_MAX_NM || fabsf(b0) > IDLE_B0_MAX) return false;
  g_a0 = a0; g_b0 = b0; g_a0SetMs = millis();
  g_bVmin = vMinKmh; g_bVmax = vMaxKmh; snprintf(g_bRev, sizeof(g_bRev), "%s", g_rev);
  touch(K_A0); mark(I_BASE);
  return true;
}
float baselineVminKmh() { return g_bVmin; }
float baselineVmaxKmh() { return g_bVmax; }
const char* baselineRev() { return g_bRev; }
float wheelA1() { return g_a1; }
float wheelB1() { return g_b1; }
bool  haveWheelModel() { return !isnan(g_a1) && !isnan(g_b1); }
bool  setWheelModel(float a1, float b1) {
  if (isnan(a1) || isnan(b1) || fabsf(a1) > WHEEL_A1_MAX_NM || fabsf(b1) > WHEEL_B1_MAX) return false;
  g_a1 = a1; g_b1 = b1; g_a1SetMs = millis();
  touch(K_A1); mark(I_WMODEL);
  // Origin: the inputs last entered for a run (saved while typing, so during a run they
  // are this run's). run.cpp overwrites it with the run id right after.
  setWheelOrigin(g_rm, "");
  return true;
}
bool npcPlausible(float x) { return okNpc(x); }
const CalRecord& calRecord() { return g_calRec; }
bool setCalRecord(const CalRecord& r) { g_calRec = r; mark(I_CALREC); return true; }
const calc::Timing& timing() { return g_timing; }
bool setTiming(const calc::Timing& t) { g_timing = t; mark(I_TIMING); return true; }
const float* timingStart() {
  static const float S[calc::TK_N] = {RT_SETTLE_S, RT_UP_S_PER_KMH, RT_UPLOAD_S_PER_KMH, RT_DOWN_S_PER_KMH,
                                      RT_STOP_S_PER_KMH, RT_POINT_KMH_S, RT_WARMUP_S, RT_WIZUP_S};
  return S;
}
const char* standRev() { return g_rev; }
bool setStandRev(const char* t) {
  if (!t || strlen(t) > STAND_REV_LEN) return false;
  snprintf(g_rev, sizeof(g_rev), "%s", t);
  touch(K_REV); mark(I_REV);
  return true;
}
const char* airspyPick() { return g_air; }
void airspyPickCopy(char* out, size_t n) {
  if (!n) return;
  portENTER_CRITICAL(&g_airMux);
  strncpy(out, g_air, n - 1); out[n - 1] = '\0';
  portEXIT_CRITICAL(&g_airMux);
}
bool setAirspyPick(const char* t) {
  if (!t || strlen(t) > AIRSPY_NAME_LEN) return false;
  char a[sizeof(g_air)]; snprintf(a, sizeof(a), "%s", t);
  portENTER_CRITICAL(&g_airMux);
  memcpy(g_air, a, sizeof(g_air));
  portEXIT_CRITICAL(&g_airMux);
  mark(I_AIR);
  return true;
}
bool  liftOn()      { return g_lift.on && liftTravelS() > 0.0f; }
bool  liftChosen()  { return g_lift.on; }
float liftTravelS() { return g_lift.travelS; }
uint32_t bleedWaitMs() { return g_bleed.waitMs; }
float bleedOffsetDeg() { return g_bleed.offDeg; }
bool setBleedOffsetDeg(float d) {
  if (!isnan(d) && !(d >= -360.0f && d <= 360.0f)) return false;
  g_bleed.offDeg = isnan(d) ? NAN : fmodf(d + 360.0f, 360.0f); mark(I_BLEED); return true;
}
float bleedLeadMs() { return g_bleed.leadMs; }
bool setBleedLeadMs(float ms) {
  if (!(ms >= 0.0f && ms <= BLEED_LEAD_MAX_MS)) return false;
  g_bleed.leadMs = ms; mark(I_BLEED); return true;
}
bool setBleedWaitMs(uint32_t ms) {
  if (ms < BLEED_WAIT_SET_MIN_MS || ms > BLEED_WAIT_SET_MAX_MS) return false;
  g_bleed.waitMs = ms; mark(I_BLEED); return true;
}
bool setLiftOn(bool on) {
  if (on && !(g_lift.travelS > 0.0f)) return false;   // travel time first
  g_lift.on = on; mark(I_LIFT); return true;
}
bool setLiftTravelS(float s) {
  if (!(s >= LIFT_TRAVEL_MIN_S && s <= LIFT_TRAVEL_MAX_S)) return false;
  g_lift.travelS = s; mark(I_LIFT); return true;
}
float pendLenM() { return g_pendL; }
float pendSpanM() { return g_pendD; }
bool setPendGeometry(float lenM, float spanM) {
  if (!(lenM >= PEND_LEN_MIN_M && lenM <= PEND_LEN_MAX_M && spanM >= PEND_SPAN_MIN_M && spanM <= PEND_SPAN_MAX_M)) return false;
  if (lenM == g_pendL && spanM == g_pendD) return true;
  g_pendL = lenM; g_pendD = spanM; mark(I_PEND);
  return true;
}
float armScaleG() { return g_armG; }
float armScaleR() { return g_armR; }
bool setArmScale(float grams, float rM) {
  if (!(grams >= ARM_SCALE_G_MIN && grams <= ARM_SCALE_G_MAX && rM >= ARM_SCALE_R_MIN_M && rM <= ARM_SCALE_R_MAX_M)) return false;
  if (grams == g_armG && rM == g_armR) return true;
  g_armG = grams; g_armR = rM; mark(I_PEND);
  return true;
}
float armT0() { return g_armT0; }
float armT0U() { return g_armU; }
bool setArmT0(float T0, float u) {
  if (!(T0 >= ARM_T_MIN_S && T0 <= ARM_T_MAX_S)) return false;
  g_armT0 = T0; g_armU = u; mark(I_PEND);
  return true;
}
bool hallPcnt() { return g_hallF != 0; }
void setHallPcnt(bool on) { g_hallF = on ? 1 : 0; mark(I_HALLF); }
uint8_t netMode() { return g_net; }
bool setNetMode(uint8_t m) {
  if (m > 1) return false;
  g_net = m; mark(I_NET);
  return true;
}
float wheelMassKg() { return g_mWheel; }
bool  setWheelMassKg(float kg) {
  if (!(kg > WHEEL_MASS_MIN_KG && kg < WHEEL_MASS_MAX_KG)) return false;
  g_mWheel = kg; touch(K_MWHEEL); mark(I_MWHEEL);
  return true;
}

float wheelJKgm2() { return g_jWheel; }
// Only for the drum it was learned on: another circumference is another drum.
bool  drumJLearned() { return fabsf(g_jDrumU - g_drum) < 1e-3f && g_jDrum > 0.0f; }
float drumJKgm2() { return drumJLearned() ? g_jDrum : CELL_INERTIA_KGM2; }
uint16_t drumJRuns() { return drumJLearned() ? g_jDrumN : 0; }
uint8_t drumMarks() { return fabsf(g_marksU - g_drum) < 1e-3f ? g_marksN : 0; }
void setDrumMarks(uint8_t n) { if (n == drumMarks()) return; g_marksN = n; g_marksU = g_drum; mark(I_MARKS); }
// Forget what was learned on the drum now set (console "dx"): inertia, marks, idle loss.
void forgetDrum() {
  g_jDrumU = NAN; g_marksU = NAN; g_lossU = NAN;
  mark(I_JDRUM); mark(I_MARKS); mark(I_LOSS);
  speed::setMarksPerRev(MARKS_PER_REV);
}

bool idleLossLearned() { return fabsf(g_lossU - g_drum) < 1e-3f && !isnan(g_lossA0) && !isnan(g_lossB0); }
void idleLossFallback(float& a0, float& b0) {
  if (idleLossLearned()) { a0 = g_lossA0; b0 = g_lossB0; }
  else { a0 = DRUM_LOSS_CONST_NM; b0 = DRUM_LOSS_OMEGA2_NM; }
}
void learnIdleLoss(float a0, float b0) { g_lossA0 = a0; g_lossB0 = b0; g_lossU = g_drum; mark(I_LOSS); }
void  learnDrumJKgm2(float j) {   // written at standstill (service), not from the control round
  if (!(j >= CELL_INERTIA_KGM2 * SPEEDCTL_J_SCALE_MIN && j <= CELL_INERTIA_KGM2 * SPEEDCTL_J_SCALE_MAX)) return;
  if (drumJLearned()) { g_jDrum += (j - g_jDrum) * DRUM_J_LEARN_WEIGHT; if (g_jDrumN < 0xFFFF) g_jDrumN++; }
  else { g_jDrum = j; g_jDrumU = g_drum; g_jDrumN = 1; }
  mark(I_JDRUM);
}
uint32_t g_jSetMs = 0;
uint32_t wheelJSetMs() { return g_jSetMs; }
bool  setWheelJKgm2(float j) {
  if (j == 0.0f) { g_jWheel = NAN; unset(K_JWHEEL); mark(I_JWHEEL); return true; }   // cleared
  if (!(j > WHEEL_J_MIN_KGM2 && j < WHEEL_J_MAX_KGM2)) return false;
  g_jWheel = j; g_jSetMs = millis() | 1;
  touch(K_JWHEEL); mark(I_JWHEEL);
  return true;
}
float armAtCalM() { return g_armCal; }

// Load at the axle without the wheel (builder 2026-11-30): measured once with the hanging scale;
// the run adds the weighed wheel of its profile. Default LOAD_NO_WHEEL_KG (2026-12-02).
float loadNoWheelKg() { return g_ld0; }
uint32_t loadNoWheelEpoch() { const int i = stampIndex(K_LD0); return i < 0 ? UINT32_MAX : g_stamp[i]; }
bool setLoadNoWheelKg(float kg) {
  if (kg == 0.0f) { g_ld0 = LOAD_NO_WHEEL_KG; unset(K_LD0); mark(I_LD0); return true; }   // back to config.h
  if (!(kg > 0.0f && kg < LOAD_MASS_MAX_KG)) return false;
  g_ld0 = kg; touch(K_LD0); mark(I_LD0);
  return true;
}
uint16_t bleedZeroUs()  { return g_blZero; }
uint16_t bleedPressUs() { return g_blPress; }
namespace {
bool setServoUs(uint16_t us, uint16_t& v, const char* k, Item i) {
  if (!okServoUs(us)) return false;
  v = us;
  if (us == 0) unset(k); else touch(k);   // 0: not taught (NVS key goes, config.h applies after a restart)
  mark(i);
  return true;
}
}  // namespace
bool setBleedZeroUs(uint16_t us)  { return setServoUs(us, g_blZero, K_BL_ZERO, I_BL_ZERO); }
bool setBleedPressUs(uint16_t us) { return setServoUs(us, g_blPress, K_BL_PRESS, I_BL_PRESS); }
float loadEmptyKg()  { return g_ldEmpty; }
float loadWeightKg() { return g_ldWeight; }
float loadArmM()     { return g_ldArm; }
bool setLoadEmptyKg(float kg)  { if (!(kg >= 0.0f && kg < LOAD_MASS_MAX_KG)) return false; g_ldEmpty = kg;  touch(K_LD_EMPTY);  mark(I_LD_EMPTY);  return true; }
bool setLoadWeightKg(float kg) { if (!(kg >= 0.0f && kg < LOAD_MASS_MAX_KG)) return false; g_ldWeight = kg; touch(K_LD_WEIGHT); mark(I_LD_WEIGHT); return true; }
bool setLoadArmM(float m)      { if (!(m > LOAD_ARM_MIN_M && m < LOAD_ARM_MAX_M)) return false; g_ldArm = m;    touch(K_LD_ARM);    mark(I_LD_ARM);    return true; }
float loadFromPosN(float posM) {
  if (isnan(posM) || posM < 0.0f || posM > LOAD_POS_MAX_M || g_ldArm <= 0.0f) return NAN;
  return (g_ldEmpty + g_ldWeight * posM / g_ldArm) * GRAVITY_MS2;
}

const RunMeta& runMeta() { return g_rm; }
const WheelOrigin& wheelOrigin() { return g_wo; }
void setWheelOrigin(const RunMeta& m, const char* run, uint32_t epoch) {
  g_wo.m = m;
  snprintf(g_wo.run, sizeof(g_wo.run), "%s", run ? run : "");
  g_wo.epoch = epoch ? epoch : wallclock::now();
  g_wo.known = true;
  mark(I_WORG);
}
void setRunMeta(const RunMeta& m) { g_rm = m; mark(I_RUNMETA); }

float wheelCircM() { return g_uWheel; }
bool  setWheelCircM(float m) {
  if (!calc::wheelCircPlausible(m)) return false;
  g_uWheel = m; touch(K_UWHEEL); mark(I_UWHEEL);
  return true;
}

// Load without wheel + the wheel in use, weighed; the entered value only without a wheel mass.
float loadN() { return isnan(g_ld0) || isnan(g_mWheel) || g_mWheel <= 0.0f ? g_load : (g_ld0 + g_mWheel) * GRAVITY_MS2; }
bool setLoadN(float n) {
  if (!(n > 0.0f && n < LOAD_MAX_N)) return false;
  g_load = n; touch(K_LOAD); mark(I_LOAD);
  return true;
}

long tareOffset() { return g_tare; }

bool setTareOffset(long counts) {
  g_tare = counts; g_tareSetMs = millis();
  touch(K_TARE); mark(I_TARE);
  return true;
}

uint8_t plateauCount() { return g_platN; }
float plateauKmh(uint8_t i) { return i < g_platN ? g_plat[i] : 0.0f; }

bool addPlateau(float kmh) {
  if (!okPlateau(kmh) || g_platN >= PLATEAU_MAX) return false;
  for (uint8_t i = 0; i < g_platN; i++)
    if (samePlateau(g_plat[i], kmh)) return false;
  g_plat[g_platN++] = kmh;
  tidyPlateaus();
  return storePlateaus();
}

bool removePlateau(float kmh) {
  for (uint8_t i = 0; i < g_platN; i++) {
    if (!samePlateau(g_plat[i], kmh)) continue;
    for (uint8_t j = i; j + 1 < g_platN; j++) g_plat[j] = g_plat[j + 1];
    g_platN--;
    return storePlateaus();
  }
  return false;
}

float drumCircumferenceM() { return g_drum; }
float drumRadiusM()        { return g_drum / (2.0f * PI); }
float torqueArmM()         { return g_arm; }
float loadcellNPerCount()  { return g_npc; }
bool  calibrated()         { return g_npc > 0.0f; }
int8_t directionSign()     { return g_dir; }

bool setDrumCircumferenceM(float m) {
  if (!okDrum(m)) return false;
  g_drum = m; touch(K_DRUM); mark(I_DRUM);
  speed::setMarksPerRev(drumMarks() ? drumMarks() : MARKS_PER_REV);   // that drum's count (or the start value)
  return true;
}

bool setTorqueArmM(float m) {
  if (!okArm(m)) return false;
  g_arm = m; touch(K_ARM); mark(I_ARM);
  return true;
}

uint32_t calibEpoch() { return g_npcEpoch; }

bool setLoadcellNPerCount(float x, uint32_t epoch) {
  if (!okNpc(x)) return false;
  g_npc = x;
  g_npcEpoch = epoch;
  g_armCal = g_arm;   // the factor applies to THIS cell arm
  touch(K_ARMCAL); touch(K_NPC); mark(I_NPC);
  return true;
}

bool setDirectionSign(int8_t sign) {
  if (sign != 1 && sign != -1) return false;
  g_dir = sign; touch(K_DIR); mark(I_DIR);
  return true;
}

void reset() {
  // NVS is cleared by service() at standstill, before anything set afterwards is written.
  // The stand revision describes the hardware, not a tunable value: it survives a reset, like
  // the AirSpy choice and the network mode.
  g_dirty.store(0);
  g_clearReq.store(true);
  g_drum = DRUM_CIRCUMFERENCE_M;
  g_arm  = TORQUE_ARM_M;
  g_npc  = LOADCELL_N_PER_COUNT;
  g_npcEpoch = 0;
  g_dir  = static_cast<int8_t>(VESC_DIRECTION_SIGN);
  g_tare = 0;
  g_load = LOAD_DEFAULT_N;
  g_a0 = g_b0 = g_a1 = g_b1 = NAN; g_bVmin = g_bVmax = NAN; g_bRev[0] = 0;
  g_a0SetMs = g_a1SetMs = g_tareSetMs = 0;
  g_calRec = CalRecord();
  g_timing = calc::Timing();
  g_mWheel = WHEEL_MASS_DEFAULT_KG;
  g_uWheel = NAN;
  g_jWheel = NAN; g_jSetMs = 0;
  g_armCal = NAN;
  g_rm = RunMeta{"", "", "", "", "", "", NAN, NAN, NAN, 0};
  g_wo = WheelOrigin{};
  g_ldEmpty = LOAD_EMPTY_KG; g_ldWeight = LOAD_WEIGHT_KG; g_ldArm = LOAD_ARM_A_M; g_ld0 = LOAD_NO_WHEEL_KG;
  g_blZero = BLEED_ZERO_US; g_blPress = BLEED_PRESS_US;
  g_bleed = BleedCfgN{BLEED_WAIT_MIN_MS, NAN, BLEED_LEAD_MS};
  defaultPlateaus();
  for (size_t i = 0; i < STAMP_N; i++) g_stamp[i] = UINT32_MAX;
  if (g_rev[0]) { touch(K_REV); mark(I_REV); }
  if (g_air[0]) mark(I_AIR);
  if (g_net != NET_MODE_DEFAULT) mark(I_NET);
  mark(I_LIFT);   // hardware: survives
  if (g_hallF != (HALL_PCNT_DEFAULT ? 1 : 0)) mark(I_HALLF);   // survives, as the network mode
  if (!isnan(g_pendL) || !isnan(g_armG) || !isnan(g_armT0)) mark(I_PEND);   // the pendulums' geometry: survives
}

size_t stampsJson(char* out, size_t n) {
  size_t p = 0;
  p += snprintf(out + p, n - p, "{");
  bool first = true;
  for (size_t i = 0; i < STAMP_N && p < n; i++) {
    if (g_stamp[i] == UINT32_MAX) continue;
    p += snprintf(out + p, n - p, "%s\"%s\":%lu", first ? "" : ",", STAMPED[i], static_cast<unsigned long>(g_stamp[i]));
    first = false;
  }
  if (p < n) p += snprintf(out + p, n - p, "}");
  return p;
}

bool anyOverridden() {
  bool plat = g_platN != PLATEAU_COUNT;
  for (uint8_t i = 0; !plat && i < g_platN; i++)
    plat = !samePlateau(g_plat[i], PLATEAUS_KMH[i]);
  return g_drum != DRUM_CIRCUMFERENCE_M || g_arm != TORQUE_ARM_M ||
         g_npc != LOADCELL_N_PER_COUNT ||
         g_dir  != static_cast<int8_t>(VESC_DIRECTION_SIGN) || plat;
}

}  // namespace settings
