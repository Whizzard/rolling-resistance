#include "evlog.h"
#include "psram.h"
#include "config.h"
#include "build_id.h"
#include "net.h"
#include "tirepressure.h"
#include "upload.h"
#include "storage.h"
#include "wallclock.h"
#include <esp_system.h>
#include <esp_core_dump.h>
#include <stdarg.h>
#include <time.h>

namespace evlog {
namespace {

portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;
auto&    g_ring = psram<char[EVLOG_RING_BYTES]>();
uint32_t g_head = 0, g_tail = 0;   // free-running byte counters, index = counter % size
uint32_t g_dropped = 0;
uint32_t g_lastFlush = 0, g_lastBeat = 0;
constexpr size_t PATH_BYTES = 48;   // storage::ROOT_DIR + "/events-old.log" with room

const char* resetName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "power-on";
    case ESP_RST_EXT:       return "external pin";
    case ESP_RST_SW:        return "software";
    case ESP_RST_PANIC:     return "panic";
    case ESP_RST_INT_WDT:   return "interrupt watchdog";
    case ESP_RST_TASK_WDT:  return "task watchdog";
    case ESP_RST_WDT:       return "other watchdog";
    case ESP_RST_DEEPSLEEP: return "deep sleep";
    case ESP_RST_BROWNOUT:  return "brownout";
    case ESP_RST_SDIO:      return "sdio";
    default:                return "unknown (USB reset when flashing)";
  }
}

// Whole lines only: a line that does not fit drops the oldest whole lines.
void push(const char* s, size_t n) {
  if (n >= EVLOG_RING_BYTES) n = EVLOG_RING_BYTES - 1;
  portENTER_CRITICAL(&g_mux);
  while (EVLOG_RING_BYTES - (g_head - g_tail) < n) {
    while (g_tail != g_head && g_ring[g_tail++ % EVLOG_RING_BYTES] != '\n') {}
    g_dropped++;
  }
  for (size_t i = 0; i < n; i++) g_ring[g_head++ % EVLOG_RING_BYTES] = s[i];
  portEXIT_CRITICAL(&g_mux);
}

void rotate(fs::FS& f, const char* path) {
  File h = f.open(path, FILE_READ);
  const size_t sz = h ? h.size() : 0;
  if (h) h.close();
  if (sz < EVLOG_MAX_BYTES) return;
  char old[PATH_BYTES]; snprintf(old, sizeof(old), "%s/events-old.log", storage::ROOT_DIR);
  f.remove(old);
  f.rename(path, old);
}

void writeSd() {
  if (g_head == g_tail) return;
  if (storage::info(storage::SD_CARD).state != storage::READY) return;
  fs::FS* f = storage::fs(storage::SD_CARD);
  if (!f || !storage::makeDir(*f, storage::ROOT_DIR)) return;
  char path[PATH_BYTES]; snprintf(path, sizeof(path), "%s/events.log", storage::ROOT_DIR);
  rotate(*f, path);
  File h = f->open(path, FILE_APPEND);
  if (!h) return;
  char buf[EVLOG_CHUNK_BYTES];
  for (;;) {
    size_t n = 0;
    portENTER_CRITICAL(&g_mux);
    const uint32_t t0 = g_tail;
    while (n < sizeof(buf) && g_tail + n != g_head) { buf[n] = g_ring[(t0 + n) % EVLOG_RING_BYTES]; n++; }
    portEXIT_CRITICAL(&g_mux);
    if (!n) break;
    if (h.write(reinterpret_cast<const uint8_t*>(buf), n) != n) break;   // stays in the ring
    // [t0, t0 + n) is in the file. push() may have dropped lines meanwhile (tail moved on):
    // the tail goes to whichever is further, so nothing is written twice.
    portENTER_CRITICAL(&g_mux);
    if (static_cast<int32_t>(g_tail - (t0 + n)) < 0) g_tail = t0 + n;
    portEXIT_CRITICAL(&g_mux);
  }
  h.close();
}

}  // namespace

void add(const char* fmt, ...) {
  char text[EVLOG_LINE_BYTES];
  va_list ap; va_start(ap, fmt);
  vsnprintf(text, sizeof(text), fmt, ap);
  va_end(ap);
  Serial.print("# "); Serial.println(text);

  char stamp[24] = "-";
  const time_t now = static_cast<time_t>(wallclock::now());
  if (now) { struct tm t; gmtime_r(&now, &t); strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &t); }   // local epoch: gmtime keeps it local
  char line[EVLOG_LINE_BYTES + 48];
  const int n = snprintf(line, sizeof(line), "%s up=%.1f %s\n", stamp, millis() / 1000.0f, text);
  if (n <= 0) return;
  const size_t len = static_cast<size_t>(n) < sizeof(line) ? static_cast<size_t>(n) : sizeof(line) - 1;
  if (line[len - 1] != '\n') line[len - 1] = '\n';
  push(line, len);
}

// The last crash (2026-12-10): the SDK writes a core dump to the "coredump" partition on a panic;
// its summary goes into the log once (task, PC, cause, backtrace), then the image is erased.
// Decode with tools/crash_decode.py and the ELF of the fw= named in the boot line before it.
static void crashSummary() {
  if (esp_core_dump_image_check() != ESP_OK) return;
  static esp_core_dump_summary_t s;   // about 300 bytes: not on the setup stack
  if (esp_core_dump_get_summary(&s) == ESP_OK) {
    add("crash task=%s pc=0x%08lx cause=%lu vaddr=0x%08lx elf=%.8s", s.exc_task, static_cast<unsigned long>(s.exc_pc),
        static_cast<unsigned long>(s.ex_info.exc_cause), static_cast<unsigned long>(s.ex_info.exc_vaddr), s.app_elf_sha256);
    char bt[EVLOG_LINE_BYTES]; int n = snprintf(bt, sizeof(bt), "crash bt%s", s.exc_bt_info.corrupted ? "(corrupt)" : "");
    for (uint32_t i = 0; i < s.exc_bt_info.depth && i < 16 && n < static_cast<int>(sizeof(bt)) - 12; i++)
      n += snprintf(bt + n, sizeof(bt) - n, " 0x%08lx", static_cast<unsigned long>(s.exc_bt_info.bt[i]));
    add("%s", bt);
  } else add("crash core dump present, no summary");
  esp_core_dump_image_erase();
}

void begin() {
  add("boot reset=%s fw=%s", resetName(esp_reset_reason()), FW_COMMIT);
  crashSummary();
}

void service() {
  const uint32_t now = millis();
  if (now - g_lastBeat >= EVLOG_HEARTBEAT_MS) {
    g_lastBeat = now;
    add("alive heap=%u min_heap=%u psram=%u link=%s rssi=%d ip=%s dropped=%lu",
        static_cast<unsigned>(ESP.getFreeHeap()), static_cast<unsigned>(ESP.getMinFreeHeap()),
        static_cast<unsigned>(ESP.getFreePsram()), net::linkName(), static_cast<int>(net::rssi()),
        net::ip().toString().c_str(), static_cast<unsigned long>(g_dropped));
  }
  // Internal heap low-water (2026-12-23): minima of 6-9 kB showed up in the alive lines with nothing logged
  // around them; say what was busy when the minimum moved (it only falls, so this logs a few times per boot).
  static uint32_t lowLogged = UINT32_MAX;
  const uint32_t mn = ESP.getMinFreeHeap();
  if (mn < EVLOG_HEAP_LOW_B && (lowLogged == UINT32_MAX || mn + EVLOG_HEAP_STEP_B <= lowLogged)) {
    lowLogged = mn;
    add("heap low min=%u now=%u upload=%d ble=%s link=%s", static_cast<unsigned>(mn), static_cast<unsigned>(ESP.getFreeHeap()),
        upload::busy() ? 1 : 0, tirepressure::paused() ? "off" : tirepressure::connected() ? "conn" : "scan", net::linkName());
  }
  if (now - g_lastFlush >= EVLOG_FLUSH_MS) { g_lastFlush = now; writeSd(); }
}

uint32_t dropped() { return g_dropped; }

}  // namespace evlog
