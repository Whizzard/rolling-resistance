#pragma once
//
// BLE bring-up and tear-down shared by the AirSpy (tirepressure.cpp) and the IMU pendulum
// (pendulum.cpp), which take turns on the one BLE connection of the stand (2026-12-06; until
// then each had its own copy).
//
// up(): host and controller on, transmit power, scan callbacks and the scan settings.
// down(): scan off, the client disconnected AND deleted, then host and controller off (frees
// their RAM). The client must be gone before deinit: CONFIG_BT_NIMBLE_MAX_CONNECTIONS is 1,
// and a client deinit finds still DISCONNECTING keeps that one slot for good -- no client
// could be created any more until a power cycle (found 2026-11-30: "no client (NimBLE)"
// after every BLE restart and every upload pause).
//
// BLE task only.
//
#include <NimBLEDevice.h>
#include "config.h"
#include "evlog.h"
#include <esp_coexist.h>

namespace blelink {

inline void up(NimBLEScanCallbacks* cb) {
  NimBLEDevice::init("");
  // The radio is shared: the WLAN first (2026-12-10: the page broke off while the scan ran, with
  // the BLE paused it loaded at once). The AirSpy sends again a second later anyway.
  const esp_err_t ce = esp_coex_preference_set(ESP_COEX_PREFER_WIFI);
  if (ce != ESP_OK) evlog::add("ble coex prefer wifi: %s", esp_err_to_name(ce));
  NimBLEDevice::setPower(AIRSPY_TX_POWER_DBM);
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setScanCallbacks(cb, false);
  scan->setActiveScan(true);           // the names are in the scan response
  scan->setInterval(AIRSPY_SCAN_ITVL_MS);
  scan->setWindow(AIRSPY_SCAN_WIN_MS);
  scan->setMaxResults(0);
  // Every advertisement, not only the first per device: "heard" and the signal must stay current,
  // otherwise a sensor chosen later is never seen as just heard and never connected (2026-11-29).
  scan->setDuplicateFilter(0);
}

// Continuous scan with the settings of up(); nothing if one runs.
inline void scan() {
  NimBLEScan* s = NimBLEDevice::getScan();
  if (!s->isScanning()) s->start(0, false, true);
}

// gone(): true once the disconnect has come through (the caller knows best: the AirSpy counts
// its disconnect callbacks). who: prefix of the event lines.
template <typename Gone>
void down(NimBLEClient*& c, Gone gone, const char* who) {
  NimBLEDevice::getScan()->stop();
  if (c) {
    if (c->isConnected()) {
      c->disconnect();
      const uint32_t t0 = millis();
      while (!gone() && millis() - t0 < AIRSPY_CONNECT_TIMEOUT_MS) vTaskDelay(pdMS_TO_TICKS(AIRSPY_POLL_MS / 10));
      if (!gone()) evlog::add("%s disconnect not confirmed", who);
    }
    if (!NimBLEDevice::deleteClient(c)) evlog::add("%s client not deleted", who);
    c = nullptr;
  }
  NimBLEDevice::deinit(true);
}

}  // namespace blelink
