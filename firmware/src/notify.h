#pragma once
//
// PUSH MESSAGES to the builder's phone (2026-11-30) through ntfy.sh: one HTTPS POST per
// message, JSON body {topic, title, message, priority, tags}. The topic name is the only
// access control (anyone who knows it can read and write), so it lives in secrets.h as
// NTFY_TOPIC with a random part; empty = off.
//
// Sent when the stand waits for the operator after an automatic phase (lift or lower the
// wheel), when a step stops (STOP/FAULT) and when a run is done. Only in the home WLAN
// (net::online()); on the access point there is no internet and messages are dropped.
//
// send() only copies into a queue and never blocks; a task on core 0 (like the web server and
// the upload) sends. Plain HTTP, not HTTPS: a TLS session needs about 40 KB of internal RAM
// (mbedTLS allocates internally in this Arduino core), and with WLAN and BLE running only about
// 6 KB were free (stand, 2026-11-30). In clear text the topic and the message can be read on the
// way; acceptable for run notes, the topic is not a credential for anything else.
// Since upload.cpp routes mbedTLS into the PSRAM (same day) HTTPS might fit again; not tried
// with BLE on.
//
#include <Arduino.h>

namespace notify {

enum Prio : uint8_t { LOW_PRIO = 2, NORMAL = 3, HIGH_PRIO = 4, URGENT = 5 };   // ntfy priorities

void begin();
bool on();   // topic set
void send(Prio p, const char* tag, const char* title, const char* fmt, ...) __attribute__((format(printf, 4, 5)));

}  // namespace notify
