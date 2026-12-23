#include "uifile.h"
#include "pendulum.h"
#include "armpend.h"
#include "ota.h"
#include "profiles.h"
#include "airspybook.h"
#include "psram.h"
#include "webui.h"
#include "ff.h"
#include "revsrc.h"
#include "run.h"
#include "settings.h"
#include "rest.h"
#include "wallclock.h"

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <DNSServer.h>
#include <LittleFS.h>

#include <esp_random.h>
#include <lwip/sockets.h>

#include "calc/armpend.h"
#include "calc/crc32.h"
#include "calc/lease.h"
#include "build_id.h"
#include "state.h"
#include "evlog.h"
#include "vesc/vesc.h"
#include "calc/zip.h"
#include "calc/rawlog.h"

#include "storage.h"
#include "rawlog.h"
#include "net.h"

#include "config.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

namespace webui {
namespace {

// Commands from the web server to the main loop (webui.h: own task).
struct CmdMsg { char text[160]; };   // run metadata (Rm...) needs room
QueueHandle_t g_cmdQueue = nullptr;
TaskHandle_t  g_task = nullptr;

// The library serves one client at a time and waits 5 s for the request of a silent one
// (browsers open connections in advance); with several viewers that could keep the operator's
// polls out until the dead-man check acts. Here a silent connection gives way as soon as another
// client waits.
class Server : public WebServer {
 public:
  using WebServer::WebServer;
  void serve() {
    handleClient();
    if (_currentStatus == HC_WAIT_READ && millis() - _statusChange > WEBUI_SILENT_MS &&
        !_currentClient.available() && _server.hasClient()) {
      _currentClient = WiFiClient();
      _currentStatus = HC_NONE;
    }
  }
};
Server        g_server(WEBUI_PORT);
DNSServer     g_dns;
CommandFn     g_cmd     = nullptr;
StateJsonFn   g_state   = nullptr;
StateJsonFn   g_runJson = nullptr;
StateJsonFn   g_status  = nullptr;

const IPAddress AP_IP(WEBUI_AP_IP[0], WEBUI_AP_IP[1], WEBUI_AP_IP[2], WEBUI_AP_IP[3]);

bool     g_seen     = false;   // has a client been there at all?
bool     g_inWebCmd = false;
bool     g_webOperator = false;
volatile uint32_t g_lastSeen = 0;   // written by the web server task (core 0) too

bool     g_byHolder = false;   // the request being served comes from the holder of the control
void checkIn() { g_seen = true; g_lastSeen = millis(); }   // the operator's page is alive (dead-man check)
// Age of the last check-in, ms. g_lastSeen is read FIRST, then millis(): in `millis() - g_lastSeen`
// the order is unspecified, and a check-in on core 0 between the two reads could underflow the
// difference to ~49 days -- a dead-man trip without cause (review 2026-12-06). One that still lands
// after the read gives a negative age, which counts as alive.
int32_t seenAgeMs() {
  const uint32_t seen = g_lastSeen;
  return static_cast<int32_t>(millis() - seen);
}
void touch() { if (g_byHolder) checkIn(); }                // only the operator counts

// ------------------------------------------------------------- Control lease
// The page keeps the token itself and sends it as a header, a download link as argument k.
// Not a cookie: the iPad (iOS 12, http://tire.local./) never sent it back (2026-12-02).
constexpr char CTL_HEADER[] = "X-Ctl";
calc::Lease g_lease;   // web task only
char g_ctlBy[sizeof(calc::LeaseKeep::by)] = "";  // who holds it, for the viewers: device, browser, IP
RTC_NOINIT_ATTR calc::LeaseKeep g_keep;   // the holder keeps the control over a restart or update (builder 2026-12-02); not over a power-off

bool holder() { return g_lease.owns(g_server.header(CTL_HEADER).c_str()) || g_lease.owns(g_server.arg("k").c_str()); }

// The lease guards the UI against two people getting in each other's way, it is no security
// (builder 2026-12-02). The page always sends its token; a request without one is an API client
// (curl, tools) and may read, and write settings (calc::settingsCmd), at any time outside a run.
bool foreignUi() { return (g_server.hasHeader(CTL_HEADER) || g_server.hasArg("k")) && !holder(); }
bool inUse() { return run::busy() || state::phase() != state::IDLE || vesc::driving(); }
bool refusedInUse() {   // a client without the control, while somebody measures or drives
  if (g_byHolder || !inUse()) return false;
  g_server.send(409, "text/plain", "Run open or drum driven");
  return true;
}

// Large downloads from anybody, the holder included, while the drum turns or is driven (builder
// 2026-12-08): the web task streams them and takes nothing else meanwhile -- no STOP, no state push.
bool refusedTurning() {
  if (!vesc::driving() && !(fabsf(revsrc::kmh()) >= STANDSTILL_KMH)) return false;
  g_server.send(409, "text/plain", "Drum turning");
  return true;
}

template <void (*Handler)()> void ctl() {
  g_byHolder = holder();
  if (foreignUi()) {
    // With the build id: a page from before an update, still polling /api/state, sees it and
    // reloads (2026-12-02: the iPad hung on "Updating" because it could not read the plain text).
    g_server.sendHeader("Cache-Control", "no-store");
    g_server.send(403, "application/json; charset=utf-8", String("{\"err\":\"No control\",\"build\":\"") + uifile::buildId() + "\"}");
    return;
  }
  if (g_byHolder) g_lease.seen(millis());
  Handler();
  if (g_byHolder) g_lease.seen(millis());   // a long download
}

// --------------------------------------------------------------- Log
// Purpose is tracing at the USB port: which address does the phone query
// (that shows whether the connectivity check takes effect), who connects,
// and is the UI's cyclic polling running. /api/state is NOT logged
// individually -- 5 lines per second would be unreadable; a count instead.
uint32_t g_polls = 0, g_cmds = 0, g_other = 0, g_pushes = 0, g_lastSummary = 0;
uint8_t wsCount();

void logReq(const char* what) {
  Serial.print("# HTTP ");
  Serial.print(g_server.method() == HTTP_GET ? "GET " : "??? ");
  Serial.print(g_server.uri());
  Serial.print("  <- ");
  Serial.print(g_server.client().remoteIP());
  Serial.print("  ");
  Serial.print(what);
  const String ua = g_server.header("User-Agent");
  if (ua.length()) { Serial.print("  UA="); Serial.print(ua.substring(0, 70)); }
  Serial.println();
}

void summary() {
  const uint32_t now = millis();
  if (now - g_lastSummary < HTTP_SUMMARY_MS) return;
  g_lastSummary = now;
  if (!g_polls && !g_cmds && !g_other && !g_pushes) return;
  Serial.printf("# HTTP %lu s: ", static_cast<unsigned long>(HTTP_SUMMARY_MS / 1000));
  Serial.print(g_polls);  Serial.print(" x /api/state, ");
  Serial.print(g_cmds);   Serial.print(" x /api/cmd, ");
  Serial.print(g_other);  Serial.print(" x other, ");
  Serial.print(g_pushes); Serial.print(" x push to "); Serial.print(wsCount()); Serial.print(" ws, clients ");
  Serial.print(WiFi.softAPgetStationNum());
  Serial.print(", Link ");
  Serial.println(linkAlive() ? "up" : "LOST");
  g_polls = g_cmds = g_other = g_pushes = 0;
}

// WLAN events: net.cpp.

// Tiny page for the portal window. It tries to hand over to Safari and
// loads the real UI afterwards if that does not work. No button: both
// happen by themselves.
// --------------------------------------------- Redirect to the name
//
// Whoever types a foreign name ends up here via the wildcard DNS and should
// then see the memorable name in the address bar.
//
// TWO THINGS ARE NEVER REDIRECTED, both for good reason:
//
//   1. The IP. It is the path that depends on NOTHING -- no DNS, no mDNS.
//      Bending it to a name would make the last resort, of all things,
//      depend on name resolution.
//   2. The host names of the connectivity checks. A redirect there is exactly
//      the "captive portal" signal -- and then iOS starts discarding the network
//      again after a short time (docs/04-hardware.md §13.2). The check paths do
//      have their own handlers, but an unknown path on a check host
//      would otherwise end up here.

bool isIpLiteral(const String& h) {
  if (h.length() == 0) return true;      // without a Host header better do nothing
  for (size_t i = 0; i < h.length(); i++) {
    const char c = h[i];
    if (c == ':') break;                 // cut off the port
    if ((c < '0' || c > '9') && c != '.') return false;
  }
  return true;
}

bool isProbeHost(const String& h) {
  static const char* const HOSTS[] = {
    "captive.apple.com", "apple.com", "www.apple.com",          // iOS, macOS
    "connectivitycheck.gstatic.com", "clients3.google.com",     // Android
    "www.msftconnecttest.com", "www.msftncsi.com",              // Windows
    "detectportal.firefox.com",
  };
  for (size_t i = 0; i < sizeof(HOSTS) / sizeof(HOSTS[0]); i++)
    if (h.equalsIgnoreCase(HOSTS[i])) return true;
  return false;
}

// true if redirected -- the caller is then done.
bool redirectedToName() {
  const String host = g_server.hostHeader();
  if (isIpLiteral(host)) return false;
  if (isProbeHost(host)) return false;
  if (host.endsWith(".local") || host.endsWith(".local.")) return false;  // already there

  const String target = String("http://") + WEBUI_HOSTNAME + ".local/";
  Serial.print("# "); Serial.print(host); Serial.print(" -> "); Serial.println(target);
  g_server.sendHeader("Location", target);
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(302, "text/plain", "");
  return true;
}

// The UI (uifile.h: pulled one or built-in), gzip as it is stored.
void sendPage(const uint8_t* html, size_t htmlLen) {
  logReq("-> UI");
  g_server.sendHeader("Content-Encoding", "gzip");
  g_server.sendHeader("Cache-Control", "no-store");
  // charset MUST be included: without it iOS reads the page as Latin-1 and "±0.5 °C"
  // becomes "Â±0.5 Â°C". The <meta charset> in the document comes too late when the
  // header claims something else.
  g_server.setContentLength(htmlLen);
  g_server.send(200, "text/html; charset=utf-8", "");
  // Own loop instead of send_P: the library waits up to 10 s for a client that takes nothing
  // (phone at the edge of the WLAN), and the operator's polls would wait with it.
  WiFiClient c = g_server.client();
  const uint32_t t0 = millis();
  for (size_t done = 0; done < htmlLen;) {
    const int k = lwip_send(c.fd(), html + done, htmlLen - done, MSG_DONTWAIT);
    if (k > 0) { done += k; continue; }
    if ((errno != EAGAIN && errno != EWOULDBLOCK) || millis() - t0 > WEBUI_PAGE_SEND_MS) { c.stop(); return; }
    vTaskDelay(1);
  }
}
void sendIndex()    { const uint8_t* p; size_t n; uifile::page(&p, &n);     sendPage(p, n); }
void sendEmbedded() { const uint8_t* p; size_t n; uifile::embedded(&p, &n); sendPage(p, n); }

// Status for everybody: small, built at most once per WEBUI_VIEW_POLL_MS however many ask, no
// SD or flash access, does not count as an operator.
// The answers to /api/status and /api/state, also pushed over the WebSocket. One character in front
// of the JSON names the kind there (WS_STATUS, WS_STATE); HTTP sends from the second one on.
constexpr char WS_STATUS = 'V', WS_STATE = 'S';
constexpr size_t STATE_JSON_MAX = 7168;   // stateOut(), the largest push

// Status for everybody: small, built at most once per WEBUI_VIEW_POLL_MS however many ask, no
// SD or flash access, does not count as an operator. mine: the asking page holds the control.
const char* statusOut(bool mine) {
  static auto& body = psram<char[3584]>();   // 2026-12-10: + lift, bleed, spin, seq, rec (viewer shows what the control page shows); 2026-12-03: + load cell and controller (statejson liveFields); 2026-12-06: + ws, reqMs (was at 2560 nearly full)
  static uint32_t at = 0;
  if (!body[0] || millis() - at >= WEBUI_VIEW_POLL_MS) { at = millis(); body[0] = '\0'; if (g_status) g_status(body, sizeof(body)); }
  if (strlen(body) < 3) snprintf(body, sizeof(body), "{\"ok\":0}");
  static auto& out = psram<char[sizeof(body) + sizeof(g_ctlBy) + 40]>();
  snprintf(out, sizeof(out), "%c{\"ctl\":\"%s\",\"by\":\"%s\",%s", WS_STATUS, mine ? "me" : g_lease.isFree(millis(), CONTROL_FREE_MS) ? "free" : "taken", g_ctlBy, body + 1);
  return out;
}

void handleStatus() {
  g_other++;
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", statusOut(holder()) + 1);
}

// POST /api/control: take the lease (answer = token), with op=release give it back,
// with op=bye the page is being closed,
// with op=override take it from whoever holds it (the page asks first). A repeated POST is harmless.
void handleControl() {
  g_other++;
  g_server.sendHeader("Cache-Control", "no-store");
  const bool mine = holder();
  if (g_server.arg("op") == "bye") {
    // Not while the drum is driven: then the dead-man check comes first, as for a lost holder.
    if (mine && state::phase() == state::IDLE && !vesc::driving()) g_lease.leave(millis(), CONTROL_FREE_MS, CONTROL_BYE_MS);
    g_server.send(200, "text/plain", "ok");
    return;
  }
  if (g_server.arg("op") == "release") {
    if (!mine) { g_server.send(403, "text/plain", "No control"); return; }
    // With the drum driven the dead-man check would stop it a few seconds later.
    if (state::phase() != state::IDLE || vesc::driving()) { g_server.send(409, "text/plain", "Drum is driven"); return; }
    g_lease.release();
    g_ctlBy[0] = '\0';
    g_keep.save(g_lease, g_ctlBy);
    evlog::add("control released by %s", g_server.client().remoteIP().toString().c_str());
    g_server.send(200, "text/plain", "ok");
    return;
  }
  if (!mine) {
    char t[calc::LEASE_TOKEN_LEN + 1];
    for (size_t i = 0; i < calc::LEASE_TOKEN_LEN; i += 8) snprintf(t + i, sizeof(t) - i, "%08lx", static_cast<unsigned long>(esp_random()));
    const bool force = g_server.arg("op") == "override";
    if (!g_lease.take(t, millis(), CONTROL_FREE_MS, force)) { g_server.send(409, "text/plain", "Control taken"); return; }
    char dev[28];
    calc::deviceName(g_server.header("User-Agent").c_str(), dev, sizeof(dev));
    snprintf(g_ctlBy, sizeof(g_ctlBy), "%s %s", dev, g_server.client().remoteIP().toString().c_str());
    g_keep.save(g_lease, g_ctlBy);
    evlog::add("control %s by %s", force ? "override" : "taken", g_ctlBy);
  }
  g_lease.seen(millis());
  g_byHolder = true;
  touch();
  g_server.send(200, "text/plain", g_lease.token);
}

// The variant knows the content, not the web server.
  // 1.5 kB: about 700 bytes for load cell, drive, temperatures, currents and
  // settings, plus since 2026-11-22 the sensor wiring test and the
  // test wheel (together a good 150 bytes). Too small, and snprintf truncates silently --
  // the page would get broken JSON.
  // Since 2026-11-24 also: tire pressure, tire temperature, sensor name, speed source.
  // Since 2026-11-25 also: storage and raw data (about 200 bytes).
  // static since 2026-11-30: on the stack it overflowed the web task (stack canary, reboot on
  // every /api/state). Only this task builds it, one request at a time.
const char* stateOut() {
  static auto& buf = psram<char[STATE_JSON_MAX]>();   // 2026-11-30: + network and upload (about 300), + UI constants (about 500); 2026-11-26: + calibration procedure (up to about 900), + change timestamps of the settings (about 450 bytes), stand revision and commit (up to 350)
  buf[0] = WS_STATE;
  buf[1] = '\0';
  if (g_state) g_state(buf + 1, sizeof(buf) - 1);
  if (buf[1] == '\0') snprintf(buf + 1, sizeof(buf) - 1, "{}");
  return buf;
}

void handleState() {
  touch();
  g_polls++;
  if (g_server.hasArg("now")) wallclock::set(strtoul(g_server.arg("now").c_str(), nullptr, 10));
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", stateOut() + 1);
}

// Guided run: own buffer, up to 48 measurement points plus reference points,
// each point with scatter, inertia correction and dv/dt.
void handleRun() {
  touch();
  g_other++;
  static auto& buf = psram<char[run::JSON_MAX]>();   // every list of the run full (run.h)
  buf[0] = '\0';
  if (g_runJson) g_runJson(buf, sizeof(buf));
  if (buf[0] == '\0') snprintf(buf, sizeof(buf), "{}");
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", buf);
}

// Pressure and drum speed of the open run, the chart in the run window when a step stops (2026-12-12).
void handleRunHist() {
  touch();
  g_other++;
  static auto& buf = psram<char[run::HIST_JSON_MAX]>();
  run::histJson(buf, sizeof(buf));
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", buf);
}

// Earlier runs of the same tire at the same pressure, for the warm-up (refruns.h, 2026-12-05).
void handleRefs() {
  g_other++;
  static char buf[REFRUN_MAX * 96 + 16];
  run::refsJson(buf, sizeof(buf));
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", buf);
}

// IMU pendulum (pendulum.h). GET = state as JSON; op=on|off|clear|geo|meas|stop. Asking keeps it on.
void handlePend() {
  touch();
  g_other++;
  const String op = g_server.arg("op");
  if (op.length() && refusedInUse()) return;
  if (op == "on") pendulum::request(true);
  else if (op == "off") pendulum::request(false);
  else if (op == "clear") pendulum::clear();
  // Step 1 (2026-12-15): geometry in mm (kept on the stand), measure with the wheel mass in kg, stop.
  else if (op == "geo") { settings::setPendGeometry(g_server.arg("l").toFloat() / 1000.0f, g_server.arg("d").toFloat() / 1000.0f); pendulum::setMass(g_server.arg("m").toFloat()); }
  else if (op == "meas") { pendulum::request(true); pendulum::measure(g_server.arg("m").toFloat()); }
  else if (op == "stop") pendulum::stopMeasure();
  static auto& buf = psram<char[16384]>();
  pendulum::json(buf, sizeof(buf));
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", buf);
}

// Arm pendulum (armpend.h, 2026-12-16). GET = state as JSON; op=on|off|meas&s=0..2|stop|clear (on, forget the
// wheel's results)|use|scale&g=&r= (scale reading g, its distance from the axis mm). Asking keeps it on.
void handleArmPend() {
  touch();
  g_other++;
  const String op = g_server.arg("op");
  if (op.length() && refusedInUse()) return;
  if (op == "on") armpend::request(true);
  else if (op == "off") armpend::request(false);
  else if (op == "meas") armpend::measure(static_cast<uint8_t>(g_server.arg("s").toInt()));
  else if (op == "stop") armpend::stop();
  else if (op == "clear") { armpend::request(true); armpend::clearWheel(); }
  else if (op == "use" && !armpend::useArm()) { g_server.send(409, "text/plain", "No result"); return; }
  else if (op == "scale" && !settings::setArmScale(g_server.arg("g").toFloat(), g_server.arg("r").toFloat() / 1000.0f)) {
    g_server.send(400, "text/plain", "Out of range"); return;
  }
  static auto& buf = psram<char[12288]>();
  armpend::json(buf, sizeof(buf));
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", buf);
}

// J history of a wheel (profiles.h, 2026-12-21): op=save stores the arm pendulum's J_wheel (both valve positions
// measured), op=sel&sel= chooses the J in use (0 newest, 1 the list's, else a record's epoch). The wheel by its
// four names t, s, r, h. Answers the profiles as /api/profiles.
// Every AirSpy ever connected (airspybook.h), for Setup › AirSpy; refetched when pBook changes.
void handleAirspy() {
  touch();
  g_other++;
  String out;
  airspybook::json(out);
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", out);
}

void handleWheelJ() {
  touch();
  g_other++;
  const String op = g_server.arg("op");
  const String t = g_server.arg("t"), s = g_server.arg("s"), r = g_server.arg("r"), h = g_server.arg("h");
  if (profiles::find(t.c_str(), s.c_str(), r.c_str(), h.c_str()) < 0) { g_server.send(404, "text/plain", "No such wheel"); return; }
  const char* why = "";
  bool ok = true;
  if (op == "save") {
    float j, u, jd, ju;
    ok = armpend::wheelJ(j, u, jd, ju);
    if (!ok) why = "No result";
    // Sealant in ml (tubeless, builder 2026-12-23): its J from the tire's ETRTO, half of it as uncertainty.
    const float ml = g_server.arg("seal").toFloat();
    float dj = 0;
    if (ok && ml > 0) {
      int w = 0, bsd = 0;
      if (sscanf(profiles::etrto(t.c_str()).c_str(), "%d-%d", &w, &bsd) != 2) { ok = false; why = "Tire without ETRTO: sealant unknown"; }
      else { dj = calc::arm::sealantJ(ml, w, bsd); j += dj; jd += dj; ju += dj; u = hypotf(u, SEALANT_U_REL * dj); }
    }
    if (ok) ok = profiles::addJ(t.c_str(), s.c_str(), r.c_str(), h.c_str(), j, u, jd, ju, 'a', &why);
    if (ok) evlog::add("wheel J %.5f +- %.5f saved for %s (sealant %.0f ml: +%.5f)", j, u, t.c_str(), ml, dj);
  } else if (op == "sel") ok = profiles::selectJ(t.c_str(), s.c_str(), r.c_str(), h.c_str(), strtoul(g_server.arg("sel").c_str(), nullptr, 10), &why);
  else { ok = false; why = "op?"; }
  if (!ok) { g_server.send(409, "text/plain", why); return; }
  String out;
  profiles::json(out);
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", out);
}

// Wheel profiles (profiles.h) as JSON for step 1. Read only since 2026-12-13: the list is edited on
// vmrr.de and pulled from there.
void handleProfiles() {
  touch();
  g_other++;
  String out;
  profiles::json(out);
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", out);
}

struct SdLock { SdLock() { storage::lockSd(); } ~SdLock() { storage::unlockSd(); } };


// ---------------------------------------------------------- Raw data
//
// A raw stream (raw_<session>.csv, calc/rawlog.h) split into one CSV per sensor with column
// names, plus its .json and .md, converted while sending (/fs/...?csv). Streamed ZIP with
// data descriptor and HTTP chunked: one read pass per CSV, no intermediate buffer, no
// Content-Length.
// If the first line is not a sync record, the file goes into the archive unchanged.
//
// While streaming, this task stands still -- /api/state waits. So fetch larger
// files at standstill. Reading from the FLASH also briefly locks the cache per
// access and with it the sensor ISRs (config.h, RAWLOG_FLASH_IDLE_MS).

struct ZipOut {
  uint8_t  buf[1436];
  size_t   n = 0;
  uint32_t pos = 0;           // byte in the archive
  uint32_t crc = 0, size = 0; // of the current entry
  void flush() { if (n) { g_server.sendContent(reinterpret_cast<const char*>(buf), n); n = 0; touch(); } }
  void raw(const uint8_t* p, size_t k) {
    while (k) { const size_t m = (sizeof(buf) - n < k) ? sizeof(buf) - n : k;
      memcpy(buf + n, p, m); n += m; p += m; k -= m; pos += m; if (n == sizeof(buf)) flush(); }
  }
  void data(const uint8_t* p, size_t k) { crc = calc::crc32(crc, p, k); size += k; raw(p, k); }
  void data(const char* s) { data(reinterpret_cast<const uint8_t*>(s), strlen(s)); }
};

struct ZipEntry { char name[64]; uint32_t crc, size, offset; };

void zipBegin(ZipOut& z, ZipEntry& e, const char* name) {
  strncpy(e.name, name, sizeof(e.name) - 1); e.name[sizeof(e.name) - 1] = '\0';
  e.offset = z.pos;
  uint8_t h[calc::ZIP_LOCAL_FIXED + sizeof(e.name)];
  z.raw(h, calc::zipLocalHeaderStreamed(h, e.name));
  z.crc = 0; z.size = 0;
}
void zipEnd(ZipOut& z, ZipEntry& e) {
  e.crc = z.crc; e.size = z.size;
  uint8_t d[calc::ZIP_DESCRIPTOR];
  z.raw(d, calc::zipDataDescriptor(d, e.crc, e.size));
}
void zipFinish(ZipOut& z, const ZipEntry* e, size_t n) {
  const uint32_t cd = z.pos;
  uint8_t h[calc::ZIP_CENTRAL_FIXED + sizeof(e->name)];
  for (size_t i = 0; i < n; i++)
    z.raw(h, calc::zipCentralHeader(h, e[i].name, e[i].crc, e[i].size, e[i].offset, 0,
                                    calc::ZIP_DOS_DATE_1980, calc::ZIP_FLAG_DESCRIPTOR));
  z.raw(h, calc::zipEndRecord(h, static_cast<uint16_t>(n), z.pos - cd, cd));
  z.flush();
  g_server.sendContent("", 0);   // end of the chunked stream
}

// Reads a file line by line through one fixed buffer in 2 kB blocks. The buffer holds
// the longest record line (calc::rawcsv::REC_MAX) many times over; a longer line is handed out
// cut short with complete = false and skipped up to its \n. lock = take the SD lock per block
// (otherwise the caller holds it for the whole pass).
struct LineReader {
  static constexpr size_t CAP = 2048 + 2 * calc::rawcsv::REC_MAX;
  File& in; bool lock;
  uint8_t* b;
  size_t have = 0, off = 0;
  bool eof = false, skip = false;
  uint32_t blocks = 0;
  LineReader(File& f, bool sdLock) : in(f), lock(sdLock) { static uint8_t buf[CAP]; b = buf; }
  // Next line incl. its \n; false at the end of the file. complete = false: no \n (cut off
  // at the end) or longer than the buffer.
  bool next(const char** p, size_t* n, bool* complete) {
    for (;;) {
      if (skip) {
        const uint8_t* nl = static_cast<const uint8_t*>(memchr(b + off, '\n', have - off));
        if (nl) { off = static_cast<size_t>(nl - b) + 1; skip = false; } else off = have;
      }
      if (!skip) {
        const uint8_t* nl = static_cast<const uint8_t*>(memchr(b + off, '\n', have - off));
        if (nl) {
          *p = reinterpret_cast<const char*>(b + off); *n = static_cast<size_t>(nl - b) + 1 - off;
          off += *n; *complete = true; return true;
        }
        if (off == 0 && have == CAP) {   // too long for the buffer
          *p = reinterpret_cast<const char*>(b); *n = have; *complete = false;
          off = have; skip = true; return true;
        }
      }
      if (eof) {
        if (!skip && off < have) {
          *p = reinterpret_cast<const char*>(b + off); *n = have - off; *complete = false;
          off = have; return true;
        }
        return false;
      }
      memmove(b, b + off, have - off); have -= off; off = 0;
      size_t want = CAP - have; if (want > 2048) want = 2048;
      if (lock) storage::lockSd();
      const size_t got = in.read(b + have, want);
      if (lock) storage::unlockSd();
      if (!got) eof = true;
      have += got;
      if (++blocks % WEBUI_TOUCH_BLOCKS == 0) touch();   // a long pass must not look like a lost web link
    }
  }
};

// A raw stream starts with a complete sync record (rawlog.cpp writes it first).
bool rawStart(LineReader& lr) {
  const char* p; size_t n; bool complete; calc::rawcsv::Rec r;
  return lr.next(&p, &n, &complete) && complete && calc::rawcsv::parseLine(p, n, r) && r.kind == calc::rawcsv::K_SYNC;
}

// <stem>.<ext> next to a raw <stem>.csv, whole into buf (at most cap - 1 bytes). Length, 0 = none.
size_t readSibling(fs::FS& f, const String& csvPath, const char* ext, char* buf, size_t cap, bool lock) {
  buf[0] = '\0';
  if (!csvPath.endsWith(".csv")) return 0;
  const String p = csvPath.substring(0, csvPath.length() - 4) + ext;
  if (lock) storage::lockSd();
  File x = f.exists(p) ? f.open(p, "r") : File();
  size_t n = 0;
  if (x) { for (size_t k; n < cap - 1 && (k = x.read(reinterpret_cast<uint8_t*>(buf) + n, cap - 1 - n)) > 0;) n += k; x.close(); }
  if (lock) storage::unlockSd();
  buf[n] = '\0';
  return n;
}

// One CSV from the raw stream: one pass, only the lines of this type.
// Returns the number of rows; bad = a line that is not a valid record (the last one cut
// off by a power loss, as a rule) -- every other line is still taken.
uint32_t csvPass(File& in, calc::rawcsv::Kind which, ZipOut& z, bool& bad) {
  static char line[calc::rawcsv::REC_MAX + 64];
  uint32_t rows = 0;
  bad = false;
  in.seek(0);
  LineReader lr(in, false);
  if (calc::rawcsv::csvHeader(line, sizeof(line), which)) z.data(line);
  const char* p; size_t n; bool complete;
  while (lr.next(&p, &n, &complete)) {
    calc::rawcsv::Rec r;
    if (!complete || !calc::rawcsv::parseLine(p, n, r)) { bad = true; continue; }
    if (!calc::rawcsv::csvBelongs(which, r.kind)) continue;
    const size_t k = calc::rawcsv::csvLine(line, sizeof(line), r);
    if (k) { z.data(reinterpret_cast<const uint8_t*>(line), k); rows++; }
  }
  return rows;
}

// Download name: inside a session directory <session>_<file>, so files from several runs
// do not overwrite each other in the Downloads folder.
String downloadName(const String& path) {
  const int s = path.lastIndexOf('/');
  const String file = path.substring(s + 1);
  const int s2 = s > 0 ? path.lastIndexOf('/', s - 1) : -1;
  const String parent = s2 >= 0 ? path.substring(s2 + 1, s) : String("");
  if (file.indexOf(parent) >= 0) return file;   // raw_<session>.csv: already unique
  return path.startsWith(String(storage::ROOT_DIR) + "/") && parent.length() && parent != "vmrr" ? parent + "_" + file : file;
}

void sendRawZip(fs::FS& f, const String& path) {
  File in = f.open(path, "r");
  if (!in) { g_server.send(404, "text/plain", "not found"); return; }
  const String file = path.substring(path.lastIndexOf('/') + 1);
  const String dl = downloadName(path);
  const String base = dl.endsWith(".csv") ? dl.substring(0, dl.length() - 4) : dl;
  bool raw = false;
  { LineReader lr(in, false); raw = rawStart(lr); }

  g_server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.sendHeader("Content-Disposition", "attachment; filename=\"" + base + ".zip\"");
  g_server.send(200, "application/zip", "");

  static ZipOut z;
  z = ZipOut();
  ZipEntry e[calc::rawcsv::CSV_FILE_N + 3];
  size_t ne = 0;
  char name[64];

  if (!raw) {   // not a raw stream: into the archive unchanged
    zipBegin(z, e[ne], file.c_str());
    in.seek(0);
    static uint8_t b[1024];
    for (size_t k; (k = in.read(b, sizeof(b))) > 0;) z.data(b, k);
    zipEnd(z, e[ne++]);
    in.close();
    zipFinish(z, e, ne);
    return;
  }

  uint32_t rows[calc::rawcsv::CSV_FILE_N];
  bool anyBad = false;
  for (size_t i = 0; i < calc::rawcsv::CSV_FILE_N; i++) {
    const calc::rawcsv::Kind t = calc::rawcsv::CSV_FILES[i];
    snprintf(name, sizeof(name), "%s_%s", base.c_str(), calc::rawcsv::csvName(t));
    zipBegin(z, e[ne], name);
    bool bad = false;
    rows[i] = csvPass(in, t, z, bad);
    anyBad |= bad;
    zipEnd(z, e[ne++]);
  }
  // Then the metadata and the legend as they are on the card, and the row counts.
  static auto& side = psram<char[calc::rawcsv::HEADER_MAX + 1]>();
  for (const char* ext : {".json", ".md"}) {
    const size_t k = readSibling(f, path, ext, side, sizeof(side), false);
    if (!k) continue;
    snprintf(name, sizeof(name), "%s%s", base.c_str(), ext);
    zipBegin(z, e[ne], name);
    z.data(reinterpret_cast<const uint8_t*>(side), k);
    zipEnd(z, e[ne++]);
  }
  snprintf(name, sizeof(name), "%s_info.txt", base.c_str());
  zipBegin(z, e[ne], name);
  char l[96];
  snprintf(l, sizeof(l), "source_file=%s\nsource_bytes=%lu\n", file.c_str(), static_cast<unsigned long>(in.size()));
  z.data(l);
  for (size_t i = 0; i < calc::rawcsv::CSV_FILE_N; i++) {
    snprintf(l, sizeof(l), "rows_%s=%lu\n", calc::rawcsv::csvName(calc::rawcsv::CSV_FILES[i]), static_cast<unsigned long>(rows[i]));
    z.data(l);
  }
  z.data(anyBad ? "end=truncated (a line incomplete or unknown, as a rule the last one; all other lines are valid)\n" : "end=clean\n");
  zipEnd(z, e[ne++]);
  in.close();
  zipFinish(z, e, ne);
}

// ---------------------------------------------------------- File browser (since 2026-11-26)
//
//   GET /api/files?m=sd|flash&p=/vmrr       one directory as JSON (Setup -> Storage)
//   GET /fs/<sd|flash><path>                 a file for download (application/octet-stream,
//                                            see below), file name <session>_<file>
//   GET /fs/<sd|flash><path>?view            the same as text/plain inline (the UI renders .md)
//   GET /fs/<sd|flash><raw_*.csv>?csv        raw stream split into one CSV per sensor (+ .json, .md), as .zip
//   GET /fs/<sd|flash><dir>?zip              all files of a directory (not recursive) as .zip
//
// Download is application/octet-stream: text/markdown with Content-Disposition was still
// shown in the window by Safari on the iPad (2026-11-24, iOS 12), and from the view the
// file cannot be passed on via AirDrop.
//
// SD ACCESS: the SD lock keeps the storage task's insertion check (CMD13, past FatFs) out of a
// multi-block read; the main loop only tries it (storage::tryLockSd). The raw log and the event
// log are written by the storage task itself, without the lock (FatFs serialises the calls).
// A plain download takes the lock per 1.4 kB chunk, never for the whole file. The two .zip
// variants read the whole file under one lock: refused while a run or a raw log is active on
// that medium (409) -- the report at the end of the run would find the card locked and go to
// the flash, a file still being written would be cut off in the archive, and the long read
// shares the SPI bus with the raw log writer.

void appendJsonString(String& o, const String& v) {
  o += '"';
  for (size_t i = 0; i < v.length(); i++) {
    const char c = v[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (static_cast<uint8_t>(c) < 0x20) { char h[8]; snprintf(h, sizeof(h), "\\u%04x", c); o += h; }
    else o += c;
  }
  o += '"';
}

bool fsMedia(const String& n, storage::Media& m) {
  if (n == "sd") { m = storage::SD_CARD; return true; }
  if (n == "flash") { m = storage::FLASH; return true; }
  return false;
}
bool pathOk(const String& p) { return p.length() && p[0] == '/' && p.indexOf("..") < 0 && p.indexOf('"') < 0; }

// SD directory in one pass through FatFs (2026-12-08): name, size and time come with every entry.
// Through the Arduino FS each entry was opened and stat'ed on its own -- a directory search per
// entry at the SD clock of 400 kHz: 78 run folders took 3 to 7 s, the web task stood all that time
// (STOP not taken, state not pushed: the STOP bar flickered).
bool listSd(const String& p, String& o) {
  const int drv = storage::sdDrive();
  if (drv < 0) return false;
  FF_DIR d;
  const String fp = String(drv) + ":" + p;
  if (f_opendir(&d, fp.c_str()) != FR_OK) return false;
  FILINFO fi;
  bool first = true;
  while (f_readdir(&d, &fi) == FR_OK && fi.fname[0]) {
    if (fi.fname[0] == '.') continue;
    if (!first) o += ",";
    first = false;
    struct tm tm = {};
    tm.tm_year = ((fi.fdate >> 9) & 0x7F) + 80; tm.tm_mon = ((fi.fdate >> 5) & 0x0F) - 1; tm.tm_mday = fi.fdate & 0x1F;
    tm.tm_hour = (fi.ftime >> 11) & 0x1F; tm.tm_min = (fi.ftime >> 5) & 0x3F; tm.tm_sec = (fi.ftime & 0x1F) * 2; tm.tm_isdst = -1;
    o += "{\"n\":"; appendJsonString(o, String(fi.fname));
    o += ",\"dir\":" + String((fi.fattrib & AM_DIR) ? 1 : 0) + ",\"s\":" + String(static_cast<unsigned long>(fi.fsize))
       + ",\"t\":" + String(static_cast<unsigned long>(mktime(&tm))) + "}";
    if (o.length() > WEBUI_LIST_JSON_MAX) break;   // a few hundred entries at most per answer
  }
  f_closedir(&d);
  return true;
}

void handleFiles() {
  g_other++;
  storage::Media m;
  String p = g_server.hasArg("p") ? g_server.arg("p") : String(storage::ROOT_DIR);
  while (p.length() > 1 && p.endsWith("/")) p.remove(p.length() - 1);
  if (!fsMedia(g_server.arg("m"), m) || !pathOk(p)) { g_server.send(400, "text/plain", "bad request"); return; }
  const storage::Info si = storage::info(m);
  // While formatting the storage task holds the SD lock for seconds; waiting for it here
  // would stall the whole web task, /api/state included (2026-11-26).
  if (si.formatting) { g_server.send(503, "text/plain", "formatting"); return; }
  String o = "{\"m\":\"" + String(storage::name(m)) + "\",\"p\":";
  appendJsonString(o, p);
  o += ",\"state\":" + String(static_cast<unsigned>(si.state)) + ",\"fs\":\"" + si.fsType + "\",\"pct\":" + String(si.pct)
     + ",\"mb\":" + String(static_cast<unsigned long>(si.total >> 20))
     + ",\"rec\":";
  appendJsonString(o, rawlog::active() && rawlog::media() == m ? String(rawlog::fileName()) : String(""));
  o += ",\"d\":[";
  bool first = true, found = false;
  if (m == storage::SD_CARD) {
    storage::lockSd();
    found = listSd(p, o);
    storage::unlockSd();
  } else {
  fs::FS* f = storage::fs(m);
  File dir = f ? f->open(p) : File();
  found = dir && dir.isDirectory();
  if (found) {
    for (File x = dir.openNextFile(); x; x = dir.openNextFile()) {
      String fn = String(x.name()); fn = fn.substring(fn.lastIndexOf('/') + 1);
      if (fn.startsWith(".")) continue;
      if (!first) o += ",";
      first = false;
      o += "{\"n\":"; appendJsonString(o, fn);
      o += ",\"dir\":" + String(x.isDirectory() ? 1 : 0) + ",\"s\":" + String(static_cast<unsigned long>(x.size()))
         + ",\"t\":" + String(static_cast<unsigned long>(x.getLastWrite())) + "}";
      if (o.length() > WEBUI_LIST_JSON_MAX) break;   // a few hundred entries at most per answer
    }
  }
  }
  o += "],\"ok\":" + String(found ? "true" : "false") + "}";
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", o);
}

void sendPlain(storage::Media m, const String& path, bool view) {
  const bool sd = m == storage::SD_CARD;
  if (sd) storage::lockSd();
  fs::FS* f = storage::fs(m);
  File in = f ? f->open(path, "r") : File();
  const size_t size = in ? in.size() : 0;
  if (sd) storage::unlockSd();
  if (!in || in.isDirectory()) { if (in) in.close(); g_server.send(404, "text/plain", "not found"); return; }
  if ((!view || size > TEXT_VIEW_MAX_BYTES) && (refusedTurning() || refusedInUse())) { if (sd) storage::lockSd(); in.close(); if (sd) storage::unlockSd(); return; }
  // Small text for the viewer in one piece through the normal send() path (2026-11-26: a
  // 713 B info.md came out empty in the viewer on the iPad with the streamed variant).
  if (view && size <= TEXT_VIEW_MAX_BYTES) {
    String body;
    body.reserve(size + 1);
    if (sd) storage::lockSd();
    static uint8_t tb[512];
    for (;;) { const size_t k = in.read(tb, sizeof(tb)); if (!k) break; body.concat(reinterpret_cast<const char*>(tb), k); }
    in.close();
    if (sd) storage::unlockSd();
    g_server.sendHeader("Cache-Control", "no-store");
    g_server.send(200, "text/plain; charset=utf-8", body);
    return;
  }
  g_server.setContentLength(size);
  g_server.sendHeader("Cache-Control", "no-store");
  if (!view) g_server.sendHeader("Content-Disposition", "attachment; filename=\"" + downloadName(path) + "\"");
  g_server.send(200, view ? "text/plain; charset=utf-8" : "application/octet-stream", "");
  WiFiClient c = g_server.client();
  static uint8_t b[1436];
  for (size_t done = 0; done < size;) {
    if (sd) storage::lockSd();
    const size_t k = in.read(b, sizeof(b));
    if (sd) storage::unlockSd();
    if (!k || c.write(b, k) != k) break;
    done += k;
    touch();
  }
  if (sd) storage::lockSd();
  in.close();
  if (sd) storage::unlockSd();
}

// Overview of a raw file as JSON for the viewer (?info, since 2026-11-26): metadata (.json next to it),
// time span, lines and bytes per kind, edges per channel, dropped bytes, the first and
// last note messages. One pass through the file on the ESP (a 10 MB file takes some
// seconds); the SD lock is taken per 2 kB block, so a running raw log is not held up.
void sendRawInfo(storage::Media m, const String& path) {
  const bool sd = m == storage::SD_CARD;
  if (sd) storage::lockSd();
  fs::FS* f = storage::fs(m);
  File in = f ? f->open(path, "r") : File();
  const size_t size = in ? in.size() : 0;
  if (sd) storage::unlockSd();
  if (!in) { g_server.send(404, "text/plain", "not found"); return; }
  // metadata from <stem>.json next to it (shown as tables by the viewer); "" if missing
  static auto& hdr = psram<char[calc::rawcsv::HEADER_MAX + 1]>();
  readSibling(*f, path, ".json", hdr, sizeof(hdr), sd);
  bool raw = false;
  { LineReader lr0(in, sd); raw = rawStart(lr0); }
  String o = "{\"size\":" + String(static_cast<unsigned long>(size)) + ",\"hdrLen\":0,\"hdr\":";
  appendJsonString(o, String(hdr));
  if (!raw) {
    o += ",\"ok\":false}";
    if (sd) storage::lockSd();
    in.close();
    if (sd) storage::unlockSd();
    g_server.send(200, "application/json; charset=utf-8", o);
    return;
  }
  if (sd) storage::lockSd();
  in.seek(0);
  if (sd) storage::unlockSd();
  LineReader lr(in, sd);
  calc::rawcsv::Summary sm;
  constexpr uint8_t TXT_FIRST = 30, TXT_LAST = 10;
  static char txt[TXT_FIRST + TXT_LAST][72];
  static int64_t txtT[TXT_FIRST + TXT_LAST];
  uint32_t txtN = 0;
  bool lastBad = false;
  const char* p; size_t n; bool complete;
  while (lr.next(&p, &n, &complete)) {
    calc::rawcsv::Rec r;
    lastBad = !complete || !calc::rawcsv::parseLine(p, n, r);
    if (lastBad) { sm.bad++; continue; }
    sm.add(r, n);
    if (r.kind == calc::rawcsv::K_NOTE) {
      const uint32_t slot = txtN < TXT_FIRST ? txtN : TXT_FIRST + (txtN - TXT_FIRST) % TXT_LAST;
      calc::rawcsv::unquote(txt[slot], sizeof(txt[0]), r.body, r.bodyLen);
      txtT[slot] = r.t;
      txtN++;
    }
  }
  if (sd) storage::lockSd();
  in.close();
  if (sd) storage::unlockSd();
  // end: clean, truncated (only the last line is broken: power loss or still recording),
  // bad (broken lines in between as well)
  const char* end = !sm.bad ? "clean" : (sm.bad == 1 && lastBad) ? "truncated" : "bad";
  char b[128];
  snprintf(b, sizeof(b), ",\"ok\":true,\"unix\":%lu,\"t0\":%lld,\"t1\":%lld,\"end\":\"%s\",\"bad\":%lu,\"gap\":%llu",
           static_cast<unsigned long>(sm.unixStart), static_cast<long long>(sm.t0), static_cast<long long>(sm.t1),
           end, static_cast<unsigned long>(sm.bad), static_cast<unsigned long long>(sm.gapBytes));
  o += b;
  o += ",\"types\":[";
  bool first = true;
  for (uint8_t t = 1; t < calc::rawcsv::K_N; t++) {
    if (!sm.n[t]) continue;
    snprintf(b, sizeof(b), "%s{\"t\":\"%s\",\"n\":%lu,\"b\":%llu}", first ? "" : ",", calc::rawcsv::kindKey(static_cast<calc::rawcsv::Kind>(t)),
             static_cast<unsigned long>(sm.n[t]), static_cast<unsigned long long>(sm.bytes[t]));
    o += b; first = false;
  }
  o += "],\"edges\":[";
  for (uint8_t c = 0; c < calc::rawcsv::EDGE_N; c++) {
    snprintf(b, sizeof(b), "%s[%lu,%lu]", c ? "," : "", static_cast<unsigned long>(sm.edges[c]), static_cast<unsigned long>(sm.rejected[c]));
    o += b;
  }
  o += "],\"textN\":" + String(static_cast<unsigned long>(txtN)) + ",\"text\":[";
  const uint32_t shown = txtN < TXT_FIRST + TXT_LAST ? txtN : TXT_FIRST + TXT_LAST;
  for (uint32_t i = 0; i < shown; i++) {
    // order: the first ones, then the ring of the last ones from its oldest entry
    uint32_t slot = i;
    if (i >= TXT_FIRST && txtN > TXT_FIRST + TXT_LAST) slot = TXT_FIRST + (txtN - TXT_LAST - TXT_FIRST + (i - TXT_FIRST)) % TXT_LAST;
    snprintf(b, sizeof(b), "%s[%lld,", i ? "," : "", static_cast<long long>(txtT[slot]));
    o += b;
    appendJsonString(o, String(txt[slot]));
    o += "]";
  }
  o += "]}";
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.send(200, "application/json; charset=utf-8", o);
}

void sendDirZip(fs::FS& f, const String& dirPath) {
  File dir = f.open(dirPath);
  if (!dir || !dir.isDirectory()) { g_server.send(404, "text/plain", "not found"); return; }
  const String base = dirPath.substring(dirPath.lastIndexOf('/') + 1);
  g_server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  g_server.sendHeader("Cache-Control", "no-store");
  g_server.sendHeader("Content-Disposition", "attachment; filename=\"" + base + ".zip\"");
  g_server.send(200, "application/zip", "");
  static ZipOut z;
  z = ZipOut();
  static ZipEntry e[WEBUI_ZIP_MAX_FILES];
  size_t ne = 0;
  static uint8_t b[1024];
  for (File x = dir.openNextFile(); x && ne < WEBUI_ZIP_MAX_FILES; x = dir.openNextFile()) {
    if (x.isDirectory()) continue;
    String fn = String(x.name()); fn = fn.substring(fn.lastIndexOf('/') + 1);
    if (fn.startsWith(".")) continue;
    zipBegin(z, e[ne], (base + "/" + fn).c_str());
    for (size_t k; (k = x.read(b, sizeof(b))) > 0;) z.data(b, k);
    zipEnd(z, e[ne++]);
  }
  zipFinish(z, e, ne);
}

void handleFs() {
  g_other++;
  // /fs/<medium><path>
  const String uri = g_server.uri();
  const int slash = uri.indexOf('/', 4);
  storage::Media m;
  if (slash < 0 || !fsMedia(uri.substring(4, slash), m)) { g_server.send(404, "text/plain", "not found"); return; }
  String path = uri.substring(slash);
  while (path.length() > 1 && path.endsWith("/")) path.remove(path.length() - 1);
  if (!pathOk(path)) { g_server.send(404, "text/plain", "not found"); return; }
  if (storage::info(m).formatting) { g_server.send(503, "text/plain", "formatting"); return; }
  // While this task streams, the operator's polls wait and the dead-man check would act: others get
  // only small text files then (sendPlain).
  if ((g_server.hasArg("info") || g_server.hasArg("zip") || g_server.hasArg("csv")) && (refusedTurning() || refusedInUse())) return;
  if (g_server.hasArg("info")) { sendRawInfo(m, path); return; }
  const bool zip = g_server.hasArg("zip"), csv = g_server.hasArg("csv");
  if (!zip && !csv) { sendPlain(m, path, g_server.hasArg("view")); return; }
  if ((rawlog::active() && rawlog::media() == m) || (m == storage::SD_CARD && run::busy())) {
    g_server.send(409, "text/plain", "Not while a run or raw log is active"); return;
  }
  SdLock lk;
  fs::FS* f = storage::fs(m);
  if (!f || !f->exists(path)) { g_server.send(404, "text/plain", "not found"); return; }
  if (zip) sendDirZip(*f, path);
  else sendRawZip(*f, path);
}

// Accept a command -- but only if it is fresh.
//
// The UI appends to every command the timestamp it last saw from
// /api/state. A browser retry carries an old one and is thrown out
// because of it. See CMD_MAX_AGE_MS in config.h -- this is not
// theoretical, it happened on 2026-11-18 on the running stand.
uint32_t g_cmdAt = 0;      // last command (0 = none), for pushMs
extern uint32_t g_wsStateAt;
void handleCmd() {
  g_cmds++;
  g_cmdAt = millis() | 1;   // fast pushes for a while (wsService)
  g_wsStateAt = 0;          // and the next one at once
  const String c = g_server.arg("c");
  // STOP is taken from anybody: an operator who just lost the lease must still be able to stop.
  g_byHolder = holder();
  if (g_byHolder) { g_lease.seen(millis()); touch(); }
  else if (c != "s") {
    if (foreignUi() || !calc::settingsCmd(c.c_str())) { g_server.send(403, "text/plain", "No control"); return; }
    if (refusedInUse()) return;
  }
  const bool stopping = c.length() && (c[0] == 's' || c[0] == 'c');

  if (!stopping) {
    const String t = g_server.arg("t");
    // Signed: the page's estimate of the stand's clock may run a few ms ahead (2026-12-10); a t from
    // before a reboot lies far ahead and is refused like an old one.
    const int32_t ageMs = t.length()
        ? static_cast<int32_t>(millis() - static_cast<uint32_t>(strtoul(t.c_str(), nullptr, 10)))
        : INT32_MAX;
    if (ageMs > static_cast<int32_t>(CMD_MAX_AGE_MS) || ageMs < -static_cast<int32_t>(CMD_MAX_AGE_MS)) {
      if (t.length()) evlog::add("cmd '%s' discarded, %ld ms old, from %s", c.c_str(), static_cast<long>(ageMs), g_server.client().remoteIP().toString().c_str());
      else            evlog::add("cmd '%s' discarded, no timestamp, from %s", c.c_str(), g_server.client().remoteIP().toString().c_str());
      g_server.sendHeader("Cache-Control", "no-store");
      g_server.send(409, "text/plain", "stale");
      return;
    }
  }

  Serial.print("# CMD '"); Serial.print(c); Serial.println("'");
  // Do not execute here -- queue it. The main loop picks it up in service().
  bool queued = false;
  if (c.length() && g_cmdQueue) {
    CmdMsg m;
    strncpy(m.text, c.c_str(), sizeof(m.text) - 1);
    m.text[sizeof(m.text) - 1] = '\0';
    queued = xQueueSend(g_cmdQueue, &m, 0) == pdTRUE;
  }
  g_server.sendHeader("Cache-Control", "no-store");
  if (queued || c.length() == 0) g_server.send(200, "text/plain", "ok");
  else                           g_server.send(503, "text/plain", "queue full");
}

// ------------------------------------------------------------ Status push (WebSocket, 2026-12-06)
//
// One standing connection per page on WEBUI_WS_PORT instead of a new HTTP request every
// WEBUI_POLL_MS. The stand pushes WS_STATE + /api/state to the holder of the control and
// WS_STATUS + /api/status to everybody else; each JSON is built once per period for all.
// The page sends
//   "k <token>"   who it is (again after taking the control; empty = viewer)
//   "a <now>"     every WEBUI_WS_ALIVE_MS: its script runs; local time in s as in /api/state?now=
// The holder's "a" is its dead-man check-in, as its polls are. Commands, files and the page itself
// stay on HTTP; when the socket fails, the page polls as before (index.html).
//
// The library does the handshake and reads the frames. The pushes are written here, non-blocking
// as sendIndex: a phone that stops taking data must not stall this task (the library would wait
// up to 5 s per frame). A frame that does not get out is finished in the next turns; a page that
// stays silent or blocked for WEBUI_WS_SILENT_MS is dropped. No library heartbeat: its pings
// could cut into a half-written frame.
class WsServer : public WebSocketsServer {
 public:
  using WebSocketsServer::WebSocketsServer;
  int fd(uint8_t i) {
    const WSclient_t& c = _clients[i];
    return c.status == WSC_CONNECTED && c.tcp ? c.tcp->fd() : -1;
  }
  // Closes the socket without a close frame: disconnect() would write one with the library's
  // blocking write, to a peer that takes nothing any more.
  void drop(uint8_t i) { clientDisconnect(&_clients[i]); }
  // The library never times out a connection stuck in its handshake; that slot would stay taken.
  void sweep(uint32_t now) {
    for (uint8_t i = 0; i < WEBSOCKETS_SERVER_CLIENT_MAX; i++) {
      if (_clients[i].status != WSC_HEADER) { m_hdrAt[i] = 0; continue; }
      if (!m_hdrAt[i]) m_hdrAt[i] = now | 1;
      else if (now - m_hdrAt[i] > WEBUI_WS_SILENT_MS) { Serial.printf("# WS %u dropped: handshake stuck\n", i); drop(i); m_hdrAt[i] = 0; }
    }
  }
 private:
  uint32_t m_hdrAt[WEBSOCKETS_SERVER_CLIENT_MAX] = {};
};
// web/embed_pio.py sets the library's slots from config.h; more connections are refused by it.
static_assert(WEBUI_WS_MAX_CLIENTS == WEBSOCKETS_SERVER_CLIENT_MAX, "library slots not taken from config.h");
static_assert(WEBUI_WS_ALIVE_MS < WEBUI_WS_SILENT_MS, "a live page would be dropped");
WsServer g_ws(WEBUI_WS_PORT);

constexpr uint8_t WS_SLOTS = WEBUI_WS_MAX_CLIENTS;
constexpr size_t  WS_FRAME_MAX = STATE_JSON_MAX + 4;   // stateOut() plus the frame header (16-bit length)
struct WsPeer {
  bool     on = false;
  bool     named = false;    // its "k" has come: before that its role is unknown, no push
  char     tok[calc::LEASE_TOKEN_LEN + 1] = "";
  uint32_t heard = 0;        // last message from the page
  size_t   len = 0, off = 0; // frame being written: out[off..len)
  uint32_t since = 0;        // when that frame was started
  uint8_t* out = nullptr;    // PSRAM, WS_FRAME_MAX
};
WsPeer   g_peer[WS_SLOTS];
uint32_t g_wsStateAt = 0, g_wsViewAt = 0;

uint8_t wsCount() { uint8_t n = 0; for (const WsPeer& c : g_peer) n += c.on; return n; }
bool wsHolder(const WsPeer& c) { return c.on && g_lease.owns(c.tok); }

void wsDrop(uint8_t i, const char* why) {
  Serial.printf("# WS %u dropped: %s\n", i, why);
  g_peer[i].on = false;
  g_ws.drop(i);
}

void wsEvent(uint8_t i, WStype_t type, uint8_t* p, size_t n) {
  if (i >= WS_SLOTS) return;
  WsPeer& c = g_peer[i];
  switch (type) {
    case WStype_CONNECTED:
      if (!c.out) c.out = static_cast<uint8_t*>(ps_malloc(WS_FRAME_MAX));   // once per slot, kept
      if (!c.out) { Serial.printf("# WS %u: no frame buffer\n", i); c.heard = millis(); return; }   // stays off, dropped below
      c.on = true; c.named = false; c.tok[0] = '\0'; c.heard = millis(); c.len = c.off = 0;
      Serial.print("# WS "); Serial.print(i); Serial.print(" open <- "); Serial.println(g_ws.remoteIP(i));
      return;
    case WStype_DISCONNECTED:
      if (c.on) Serial.printf("# WS %u closed\n", i);
      c.on = false;
      return;
    case WStype_TEXT:   // the library ends the payload with a 0
      if (!c.on || n < 1) return;
      c.heard = millis();
      if (p[0] == 'k') {
        const char* t = n > 2 ? reinterpret_cast<const char*>(p) + 2 : "";
        strncpy(c.tok, t, sizeof(c.tok) - 1); c.tok[sizeof(c.tok) - 1] = '\0';
        c.named = true;
        g_wsStateAt = g_wsViewAt = millis() - WEBUI_VIEW_POLL_MS;   // answer at once in its new role
      } else if (p[0] == 'a') {
        // "a <local time>[ A]": A = Setup is open on this page (AirSpy list kept only then, builder 2026-12-23)
        if (memchr(p, 'A', n)) airspybook::setupSeen();
        if (wsHolder(c)) {
          g_lease.seen(millis());
          checkIn();
          if (n > 2) wallclock::set(strtoul(reinterpret_cast<const char*>(p) + 2, nullptr, 10));
        }
      }
      return;
    default:
      return;
  }
}

// Goes on with the frame of slot i; false = the connection was dropped.
bool wsFlush(uint8_t i) {
  WsPeer& c = g_peer[i];
  const int fd = g_ws.fd(i);
  if (fd < 0) { c.on = false; return false; }
  while (c.off < c.len) {
    const int k = lwip_send(fd, c.out + c.off, c.len - c.off, MSG_DONTWAIT);
    if (k > 0) { c.off += k; continue; }
    if (errno != EAGAIN && errno != EWOULDBLOCK) { wsDrop(i, "send failed"); return false; }
    if (millis() - c.since > WEBUI_WS_SILENT_MS) { wsDrop(i, "push stuck"); return false; }
    return true;
  }
  return true;
}

// One unmasked text frame (RFC 6455 §5.2) into the slot's buffer; skipped while the last one is
// still on its way, so a slow page simply gets fewer updates.
void wsQueue(uint8_t i, const char* text) {
  WsPeer& c = g_peer[i];
  if (c.off < c.len) return;
  const size_t n = strlen(text);
  if (n > 0xFFFF || n + 4 > WS_FRAME_MAX) return;
  size_t h = 0;
  c.out[h++] = 0x81;   // FIN, text
  if (n < 126) c.out[h++] = static_cast<uint8_t>(n);
  else { c.out[h++] = 126; c.out[h++] = static_cast<uint8_t>(n >> 8); c.out[h++] = static_cast<uint8_t>(n); }
  memcpy(c.out + h, text, n);
  c.len = h + n; c.off = 0; c.since = millis();
  g_pushes++;
}

// Push period to the holder: fast while something moves or right after a command, slow at standstill
// (builder 2026-12-12: 2 to 4 Hz are plenty; at rest the upload gets core 0 and the airtime).
uint32_t pushMs(uint32_t now) {
  const bool live = !rest::still() || (g_cmdAt && now - g_cmdAt < WEBUI_CMD_FAST_MS);
  return live ? WEBUI_POLL_MS : WEBUI_POLL_IDLE_MS;
}

void wsService() {
  g_ws.loop();
  const uint32_t now = millis();
  g_ws.sweep(now);
  const bool st = now - g_wsStateAt >= pushMs(now), vw = now - g_wsViewAt >= WEBUI_VIEW_POLL_MS;
  const char* state = nullptr;
  const char* view = nullptr;
  for (uint8_t i = 0; i < WS_SLOTS; i++) {
    WsPeer& c = g_peer[i];
    if (!c.on) {
      if (g_ws.fd(i) >= 0 && now - c.heard > WEBUI_WS_SILENT_MS) wsDrop(i, "no frame buffer");
      continue;
    }
    if (now - c.heard > WEBUI_WS_SILENT_MS) { wsDrop(i, "silent"); continue; }
    const bool idle = c.named && c.off >= c.len;   // role known, last frame out: build only then
    if (idle && wsHolder(c)) { if (st) wsQueue(i, state ? state : (state = stateOut())); }
    else if (idle && vw) wsQueue(i, view ? view : (view = statusOut(false)));
    wsFlush(i);
  }
  if (st) g_wsStateAt = now;
  if (vw) g_wsViewAt = now;
}

// Everything the web task answers; also called during an update transfer (ota::netService).
void serveAll() {
  g_server.serve();
  wsService();
}

// The network task: DNS, web server, summary. May block.
void webTask(void*) {
  for (;;) {
    net::service();
    g_dns.processNextRequest();
    uifile::service();   // a freshly pulled UI: from now on
    serveAll();
    ota::netService(serveAll);
    summary();
    vTaskDelay(pdMS_TO_TICKS(WEBUI_TASK_TICK_MS));   // WLAN, upload and idle task on core 0 get their turn
  }
}

// Every unknown address shows the UI. The DNS answers everything with its own
// address anyway -- whatever someone types, they want to come here.
void handleNotFound() {
  if (g_server.uri().startsWith("/fs/")) { ctl<handleFs>(); return; }
  g_other++;
  if (redirectedToName()) return;
  sendIndex();
}

// Connectivity check. In the portal phase redirect it (the phone opens the page
// by itself), afterwards answer it (the network counts as fine and stays up).
// The connectivity check gets exactly what it expects. Then the network counts as
// fine, no window pops up, and -- the actual point -- the phone keeps the
// connection instead of discarding it after a short time.
// The length must match to the byte, otherwise iOS keeps checking endlessly.
void probe(const char* body, int code, const char* type) {
  g_other++;
  logReq("check -> ok");
  g_server.send(code, type, body);
}
// The checkers expect exactly these strings; a wrong length makes iOS
// keep checking endlessly (tzapu/WiFiManager #868).
void handleProbeApple() { probe(
  "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>\n", 200, "text/html"); }
void handleProbe204()   { probe("", 204, "text/plain"); }
void handleProbeMsft()  { probe("Microsoft Connect Test", 200, "text/plain"); }

}  // namespace

void begin(CommandFn handler, StateJsonFn state, StateJsonFn runJson, StateJsonFn status,
           const uint8_t* htmlGz, size_t htmlGzLen) {
  g_cmd     = handler;
  g_state   = state;
  g_runJson = runJson;
  g_status  = status;
  uifile::begin(htmlGz, htmlGzLen);   // the pulled UI from the flash, if it belongs to this firmware
  g_keep.restore(g_lease, g_ctlBy, sizeof(g_ctlBy), millis());

  net::begin();   // access point or home WLAN (net.h), mDNS included

  g_dns.setErrorReplyCode(DNSReplyCode::NoError);
  g_dns.start(53, "*", AP_IP);            // every query to ourselves

  // "/" is decided at run time: in the portal window the hand-over attempt,
  // otherwise the UI right away. "/ui" is always the UI.
  g_server.on("/", []() { if (!redirectedToName()) sendIndex(); });
  g_server.on("/ui", sendIndex);   // always the UI, never redirected
  g_server.on(UI_EMBEDDED_PATH, sendEmbedded);   // the UI built into the firmware (uifile.h)
  g_server.on("/api/status", handleStatus);
  g_server.on("/api/control", HTTP_POST, handleControl);
  g_server.on("/api/state", ctl<handleState>);
  // POST only. A GET repeated by the browser thus ends up in onNotFound and
  // shows the UI -- instead of starting the drive.
  g_server.on("/api/cmd", HTTP_POST, handleCmd);
  g_server.on("/api/ota-cancel", HTTP_POST, []() {   // not a console command: only the web task can stop its own transfer
    if (foreignUi()) { g_server.send(403, "text/plain", "No control"); return; }
    const bool ok = ota::cancel();
    g_server.send(ok ? 200 : 409, "text/plain", ok ? "ok" : "no transfer");
  });
  g_server.on("/api/run", ctl<handleRun>);
  g_server.on("/api/refs", ctl<handleRefs>);
  g_server.on("/api/runhist", handleRunHist);   // viewers too: it only reads
  g_server.on("/api/profiles", ctl<handleProfiles>);
  g_server.on("/api/wheelj", ctl<handleWheelJ>);
  g_server.on("/api/airspy", handleAirspy);   // viewers too: it only reads
  g_server.on("/api/pend", ctl<handlePend>);
  g_server.on("/api/parm", ctl<handleArmPend>);
  g_server.on("/api/files", ctl<handleFiles>);

  g_server.on("/hotspot-detect.html", handleProbeApple);     // iOS, macOS
  g_server.on("/library/test/success.html", handleProbeApple);
  g_server.on("/generate_204", handleProbe204);              // Android
  g_server.on("/gen_204", handleProbe204);
  g_server.on("/connecttest.txt", handleProbeMsft);          // Windows
  g_server.on("/ncsi.txt", handleProbeMsft);

  const char* collect[] = {"User-Agent", "Host", CTL_HEADER};
  g_server.collectHeaders(collect, sizeof(collect) / sizeof(collect[0]));
  g_server.onNotFound(handleNotFound);
  g_server.begin();
  g_ws.onEvent(wsEvent);
  g_ws.begin();
  Serial.print("# Control panel: http://"); Serial.print(net::ip());
  Serial.println("/  — no portal, network counts as fine immediately");

  // Network into its own task (webui.h). Core 0 is the WLAN core; the
  // main loop runs on core 1 and stays free of network waits.
  g_cmdQueue = xQueueCreate(WEBUI_CMD_QUEUE_N, sizeof(CmdMsg));
  const BaseType_t ok2 = xTaskCreatePinnedToCore(webTask, "webui", WEBUI_STACK, nullptr,
                                                 1, &g_task, 0);
  Serial.print("# Web server task on core 0: ");
  Serial.println(ok2 == pdPASS ? "running" : "START FAILED");
}

void service() {
  // Only fetch commands; the network is served by its own task.
  if (!g_cmdQueue) return;
  CmdMsg m;
  while (xQueueReceive(g_cmdQueue, &m, 0) == pdTRUE) {
    g_inWebCmd = true;
    if (g_cmd) g_cmd(String(m.text));
    g_inWebCmd = false;
  }
}

bool linkAlive() {
  if (!g_seen) return true;             // without an operator device the console rules
  if (!g_webOperator) return true;      // console is driving: the phone does not matter
  return seenAgeMs() < static_cast<int32_t>(LINK_TIMEOUT_MS);
}

bool inWebCommand() { return g_inWebCmd; }
void setWebOperator(bool web) { g_webOperator = web; }
bool webOperator() { return g_webOperator; }

bool clientSeen() { return g_seen; }
uint32_t msSinceClient() { const int32_t a = seenAgeMs(); return g_seen && a > 0 ? static_cast<uint32_t>(a) : 0; }

}  // namespace webui
