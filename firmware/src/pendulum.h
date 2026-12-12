#pragma once
//
// IMU PENDULUM (2026-12-02): the XIAO nRF52840 Sense on the hub of a wheel on the bifilar
// pendulum (sketch pendulum/xiao) sends raw samples over BLE. Here: connection, swings and
// period at zero amplitude (calc/pendulum.h), raw stream on the SD (rawlog, type B).
//
// The stand has ONE BLE connection (CONFIG_BT_NIMBLE_MAX_CONNECTIONS=1): while the pendulum is
// asked for, the AirSpy is off. Only outside a run. Without a request from the UI for
// PEND_REQ_TIMEOUT_MS it switches itself off.
//
#include <Arduino.h>

namespace pendulum {

void request(bool on);               // web task
bool wanted();                       // BLE task
bool requested();                    // asked for, whatever Bluetooth does (keeps the AirSpy idle-off away)
void session();                      // BLE task: BLE is down on entry and on return; blocks while wanted
void service();                      // main loop
void clear();                        // forget the swings (done by the main loop)
void json(char* buf, size_t len);    // web task; also counts as a request that keeps it on

}  // namespace pendulum
