#pragma once
//
// RAW DATA RECORDING, since 2026-11-25. Format since 2026-11-27: one CSV stream
// raw_<session>.csv (type,t_us,fields per line), metadata raw_<session>.json, legend
// raw_<session>.md; calc/rawlog.h, docs/10-firmware.md §11.
//
// Everything the sensors deliver, timestamped in µs: every edge of the four
// Hall sensors (from the ISRs), every load cell value (80 SPS), every measurement packet
// of the controller (speed, tacho, currents, voltage, temperatures), the tire pressure, plus
// setpoint/duty/brake/phase on every change and the messages.
//
// WHERE: ONLY to the SD, into /vmrr/<session>/ (storage.h; SD only since 2026-11-26, until
// then the flash as fallback).
// Without a ready SD no recording: writing to the flash locks the sensor ISRs.
// DATA PATH: the main loop encodes into a ring in PSRAM (RAWLOG_BUF_BYTES),
// the storage task writes it out in RAWLOG_CHUNK_BYTES chunks. The main loop
// never waits for a file system.
// If the ring runs full, lines are dropped; the next line that fits is preceded by a
// gap line with the dropped byte count.
//
// WHEN: by hand (console L1/L0, UI) or automatically while a
// guided run is active (run::active()).
//
#include <Arduino.h>
#include "storage.h"

namespace rawlog {

void begin();                        // from storage::begin()
void service(bool loadcellFresh);    // main loop, after torque::update()
void writerService();                // ONLY from the storage task
void mediaLost(storage::Media m);    // ONLY from the storage task

bool start();                        // by hand; false with reason in logger::lastNote()
void stop();
bool active();                       // requested or file open
bool manual();
bool draining();                     // stopped, ring still being written
storage::Media media();
String fileName();                   // "/vmrr/<session>/raw_<session>.csv" or "", a copy (any task)
uint32_t bytesWritten();
uint32_t bytesPending();             // still in the ring
uint32_t bytesDropped();             // dropped since start

// One sample of the pendulum IMU (pendulum.cpp, main loop): received at us, taken at imuUs.
void imu(uint32_t us, uint32_t imuUs, const int16_t g[3], const int16_t a[3]);
void text(const char* s);            // message as a note line (main loop)

}  // namespace rawlog
