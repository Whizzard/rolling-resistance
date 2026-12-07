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
// Power (2026-12-07): not connected, the IMU idles (accelerometer 12.5 Hz low power, gyro off) and
// the CPU sleeps between PEND_IDLE_TICK_MS ticks while it advertises every PEND_ADV_SLOW_MS. Connected,
// both run at PEND_ODR_HZ and stream. After a reset or power-up it goes straight to System OFF. Not connected and not moved for PEND_SLEEP_MS: System OFF, the IMU
// keeps watching and its wake-up interrupt on INT1 restarts the XIAO. No button.
// LEDs: blue flash every second = awake, advertising (dark = asleep); red flash instead = battery low;
// green flash = woken up; blue steady = connected (red flash on top when low); red steady = IMU failed. Charging: the XIAO's own charge LED.
//
// Board: Seeed nRF52 Boards (non-mbed, Bluefruit), "Seeed XIAO nRF52840 Sense".
// Battery: one Li-ion/LiPo cell on the BAT+/BAT- pads; the BQ25101 charges it from USB-C
// (about 50 mA with P0.13 left floating, as here). P0.14 (VBAT_ENABLE) stays LOW for good: HIGH
// would put the full cell voltage on P0.31 and can damage it (Seeed wiki, Q3).
#include <Adafruit_TinyUSB.h>   // USB serial; without it the Seeed core keeps USB silent
#include <bluefruit.h>
#include <Wire.h>

#include "config.h"
#include "calc/pendulum.h"

namespace {

// LSM6DS3TR-C registers [DS]
constexpr uint8_t REG_WHO_AM_I = 0x0F, REG_CTRL1_XL = 0x10, REG_CTRL2_G = 0x11, REG_CTRL3_C = 0x12,
                  REG_STATUS = 0x1E, REG_OUTX_L_G = 0x22, REG_CTRL6_C = 0x15, REG_WAKE_UP_SRC = 0x1B,
                  REG_TAP_CFG = 0x58, REG_WAKE_UP_THS = 0x5B, REG_WAKE_UP_DUR = 0x5C, REG_MD1_CFG = 0x5E;
constexpr uint8_t WHO_AM_I_LSM6DS3TRC = 0x6A;
constexpr uint8_t ODR_104 = 0x40;          // ODR 104 Hz (0100) in bits 7:4, full scale +-2 g / +-250 dps (00)
constexpr uint8_t CTRL3_BDU_INC = 0x44;    // block data update, register auto-increment
constexpr uint8_t STATUS_XLDA_GDA = 0x03;
constexpr uint8_t ODR_12_5 = 0x10;         // ODR 12.5 Hz, +-2 g
constexpr uint8_t CTRL6_XL_LP = 0x10;      // XL_HM_MODE: high-performance off = low power below 104 Hz
constexpr uint8_t TAP_CFG_WU = 0x81;       // INTERRUPTS_ENABLE, slope filter, LIR (latched until WAKE_UP_SRC is read)
constexpr uint8_t MD1_INT1_WU = 0x20;      // wake-up on INT1
constexpr uint8_t WU_IA = 0x08;            // WAKE_UP_SRC: wake-up event
constexpr float   WU_LSB_MG = 2000.0f / 64.0f;   // threshold step at +-2 g
constexpr uint8_t WU_THS = static_cast<uint8_t>(PEND_WAKE_MG / WU_LSB_MG + 0.5f);
static_assert(PEND_WAKE_MG / WU_LSB_MG >= 0.5f && PEND_WAKE_MG / WU_LSB_MG < 63.5f, "PEND_WAKE_MG out of the 6-bit range");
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
  // The pin is the IMU's supply (and its I2C pull-ups): high drive, the standard 0.5 mA is not enough
  // and the first I2C transfer hangs (found 2026-12-07).
  nrf_gpio_cfg(g_ADigitalPinMap[PIN_LSM6DS3TR_C_POWER], NRF_GPIO_PIN_DIR_OUTPUT, NRF_GPIO_PIN_INPUT_DISCONNECT,
               NRF_GPIO_PIN_NOPULL, NRF_GPIO_PIN_H0H1, NRF_GPIO_PIN_NOSENSE);
  digitalWrite(PIN_LSM6DS3TR_C_POWER, HIGH);
  delay(20);   // power-up of the IMU, once in setup
  Wire1.begin(); Wire1.setClock(400000);
  uint8_t who = 0;
  if (!imuRead(REG_WHO_AM_I, &who, 1) || who != WHO_AM_I_LSM6DS3TRC) return false;
  return imuWrite(REG_CTRL3_C, CTRL3_BDU_INC) && imuWrite(REG_WAKE_UP_DUR, 0) && imuWrite(REG_WAKE_UP_THS, WU_THS) &&
         imuWrite(REG_TAP_CFG, TAP_CFG_WU) && imuWrite(REG_MD1_CFG, MD1_INT1_WU);
}
// Streaming: both at PEND_ODR_HZ, high performance. Idle: accelerometer 12.5 Hz low power, gyro off.
bool imuRun(bool on) {
  return on ? imuWrite(REG_CTRL6_C, 0) && imuWrite(REG_CTRL1_XL, ODR_104) && imuWrite(REG_CTRL2_G, ODR_104)
            : imuWrite(REG_CTRL2_G, 0) && imuWrite(REG_CTRL6_C, CTRL6_XL_LP) && imuWrite(REG_CTRL1_XL, ODR_12_5);
}
// Reads (and so clears) the latched wake-up event.
bool imuMoved() {
  uint8_t src = 0;
  return imuRead(REG_WAKE_UP_SRC, &src, 1) && (src & WU_IA);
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
  Serial.println(g_imuOk ? "# not moved, not connected: off (motion wakes)" : "# not connected: off (reset button wakes, IMU failed)");
  digitalWrite(LED_RED, HIGH); digitalWrite(LED_GREEN, HIGH); digitalWrite(LED_BLUE, HIGH);
  if (g_imuOk) {
    imuRun(false); imuMoved();   // idle rate, latch cleared: INT1 low until the next motion
    nrf_gpio_cfg_sense_input(g_ADigitalPinMap[PIN_LSM6DS3TR_C_INT1], NRF_GPIO_PIN_NOPULL, NRF_GPIO_PIN_SENSE_HIGH);
  } else digitalWrite(PIN_LSM6DS3TR_C_POWER, LOW);
  delay(100);   // the line out, once before switching off; the IMU stays powered (GPIO state holds in System OFF)
  sd_power_system_off();
}

bool batteryLow() { return digitalRead(PIN_CHG_N) != LOW && batteryV() < PEND_BAT_LOW_V; }

// LEDs, LOW = on. Not connected: a flash every PEND_LED_PERIOD_MS, blue, red when the battery is low;
// dark once asleep. Connected: blue steady, only the red flash. Not connected the loop sleeps
// PEND_IDLE_TICK_MS, so a flash is timed here (blocking, short); connected the loop runs fast.
void flash(uint8_t pin) { digitalWrite(pin, LOW); delay(PEND_LED_FLASH_MS); digitalWrite(pin, HIGH); }

void leds(uint32_t now, bool conn, bool low) {
  static uint32_t flashMs = 0;
  digitalWrite(LED_BLUE, conn ? LOW : HIGH);
  if (!g_imuOk) { digitalWrite(LED_RED, LOW); return; }
  if (now - flashMs >= PEND_LED_PERIOD_MS) flashMs = now;
  const bool fl = now - flashMs < PEND_LED_FLASH_MS;
  if (!conn) { if (fl) flash(low ? LED_RED : LED_BLUE); return; }
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, fl && low ? LOW : HIGH);
}

}  // namespace

void setup() {
  pinMode(VBAT_ENABLE, OUTPUT); digitalWrite(VBAT_ENABLE, LOW);   // first of all, and never HIGH
  const bool woke = readResetReason() & POWER_RESETREAS_OFF_Msk;   // woken from System OFF by motion; the core
                                                                    // saved and cleared RESETREAS before setup()
  pinMode(PIN_CHARGING_CURRENT, INPUT);                             // floating: about 50 mA
  pinMode(PIN_CHG_N, INPUT);
  pinMode(LED_RED, OUTPUT); pinMode(LED_GREEN, OUTPUT); pinMode(LED_BLUE, OUTPUT);
  digitalWrite(LED_RED, HIGH); digitalWrite(LED_GREEN, HIGH); digitalWrite(LED_BLUE, HIGH);   // LOW = on
  Serial.begin(115200);

  g_imuOk = imuBegin() && imuRun(false);
  if (!g_imuOk) digitalWrite(LED_RED, LOW);

  Bluefruit.configPrphBandwidth(BANDWIDTH_MAX);   // MTU 247 for a whole packet per notification
  Bluefruit.begin();
  Bluefruit.autoConnLed(false);   // the core blinks the blue LED while advertising; the LEDs are ours (leds())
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
  Bluefruit.Advertising.setInterval(32, static_cast<uint16_t>(PEND_ADV_SLOW_MS / 0.625f));   // 20 ms fast, then slow; units of 0.625 ms
  Bluefruit.Advertising.setFastTimeout(PEND_ADV_FAST_S);
  Bluefruit.Advertising.start(0);
  g_lastMoveMs = millis();
  // After a reset or power-up it sleeps at once, only motion wakes it (builder 2026-12-07). Without the
  // IMU nothing could wake it but the reset button, so it stays on then.
  if (g_imuOk && !woke) sleepNow();
  if (g_imuOk) flash(LED_GREEN);   // woken by motion
}

void loop() {
  static uint32_t statusMs = 0, firstMs = 0;
  static bool wasConn = false, low = false;
  const uint32_t now = millis();
  const bool conn = Bluefruit.connected();
  if (conn != wasConn) {   // streaming only while connected
    wasConn = conn;
    if (g_imuOk) g_imuOk = imuRun(conn);
    g_n = 0; g_still = calc::pend::StillTracker(); g_lastMoveMs = now;
  }
  if (g_imuOk && conn) {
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
        if (!g_n) firstMs = now;
        if (++g_n == PEND_PKT_SAMPLES) flush();
      }
    }
  }
  if (g_n && now - firstMs >= PEND_PKT_MAX_AGE_MS) flush();
  if (now - statusMs >= PEND_STATUS_MS) {
    statusMs = now; sendStatus(); low = batteryLow();
    if (!conn && g_imuOk && imuMoved()) g_lastMoveMs = now;
  }
  leds(now, conn, low);
  if (!conn) {
    if (now - g_lastMoveMs >= PEND_SLEEP_MS) sleepNow();
    delay(PEND_IDLE_TICK_MS);   // FreeRTOS idle: the CPU sleeps, the SoftDevice keeps advertising
  }
}
