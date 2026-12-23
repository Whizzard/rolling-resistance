#pragma once
//
// IMU PENDULUM (2026-12-02): the XIAO nRF52840 Sense on the hub of a wheel on the bifilar
// pendulum (sketch pendulum/xiao) sends raw samples over BLE. Here: connection, swings and
// period at zero amplitude (calc/pendulum.h), raw stream on the SD (rawlog, type B).
//
// The stand has ONE BLE connection (CONFIG_BT_NIMBLE_MAX_CONNECTIONS=1): while the pendulum is
// asked for, the AirSpy is off. Only outside a run or in its step 1. Without a request from the UI for
// PEND_REQ_TIMEOUT_MS it switches itself off.
//
#include <Arduino.h>

namespace pendulum {

void request(bool on);               // web task
bool wanted();                       // BLE task
bool requested();                    // asked for, whatever Bluetooth does (rest.h: the stand is not at rest)
void session();                      // BLE task: BLE is down on entry and on return; blocks while wanted
void service();                      // main loop
void clear();                        // forget the swings (done by the main loop)
// Measurement from step 1 (2026-12-15): forget the swings, wait for clean bifilar swings, measure until
// T0 is certain (calc::pend::Auto); J from the mass given here and settings::pendLenM/pendSpanM. Web task.
void measure(float massKg);
void setMass(float massKg);          // J from this mass from now on, no restart
void stopMeasure();
void json(char* buf, size_t len);    // web task; also counts as a request that keeps it on

}  // namespace pendulum
