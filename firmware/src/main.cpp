//
// Bicycle tire test stand -- main program.
//
// ONE path: motor controller over UART, load cell on the HX711, state machine with
// plateaus and log, operation over WLAN. The earlier two variants
// (stub drive with LCD and the test-run variant) were merged on 2026-11-20 --
// whatever never drove the motor is gone.
// Reasoning: docs/04-hardware.md §14.
//
// SPEED comes from the drum marks (eight Hall marks on the drum, wired since 2026-11-25)
// as soon as they count, otherwise from the controller speed: with the number of pole
// pairs measured on 2026-11-17, ERPM / 15 is the drum speed (revsrc.h arbitrates).
//
// THREE DEAD-MAN SWITCHES, independent of each other:
//   1. Here: if the operator computer stays away longer than LINK_TIMEOUT_MS, the
//      drive is released (drum coasts) -- when driving by hand; a guided run, the bleed
//      test and a measuring sequence go on without the page (builder 2026-12-09, state::unattended).
//   2. In the controller: if no setpoint arrives for longer than timeout_msec, it shuts
//      off by itself. Also works when THIS firmware hangs.
//   3. In hardware: the short-circuit relays on the emergency stop. The only one that
//      also works if the controller or computer fails (docs/07-safety.md §3).
//
#include "calib.h"
#include "airspybook.h"
#include "autozero.h"
#include "relaytest.h"
#include "profiles.h"
#include <Arduino.h>
#include "config.h"
#include "evlog.h"
#include "settings.h"
#include "tune.h"
#include "webui.h"
#include "webui_html.h"
#include "console.h"
#include "brake.h"
#include "bleeder.h"
#include "live.h"
#include "statejson.h"
#include "statusled.h"
#include "torque.h"
#include "bleedtest.h"
#include "lift.h"
#include "drumlearn.h"
#include "speedctl.h"
#include "revsrc.h"
#include "speed.h"
#include "state.h"
#include "logger.h"
#include "tirepressure.h"
#include "vesc/vesc.h"
#include "vesc/packet.h"
#include "wheel.h"
#include "run.h"
#include "storage.h"
#include "rawlog.h"
#include "pendulum.h"
#include "armpend.h"
#include "upload.h"
#include "notify.h"
#include "ota.h"

namespace {

bool g_linkWasAlive = true;

}  // namespace

void setup() {
  // USB CDC: if no computer is reading, the transmit buffer fills up, and every
  // print() blocks until the timeout. Measured with a 20 ms timeout: 266 ms per round
  // without a reader, and on 2026-11-24 a round of 980 ms at the end of a
  // measurement point (logger::point and the angle bins are over 30 single prints) --
  // the controller counted as silent for 1 s, the control shut off. Hence: large buffer
  // and timeout 0. With a reader the buffer never fills, without one data is discarded.
  Serial.setTxBufferSize(CONSOLE_TX_BUF_BYTES);
  Serial.begin(CONSOLE_BAUD);
  evlog::begin();
  Serial.setTxTimeoutMs(0);
  delay(BOOT_SERIAL_WAIT_MS);
  Serial.println();
  Serial.println("# Bicycle tire test stand -- firmware");

  settings::begin();
  tune::begin();
  brake::begin();      // energise the relays as soon as the firmware runs (brake.h)
  bleeder::begin();    // servo of the valve bleeder to zero
  lift::begin();       // wheel-lift relays released
  statusled::begin();
  torque::begin();
  revsrc::begin();
  wheel::begin();
  speedctl::begin();
  logger::begin();
  tirepressure::begin();
  state::begin();
  storage::begin();    // flash + SD + storage task, BEFORE run::begin (writes to /runs)
  profiles::begin();   // wheel profiles from the flash (needs storage)
  run::begin(live::forRun);
  webui::begin(console::handleCommand, statejson::build, run::json, statejson::status,
               WEBUI_HTML_GZ, WEBUI_HTML_GZ_LEN);
  upload::begin();   // after webui: needs the network (net.h)
  notify::begin();
  ota::begin();
  vesc::begin();

  if (!settings::calibrated())
    Serial.println("# Load cell NOT calibrated -- raw values only, no forces.");

  console::printHelp();
}

void loop() {
  {
    static uint32_t prevMs = 0;
    const uint32_t now = millis();
    if (prevMs) console::loopRound(now - prevMs, vesc::values().ageMs);
    prevMs = now;
  }
  // Internal messages (state machine, control) also into the UI.
  {
    // As large as logger's buffer and compared over its full length: with 96 bytes a
    // longer note (W18, 114 characters) never matched its truncated copy and was written
    // to the raw log on every loop round -- 42029 times in run 2026-11-26-1651, 90 s of
    // raw data lost to the overflow (2026-11-26).
    static char seen[128] = "";
    if (strncmp(logger::lastNote(), seen, sizeof(seen) - 1) != 0) {
      strncpy(seen, logger::lastNote(), sizeof(seen) - 1);
      if (logger::lastNoteBad()) console::fail(seen); else console::note(seen);
      rawlog::text(seen);
    }
  }
  // Every section is timed; the longest of the reporting period appears by
  // name in the status line ('i'). That way a blocker can be found without guessing.
#define TIMED(name, call) do { const uint32_t t0_ = millis(); call; const uint32_t dt_ = millis() - t0_; \
    console::loopSection(name, dt_); } while (0)
  TIMED("statusled", statusled::service());
  TIMED("webui", webui::service());
  TIMED("vesc", vesc::service());

  // In the measuring state every new raw value of the cell is sorted into the
  // revolution-synchronous accumulator. This must be HERE, where update() is called:
  // only this call knows that a new value has just arrived.
  // Each service timed on its own (2026-12-23): W30 names the longest section of a point, so a block of
  // several would hide which one held the loop up.
  bool fresh = false;
  TIMED("torque", {
    fresh = torque::update();
    if (fresh && state::phase() == state::POINT) torque::accumulate(revsrc::markIndexInRev());
  });
  TIMED("live", live::service(fresh));
  TIMED("settings", settings::service());   // pending settings into NVS, at standstill
  TIMED("profiles", profiles::service());   // pending profile changes, written at standstill
  TIMED("pendulum", pendulum::service());   // IMU pendulum: swings, raw samples
  TIMED("armpend", armpend::service());     // arm pendulum: wheel Hall passes, swings
  TIMED("rawlog", rawlog::service(fresh));  // raw data: edges, cell, controller, pressure, setpoints

  TIMED("revsrc", revsrc::service());
  TIMED("wheel", wheel::service());
  TIMED("speedctl", speedctl::service());
  TIMED("drumlearn", drumlearn::service());
  TIMED("lift", lift::service());
  TIMED("brake", brake::service());
  TIMED("bleeder", bleeder::service());
  TIMED("bleedtest", bleedtest::service());
  TIMED("relaytest", relaytest::service());
  TIMED("calib", calib::service());
  TIMED("airspybook", airspybook::service());   // sensors ever connected: SD + flash
  TIMED("autozero", autozero::service());   // console Z only (autozero.h)
  TIMED("state", state::service());
  TIMED("run", run::service());
  TIMED("ota", ota::service());
  TIMED("serial", console::pollSerial());
  TIMED("telemetry", console::telemetry());
#undef TIMED

  // Dead-man switch: if the operator connection breaks, the drive is released -- any drive
  // mode (speedctl::driving(): also breakaway, direction detection, crawl; until 2026-12-06
  // only the speed control). Evaluate only the EDGE, otherwise every pass would send release().
  const bool alive = !state::operatorGone();   // a run, the bleed test or a sequence goes on (builder 2026-12-09)
  if (g_linkWasAlive && !alive && speedctl::driving()) {
    speedctl::coast();
    console::note("Link lost, drive released");
    Serial.println("# Operator link lost -- drive released");
  }
  g_linkWasAlive = alive;
}
