#pragma once
//
// WEB UI APART FROM THE FIRMWARE (builder 2026-12-13): a change of look or display only goes out
// with tools/release_fw.py --ui; the stand pulls it with its release check (ota.cpp), keeps it in
// the flash (UI_FILE) and serves it at once, no restart. The open pages reload by themselves: the
// "build" of the state JSON names the UI (buildId()).
//
// SAFE BY CONSTRUCTION
// - Signed with OTA_KEY like the firmware (calc/otapull.h uiSigned), sha256 checked after the
//   download and again at every boot against the value in NVS.
// - Only for the firmware build it was released against (calc::uiWanted): the UI reads exactly
//   that build's JSON. Any other firmware, a missing or damaged file: the UI built into the
//   firmware. UI_EMBEDDED_PATH always serves that one.
//
#include <Arduino.h>
#include "calc/otapull.h"

namespace uifile {

void begin(const uint8_t* embedded, size_t len);   // setup(), after storage::begin()
void page(const uint8_t** p, size_t* n);           // web task: the UI to send
void embedded(const uint8_t** p, size_t* n);       // web task: the built-in UI
void service();                                    // web task: takes a freshly pulled UI
uint32_t version();                                // release time of the UI in use or just handed over, 0 = built-in
const char* buildId();                             // FW_BUILD, plus " · UI <build>" for a pulled one
// Pull task: the downloaded UI in a buffer from malloc (taken over in any case). sha256 checked
// against r, written to the flash, handed to the web task. nullptr, or why not.
const char* offer(uint8_t* buf, size_t n, const calc::UiInfo& r);

}  // namespace uifile
