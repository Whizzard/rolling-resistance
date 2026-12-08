#pragma once
// Who holds the control of the stand (webui.cpp, 2026-12-02): one token, taken when free.
// The holder checks in with every request; silent longer than freeMs, the lease can be taken by
// somebody else. Until that happens the old holder simply goes on (a sleeping iPad wakes up).
// millis() may wrap, hence only differences.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "crc32.h"

namespace calc {

constexpr size_t LEASE_TOKEN_LEN = 32;   // hex digits

struct Lease {
  char     token[LEASE_TOKEN_LEN + 1] = "";
  uint32_t last = 0;

  bool owns(const char* t) const { return token[0] && strcmp(t, token) == 0; }
  bool isFree(uint32_t now, uint32_t freeMs) const { return !token[0] || now - last > freeMs; }
  void seen(uint32_t now) { last = now; }
  // force: override, confirmed on the page of whoever takes it.
  bool take(const char* fresh, uint32_t now, uint32_t freeMs, bool force = false) {
    if ((!force && !isFree(now, freeMs)) || strlen(fresh) != LEASE_TOKEN_LEN) return false;
    memcpy(token, fresh, sizeof(token));
    last = now;
    return true;
  }
  // Page closed: free after graceMs instead of freeMs, unless the holder checks in again (reload).
  void leave(uint32_t now, uint32_t freeMs, uint32_t graceMs) { last = now - (freeMs - graceMs); }
  void release() { token[0] = '\0'; }
};

// Copy that outlives a restart (webui.cpp keeps it in RTC memory, no flash write). After a power-up
// the memory holds noise, hence the CRC.
struct LeaseKeep {
  char     token[LEASE_TOKEN_LEN + 1];
  char     by[48];
  uint32_t crc;

  uint32_t sum() const { return crc32(0, reinterpret_cast<const uint8_t*>(token), sizeof(token)) ^ crc32(1, reinterpret_cast<const uint8_t*>(by), sizeof(by)); }
  void save(const Lease& l, const char* who) {
    memcpy(token, l.token, sizeof(token));
    memset(by, 0, sizeof(by));
    snprintf(by, sizeof(by), "%s", who);
    crc = sum();
  }
  bool restore(Lease& l, char* who, size_t n, uint32_t now) const {
    if (crc != sum() || strnlen(token, sizeof(token)) != LEASE_TOKEN_LEN || strnlen(by, sizeof(by)) == sizeof(by)) return false;
    memcpy(l.token, token, sizeof(token));
    l.last = now;
    snprintf(who, n, "%s", by);
    return true;
  }
};

// Commands an API client may send without the control (console.cpp): settings, wheel and parts
// entries, calibration, tare, status. Not: anything that drives, brakes, runs or ends a run, talks
// to the motor controller directly, resets, formats, records or changes the network.
inline bool settingsCmd(const char* c) {
  return (*c && strchr("CPYAWQBKhdalpnwytgik?", *c)) || strcmp(c, "e1") == 0 || strcmp(c, "e-1") == 0;
}

// "iPad Safari" from a User-Agent; only for the display. Order matters: Chrome also says Safari,
// iPhone also says Mac. An iPad from iPadOS 13 on calls itself a Mac.
inline void deviceName(const char* ua, char* out, size_t n) {
  static const char* const DEV[] = {"iPad", "iPhone", "Android", "Macintosh", "Windows", "Linux"};
  static const char* const BRW[][2] = {{"Edg", "Edge"}, {"Firefox", "Firefox"}, {"FxiOS", "Firefox"}, {"CriOS", "Chrome"},
                                       {"Chrome", "Chrome"}, {"Safari", "Safari"}, {"AppleWebKit", "Safari"}};
  const char *d = "", *b = "";
  for (const char* k : DEV) if (strstr(ua, k)) { d = strcmp(k, "Macintosh") ? k : "Mac"; break; }
  for (const auto& k : BRW) if (strstr(ua, k[0])) { b = k[1]; break; }
  snprintf(out, n, "%s%s%s", *d || *b ? d : "unknown device", *d && *b ? " " : "", b);
}

}  // namespace calc
