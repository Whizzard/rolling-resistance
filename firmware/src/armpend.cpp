#include "armpend.h"
#include <atomic>
#include "calc/armpend.h"
#include "config.h"
#include "evlog.h"
#include "psram.h"
#include "rawlog.h"
#include "run.h"
#include "settings.h"
#include "speed.h"

namespace armpend {
namespace {

using calc::pend::Cycle;

std::atomic<bool>     g_req{false}, g_stopReq{false}, g_clearWheel{false}, g_at{false};
std::atomic<int>      g_startSlot{-1};
std::atomic<uint32_t> g_askMs{0}, g_lost{0};

// Swings: written by the main loop, read by the web task up to the count.
auto& g_cyc = psram<Cycle[PEND_MAX_CYCLES]>();
std::atomic<uint32_t> g_nCyc{0};

// Results per slot and the measurement's state, copied for the web task under g_mux.
struct Res { float T0 = NAN, u = NAN; };
struct View { int slot = -1; uint8_t phase = calc::pend::P_IDLE; bool ready = false; calc::pend::Fault why = calc::pend::Fault::Ok;
              int first = 0, okRun = 0; calc::pend::T0Fit fit; bool any = false; Res res[S_N]; };
View g_v;
portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;

// Main loop only.
calc::arm::PassFinder g_pf;
calc::arm::Swings     g_sw;
calc::pend::Auto      g_auto(calc::arm::LIMITS);
rawlog::Borrow        g_raw;
int      g_slot = -1;
Res      g_res[S_N];
uint32_t g_lastUs = 0, g_wraps = 0;
bool     g_haveUs = false;

const char* const SLOT_NAME[S_N] = {"empty arm", "wheel valve down", "wheel valve up"};

double seconds(uint32_t us) {
  if (g_haveUs && us < g_lastUs && g_lastUs - us > 0x80000000UL) g_wraps++;   // micros() wrapped
  if (!g_haveUs || static_cast<int32_t>(us - g_lastUs) > 0) g_lastUs = us;
  g_haveUs = true;
  return (g_wraps * 4294967296.0 + us) * 1e-6;
}

void publish(calc::pend::Fault why, bool any) {
  View v; v.slot = g_slot; v.phase = g_auto.phase(); v.ready = g_auto.ready(); v.first = g_auto.first(); v.okRun = g_auto.okRun();
  v.fit = g_auto.fit(); v.why = why; v.any = any;
  for (int i = 0; i < S_N; i++) v.res[i] = g_res[i];
  portENTER_CRITICAL(&g_mux); g_v = v; portEXIT_CRITICAL(&g_mux);
}

void pass(double tc, double tau) {
  Cycle c;
  const uint32_t n = g_nCyc.load();
  if (!g_sw.feed(tc, tau, c) || n >= PEND_MAX_CYCLES) return;
  g_cyc[n] = c; g_nCyc.store(n + 1);
  const calc::pend::Phase before = g_auto.phase();
  const calc::pend::Fault why = g_auto.feed(g_cyc, static_cast<int>(n + 1));
  if (g_auto.phase() != before) evlog::add("arm pendulum phase %u -> %u at swing %lu", static_cast<unsigned>(before), static_cast<unsigned>(g_auto.phase()), static_cast<unsigned long>(n + 1));
  // Everything into the log (builder 2026-12-23: a valve-down T0 was lost with the page, "log everything, all must
  // be reconstructable"): every swing with the fit so far; the result of every phase change.
  const calc::pend::T0Fit& f = g_auto.fit();
  evlog::add("arm swing slot %d #%lu T %.5f pp %.3f why %u ph %u fit %.5f +- %.5f n %d", g_slot, static_cast<unsigned long>(n + 1),
             c.T, c.pp, static_cast<unsigned>(g_cyc[n].why), static_cast<unsigned>(g_auto.phase()), f.T0, f.u, f.n);
  if (g_auto.phase() != before && (g_auto.phase() == calc::pend::P_DONE || g_auto.phase() == calc::pend::P_FAIL))
    evlog::add("arm pendulum slot %d %s T0 %.5f +- %.5f s, %d swings, extrap %d", g_slot, g_auto.phase() == calc::pend::P_DONE ? "done" : "failed",
               f.T0, f.u, f.n, f.extrap ? 1 : 0);
  if (g_slot >= 0 && g_auto.ready()) { g_res[g_slot].T0 = g_auto.fit().T0; g_res[g_slot].u = g_auto.fit().u; }
  publish(why, true);
}

}  // namespace

void request(bool on) {
  if (on && !run::pendulumOk()) return;
  g_askMs = millis();
  g_req = on;
}
void measure(uint8_t slot) { if (slot < S_N) { request(true); g_startSlot = slot; } }
void stop() { g_stopReq = true; }
void clearWheel() { g_clearWheel = true; }
bool useArm() {
  Res r;
  portENTER_CRITICAL(&g_mux); r = g_v.res[S_ARM]; portEXIT_CRITICAL(&g_mux);
  const bool ok = !isnan(r.T0) && settings::setArmT0(r.T0, r.u);
  if (ok) evlog::add("arm pendulum: empty arm T0 %.5f +- %.5f s stored", r.T0, r.u);
  return ok;
}

bool wheelJ(float& j, float& u, float& jd, float& ju) {
  Res d, up;
  portENTER_CRITICAL(&g_mux); d = g_v.res[S_DOWN]; up = g_v.res[S_UP]; portEXIT_CRITICAL(&g_mux);
  const float M = calc::arm::torqueNm(settings::armScaleG(), settings::armScaleR());
  const calc::arm::WheelJ w = calc::arm::wheelJ(M, settings::armT0(), settings::armT0U(), d.T0, d.u, up.T0, up.u);
  j = w.J; u = w.u;
  const float ja = calc::arm::inertia(M, settings::armT0());
  jd = calc::arm::inertia(M, d.T0) - ja; ju = calc::arm::inertia(M, up.T0) - ja;
  return !isnan(j);
}

void service() {
  if (g_req && (!run::pendulumOk() || millis() - g_askMs >= PEND_REQ_TIMEOUT_MS)) g_req = false;
  const bool on = g_req;
  if (on != speed::armCapturing()) { speed::armCapture(on); g_pf.reset(); g_sw.reset(); g_at = false; }
  bool changed = false;
  const int s = g_startSlot.exchange(-1);
  if (s >= 0) {
    g_nCyc = 0; g_pf.reset(); g_sw.reset(); g_auto.start(0); g_slot = s; g_res[s] = Res();
    evlog::add("arm pendulum: %s", SLOT_NAME[s]);
    if (rawlog::active()) { char t[48]; snprintf(t, sizeof(t), "arm pendulum: %s", SLOT_NAME[s]); rawlog::text(t); }
    changed = true;
  }
  // a finished wheel slot would refill its result from later passes (turning the wheel moves the arm): forget it too
  if (g_clearWheel.exchange(false)) { g_res[S_DOWN] = g_res[S_UP] = Res(); if (g_slot != S_ARM) g_slot = -1; changed = true; }
  if ((g_stopReq.exchange(false) || !on) && g_auto.phase() != calc::pend::P_IDLE) {
    // a finished or failed measurement keeps its phase for the UI until the next start; only a running one stops
    if (g_auto.phase() == calc::pend::P_WAIT || g_auto.phase() == calc::pend::P_MEAS) { g_auto.stop(); changed = true; }
  }
  if (on) {
    uint32_t us[32]; bool low[32]; uint32_t lost = 0; int n;
    double tc, tau;
    while ((n = speed::armEdges(us, low, 32, &lost)) > 0 || lost) {
      g_lost += lost; lost = 0;
      for (int i = 0; i < n; i++) if (g_pf.feed(seconds(us[i]), low[i], tc, tau)) pass(tc, tau);
      if (n < 32) break;
    }
    if (g_pf.tick(seconds(micros()), tc, tau)) pass(tc, tau);
    g_at = g_pf.atSensor();
  }
  if (changed) publish(calc::pend::Fault::Ok, false);
  g_raw.service(on, on, run::busy());
}

void json(char* b, size_t len) {
  g_askMs = millis();
  View v;
  portENTER_CRITICAL(&g_mux); v = g_v; portEXIT_CRITICAL(&g_mux);
  const int n = static_cast<int>(g_nCyc.load());
  const float G = settings::armScaleG(), R = settings::armScaleR(), M = calc::arm::torqueNm(G, R);
  const float T0a = settings::armT0(), uA = settings::armT0U(), Ja = calc::arm::inertia(M, T0a);
  const float alpha = calc::arm::alphaDeg(v.fit);
  size_t o = 0;
#define add(...) do { if (o < len) { const int w_ = snprintf(b + o, len - o, __VA_ARGS__); if (w_ > 0) o += w_; } } while (0)
#define num(key, x, fmt) do { if (!isnan(x)) add(",\"" key "\":" fmt, static_cast<double>(x)); else add(",\"" key "\":null"); } while (0)
  add("{\"on\":%d,\"cap\":%d,\"at\":%d,\"lost\":%lu,\"raw\":%d,\"n\":%d", g_req ? 1 : 0, speed::armCapturing() ? 1 : 0, g_at ? 1 : 0,
      static_cast<unsigned long>(g_lost.load()), g_raw.ours() ? 1 : 0, n);
  add(",\"cur\":%d,\"ph\":%u,\"rdy\":%d,\"first\":%d,\"okN\":%d,\"okNeed\":%u,\"why\":%d", v.slot, v.phase, v.ready ? 1 : 0, v.first, v.okRun,
      PEND_OK_START, v.any ? static_cast<int>(v.why) : -1);
  if (!isnan(v.fit.T0)) add(",\"aT0\":%.5f,\"aU\":%.5f,\"aN\":%d,\"aExt\":%d", v.fit.T0, v.fit.u, v.fit.n, v.fit.extrap ? 1 : 0); else add(",\"aT0\":null");
  num("alpha", alpha, "%.2f");
  num("amp", n > 0 ? g_cyc[n - 1].pp * 0.5f * alpha : NAN, "%.1f");
  // the stand's arm: scale reading g, distance mm, torque N m, the empty arm's T0 and J
  num("g", G, "%.1f"); num("r", R * 1000.0f, "%.1f"); num("M", M, "%.4f");
  num("T0arm", T0a, "%.5f"); num("uArm", uA, "%.5f"); num("Jarm", Ja, "%.5f");
  // results of this session: [T0, u] per slot; J of a new empty arm; J of the wheel from both valve positions
  add(",\"res\":[");
  for (int i = 0; i < S_N; i++) { if (i) add(","); if (!isnan(v.res[i].T0)) add("[%.5f,%.5f]", v.res[i].T0, v.res[i].u); else add("null"); }
  add("]");
  num("Jnew", calc::arm::inertia(M, v.res[S_ARM].T0), "%.5f");
  const calc::arm::WheelJ w = calc::arm::wheelJ(M, T0a, uA, v.res[S_DOWN].T0, v.res[S_DOWN].u, v.res[S_UP].T0, v.res[S_UP].u);
  num("J", w.J, "%.5f"); num("uJ", w.u, "%.5f");
  add(",\"cyc\":[");
  for (int i = 0; i < n; i++) add("%s[%.4f,%.2f,%u]", i ? "," : "", g_cyc[i].T, g_cyc[i].pp, g_cyc[i].why);
  add("]}");
#undef num
#undef add
}

}  // namespace armpend
