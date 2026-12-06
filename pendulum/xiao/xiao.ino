// VMRR IMU pendulum -- Seeed XIAO nRF52840 Sense on the hub of a wheel on the bifilar pendulum
// (2026-12-02). Streams the raw IMU samples over BLE; everything else happens on the stand
// (firmware/src/pendulum.cpp): swings, period at zero amplitude, J, raw CSV on the SD.
//
//   pendulum/build.sh            build
//   pendulum/build.sh upload     build and flash over USB
//
// Constants and the packet format are the stand's (firmware/src/config.h PEND_*, calc/pendulum.h),
// included through the build script's include path.
//
// Board: Seeed nRF52 Boards (non-mbed, Bluefruit), "Seeed XIAO nRF52840 Sense".
// Battery: one Li-ion/LiPo cell on the BAT+/BAT- pads; the BQ25101 charges it from USB-C
// (about 50 mA with P0.13 left floating, as here). P0.14 (VBAT_ENABLE) stays LOW for good: HIGH
// would put the full cell voltage on P0.31 and can damage it (Seeed wiki, Q3).
#include <bluefruit.h>
#include <Wire.h>

#include "config.h"
#include "calc/pendulum.h"

namespace {

// LSM6DS3TR-C registers [DS]
constexpr uint8_t REG_WHO_AM_I = 0x0F, REG_CTRL1_XL = 0x10, REG_CTRL2_G = 0x11, REG_CTRL3_C = 0x12,
                  REG_STATUS = 0x1E, REG_OUTX_L_G = 0x22;
constexpr uint8_t WHO_AM_I_LSM6DS3TRC = 0x6A;
constexpr uint8_t ODR_104 = 0x40;          // ODR 104 Hz (0100) in bits 7:4, full scale +-2 g / +-250 dps (00)
constexpr uint8_t CTRL3_BDU_INC = 0x44;    // block data update, register auto-increment
constexpr uint8_t STATUS_XLDA_GDA = 0x03;
static_assert(PEND_ODR_HZ == 104, "ODR_104 must match PEND_ODR_HZ");

// Pins of the XIAO nRF52840 Sense (variant.h / variant.cpp of the Seeed core)
constexpr uint8_t PIN_CHG_N = 23;          // P0.17, LOW while the BQ25101 charges

BLEService        g_svc(PEND_SVC_UUID);
BLECharacteristic g_raw(PEND_RAW_UUID);
BLECharacteristic g_stat(PEND_STAT_UUID);
BLEBas            g_bas;                   // standard Battery Service 0x180F, level in %
BLEDis            g_dis;

calc::pend::Raw g_buf[PEND_PKT_SAMPLES];
int      g_n = 0;
uint16_t g_seq = 0;
uint32_t g_sent = 0;
bool     g_imuOk = false;
uint32_t g_lastMoveMs = 0;
calc::pend::StillTracker g_still;

bool imuWrite(uint8_t reg, uint8_t v) {
  Wire1.beginTransmission(PEND_IMU_ADDR); Wire1.write(reg); Wire1.write(v);
  return Wire1.endTransmission() == 0;
}
bool imuRead(uint8_t reg, uint8_t* p, uint8_t n) {
  Wire1.beginTransmission(PEND_IMU_ADDR); Wire1.write(reg);
  if (Wire1.endTransmission(false) != 0) return false;
  if (Wire1.requestFrom(PEND_IMU_ADDR, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) p[i] = Wire1.read();
  return true;
}
bool imuBegin() {
  pinMode(PIN_LSM6DS3TR_C_POWER, OUTPUT); digitalWrite(PIN_LSM6DS3TR_C_POWER, HIGH);
  delay(20);   // power-up of the IMU, once in setup
  Wire1.begin(); Wire1.setClock(400000);
  uint8_t who = 0;
  if (!imuRead(REG_WHO_AM_I, &who, 1) || who != WHO_AM_I_LSM6DS3TRC) return false;
  return imuWrite(REG_CTRL3_C, CTRL3_BDU_INC) && imuWrite(REG_CTRL1_XL, ODR_104) && imuWrite(REG_CTRL2_G, ODR_104);
}

float batteryV() {
  analogReference(AR_INTERNAL); analogReadResolution(12);
  return analogRead(PIN_VBAT) * PEND_ADC_FS_V / 4096.0f * PEND_VBAT_DIV;
}
uint8_t batteryPct(float v) {
  const float f = (v - PEND_BAT_EMPTY_V) / (PEND_BAT_FULL_V - PEND_BAT_EMPTY_V);
  return static_cast<uint8_t>(f <= 0 ? 0 : f >= 1 ? 100 : f * 100.0f + 0.5f);
}

// Status, PEND_STAT_BYTES: battery mV (uint16), level % (uint8), flags (PEND_FLAG_*), packets
// sent (uint32).
void sendStatus() {
  const float v = batteryV();
  const uint8_t pct = batteryPct(v);
  uint8_t s[PEND_STAT_BYTES];
  calc::pend::put16(s, static_cast<uint16_t>(v * 1000.0f + 0.5f));
  s[2] = pct;
  s[3] = (digitalRead(PIN_CHG_N) == LOW ? PEND_FLAG_CHARGING : 0) | (g_still.still() ? PEND_FLAG_REST : 0) | (g_imuOk ? PEND_FLAG_IMU_OK : 0);
  memcpy(s + 4, &g_sent, 4);
  g_stat.write(s, sizeof(s));
  if (Bluefruit.connected()) { g_stat.notify(s, sizeof(s)); g_bas.notify(pct); } else g_bas.write(pct);
  Serial.printf("# %.3f V %u %% %s%s, %lu packets\n", v, pct, (s[3] & PEND_FLAG_CHARGING) ? "charging" : "not charging",
                (s[3] & PEND_FLAG_REST) ? ", at rest" : "", static_cast<unsigned long>(g_sent));
}

void flush() {
  if (!g_n) return;
  uint8_t p[PEND_PKT_HDR + PEND_PKT_SAMPLES * PEND_SAMPLE_BYTES];
  const size_t len = calc::pend::encode(p, g_seq++, g_buf, g_n);
  if (g_raw.notify(p, len)) g_sent++;
  g_n = 0;
}

void sleepNow() {
  Serial.println("# at rest, not connected: off (reset button wakes)");
  digitalWrite(LED_RED, HIGH); digitalWrite(LED_GREEN, HIGH); digitalWrite(LED_BLUE, HIGH);
  digitalWrite(PIN_LSM6DS3TR_C_POWER, LOW);
  delay(100);   // the line out, once before switching off
  sd_power_system_off();
}

}  // namespace

void setup() {
  pinMode(VBAT_ENABLE, OUTPUT); digitalWrite(VBAT_ENABLE, LOW);   // first of all, and never HIGH
  pinMode(PIN_CHARGING_CURRENT, INPUT);                             // floating: about 50 mA
  pinMode(PIN_CHG_N, INPUT);
  pinMode(LED_RED, OUTPUT); pinMode(LED_GREEN, OUTPUT); pinMode(LED_BLUE, OUTPUT);
  digitalWrite(LED_RED, HIGH); digitalWrite(LED_GREEN, HIGH); digitalWrite(LED_BLUE, HIGH);   // LOW = on
  Serial.begin(115200);

  g_imuOk = imuBegin();
  if (!g_imuOk) digitalWrite(LED_RED, LOW);

  Bluefruit.configPrphBandwidth(BANDWIDTH_MAX);   // MTU 247 for a whole packet per notification
  Bluefruit.begin();
  Bluefruit.setTxPower(4);
  Bluefruit.setName(PEND_NAME);
  g_dis.setManufacturer("vmrr.de"); g_dis.setModel("XIAO nRF52840 Sense, IMU pendulum"); g_dis.begin();
  g_bas.begin(); g_bas.write(batteryPct(batteryV()));
  g_svc.begin();
  g_raw.setProperties(CHR_PROPS_NOTIFY); g_raw.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
  g_raw.setMaxLen(PEND_PKT_HDR + PEND_PKT_SAMPLES * PEND_SAMPLE_BYTES); g_raw.begin();
  g_stat.setProperties(CHR_PROPS_NOTIFY | CHR_PROPS_READ); g_stat.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
  g_stat.setFixedLen(8); g_stat.begin();

  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addTxPower();
  Bluefruit.Advertising.addService(g_svc);
  Bluefruit.ScanResponse.addName();   // the name does not fit next to the 128-bit UUID
  Bluefruit.Advertising.restartOnDisconnect(true);
  Bluefruit.Advertising.start(0);
  g_lastMoveMs = millis();
}

void loop() {
  static uint32_t statusMs = 0, firstMs = 0;
  const uint32_t now = millis();
  if (g_imuOk) {
    uint8_t st = 0;
    if (imuRead(REG_STATUS, &st, 1) && (st & STATUS_XLDA_GDA) == STATUS_XLDA_GDA) {
      uint8_t b[12];
      const uint32_t us = micros();
      static uint32_t usPrev = 0, wraps = 0;   // seconds for the rest detection past the 71-min wrap
      if (us < usPrev) wraps++;
      usPrev = us;
      if (imuRead(REG_OUTX_L_G, b, sizeof(b))) {
        calc::pend::Raw& r = g_buf[g_n];
        r.us = us;
        for (int k = 0; k < 3; k++) { r.g[k] = static_cast<int16_t>(b[2 * k] | (b[2 * k + 1] << 8)); r.a[k] = static_cast<int16_t>(b[6 + 2 * k] | (b[7 + 2 * k] << 8)); }
        float g[3], a[3]; calc::pend::toSI(r, g, a);
        g_still.feed((static_cast<double>(wraps) * 4294967296.0 + us) * 1e-6, calc::pend::verticalRate(g, a));
        if (!g_still.still()) g_lastMoveMs = now;
        if (Bluefruit.connected()) {
          if (!g_n) firstMs = now;
          if (++g_n == PEND_PKT_SAMPLES) flush();
        }
      }
    }
  }
  if (g_n && now - firstMs >= PEND_PKT_MAX_AGE_MS) flush();
  digitalWrite(LED_BLUE, Bluefruit.connected() ? LOW : HIGH);
  if (now - statusMs >= PEND_STATUS_MS) { statusMs = now; sendStatus(); }
  if (!Bluefruit.connected() && now - g_lastMoveMs >= PEND_SLEEP_MS) sleepNow();
}
