#pragma once
//
// EVENT LOG (2026-11-30): what the stand does and suffers, on the SD, without anyone watching
// the console. One line per event in /vmrr/events.log (storage.h layout), e.g.
//
//   2026-11-30 10:41:07 up=612.3 wlan lost reason=200 (BEACON_TIMEOUT) rssi=-81
//
// Time: local wall clock once the browser or NTP set it, "-" before; up = s since boot.
// What goes in: boot with reset reason and firmware commit, WLAN joins/losses/fallbacks with
// the driver's reason code, NTP, upload and push results, SD mounts, every logger::fail(),
// the run's events, and every EVLOG_HEARTBEAT_MS a line with heap, link and RSSI (the last
// one before a "boot" line dates a crash or power loss).
//
// add() works from any task and core: it prints "# <text>" to the console and copies the line
// into a RAM ring (EVLOG_RING_BYTES). The storage task (core 0) appends the ring to the file
// every EVLOG_FLUSH_MS while the SD is ready; without a card the ring keeps the newest lines and
// writes them once a card is there. Past EVLOG_MAX_BYTES the file becomes events-old.log.
//
#include <Arduino.h>

namespace evlog {

void begin();                                  // in setup() right after Serial: the boot line
void add(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void service();                                // storage task only: heartbeat + write to the SD
uint32_t dropped();                            // lines lost because the ring was full

}  // namespace evlog
