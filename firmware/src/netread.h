#pragma once
//
// Reading an HTTP answer without spinning (2026-12-10). Arduino's Stream reads (readStringUntil,
// readBytes) loop without yielding while they wait: a slow answer held the OTA pull task on
// core 0 past the task watchdog (reboots 2026-12-10 09:44, 11:09, 11:12, 11:13, crash
// task=otapull). These wait with a tick in between. timeoutMs counts per call.
//
#include <Arduino.h>
#include <Client.h>

namespace netread {

// One byte, or -1 on timeout or a closed connection with nothing left.
inline int byte(Client& c, uint32_t t0, uint32_t timeoutMs) {
  for (;;) {
    const int b = c.read();
    if (b >= 0) return b;
    if (!c.connected() || millis() - t0 >= timeoutMs) return -1;
    vTaskDelay(1);
  }
}
// One line without the '\n'.
inline String line(Client& c, uint32_t timeoutMs) {
  String s; const uint32_t t0 = millis();
  for (int b; (b = byte(c, t0, timeoutMs)) >= 0 && b != '\n';) s += static_cast<char>(b);
  return s;
}
// Up to n bytes; how many came.
inline size_t bytes(Client& c, char* buf, size_t n, uint32_t timeoutMs) {
  size_t k = 0; const uint32_t t0 = millis();
  for (int b; k < n && (b = byte(c, t0, timeoutMs)) >= 0;) buf[k++] = static_cast<char>(b);
  return k;
}

}  // namespace netread
