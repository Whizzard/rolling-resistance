#pragma once
//
// Tire pressure and tire temperature: SKS AIRSPY via BLE, manual entry as fallback.
//
// Protocol from the sister project ~/git/airspy (docs/20-protocol.md, measured against
// the sensor there): name "AIRSPY-<serial number>", service 0xFFF0, characteristic
// 0xFFF4 streams unsolicited at 2 Hz; 15 bytes per notification, float32 at offset 8
// and the field tag in byte 14 (0x2E pressure kPa), in the second half
// temperature °C (offset 0, tag byte 6 = 0x22) and battery % (offset 7).
// Constants in config.h (AIRSPY_*).
//
// SEVERAL SENSORS (2026-11-29, builder): every "AIRSPY-*" heard goes into a list. With one in
// range it is taken as before; with several and no choice nothing is connected and ambiguous()
// warns -- the operator picks one (Q<name>, stored in the NVS, settings::airspyPick()); "Q"
// alone returns to "the only one in range". Scanning goes on while connected, so a second
// sensor showing up later is noticed too.
// Scanning, connecting and subscribing run in a TASK OF THEIR OWN on core 0 -- the
// NimBLE calls block for up to seconds, and the main loop must send the setpoint to
// the controller every 150 ms (VESC_ALIVE_MS). Values come across as 32-bit floats,
// whose writes are atomic on the ESP32.
//
// The sensor falls asleep about 10 minutes after it was last moved and then sends
// nothing: turn the wheel once before the run. A value older than
// AIRSPY_STALE_MS counts as old (fresh() == false), but stays readable.
//
// [INFERRED] The sensor delivers gauge pressure (manometer). The absolute offset is
// still open in the protocol project (§3.4) -- hence UNC_P_REL stays in the budget.
//
#include <Arduino.h>
#include "config.h"

namespace tirepressure {

enum Source : uint8_t { SRC_NONE = 0, SRC_MANUAL, SRC_BLE };
constexpr char AIRSPY_RELEASED[] = "-";   // stored choice "none": released (Qx), no sensor name

void begin();
void service();

float bar();          // pressure [bar]; NAN as long as nothing was set. BLE before manual entry.
float tempC();        // tire/sensor temperature [°C], BLE only; otherwise NAN
float battery();      // sensor battery [%], BLE only; otherwise NAN
Source source();
const char* sourceName();   // "none" | "manual" | "ble"
const char* name();         // "AIRSPY-14203" or ""
bool connected();           // connection up and notifications subscribed
float liveBar();            // fresh AirSpy value, else NAN (never the manual entry)
bool fresh();               // last pressure value younger than AIRSPY_STALE_MS
uint32_t ageMs();           // age of the last pressure value, UINT32_MAX without a value
float bleBar();             // last AirSpy value whatever its age and any manual entry; NAN if none came

void setManual(float bar);  // manual entry; applies while no fresh BLE value is there and none came after it

bool ambiguous();           // no choice made and more than one sensor in range: warn, offer the list
int  others();              // sensors in range besides the connected (or chosen) one: warn, not block
const char* pick();         // chosen sensor name, "" = automatic, AIRSPY_RELEASED = none
bool choose(const char* name);   // "" = automatic; false if too long
// Released (2026-11-29): connection dropped, nothing connects until one is chosen (Qx).
void release();
bool released();
// Scan (Qs, Setup › AirSpy, 2026-12-23): listen AIRSPY_PROBE_LISTEN_MS, then connect each one heard meanwhile
// in turn for its pressure and battery (listJson; neither is in the advertisement). The
// measuring sensor is dropped meanwhile and reconnects afterwards. The caller refuses it during a run.
void scan();
bool scanning();
void scanProgress(uint8_t& i, uint8_t& n);   // probe i of n; i = 0 while listening
// NEVER SWITCHES BY ITSELF (builder 2026-11-29): with a choice only that one; in automatic mode
// the one connected first this session, a lost one is not replaced by another one.
// PAUSE (2026-11-30): BLE fully off (NimBLE and controller deinitialised) so its internal RAM
// is free for a TLS session (upload.h); with BLE on only about 6 KB were left. pause(true) asks,
// paused() says when it is off; pause(false) brings it back and the sensor reconnects as after
// boot. Only outside a run -- the upload runs only then.
// Several may ask at once (2026-12-12): each holder its own bit, BLE is off while any holds it.
enum Hold : uint8_t { HOLD_CONSOLE = 1, HOLD_OTA = 2, HOLD_UPLOAD = 4 };   // HOLD_IDLE (8, idle-off at standstill) dropped 2026-12-23
void hold(uint8_t who, bool on);
bool held(uint8_t who);
void pause(bool on);     // the console's hold (Qp)
bool paused();
bool pauseRequested();   // any hold (paused() lags while BLE goes down or up)
// Sensors in range (airspybook.cpp books them): name, ms since heard, pressure and battery read by the last scan
// (NAN without). Returns how many went into out.
struct Heard { char name[AIRSPY_NAME_LEN + 1]; uint32_t ageMs; float bar, batt; };
int heard(Heard* out, int max);
// Sensors in range as JSON array [[name, rssi dBm, age s, connected 0/1, bar, battery %], ...]; bar and
// battery live for the connected one, else from the last scan (null without)
void listJson(char* buf, size_t len);

}  // namespace tirepressure
