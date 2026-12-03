#include "pendulum.h"
#include <NimBLEDevice.h>
#include <atomic>
#include "calc/pendulum.h"
#include "config.h"
#include "evlog.h"
#include "psram.h"
#include "rawlog.h"
#include "run.h"
#include "tirepressure.h"

namespace pendulum {
namespace {

using calc::pend::Cycle;
using calc::pend::Raw;

std::atomic<bool>     g_req{false}, g_conn{false}, g_clear{false};
std::atomic<uint32_t> g_askMs{0};

// Samples: NimBLE host task -> main loop.
struct Item { uint32_t rxUs; Raw r; };
auto& g_ring = psram<Item[PEND_RING]>();
std::atomic<uint32_t> g_head{0}, g_tail{0}, g_lost{0}, g_total{0};
bool     g_haveSeq = false;          // host task only
uint16_t g_seq = 0;

// Status of the XIAO.
std::atomic<uint32_t> g_mv{0};
std::atomic<uint8_t>  g_pct{0}, g_flags{0};

// Swings and live curve: written by the main loop, read by the web task up to the count.
auto& g_cyc = psram<Cycle[PEND_MAX_CYCLES]>();
auto& g_wave = psram<float[PEND_WAVE_N]>();
std::atomic<uint32_t> g_nCyc{0}, g_nWave{0};
std::atomic<bool>     g_rest{false}, g_haveBias{false};

void onRaw(NimBLERemoteCharacteristic*, uint8_t* d, size_t len, bool) {
  Raw r[PEND_PKT_SAMPLES]; uint16_t seq = 0;
  const int n = calc::pend::decode(d, len, seq, r, PEND_PKT_SAMPLES);
  if (n < 0) { g_lost++; return; }
  if (g_haveSeq) g_lost += static_cast<uint16_t>(seq - g_seq - 1);
  g_haveSeq = true; g_seq = seq;
  const uint32_t us = micros();
  for (int i = 0; i < n; i++) {
    const uint32_t h = g_head.load();
    if (h - g_tail.load() >= PEND_RING) { g_lost++; return; }
    g_ring[h % PEND_RING] = {us, r[i]};
    g_head.store(h + 1);
  }
}
void onStat(NimBLERemoteCharacteristic*, uint8_t* d, size_t len, bool) {
  if (len != 8) return;
  g_mv = calc::pend::get16(d); g_pct = d[2]; g_flags = d[3];
}

portMUX_TYPE  g_mux = portMUX_INITIALIZER_UNLOCKED;
NimBLEAddress g_addr;
uint32_t      g_heardMs = 0;         // 0 = not heard

class ScanCB : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice* dev) override {
    if (dev->getName() != PEND_NAME) return;
    const uint32_t now = millis();
    portENTER_CRITICAL(&g_mux);
    g_addr = dev->getAddress(); g_heardMs = now ? now : 1;
    portEXIT_CRITICAL(&g_mux);
  }
} g_scanCB;
class ClientCB : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient*, int reason) override { g_conn = false; evlog::add("pendulum lost reason=%d", reason); }
} g_clientCB;

bool connect(NimBLEClient* c, const NimBLEAddress& a) {
  if (!c->connect(a, true)) return false;
  NimBLERemoteService* s = c->getService(NimBLEUUID(PEND_SVC_UUID));
  NimBLERemoteCharacteristic* raw = s ? s->getCharacteristic(NimBLEUUID(PEND_RAW_UUID)) : nullptr;
  NimBLERemoteCharacteristic* st = s ? s->getCharacteristic(NimBLEUUID(PEND_STAT_UUID)) : nullptr;
  g_haveSeq = false;
  if (!raw || !st || !st->subscribe(true, onStat) || !raw->subscribe(true, onRaw)) { c->disconnect(); return false; }
  g_conn = true;
  evlog::add("pendulum connected, MTU %u", static_cast<unsigned>(c->getMTU()));
  return true;
}

// Main loop only.
calc::pend::Detector     g_det;
calc::pend::StillTracker g_still;
uint32_t g_lastUs = 0, g_wraps = 0, g_decim = 0;
bool     g_first = true, g_rawOurs = false, g_rawTried = false;

void reset() {
  g_det.reset(); g_still = calc::pend::StillTracker(); g_first = true; g_wraps = 0; g_rest = false;
}

void sample(const Item& it) {
  if (!g_first && it.r.us < g_lastUs) g_wraps++;
  g_first = false; g_lastUs = it.r.us;
  const double t = (g_wraps * 4294967296.0 + it.r.us) * 1e-6;
  rawlog::imu(it.rxUs, it.r.us, it.r.g, it.r.a);
  g_total++;
  float g[3], a[3]; calc::pend::toSI(it.r, g, a);
  const float w = calc::pend::verticalRate(g, a);
  if (isnan(w)) return;
  if (g_still.feed(t, w)) { g_det.setBias(g_still.mean()); g_haveBias = true; }
  g_rest = g_still.still();
  if (++g_decim >= PEND_WAVE_DECIM) {
    g_decim = 0;
    const uint32_t n = g_nWave.load();
    g_wave[n % PEND_WAVE_N] = w - g_det.bias();
    g_nWave.store(n + 1);
  }
  Cycle c;
  const uint32_t n = g_nCyc.load();
  if (g_det.feed(t, w, c) && n < PEND_MAX_CYCLES) { g_cyc[n] = c; g_nCyc.store(n + 1); }
}

}  // namespace

void request(bool on) {
  if (on && run::busy()) return;
  g_askMs = millis();
  g_req = on;
}
bool wanted() { return g_req && !tirepressure::pauseRequested(); }
void clear() { g_clear = true; }

void session() {
  NimBLEDevice::init("");
  NimBLEDevice::setPower(AIRSPY_TX_POWER_DBM);
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setScanCallbacks(&g_scanCB, false);
  scan->setActiveScan(true);           // the name is in the scan response
  scan->setInterval(AIRSPY_SCAN_ITVL_MS);
  scan->setWindow(AIRSPY_SCAN_WIN_MS);
  scan->setMaxResults(0);
  scan->setDuplicateFilter(0);
  g_heardMs = 0;
  evlog::add("pendulum on");
  NimBLEClient* c = NimBLEDevice::createClient();
  if (c) { c->setClientCallbacks(&g_clientCB, false); c->setConnectTimeout(AIRSPY_CONNECT_TIMEOUT_MS); }
  while (c && wanted()) {
    if (!g_conn && !c->isConnected()) {
      portENTER_CRITICAL(&g_mux);
      const NimBLEAddress a = g_addr; const uint32_t h = g_heardMs;
      portEXIT_CRITICAL(&g_mux);
      if (h && millis() - h < AIRSPY_SEEN_MS) {
        scan->stop();
        if (!connect(c, a)) { g_heardMs = 0; evlog::add("pendulum connect failed"); vTaskDelay(pdMS_TO_TICKS(AIRSPY_RETRY_MS)); }
      } else if (!scan->isScanning()) scan->start(0, false, true);
    }
    vTaskDelay(pdMS_TO_TICKS(AIRSPY_TASK_MS));
  }
  scan->stop();
  if (c) {   // disconnected and deleted before deinit, see bleDown() in tirepressure.cpp
    if (c->isConnected()) {
      c->disconnect();
      const uint32_t t0 = millis();
      while (c->isConnected() && millis() - t0 < AIRSPY_CONNECT_TIMEOUT_MS) vTaskDelay(pdMS_TO_TICKS(AIRSPY_POLL_MS / 10));
    }
    NimBLEDevice::deleteClient(c);
  } else { g_req = false; evlog::add("pendulum: no client (NimBLE)"); }
  g_conn = false;
  NimBLEDevice::deinit(true);
  evlog::add("pendulum off");
}

void service() {
  if (g_req && (run::busy() || millis() - g_askMs >= PEND_REQ_TIMEOUT_MS)) g_req = false;
  if (g_clear.exchange(false)) { g_nCyc = 0; g_nWave = 0; g_total = 0; g_lost = 0; g_det.reset(); }
  static bool was = false;
  const bool conn = g_conn;
  if (conn != was) {
    was = conn;
    if (conn) { reset(); g_rawTried = false; }
  }
  if (conn && !g_rawTried) {           // raw stream with the pendulum; without an SD only the live result
    g_rawTried = true;
    if (!rawlog::active()) g_rawOurs = rawlog::start();
  }
  if (!g_req && !conn && g_rawOurs) { g_rawOurs = false; if (!run::busy()) rawlog::stop(); }
  for (uint32_t t = g_tail.load(); t != g_head.load(); g_tail.store(++t)) sample(g_ring[t % PEND_RING]);
}

void json(char* b, size_t len) {
  g_askMs = millis();
  const int n = static_cast<int>(g_nCyc.load());
  const calc::pend::T0Fit f = calc::pend::fitT0(g_cyc, n);
  size_t o = 0;
#define add(...) do { if (o < len) { const int w_ = snprintf(b + o, len - o, __VA_ARGS__); if (w_ > 0) o += w_; } } while (0)
  const uint8_t fl = g_flags;
  add("{\"on\":%d,\"conn\":%d,\"mv\":%lu,\"pct\":%u,\"low\":%d,\"chg\":%d,\"imu\":%d,\"rest\":%d,\"bias\":%d,\"smp\":%lu,\"lost\":%lu,\"raw\":%d",
      g_req ? 1 : 0, g_conn ? 1 : 0, static_cast<unsigned long>(g_mv.load()), g_pct.load(),
      g_mv && g_mv < PEND_BAT_LOW_V * 1000.0f ? 1 : 0, fl & 1, (fl >> 2) & 1, g_rest ? 1 : 0, g_haveBias ? 1 : 0,
      static_cast<unsigned long>(g_total.load()), static_cast<unsigned long>(g_lost.load()), g_rawOurs ? 1 : 0);
  add(",\"n\":%d,\"fitN\":%d,\"extrap\":%d", n, f.n, f.extrap ? 1 : 0);
  if (!isnan(f.T0)) add(",\"T0\":%.5f,\"u\":%.5f,\"ppMin\":%.1f,\"ppMax\":%.1f", f.T0, f.u, f.ppMin, f.ppMax);
  else add(",\"T0\":null");
  add(",\"cyc\":[");
  for (int i = 0; i < n; i++) add("%s[%.4f,%.1f]", i ? "," : "", g_cyc[i].T, g_cyc[i].pp);
  add("],\"waveHz\":%.1f,\"wave\":[", static_cast<double>(PEND_ODR_HZ) / PEND_WAVE_DECIM);
  const uint32_t w = g_nWave.load(), m = w < PEND_WAVE_N ? w : PEND_WAVE_N;
  for (uint32_t i = 0; i < m; i++) add("%s%.2f", i ? "," : "", g_wave[(w - m + i) % PEND_WAVE_N]);
  add("]}");
#undef add
}

}  // namespace pendulum
