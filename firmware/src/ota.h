#pragma once
//
// FIRMWARE UPDATE OVER WLAN (2026-12-02), sent by tools/flash_wlan.py. The default_16MB partition
// table has two firmware slots: the new image goes into the idle one, the running one stays.
//
// OWN TCP PORT (OTA_PORT), served by the web task. Not the web server: its library cannot take raw
// bodies. One connection, text lines, then the raw image:
//
//   stand:  VMRR-OTA 1 <nonce> <elf sha256 of the running firmware> <commit> <run|unconfirmed>
//   tool:   PUT <size> <sha256 of the image> <hmac>        tool:   CONFIRM <elf sha256> <hmac>
//   stand:  GO                                             stand:  OK | ERR <reason>
//   tool:   <size> bytes
//   stand:  OK | ERR <reason>, then it restarts
//
// ACCESS: OTA_KEY (secrets.h) as HMAC-SHA256 key over the stand's fresh random nonce and the image
// hash (calc/otaline.h). The key never travels, a recorded exchange cannot be replayed, and an
// image other than the signed one is refused. Key shorter than OTA_KEY_MIN_LEN: port closed.
// Only in the home WLAN (net::online()), never on the access point.
//
// ONLY AT STANDSTILL: the MAIN LOOP grants the update (the only place where drives start, so
// nothing can start in between): idle, drum still, no run, recording, upload or test, controller
// answering. While locked() every command except s, c and i is refused (console.cpp).
// While the drum is driven or a run is open a connection is refused without reading from it: the
// web task must not stall, the operator's dead-man check depends on it.
//
// FALL BACK: the new firmware boots unconfirmed and locked. It is kept only once the tool, over
// WLAN, has confirmed it (so it can be updated again), with the main loop and the controller
// working. Without that within OTA_CONFIRM_MS, or after any reset before it, the previous firmware
// runs again (bootloader rollback). A USB flash is not affected: it needs no confirmation.
//
#include <Arduino.h>

namespace ota {

void begin();        // setup(), after webui::begin()
void service();      // main loop: grant, confirm, restart
void netService(void (*serveWeb)());   // web task: the TCP port; serveWeb keeps the web UI answered during the transfer
bool cancel();       // web task, from the web UI: drop the transfer, the running firmware stays; false = none running
bool locked();       // update running or firmware not confirmed yet: no drive
size_t json(char* out, size_t len);    // web UI: "null" or {"p":percent received,"boot":not confirmed yet}

}  // namespace ota
