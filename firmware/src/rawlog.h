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
// For a run's watch (run.cpp W31): both count since boot and never reset, so a restarted file does not hide
// what an earlier one lost. runFails counts the run logs (not manual) an error ended; runFailWhy is the last reason.
uint32_t droppedTotal();
uint32_t runFails();
const char* runFailWhy();

// One sample of the pendulum IMU (pendulum.cpp, main loop): received at us, taken at imuUs.
void imu(uint32_t us, uint32_t imuUs, const int16_t g[3], const int16_t a[3]);
void text(const char* s);            // message as a note line (main loop)

// A manual log for a measurement outside a run (the two pendulums, 2026-12-16). Main loop. Started once per
// `start` phase when no run is busy and nothing records yet; stopped when neither start nor keep holds, and AT ONCE
// when a run becomes busy: a manual log keeps the run from opening its own (rawlog.cpp starts it only when none is
// manual), and its data would land in a clock session without the run id (until 2026-12-06 it ran on).
class Borrow {
 public:
  void service(bool start, bool keep, bool runBusy);
  bool ours() const { return ours_; }
 private:
  bool ours_ = false, tried_ = false;
};

}  // namespace rawlog
