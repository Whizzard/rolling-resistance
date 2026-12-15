#include "pendulum.h"
#include <NimBLEDevice.h>
#include "blelink.h"
#include <atomic>
#include "calc/bifilar.h"
#include "calc/pendulum.h"
#include "config.h"
#include "evlog.h"
#include "psram.h"
#include "rawlog.h"
#include "run.h"
#include "settings.h"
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

// Measurement from step 1 (2026-12-15): asked for by the web task, run by the main loop (calc::pend::Auto),
// its state copied for the web task under g_autoMux.
std::atomic<bool>  g_startReq{false}, g_stopReq{false};
std::atomic<float> g_massKg{NAN};      // wheel mass for J, sent with the start
struct AutoView { uint8_t phase = calc::pend::P_IDLE; calc::pend::Fault why = calc::pend::Fault::Ok; int first = 0, okRun = 0; calc::pend::T0Fit fit; float sway = NAN; bool any = false; };
AutoView g_av;
portMUX_TYPE g_autoMux = portMUX_INITIALIZER_UNLOCKED;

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
  if (len != PEND_STAT_BYTES) return;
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
calc::pend::Auto         g_auto;
double g_swH = 0, g_swV = 0;         // squares of the rate about horizontal axes and about the vertical since the last swing
float  g_gb[3] = {0, 0, 0};          // gyro offset per axis, followed at rest (the sway is small, an offset would look like one)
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
  if (g_rest) for (int k = 0; k < 3; k++) g_gb[k] += (g[k] - g_gb[k]) * (1000.0f / (PEND_ODR_HZ * PEND_STILL_MS));
  { float gc[3]; for (int k = 0; k < 3; k++) gc[k] = g[k] - g_gb[k];
    const float wv = calc::pend::verticalRate(gc, a), h2 = gc[0] * gc[0] + gc[1] * gc[1] + gc[2] * gc[2] - wv * wv;
    g_swV += wv * wv; g_swH += h2 > 0 ? h2 : 0; }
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
  if (g_det.feed(t, w, c) && n < PEND_MAX_CYCLES) {
    c.sway = g_swV > 0 ? static_cast<float>(std::sqrt(g_swH / g_swV)) : NAN;
    g_swH = g_swV = 0;
    g_cyc[n] = c; g_nCyc.store(n + 1);
    const calc::pend::Phase before = g_auto.phase();
    const calc::pend::Fault why = g_auto.feed(g_cyc, static_cast<int>(n + 1));
    g_cyc[n].why = static_cast<uint8_t>(why);
    if (g_auto.phase() != before) evlog::add("pendulum phase %u -> %u at swing %lu", static_cast<unsigned>(before), static_cast<unsigned>(g_auto.phase()), static_cast<unsigned long>(n + 1));
    AutoView v; v.phase = g_auto.phase(); v.first = g_auto.first(); v.okRun = g_auto.okRun(); v.fit = g_auto.fit(); v.why = why; v.sway = c.sway; v.any = true;
    portENTER_CRITICAL(&g_autoMux); g_av = v; portEXIT_CRITICAL(&g_autoMux);
  }
}

}  // namespace

void request(bool on) {
  if (on && !run::pendulumOk()) return;
  g_askMs = millis();
  g_req = on;
}
bool wanted() { return g_req && !tirepressure::pauseRequested(); }
bool requested() { return g_req; }
void clear() { g_clear = true; }
void setMass(float massKg) { g_massKg = massKg > 0 ? massKg : NAN; }
void measure(float massKg) { setMass(massKg); g_startReq = true; }
void stopMeasure() { g_stopReq = true; }

void session() {
  blelink::up(&g_scanCB);
  NimBLEScan* scan = NimBLEDevice::getScan();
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
      } else blelink::scan();
    }
    vTaskDelay(pdMS_TO_TICKS(AIRSPY_TASK_MS));
  }
  if (!c) { g_req = false; evlog::add("pendulum: no client (NimBLE)"); }
  blelink::down(c, [&c] { return !c->isConnected(); }, "pendulum");
  g_conn = false;
  evlog::add("pendulum off");
}

void service() {
  if (g_req && (!run::pendulumOk() || millis() - g_askMs >= PEND_REQ_TIMEOUT_MS)) g_req = false;
  const bool start = g_startReq.exchange(false);
  if (g_clear.exchange(false) || start) { g_nCyc = 0; g_nWave = 0; g_total = 0; g_lost = 0; g_det.reset(); g_swH = g_swV = 0; }
  if (start) g_auto.start(0);
  if (g_stopReq.exchange(false) || !g_req) g_auto.stop();
  if (start || g_auto.phase() == calc::pend::P_IDLE) {
    AutoView v; v.phase = g_auto.phase();
    portENTER_CRITICAL(&g_autoMux); if (start || g_av.phase == calc::pend::P_WAIT || g_av.phase == calc::pend::P_MEAS) g_av = v; portEXIT_CRITICAL(&g_autoMux);
  }
  static bool was = false;
  const bool conn = g_conn;
  if (conn != was) {
    was = conn;
    if (conn) { reset(); g_rawTried = false; }
  }
  if (conn && !g_rawTried && !run::busy()) {   // raw stream with the pendulum; without an SD only the live result
    g_rawTried = true;
    if (!rawlog::active()) g_rawOurs = rawlog::start();
  }
  // Our manual log ends with the pendulum, and AT ONCE when a run becomes busy: a manual log
  // keeps the run from opening its own (rawlog.cpp starts it only when none is manual), and its
  // data would land in a clock session without the run id (until 2026-12-06 it ran on).
  if (g_rawOurs && (run::busy() || (!g_req && !conn))) {
    g_rawOurs = false;
    if (rawlog::manual()) rawlog::stop();   // only while it is still a manual log (not the run's)
  }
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
      g_mv && g_mv < PEND_BAT_LOW_V * 1000.0f ? 1 : 0, fl & PEND_FLAG_CHARGING ? 1 : 0, fl & PEND_FLAG_IMU_OK ? 1 : 0,
      g_rest ? 1 : 0, g_haveBias ? 1 : 0,
      static_cast<unsigned long>(g_total.load()), static_cast<unsigned long>(g_lost.load()), g_rawOurs ? 1 : 0);
  add(",\"n\":%d,\"fitN\":%d,\"extrap\":%d", n, f.n, f.extrap ? 1 : 0);
  if (!isnan(f.T0)) add(",\"T0\":%.5f,\"u\":%.5f,\"ppMin\":%.1f,\"ppMax\":%.1f", f.T0, f.u, f.ppMin, f.ppMax);
  else add(",\"T0\":null");
  // Measurement from step 1: phase, the clean swings, J from the stand's geometry and the mass sent with the start.
  AutoView v;
  portENTER_CRITICAL(&g_autoMux); v = g_av; portEXIT_CRITICAL(&g_autoMux);
  const float L = settings::pendLenM(), D = settings::pendSpanM(), mk = g_massKg;
  add(",\"ph\":%u,\"first\":%d,\"okN\":%d,\"okNeed\":%u,\"why\":%d", v.phase, v.first, v.okRun, PEND_OK_START, v.any ? static_cast<int>(v.why) : -1);
  if (!isnan(v.sway)) add(",\"sway\":%.3f", v.sway); else add(",\"sway\":null");
  if (!isnan(L)) add(",\"L\":%.1f", L * 1000.0f); else add(",\"L\":null");
  if (!isnan(D)) add(",\"D\":%.1f", D * 1000.0f); else add(",\"D\":null");
  if (!isnan(mk)) add(",\"mkg\":%.3f", mk); else add(",\"mkg\":null");
  const float aT = v.fit.T0, J = calc::bifilarJ(mk, D * 1000.0f, L * 1000.0f, 1.0f, aT);
  if (!isnan(aT)) add(",\"aT0\":%.5f,\"aU\":%.5f,\"aN\":%d,\"aExt\":%d", aT, v.fit.u, v.fit.n, v.fit.extrap ? 1 : 0); else add(",\"aT0\":null");
  if (!isnan(J)) add(",\"J\":%.5f,\"uJ\":%.5f", J, 2.0f * J * v.fit.u / aT); else add(",\"J\":null");
  add(",\"cyc\":[");
  for (int i = 0; i < n; i++) {
    if (isnan(g_cyc[i].sway)) add("%s[%.4f,%.1f,null,%u]", i ? "," : "", g_cyc[i].T, g_cyc[i].pp, g_cyc[i].why);
    else add("%s[%.4f,%.1f,%.3f,%u]", i ? "," : "", g_cyc[i].T, g_cyc[i].pp, g_cyc[i].sway, g_cyc[i].why);
  }
  add("],\"waveHz\":%.1f,\"wave\":[", static_cast<double>(PEND_ODR_HZ) / PEND_WAVE_DECIM);
  const uint32_t w = g_nWave.load(), m = w < PEND_WAVE_N ? w : PEND_WAVE_N;
  for (uint32_t i = 0; i < m; i++) add("%s%.2f", i ? "," : "", g_wave[(w - m + i) % PEND_WAVE_N]);
  add("]}");
#undef add
}

}  // namespace pendulum
