#include "notify.h"

#include <WiFiClientSecure.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include "config.h"
#include "upload_ca.h"
#include "net.h"
#include "calc/json.h"

namespace notify {
namespace {

struct Msg { uint8_t prio; char tag[24]; char title[NOTIFY_TITLE_LEN]; char text[NOTIFY_TEXT_LEN]; };
QueueHandle_t g_q = nullptr;

void post(const Msg& m) {
  if (!net::online()) { Serial.printf("# Notify: offline, dropped \"%s\"\n", m.title); return; }
  if (ESP.getFreeHeap() < NOTIFY_MIN_HEAP) { Serial.println("# Notify: heap low, dropped"); return; }
  static char body[NOTIFY_TEXT_LEN * 2 + NOTIFY_TITLE_LEN * 2 + 160];
  char topic[2 * sizeof(NTFY_TOPIC) + 4], title[2 * NOTIFY_TITLE_LEN + 4], text[2 * NOTIFY_TEXT_LEN + 4], tag[64];
  calc::jsonStr(topic, sizeof(topic), NTFY_TOPIC);
  calc::jsonStr(title, sizeof(title), m.title);
  calc::jsonStr(text, sizeof(text), m.text);
  calc::jsonStr(tag, sizeof(tag), m.tag);
  const int n = snprintf(body, sizeof(body), "{\"topic\":%s,\"title\":%s,\"message\":%s,\"priority\":%u,\"tags\":[%s]}",
                         topic, title, text, static_cast<unsigned>(m.prio), m.tag[0] ? tag : "");
  if (n <= 0 || static_cast<size_t>(n) >= sizeof(body)) return;
  WiFiClientSecure c;
  c.setCACert(UPLOAD_CA_PEM);
  c.setTimeout(NOTIFY_TIMEOUT_MS / 1000);
  c.setHandshakeTimeout(NOTIFY_TIMEOUT_MS / 1000);
  if (!c.connect(NTFY_HOST, NTFY_PORT)) { Serial.println("# Notify: no connection"); return; }
  c.printf("POST / HTTP/1.1\r\nHost: %s\r\nContent-Type: application/json\r\nContent-Length: %d\r\nConnection: close\r\n\r\n", NTFY_HOST, n);
  c.write(reinterpret_cast<const uint8_t*>(body), n);
  const String line = c.readStringUntil('\n');
  c.stop();
  if (line.substring(9, 12).toInt() / 100 != 2) Serial.printf("# Notify: %s\n", line.c_str());
}

void task(void*) {
  Msg m;
  for (;;) if (xQueueReceive(g_q, &m, portMAX_DELAY) == pdTRUE) post(m);
}

}  // namespace

bool on() { return NTFY_TOPIC[0] != '\0'; }

void begin() {
  if (!on()) { Serial.println("# Notify: no NTFY_TOPIC in secrets.h, off"); return; }
  g_q = xQueueCreate(NOTIFY_QUEUE_N, sizeof(Msg));
  if (g_q) xTaskCreatePinnedToCore(task, "notify", NOTIFY_STACK, nullptr, 1, nullptr, 0);
}

void send(Prio p, const char* tag, const char* title, const char* fmt, ...) {
  if (!g_q) return;
  Msg m; m.prio = p;
  snprintf(m.tag, sizeof(m.tag), "%s", tag ? tag : "");
  snprintf(m.title, sizeof(m.title), "%s", title);
  va_list a; va_start(a, fmt); vsnprintf(m.text, sizeof(m.text), fmt, a); va_end(a);
  if (xQueueSend(g_q, &m, 0) != pdTRUE) Serial.println("# Notify: queue full, dropped");
}

}  // namespace notify
