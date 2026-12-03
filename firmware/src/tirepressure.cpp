#include "tirepressure.h"
#include "config.h"
#include "settings.h"
#include "calc/json.h"
#include "evlog.h"
#include "pendulum.h"
#include <NimBLEDevice.h>

namespace tirepressure {
namespace {

// State, written from the BLE task, read from the main loop.
// 32-bit writes are atomic on the ESP32; no further protection is needed.
volatile float    g_bleBar  = NAN;     // moving average over AIRSPY_AVG_N values
volatile float    g_bleTemp = NAN;
volatile float    g_bleBatt = NAN;
volatile uint32_t g_bleLastMs = 0;     // millis() of the last pressure value, 0 = never
volatile bool     g_connected = false;
char              g_name[AIRSPY_NAME_LEN + 1] = "";
// Automatic mode: the sensor connected first this session. Lost, it is the only one taken back;
// another one needs a choice (never switch by itself, builder 2026-11-29).
char              g_auto[AIRSPY_NAME_LEN + 1] = "";
volatile bool     g_rescan = false;    // rescan(): set by the main loop, done by the BLE task
volatile bool     g_resetReq = false;  // a clean BLE restart is due (stale client, failed attempts)
uint8_t           g_fails = 0;         // failed connection attempts in a row
volatile uint32_t g_discN = 0;         // disconnect callbacks so far (bleDown waits for the next one)
uint32_t          g_connMs = 0;        // millis() of the last subscribe: silence counts from here at the earliest
const char*       g_lastWhy = "";      // last reason an attempt ended early, logged once per change

// Every way an attempt can end early leaves one event line (2026-11-30: two silent returns kept
// the sensor away with nothing in the log); the same reason again only counts.
bool attemptFailed(const char* why) {
  if (strcmp(why, g_lastWhy) != 0) { g_lastWhy = why; evlog::add("airspy %s", why); }
  if (++g_fails >= AIRSPY_RESET_AFTER_FAILS) g_resetReq = true;
  return false;
}

float g_manualBar = NAN;

// Averaging, used only in the BLE task.
float   g_ring[AIRSPY_AVG_N];
uint8_t g_ringPos = 0, g_ringFill = 0;

// Every sensor heard (scan callback, NimBLE host task); read by the BLE task and the main
// loop, so copied under a spinlock.
struct Seen { char name[AIRSPY_NAME_LEN + 1]; NimBLEAddress addr; uint32_t ms; int8_t rssi; };
Seen g_list[AIRSPY_LIST_MAX] = {};
portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;
bool inRange(const Seen& e, uint32_t now) { return e.ms && now - e.ms < AIRSPY_LIST_MS; }

static float readF32(const uint8_t* p) { float f; memcpy(&f, p, 4); return f; }

// One notification: 15 bytes. Pressure in the first half, temperature and battery in
// the second. Runs in the context of the NimBLE host.
void onNotify(NimBLERemoteCharacteristic*, uint8_t* d, size_t len, bool) {
  if (len != 15) return;
  if (d[14] == AIRSPY_TAG_PRESSURE) {
    const float kPa = readF32(d + 8);
    if (kPa > AIRSPY_KPA_MIN && kPa < AIRSPY_KPA_MAX) {
      g_ring[g_ringPos] = kPa / 100.0f;
      g_ringPos = (g_ringPos + 1) % AIRSPY_AVG_N;
      if (g_ringFill < AIRSPY_AVG_N) g_ringFill++;
      float sum = 0; for (uint8_t i = 0; i < g_ringFill; i++) sum += g_ring[i];
      g_bleBar = sum / g_ringFill;
      g_bleLastMs = millis();
    }
  } else if (d[6] == AIRSPY_TAG_TEMP && d[13] == AIRSPY_TAG_BATTERY) {
    g_bleTemp = readF32(d + 0);
    g_bleBatt = readF32(d + 7);
  }
}

class ScanCB : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice* dev) override {
    const std::string n = dev->getName();
    if (n.rfind(AIRSPY_NAME_PREFIX, 0) != 0) return;
    const uint32_t now = millis();
    portENTER_CRITICAL(&g_mux);
    int slot = -1, oldest = 0;
    for (int i = 0; i < AIRSPY_LIST_MAX; i++) {
      if (g_list[i].ms && strncmp(g_list[i].name, n.c_str(), AIRSPY_NAME_LEN) == 0) { slot = i; break; }
      if (now - g_list[i].ms > now - g_list[oldest].ms || !g_list[i].ms) oldest = i;
    }
    if (slot < 0) { slot = oldest; snprintf(g_list[slot].name, sizeof(g_list[slot].name), "%s", n.c_str()); }
    g_list[slot].addr = dev->getAddress();
    g_list[slot].ms = now ? now : 1;
    g_list[slot].rssi = static_cast<int8_t>(dev->getRSSI());
    portEXIT_CRITICAL(&g_mux);
  }
};
ScanCB g_scanCB;

class ClientCB : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient*, int reason) override {
    g_connected = false;
    g_discN++;
    g_ringFill = g_ringPos = 0;    // never average across a gap
    g_resetReq = true;             // start clean (2026-11-30): no half-dead client left behind
    evlog::add("airspy lost reason=%d", reason);
  }
};
ClientCB g_clientCB;

NimBLEClient* g_client = nullptr;

void startScan() {
  NimBLEScan* scan = NimBLEDevice::getScan();
  if (scan->isScanning()) return;
  scan->setActiveScan(true);           // the name is in the scan response
  scan->setInterval(AIRSPY_SCAN_ITVL_MS);
  scan->setWindow(AIRSPY_SCAN_WIN_MS);
  scan->setMaxResults(0);
  // Every advertisement, not only the first per device: "heard" and the signal must stay current,
  // otherwise a sensor chosen later is never seen as just heard and never connected (2026-11-29).
  scan->setDuplicateFilter(0);
  scan->start(0, false, true);
}

// Connect and subscribe. Blocks for up to AIRSPY_CONNECT_TIMEOUT_MS -- hence in
// its own task.
bool connectAndSubscribe(const NimBLEAddress& addr, const char* nm) {
  if (!g_client) {
    g_client = NimBLEDevice::getDisconnectedClient();   // one left over from before a restart
    if (!g_client) g_client = NimBLEDevice::createClient();
    if (!g_client) return attemptFailed("no client (NimBLE)");
    g_client->setClientCallbacks(&g_clientCB, false);
    g_client->setConnectTimeout(AIRSPY_CONNECT_TIMEOUT_MS);
  }
  // The client still thinks it is connected while we are not (2026-11-30: after a tire change
  // the sensor never came back; this returned true without a word, for good): restart BLE.
  if (g_client->isConnected()) { g_resetReq = true; return attemptFailed("stale client, BLE restart"); }
  NimBLEDevice::getScan()->stop();
  if (!g_fails) evlog::add("airspy connecting %s", nm);   // retries are counted, not logged
  if (!g_client->connect(addr, true)) return attemptFailed("connect failed");
  NimBLERemoteService* svc = g_client->getService(NimBLEUUID(AIRSPY_SVC_UUID16));
  NimBLERemoteCharacteristic* chr = svc ? svc->getCharacteristic(NimBLEUUID(AIRSPY_CHR_UUID16)) : nullptr;
  if (!chr || !chr->canNotify() || !chr->subscribe(true, onNotify)) {
    attemptFailed("cannot subscribe to 0xFFF4");
    g_client->disconnect();
    return false;
  }
  // Request a slow connection interval, otherwise the coin cell is empty within a day.
  g_client->updateConnParams(AIRSPY_CONN_ITVL_MIN, AIRSPY_CONN_ITVL_MAX, AIRSPY_CONN_LATENCY, AIRSPY_CONN_SUP_10MS);
  // A value of the sensor before must not pass for this one.
  if (strcmp(g_name, nm) != 0) { g_bleLastMs = 0; g_bleBar = g_bleTemp = g_bleBatt = NAN; }
  snprintf(g_name, sizeof(g_name), "%s", nm);
  if (!settings::airspyPick()[0]) snprintf(g_auto, sizeof(g_auto), "%s", nm);
  g_connected = true; g_fails = 0; g_lastWhy = ""; g_connMs = millis();
  evlog::add("airspy %s subscribed", g_name);
  return true;
}

volatile bool g_pauseReq = false, g_paused = false;

void bleUp() {
  NimBLEDevice::init("");
  NimBLEDevice::setPower(AIRSPY_TX_POWER_DBM);
  NimBLEDevice::getScan()->setScanCallbacks(&g_scanCB, false);
  startScan();
}

// BLE off for the upload: drop the connection, then deinit host and controller (frees their RAM).
// The client must be disconnected AND deleted before deinit: CONFIG_BT_NIMBLE_MAX_CONNECTIONS is 1,
// and a client deinit finds still DISCONNECTING keeps that one slot for good -- no client could be
// created any more until a power cycle (found 2026-11-30: "no client (NimBLE)" after every
// rescan and after every upload pause).
void bleDown() {
  NimBLEDevice::getScan()->stop();
  if (g_client) {
    if (g_client->isConnected()) {
      const uint32_t n0 = g_discN, t0 = millis();
      g_client->disconnect();
      while (g_discN == n0 && millis() - t0 < AIRSPY_CONNECT_TIMEOUT_MS) vTaskDelay(pdMS_TO_TICKS(AIRSPY_POLL_MS / 10));
      if (g_discN == n0) evlog::add("airspy disconnect not confirmed");
    }
    if (!NimBLEDevice::deleteClient(g_client)) evlog::add("airspy client not deleted");
    g_client = nullptr;
  }
  g_connected = false;
  NimBLEDevice::deinit(true);
  Serial.printf("# AirSpy: paused, internal heap %u free\n", static_cast<unsigned>(ESP.getFreeHeap()));
}

void bleTask(void*) {
  bleUp();
  uint32_t nextTry = 0;
  for (;;) {
    if (g_pauseReq != g_paused) {
      if (g_pauseReq) bleDown(); else { bleUp(); g_resetReq = false; Serial.println("# AirSpy: resumed"); }   // fresh already
      g_paused = g_pauseReq;
    }
    if (g_paused) { vTaskDelay(pdMS_TO_TICKS(AIRSPY_TASK_MS)); continue; }
    // Clean restart: BLE host and controller down and up, a new client (builder 2026-11-30:
    // "restart cleanly on a lost connection"). Also what rescan() does.
    if (g_resetReq) {
      g_resetReq = false; g_fails = 0;
      bleDown(); bleUp();
      g_resetReq = false;   // the disconnect callback of this very restart must not ask for another
      evlog::add("airspy BLE restarted, heap %u", static_cast<unsigned>(ESP.getFreeHeap()));
      nextTry = 0;
      vTaskDelay(pdMS_TO_TICKS(AIRSPY_TASK_MS));
      continue;
    }
    // IMU pendulum (2026-12-02): there is one BLE connection; while the Setup page asks for the
    // pendulum, it gets the whole stack, the AirSpy comes back afterwards as after a restart.
    if (pendulum::wanted()) {
      bleDown();
      pendulum::session();
      bleUp();
      g_resetReq = false; nextTry = 0;
      continue;
    }
    char pk[AIRSPY_NAME_LEN + 1];
    snprintf(pk, sizeof(pk), "%s", settings::airspyPick());
    const bool released = strcmp(pk, AIRSPY_RELEASED) == 0;
    if (g_rescan) {   // forget everything heard except the connected one, listen afresh
      g_rescan = false;
      portENTER_CRITICAL(&g_mux);
      for (Seen& e : g_list) if (!(g_connected && strcmp(e.name, g_name) == 0)) e = Seen{};
      portEXIT_CRITICAL(&g_mux);
      g_resetReq = true;   // since 2026-11-30 a full BLE restart, not only a fresh list
      evlog::add("airspy rescan");
    }
    if (g_connected) {
      // A different sensor was chosen, or released: drop this one; the next pass connects the
      // chosen one (released: none).
      static uint32_t dropMs = 0;   // the disconnect takes a few seconds: ask (and log) once
      if (pk[0] && strcmp(pk, g_name) != 0 && g_client && millis() - dropMs > AIRSPY_CONNECT_TIMEOUT_MS) {
        dropMs = millis();
        Serial.println(released ? "# AirSpy: released" : "# AirSpy: other sensor chosen");
        g_client->disconnect();
        g_bleLastMs = 0; g_bleBar = g_bleTemp = g_bleBatt = NAN;
      }
      startScan();   // keep listening: a second sensor showing up is reported (ambiguous())
      // Connected but silent: the sensor is asleep or the connection is dead.
      // Silence counts from the subscribe at the earliest: the last value may be from the connection
      // before (2026-11-30: a fresh connection was dropped at once as "silent").
      const uint32_t heard = (g_bleLastMs && g_bleLastMs - g_connMs < 0x80000000UL) ? g_bleLastMs : g_connMs;
      if (millis() - heard > AIRSPY_MUTE_MS && g_client && g_client->isConnected()) {
        evlog::add("airspy silent, BLE restart");
        g_resetReq = true;
      }
      vTaskDelay(pdMS_TO_TICKS(AIRSPY_POLL_MS));
      continue;
    }
    // Which one: the chosen one, or the only one in range. Only connect if it was just heard
    // -- then it answers at once.
    // Automatic: the one connected before this session, else the only one in range.
    const uint32_t now = millis();
    const char* want = pk[0] ? pk : g_auto;
    Seen t = {}; int inR = 0; bool found = false;
    portENTER_CRITICAL(&g_mux);
    for (const Seen& e : g_list) {
      if (!inRange(e, now)) continue;
      inR++;
      if (want[0] ? strcmp(e.name, want) == 0 : true) { t = e; found = true; }
    }
    portEXIT_CRITICAL(&g_mux);
    if (!released && found && (want[0] || inR == 1) && now - t.ms < AIRSPY_SEEN_MS && now >= nextTry) {
      if (!connectAndSubscribe(t.addr, t.name)) nextTry = millis() + AIRSPY_RETRY_MS;
    }
    // Chosen but not connected: say why, every AIRSPY_LIST_MS (it connects only right after an
    // advertisement; an AirSpy at rest sends none).
    static uint32_t waitLogMs = 0;
    if (!g_connected && want[0] && !released && now - waitLogMs >= AIRSPY_LIST_MS) {
      waitLogMs = now;
      Serial.printf("# AirSpy: waiting for %s, %s, scan %s\n", want,
                    found ? (now - t.ms < AIRSPY_SEEN_MS ? "heard just now" : "not heard for a while") : "not heard",
                    NimBLEDevice::getScan()->isScanning() ? "on" : "OFF");
    }
    if (!g_connected) startScan();
    vTaskDelay(pdMS_TO_TICKS(AIRSPY_TASK_MS));
  }
}

}  // namespace

void pause(bool on) { g_pauseReq = on; }
bool paused() { return g_paused; }
bool pauseRequested() { return g_pauseReq; }

void begin() {
  // Core 0, below the network task; the main loop runs on core 1.
  xTaskCreatePinnedToCore(bleTask, "airspy", AIRSPY_STACK, nullptr, 1, nullptr, 0);
}

void service() {}

bool connected() { return g_connected; }
bool fresh() { return g_bleLastMs != 0 && millis() - g_bleLastMs < AIRSPY_STALE_MS; }
uint32_t ageMs() { return g_bleLastMs ? millis() - g_bleLastMs : UINT32_MAX; }
const char* name() { return g_name; }

float bar() {
  if (fresh()) return g_bleBar;
  if (!isnan(g_manualBar)) return g_manualBar;
  return isnan(g_bleBar) ? NAN : g_bleBar;   // old, but better than nothing; fresh() tells
}
float liveBar() { return fresh() ? static_cast<float>(g_bleBar) : NAN; }
float bleBar()  { return g_bleLastMs ? g_bleBar : NAN; }
float tempC()   { return g_bleLastMs ? g_bleTemp : NAN; }
float battery() { return g_bleLastMs ? g_bleBatt : NAN; }

Source source() {
  if (fresh()) return SRC_BLE;
  if (!isnan(g_manualBar)) return SRC_MANUAL;
  return g_bleLastMs ? SRC_BLE : SRC_NONE;
}

const char* sourceName() {
  switch (source()) {
    case SRC_MANUAL: return "manual";
    case SRC_BLE:    return "ble";
    default:         return "none";
  }
}

void setManual(float b) { g_manualBar = b; }

const char* pick() { return settings::airspyPick(); }
bool choose(const char* n) {
  if (n && !n[0]) g_auto[0] = 0;   // back to automatic: the only one in range, chosen afresh
  return settings::setAirspyPick(n ? n : "");
}
bool released() { return strcmp(pick(), AIRSPY_RELEASED) == 0; }
void release() { g_auto[0] = 0; settings::setAirspyPick(AIRSPY_RELEASED); }
void rescan() { g_rescan = true; }

int others() {
  const uint32_t now = millis();
  const char* mine = g_connected ? g_name : (released() ? "" : pick());
  int n = 0;
  portENTER_CRITICAL(&g_mux);
  for (const Seen& e : g_list) if (inRange(e, now) && strcmp(e.name, mine) != 0) n++;
  portEXIT_CRITICAL(&g_mux);
  return n;
}

bool ambiguous() {
  if (pick()[0]) return false;
  const uint32_t now = millis();
  int n = g_connected ? 1 : 0;   // a connected sensor stops advertising: count it once
  portENTER_CRITICAL(&g_mux);
  for (const Seen& e : g_list) if (inRange(e, now) && !(g_connected && strcmp(e.name, g_name) == 0)) n++;
  portEXIT_CRITICAL(&g_mux);
  return n > 1;
}

void listJson(char* buf, size_t len) {
  Seen l[AIRSPY_LIST_MAX];
  portENTER_CRITICAL(&g_mux);
  memcpy(l, g_list, sizeof(l));
  portEXIT_CRITICAL(&g_mux);
  const uint32_t now = millis();
  size_t o = snprintf(buf, len, "[");
  bool first = true, conInList = false;
  char q[2 * AIRSPY_NAME_LEN + 8];
  for (const Seen& e : l) {
    const bool con = g_connected && strcmp(e.name, g_name) == 0;
    if (!inRange(e, now) && !con) continue;
    conInList |= con;
    calc::jsonStr(q, sizeof(q), e.name);
    if (o < len) o += snprintf(buf + o, len - o, "%s[%s,%d,%lu,%d]", first ? "" : ",", q, e.rssi,
                               static_cast<unsigned long>((now - e.ms) / 1000), con ? 1 : 0);
    first = false;
  }
  if (g_connected && !conInList) {
    calc::jsonStr(q, sizeof(q), g_name);
    if (o < len) o += snprintf(buf + o, len - o, "%s[%s,null,null,1]", first ? "" : ",", q);
  }
  if (o < len) snprintf(buf + o, len - o, "]");
}

}  // namespace tirepressure
