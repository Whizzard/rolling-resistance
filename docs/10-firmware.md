# Firmware Requirements

What the firmware must do. The *how* is not covered here.

Priority: **M** = must for the first measurement run · **S** = should · **K** = can, later.
As of 2026-11-01, first version as dictated.

## 1 Principles

| | P | Requirement |
|---|---|---|
| G1 | M | No `delay()` in the main loop path; the state machine is non-blocking. |
| G2 | M | ISRs are short: timestamp into ring buffer, nothing else, `IRAM_ATTR`. |
| G3 | M | Without a valid calibration factor **no** forces and no Crr are output, only raw values: `settings::calibrated()` is false while the active factor (NVS, else `LOADCELL_N_PER_COUNT`) is 0, and a new factor is taken only within 0 < k < `LOADCELL_NPC_MAX`. |
| G4 | M | All physical constants come from `config.h`, no literals in the code. |
| G5 | S | Every operating mode is reachable via the serial console, even without a control panel. |

## 2 Test Mode

Purpose: commission motor and mechanics before measuring.

| | P | Requirement |
|---|---|---|
| T1 | M | Switch the motor on and off. |
| T2 | M | Adjust the target speed via **Up/Down**. |
| T3 | M | Step size **1 km/h and 5 km/h**, switchable. |
| T4 | M | Setpoint range **0 to 80 km/h**, limited by `MAX_DRUM_RPM`. Above the release per [07-safety](07-safety.md) §5 the firmware refuses the setpoint. |
| T5 | M | Display **setpoint and actual speed** simultaneously. |
| T6 | M | Display **circumferential speed in km/h and rotational speed in rpm**. |
| T7 | S | Display the raw value of the load cell so the torque path can be checked. |
| T8 | S | Setpoint is set to 0 when leaving test mode. |

## 3 Operation

**Five-way switch with five buttons plus separate emergency stop.**

| | P | Requirement |
|---|---|---|
| B1 | M | Buttons **Up / Down / In / Out**, each to ground, internal pull-up. |
| B2 | M | Fifth button **Center = Confirm**. Decided and wired, `PIN_BTN_OK` = GPIO 39 ([04-hardware](04-hardware.md) §12.3). |
| B3 | M | Debounce in software, no RC in the signal path. |
| B4 | M | Holding Up/Down repeats with autorepeat. |
| B5 | M | **Step size 1 or 5 km/h** via In/Out or a mode switch, not via a hidden key combination. |
| B6 | M | The **emergency stop is not a button on the five-way switch** but the positively opening mushroom switch in the power path ([07-safety](07-safety.md) §3). The firmware has no input for it (the feedback `PIN_ESTOP_FB` was never wired and was removed on 2026-12-07); it detects the emergency stop from the missing motor current ([07-safety](07-safety.md) §4). |
| B7 | S | The same navigation via the serial console, so work is possible without a control panel. |

Form factor: **five-way tactile switch** (navigation switch, e.g. ALPS SKQU), one component,
five contacts, common ground. Alternatively five individual buttons. **No** analog
joystick breakouts: they output a voltage, not five contacts.

## 4 Emergency Stop

| | P | Requirement |
|---|---|---|
| N1 | M | Can be triggered at any time and from any operating mode. |
| N2 | M | **Sequence: first disable the driver, then drop the relays.** The phases must not be shorted while the motor controller is still driving. Since 2026-12-06 `brake::engage()` releases the controller itself, the drive control keeps it released while the relays are dropped (slow drives end), and the relay pulse test is refused or aborted while any drive mode is active. |
| N3 | M | Relays dropped = phases shorted = braked. Measured 2026-11-01: about **25 s** from over 400 rpm. |
| N4 | M | The state holds until the drum stands still and then clears itself (since 2026-11-23; previously latching with acknowledgement). |
| N5 | M | The same state is reached by the shutdown criteria in [07-safety](07-safety.md) §4. |
| N6 | M | On reset the relays are dropped, so the stand is braked (R2 at the gate, hardware). Since 2026-11-25 the firmware energizes them in `setup()` and keeps them energized; it drops them only for a stop, at any speed since the evening of 2026-11-25 ([04-hardware](04-hardware.md) §9.4). |
| N7 | M | **Since 2026-11-25 (`brake.cpp`):** the firmware drops the relays itself for every stop (until the evening of 2026-11-25 only above 40 km/h) (large descents within a run: one relay pulse each, released again before standstill by `releaseEarly`; the first attempt with a full stop made the weighing arm rattle), in the order of N2 (`RELAY_DRIVER_OFF_MS` after releasing the controller), and pulls them in again after `RELAY_RELEASE_STILL_MS` of standstill. While it has dropped them, the criterion "no motor on the controller" is muted and nothing is driven: a new target during a STOP becomes a descent (since 2026-12-03 -- the relays let go at the target, then the drive picks up once the controller speed matches the drum marks), the slow drives (breakaway, crawl) end; in FAULT a target is refused. The hand emergency stop stays detected. Only with `RELAY_BRAKE_WIRED`. Circuit [04-hardware](04-hardware.md) §9.1, behaviour §9.4. |

## 3.1 Web UI over Wi-Fi

| | P | Requirement |
|---|---|---|
| W1 | M | The stand serves the web UI **itself**, via its own access point. No internet, no router, no app ([04-hardware](04-hardware.md) §13). |
| W2 | M | **The same command vocabulary as the serial console.** `/api/cmd?c=…` passes the string on to the same parser; there is only one list of commands (G5). |
| W3 | M | **Dead-man switch**: without a heartbeat from the operator's computer, the drum coasts and the guided run stops the current step ([07-safety](07-safety.md) §4, §4.y). Every drive mode (`speedctl::driving()`: speed control, breakaway, direction detection, crawl; since 2026-12-06), and the shutdown criteria run whenever it is true. |
| W7 | M | **One operator, any number of viewers** (builder, 2026-12-02): a new client sees a status page only (speed, pressure, run step, progress, time left, sync). *Take control here* at the bottom takes the control lease while it is free and opens the full UI; a taken lease stays taken. Below. |
| W4 | S | The same file is served by the stand and by `tools/fake_stand.py`, which simulates the stand for work on the page. The page has no numbers of its own: times, tolerances and display filters come from `config.h` through the `ui` block of /api/state (viewers: /api/status); only `BOOT_MS` paces the requests before the stand's first answer (2026-12-06). |
| W5 | S | Refresh display values at most **5 times per second**. The HX711 delivers 80 SPS; the display shows the moving average over 40 values. A number jittering at 80 Hz is neither readable nor meaningful. |
| W6 | K | Designed for an **iPad in landscape** in kiosk mode, but usable down to phone width. |

**Control lease, since 2026-12-02** (`calc/lease.h`, `webui.cpp`). `POST /api/control` hands out a
token, which the page stores and sends as header `X-Ctl` (download links: argument `k`; a cookie did
not come back from the iPad); a page whose
token is no longer valid gets 403 and drops to the status page. **The lease is for the UI only, no
security** (builder): a request without a token is an API client. It reads everything (state, run,
files, profiles, calibration book) and writes settings, calibration and wheel data
(`calc::settingsCmd`, `/api/profiles`) without the control. While a run is open or the drum is
driven it gets 409 for writes and for large downloads, because a download holds the single-client
server and the operator's polls would wait. Driving, runs, formatting, reset and the network need
the control; STOP (`s`) is taken from anybody. The holder checks in with every request;
silent for `CONTROL_FREE_MS` the lease is free for others, until then and as long as nobody takes
it the old holder goes on. Viewers see who holds it (device and browser from the User-Agent, IP); *Override*, small under the
button, takes it after a question in the page. Closing the page gives it back after
`CONTROL_BYE_MS` (a reload keeps it; not while the drum is driven). *Release control* in Setup → Network, refused while the drum is driven.
An iPad takes a free lease by itself (builder 2026-12-03, `autoTake` in index.html): the first one gets it, it never overrides, and not again after *Release control* until the page is reloaded.
The token lies in the page's `localStorage` (key `ctl`).
The holder keeps the lease over a restart or an update (copy in RTC memory, `calc::LeaseKeep`, no flash write); a power-off clears it. USB and the WLAN update do not need it. Viewers see the "Updating" box too, without Cancel.

The viewer shows every passive element of the control page (builder 2026-12-10): speeds and rpm,
wheel lift, bleeding, the load cell and drive tiles, temperature warnings, the end-stop test, the line
of a manual sequence, the recording, and the run's progress. Each comes from one field function in
`statejson.cpp` (`liftFields`, `bleedFields`, `spinFields`, `seqFields`, …) that both JSONs use, and
is painted by one function in the page for both views. **Bleeding** at the AirSpy tile (`bleed`: [mode,
target bar]): a pulsing drop while the valve is pushed (a pass of the dosing loop, Manual Bleed, or held
pressed), a still drop while the loop waits for the wheel pulse, a gauge while the AirSpy settles to
judge a dose; the target beside it while a dosing loop runs (run step or Setup test).

Viewers must not disturb a measurement:

- `/api/status` is small, built at most once per `WEBUI_VIEW_POLL_MS` for all viewers together,
  touches neither SD nor flash files, and does not count for the dead-man check.
- While somebody measures or drives, others get only text files up to `TEXT_VIEW_MAX_BYTES`.
- The library serves one client at a time. A connection without a request gives way after
  `WEBUI_SILENT_MS` when another client waits (library: 5 s), and the page itself is dropped after
  `WEBUI_PAGE_SEND_MS` if a client does not take it (library: up to 10 s).
- As before the web server has its own task on core 0; control and measurement run on core 1.

**Status push over a WebSocket, since 2026-12-06** (`webui.cpp`, library `links2004/WebSockets`).
Every page keeps one connection on `WEBUI_WS_PORT` instead of opening a new HTTP request every
`WEBUI_POLL_MS`. The stand pushes `S` + the /api/state JSON to the holder every `WEBUI_POLL_MS` and
`V` + the /api/status JSON to the others every `WEBUI_VIEW_POLL_MS`; each JSON is built once per
period for all. The page sends `k <token>` (who it is, again after taking the control) and
`a <local time>` every `WEBUI_WS_ALIVE_MS`; the holder's `a` is its dead-man check-in and sets the
clock, as `/api/state?now=` does. Commands, files, run JSON and the page itself stay on HTTP.

- **Fallback.** The page learns port and times from /api/status. Without a push for
  `WEBUI_WS_STALE_MS` it closes the socket and polls as before; it tries again after
  `WEBUI_WS_RETRY_MS`. During an update transfer the pushes go on (`serveAll`).
- **Never blocking.** The library does the handshake and reads; it waits at most `WEBUI_WS_READ_MS`
  for the rest of a line or frame (its `WEBSOCKETS_TCP_TIMEOUT`, 5 s by default). The pushes are
  written by `webui.cpp` with `MSG_DONTWAIT`, as the page itself. A frame that does not get out is
  finished in the next turns and the page skips updates meanwhile; a page silent or blocked for
  `WEBUI_WS_SILENT_MS`, or stuck in the handshake that long, is dropped by closing the socket, without
  the close frame the library would write blocking. No library heartbeat: its pings could cut into a
  half-written frame.
- **Resources.** At most `WEBUI_WS_MAX_CLIENTS` standing connections, further pages poll; the
  library is built with that many slots and refuses more (`web/embed_pio.py` passes the two
  library macros from config.h). Each holds one lwIP socket (16 in all: HTTP, DNS, mDNS, WS
  listener, upload and OTA share them) and a 7 kB frame buffer in PSRAM; the slots take 0.8 kB of
  internal RAM. lwIP may put its send
  buffers in PSRAM (`CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP`). Less radio time than polling, which
  leaves more air for the BLE tire sensor sharing the antenna (coexistence).
- `tools/fake_stand.py` serves the same push on its port + 1.

**Web server in its own task, since 2026-11-23.** The Arduino library blocks for up
to 5 s when a browser opens a connection but sends nothing, which iOS does as a
precaution. In the main loop, control stalled for 2.8 s as a result, the motor
controller's dead-man (300 ms) tripped, and two starts aborted. DNS, web server and
JSON building therefore run in their own task on core 0; commands from the browser
go through a queue to the main loop. Nothing is actuated from the network task. The
longest loop iteration is shown by `i`.

**The LCD is thus optional.** `display::present()` is false if nobody answers at
its I²C address; then everything runs via console and web UI (LCD dropped for good 2026-12-23). The LCD shows the same
once more; it replaces nothing and nothing depends on it.

## 4.1 Status LED

| | P | Requirement |
|---|---|---|
| L1 | M | The DevKit's RGB LED shows the network only (since 2026-11-30; before: operator connection and raw-data recording). No startup animation: the indicator is up a few milliseconds after start and says more. The board's red LED is the power LED and cannot be switched. |
| L2 | M | First match wins (builder, 2026-11-30): **steady green** = a browser checks in; **steady red** = network fault (home WLAN without internet — the last upload, push or NTP connection failed —, fell back to the access point although the home WLAN is wanted, or the access point did not start); **blue blinking** = looking for the home WLAN; **steady blue** = WLAN up (home WLAN or own access point in autark mode). Nothing about the drum or the raw data. Written only when the colour changes; `neopixelWrite()` occupies the RMT and takes about 30 µs. |
| L3 | M | The animation is **non-blocking** (G1): `statusled::service()` runs from `loop()`, there is no `delay()`. |

Constants in [03-parameters](03-parameters.md) §8; the pin question v1.0/v1.1 is listed
there as TBD.

## 4.2 Structure and Host Tests

**Modules, as of 2026-11-25.** `main.cpp` holds `setup()` and `loop()` and nothing
else; the console (parser, help, status line, telemetry, the error text for the UI)
is `console.cpp`, the `/api/state` JSON is `statejson.cpp`, the steady-state live
values are `live.cpp`. The drum speed from the controller is computed in exactly one
place, `drivespeed.cpp`; `revsrc` (marks or controller) and `speedctl` both read it,
and everything above `revsrc` asks only `revsrc`. Refusals and faults go through
`logger::fail()`, so the UI colours by that flag and no longer by the first word of the
text. The end of a sequence is delivered to `run.cpp` on the next `state::service()`
tick, never from inside the state machine's own call.

### Host tests

Since 2026-11-25 the pure arithmetic lives in Arduino-free headers under
`firmware/src/calc/` — least-squares line and standard deviation (`linfit.h`), the
loss-model correction (`loss.h`), the spin-down normal equations (`spindown.h`), the
time format (`timefmt.h`) and the JSON string escape (`json.h`). Until then the same
regression stood five times in the firmware with five different degeneracy guards.
The firmware calls these headers; so do the tests:

```sh
cd firmware && pio test -e native          # Unity, 73 cases (2026-12-06) + the VESC frame test
.venv/bin/python -m pytest analysis -q     # crr.py: header, loss model, plateau statistics, drift
tools/report_pdf/check.sh                  # report PDF of every run in data/sd/vmrr: no nan/inf, two pages
```

**Lessons as tests (2026-11-28).** Every fault found on the stand or in the logs gets a host
test next to the fix, named after what went wrong:

| Header | Fault | Tests |
|---|---|---|
| `calc/settle.h` (state.cpp SPINUP/SETTLE) | run 2026-11-28-1709: steady judged against the ramp, points at 60 and 100 km/h taken while accelerating; an unreachable target (ramp only `SPEEDCTL_LEAD_KMH` ahead) would have hung in SPINUP; run 2026-11-28-2011 (review 2026-11-29): in the band but still creeping at 0.03 km/h/s, now also net dv/dt < `SETTLE_DVDT_KMH_S` | `test_settle_*` |
| `calc/wheelmodel.h` (profiles.cpp, wheel.cpp, tools/report_pdf) | wheel model fitted with the estimated J_wheel; UI rounding of J must not drop a model; 0.8485 instead of 1.524 m wheel circumference stored from the end of a spin-down | `test_wheel_*` |
| `calc/runid.h` | 40 + 12 + 16 characters did not fit the 64-byte id, the time stamp was cut | `test_run_id_length` |
| `calc/runtime.h` (run_json.cpp etaS, state.cpp samples) | remaining time of the guided run (2026-11-29): window of the last three runs, plateau change = settle + rate · Δv, never a negative rest | `test_runtime_*` |
| `calc/runstats.h` (run.cpp, run_report.cpp, run_json.cpp) | review 2026-12-06: the u(Crr) budget, drift and reference statistics lived untested in run.cpp | `test_runstats_*` |
| `calc/warmup.h` `WarmAvg` (run.cpp warm-up) | review 2026-12-06: a live value without Crr (no wheel load) counted as Crr 0 in the minute mean | `test_warmup_minute_mean` |
| `calc/report_pdf.h`, `calc/pdfw.h` | a plateau without a valid point broke page 1 (NaN in the path); NaN printed in the header | `test_pdf_*`, `tools/report_pdf/check.sh` |

Not covered by a host test: the stack overflow of the loopTask when the stand wrote the PDF
(frame sizes differ on the host); the PDF is no longer written on the stand.

The expected values in the tests are computed independently (an exact line, a
spin-down integrated from known A₁/B₁/J, calendar dates, a power balance for the
wheel loss), not with the function under test. `pio run -e esp32s3` remains the
compile check; both belong before a commit.

**Keys, since 2026-11-25.** The JSON of `/api/state` and `/api/run`, the NVS keys and
the header keys of the run CSV are English throughout (`target`, `driving`, `sensors`,
`cal`, `taring`, `mWheel`, `uWheel`, `relayBrake`, `ctrlTarget`, `U_wheel`,
`J_wheel_src` = `meas`/`est`, NVS namespace `teststand`). The NVS namespace change
drops the values stored before: calibration factor, circumference, models and wheel
mass have to be entered again once — accepted during development.

**Run files as one archive.** `/fs/<medium>/vmrr/<id>?zip=1` delivers all files of the run's
session directory (protocol, points, raw log) as a stored (uncompressed) ZIP built on the
fly (`calc/zip.h`, `calc/crc32.h`); the report step links to it (§11.7).

### Drive model and tunable control values (as of 2026-12-07)
The loop proper is `calc/speedloop.h` (Arduino-free, host-tested against a plant model in
`test/test_speedloop`); `speedctl.cpp` keeps the hardware around it. It plans the reference speed
(calc/accel.h `Planner`): the acceleration changes by at most `SPEEDCTL_JERK_KMH_S2` per second,
stays below a limit that starts from the model (force target over J) and is trimmed along the force
and current headroom, and fades to zero on the target. Feed-forward: duty = (back-EMF + R_eff·I)/Vin
with I = (J·α_plan + M_load)/kt, the load from the motor current minus what accelerates the drum
(`SPEEDCTL_R_EFF_OHM`, `SPEEDCTL_LOAD_FF`). The PI trim only corrects the model (no D part since 2026-12-07, run -2015); P and I act on the
same error, the I part stops only at a limit it presses against (the hold while the plan
accelerated and the measurement-lag shift went on 2026-12-08: less overshoot in the sim). Never below
the no-load duty of the actual speed (no regeneration). J is the learned drum inertia plus the wheel
seen from the drum while it turns; it is measured in every run-up from the momentum it took (JFit,
from `SPEEDCTL_DVDT_MIN_KMH` to `SPEEDCTL_J_FIT_HOLD_S` after arrival; the load comes off with the
torque of the hold). The torque is the load cell's where it is calibrated, so J is the one the cell
sees, as the point correction needs (2026-12-08 live: the cell read 7.5 % more than the calculated
kt·I, J 1.76 against 1.6); without calibration kt·I and learned into the drum's share (below). State JSON `jDrive` (J in use),
raw-log note `event jfit J=... wheel=... J_drum=...`. Live 2026-12-07,
drum 2.0 lifted: J 1.6 against 1.82 assumed; on 1.82 the drum hung 0.5 km/h below the target, then
went 0.6 over.

**Nothing fixed about the drum but its circumference** (builder, 2026-12-08). Learned and stored per
drum circumference (NVS): the drum inertia from every run-up (the wheel's share taken off while its
sensor pulses; point correction, auto zero, coast time, protocol), the idle loss from every free
coast-down with the wheel lifted (fallback where no baseline was measured, calc/coastfit.h, raw note
`event coastloss`), the marks per revolution from the motor (direct drive, calc/markslearn.h, raw
note `event marks_learned`; only from evenly spaced marks). `CELL_INERTIA_KGM2`, `DRUM_LOSS_*` and
`MARKS_PER_REV` are start values for a drum not seen yet. State JSON `jDrum` (learned, null before). Setup shows what is learned on the drum
set (J with its run-ups, marks, coast-down; JSON `jDrum`, `jRuns`, `dMarks`, `dLoss`), "Reset
learned" forgets it (console `dx`, not while driving), and "Learn drum" (console `b`,
calc/drumlearn.h, JSON `dLearn`) does it in one go with the wheel lifted: `DRUMLEARN_RUNS` run-ups
to `DRUMLEARN_KMH`, each held until JFit measured and `DRUMLEARN_HOLD_S` at speed, relay stop
between, the last coasts down freely (one run-up since 2026-12-08: about 2 min; it is optional, a new drum can be measured at once, the measuring runs refine J, marks and idle loss). A STOP, a new target or a fault ends it. Until 2026-12-07 the load came from hold
duties learned per mode, and four conditions froze the I part: a drum heavier than learned stuck
1.1 km/h below the target (logbook 2026-12-07).

The control values can be changed on the stand without flashing (`tune.h`, NVS namespace `tune`):
console or `/api/cmd` `K<key>=<value>`, `K<key>=` resets to the config.h default; the state JSON
lists them as `tune` ([key, value, default, unit]). Keys: `ki`, `kpp`, `jerk`, `amax`,
`ftgt`, `lff`, `aup`, `adown`, `lead`, `lag`; range per [03-parameters](03-parameters.md) `TUNE_RANGE`.

## 5 Diagnostic Pages

One page per sensor, individually selectable. Purpose: during assembly, check
**whether** a sensor switches, and **how well**.

| | P | Requirement |
|---|---|---|
| D1 | M | Every page works **at standstill while turning by hand**; individual pulses become visible, not just an average. |
| D2 | M | Every page shows a **pulse counter**, individually resettable. |
| D3 | M | Display is **4 × 20 characters**. If a page does not fit, it is paged, not shortened. |

### 5.1 Raw Values Overview

| | P | Requirement |
|---|---|---|
| D4 | M | **One page with all sensors at once**, each as a raw value: drum marks, motor Hall, wheel, optical sensor, load cell. |
| D5 | M | Digital sensors as **level and counter**, the load cell as **raw value in counts**, unfiltered, uncalibrated. |
| D6 | M | Update at least 5 times per second so that turning by hand becomes visible. |

The purpose is the wiring test: one glance to see whether every channel is alive at all.

**As of 2026-11-22:** the digital sensors (D4, D5 without optical sensor) are available in
the web UI under *Setup → Hall sensors* as counter, time since the last pulse and
level, 5 times per second (D6), counters jointly zeroable with `g`
([04-hardware](04-hardware.md) §14.1). The load cell stands next to it as a raw value under
*Calibrate load cell*.

### 5.2 Drum Marks: Rotational Speed and Even Spacing

| | P | Requirement |
|---|---|---|
| D7 | M | Rotational speed in **rpm with one decimal place** and circumferential speed in km/h, for comparison with a handheld tachometer. |
| D8 | M | **Pulse count per revolution** against the target of 8. Any deviation means: a mark is not switching or is bouncing. |
| D9 | M | **Angular deviation per mark** against the ideal 45° pitch, in degrees **and** in mm on the circumference. |
| D10 | M | **Figure of merit**: largest magnitude and standard deviation over all eight marks. |
| D11 | S | **Pulse width per mark** in degrees. A noticeably narrower mark means too large an air gap or a weak magnet; this is the measure of switching margin. Requires evaluation of **both edges**. |
| D12 | M | Averaging over ≥ 50 revolutions at steady rotational speed; valid only on a plateau, not during the ramp. |

```
φ_i = 360° · (Σ_{k≤i} t_k) / T_U  −  i · 45°
```

Admissible because ω changes by at most 0.15 % within one revolution
([09-measurement-theory](09-measurement-theory.md) §1.7). The same φ_i form the correction table from
[04-hardware](04-hardware.md) §8.5, measured instead of drilled.


**Glitch filter** (builder 2026-12-10, while the lift actuator is not suppressed): Setup → Sensors,
checkbox *Glitch filter 12 µs* (console `gf1` / `gf0`, NVS `hall_pcnt`). Drum and wheel edges then come
from the pulse counters (PCNT units 0 and 1 on the same pins, falling edge, filter
`HALL_PCNT_FILTER_US`) instead of the GPIO interrupt; the evaluation after the edge (echo and crosstalk
checks) is the same. Takes effect at once; the raw log notes `event hall_glitch_filter on|off` and its
metadata `setup.hall_glitch_filter_us` (0 = off).
The counters' interrupt is IRAM-flagged and runs during flash writes too: everything it calls must be
in IRAM (`esp_timer_get_time`, not Arduino's `micros()`, which is in flash and crashed the stand on 2026-12-10).
### 5.3 Further Sensor Pages

| | P | Requirement |
|---|---|---|
| D13 | – | ~~**Index**~~: dropped 2026-12-07, no index Hall (the 8 marks count the revolutions). |
| D14 | M | **Motor Hall**: counter and **pulses per drum revolution**; dropped 2026-12-23: the motor Hall was never wired to the ESP32. |
| D15 | S | **Wheel**: counter, rotational speed, pulses per revolution. *Counter and rotational speed available since 2026-11-22, plus since 2026-11-23 the effective wheel circumference from the speed ratio, integrated over a window of steady running ([04-hardware](04-hardware.md) §14.1).* |
| D16 | S | **Light barrier**: state and edge counter. |

### 5.4 Load Cell

| | P | Requirement |
|---|---|---|
| D17 | M | **Raw value** in counts, unfiltered. |
| D18 | M | **Mean, scatter and peak-to-peak** over the last N values. |
| D19 | M | **Smoothing N adjustable at runtime**, effect on the scatter immediately visible. This is how `AVG_REVS_PER_POINT` gets substantiated instead of estimated. |
| D20 | M | **Actual sample rate** in SPS, so it becomes apparent when the RATE pin is set to 10 instead of 80 SPS ([04-hardware](04-hardware.md) §5.5). |
| D21 | S | **Drift since the last tare**, in counts and in minutes. |
| D22 | S | After calibration additionally in **N and Nm**. |

### 5.5 Motor

Values from the motor controller via UART. Turns the motor controller into a second measuring instrument.

| | P | Requirement |
|---|---|---|
| D23 | M | **Rotational speed** from the motor controller, converted to mechanical rpm; cross-check against the drum marks. |
| D24 | M | **Motor current and input current**, **bus voltage**, **duty cycle**. |
| D25 | M | **Controller temperature** and, once A5 is settled, **motor temperature**. |
| D26 | M | **Motor controller error code** in plain text. |
| D27 | S | Consumed Ah and Wh since start of the run. |
| D28 | S | Compute **torque from current** (`M = kt · I`) and place it next to the torque from the load cell. |

> D28 is the most valuable line on this page: two mutually independent torque
> measurements. It does not replace the load cell, since kt is only known to 10 to 20 %
> and is temperature-dependent, but a deviation by a factor of 2 shows up immediately.
> Requires kt from A13 and the pole count from A4.

## 6 Load Cell Calibration Mode

As of 2026-12-21: two methods (`calib.h`, Setup → Calibration, console `C…`), chosen with a
switch before the zero. **Stirrup** (since 2026-11-28): the arm is lifted off the Bowden cable,
a stirrup hangs on the cable and stays on during the zero; the weights hang in the stirrup.
`F = m · g`, no lever ratio; [09-measurement-theory](09-measurement-theory.md) §5.1. **Drum edge**
(since 2026-12-21): the arm stays in place, the printed stop on it holds the rotor, the weight
hangs on a thin string from the hook at the drum edge ([04-hardware](04-hardware.md) §20);
`F = m · g · (R + d/2) / arm` with R from the drum circumference and d the string diameter
entered at the start. The factor stays N at the cell per count; it holds only for the arm it
was made with.

| | P | Requirement |
|---|---|---|
| W1 | M | Zero with the stirrup on, mean over `CAL_AVG_MS` (5 s, about 400 values) at rest. Done. |
| W2 | M | The masses are buttons (stirrup `CAL_MASSES_G`: 200, 500, 1000, 2000 g; drum `CAL_DRUM_MASSES_G`: 200, 500 g; 1000 g dropped 2026-12-23, it lies in the end stop's range), each with its absolute cell load in % FS; the console takes any mass (`Cm<kg>`). At the drum masses up to `RUN_STOP_MAX_PCT` absolute are accepted; a button above the stop's lower limit is marked. Done. |
| W3 | M | Each load read the same way, factor from a least-squares line `counts = a + b·F`, `k = 1/|b|`. Done. |
| W4 | M | The factor is shown with its change against the old one; **Accept** stores it in NVS with a calibration record (ver 2) and a row in `/vmrr/calibration.md` on the SD and in the flash (mirror, so the history survives without a card; the flash row is skipped while the drum turns). The two books are compared at every SD mount and after every calibration; rows one side lacks are added from the other. Setup → Calibration → **History** shows the factor over time (% against the latest) and the last rows. After **Evaluate** a verdict: *Do not accept* when linearity, hysteresis or zero return exceed the calibration's share of the budget (`UNC_K_REL`), when only one load was read, or when a load above the stop's lower limit falls short of the line (arm on the end stop); *Accept after a repeat* when the factor moved more than that against the last calibration of the same method; else *Accept*. Shown with it: change against the factor in use, the last calibration of the same and of the other method (book). The temporary method comparison (Compare, 2026-11-28) was dropped 2026-12-21; its readings stay exportable from History while the browser keeps them. Entering the factor into `config.h` stays manual. |
| W5 | S | Linearity: largest residual of a load in % of that load and in % FS; graphic of counts against load (fit line) and of the residuals per load (±2 σ of the mean as a bar). Done 2026-11-28. |
| W6 | – | Dropped with the lever calibration (2026-11-28). The cell arm enters every torque and is measured separately (A12 in [06-open-questions](06-open-questions.md)). |
| W7 | K | Creep: leave the load on for 5 min, log the deviation. Open. |

Console: `C0` start with the stirrup (reads zero) · `C0d<mm>` start at the drum edge, string
diameter in mm · `Cm<kg>` read with this mass · `Cz` zero again ·
`Ce` evaluate · `Ca` accept · `Cx` cancel. Allowed outside a run with the cell responding.
`calib::validity()` before every run: a stirrup calibration is valid for any cell arm, a drum
calibration only for its own (`CAL_ARM_SAME_M`); HX711 rate and gain must match; a factor from the lever calibration (record ver 1, before 2026-11-28) or without
record counts as "conditions unknown". Dropped on 2026-11-28: `k<kg>` (single point),
`K<kg>` (check-weight mass), `b<m>` (calibration arm), the check weight in the run.

## 7 Measurement Page

The page on which everything that matters is shown during a run.

| | P | Requirement |
|---|---|---|
| L1 | M | **Rotational speed** in rpm and **circumferential speed** in km/h, each as **setpoint and actual value**. |
| L2 | M | **Power in W**. As long as the cell is not calibrated, the **electrical** power from the motor controller, explicitly labelled as such. |
| L3 | M | **Motor current** and **motor temperature**. |
| L4 | M | **Speed state**: steady / accelerating / braking. |
| L5 | M | **dv/dt numerically** in km/h/s, not just as a symbol. |
| L6 | M | Crr, as soon as `LOADCELL_N_PER_COUNT` is set. |
| L7 | S | Remaining hold time on the plateau. |
| L8 | S | Tire pressure and wheel load, as entered before the run. |
| L12 | M | Compute and display the **rolling radius `r_wheel` from the speed ratio** `r_drum · n_drum / n_wheel` instead of having it entered. Averaging over ≥ 30 s on a plateau. |
| L13 | S | The ratio as **slip monitoring**: a deviation from the settled value by more than 1 % reports a slipping tire. |

### 7.1 When the Speed Is "Steady"

Not by eye, but by threshold. A residual acceleration produces, via
`M = J · dω/dt`, an apparent torque that goes directly into the result:

```
1 % of the signal of a good racing tire  = 0.012 Nm
α = 0.012 / 1.94 kg·m²                   = 0.0062 rad/s²
dv/dt                                    = 0.010 km/h/s
```

With drum 1.x (J = 1.94 kg·m², r = 0.4523 m). Drum 2.0 (J 1.565 learned, r = 0.467 m) gives
0.013 km/h/s; the limit stays at 0.010, the stricter.

| | P | Requirement |
|---|---|---|
| L9 | M | The apparent torque is **subtracted per point**: `M = M_raw − J_eff·dω/dt` with the net acceleration as the slope of the regression line v(t) over the point (since 2026-11-24, `state.cpp`). Residual: `UNC_J_REL` = 3 % of it (5 % until 2026-11-29). |
| L10 | M | Measurement points whose inertia-correction residual `UNC_J_REL · |M_inert| / |M|` reaches `POINT_INERT_RESID_MAX` = 0.2 % of M (since 2026-12-13, builder and Julian Kraft; calc/settle.h `pointValid`; before, and still in the baseline run, a net acceleration above `POINT_DVDT_NET_MAX_KMH_S` = 0.02 km/h/s, 0.2 km/h/s until 2026-11-29) are **marked invalid**, in the display, in the report (W03) and in the CSV row. Peak |dv/dt| and M_inert are listed per point alongside. |
| ~~L11~~ | — | The tighter window has been dropped: the correction replaces it. |

For perspective: over an averaging window of 10 revolutions at 60 km/h (1.7 s),
0.010 km/h/s is just **0.017 km/h of drift**, i.e. 0.03 % of the speed. The plateau
has to stand more precisely than one would assume, which is why the value belongs on the page and not
in the analysis afterwards.

### 7.2 Guided run window (as of 2026-12-02)

Started with *Measure* at the top right, set apart from the tabs and present on both (*Back to
run* while a run is active). One page per step: title, the steps of the run as a bar
(done green, with a warning orange, current blue, stopped or aborted red), "Step k of N" and the
remaining machine time. Pages: create run, system check, zero, no-load + wheel coast-down, wheel
down/load, warm-up, reference + plateaus, reference after, stop, after-run; the wheel-model page
only when the model is missing, the visual check is gone.

**Remaining time** (`calc/runtime.h`, `run_json.cpp` `etaS`): machine time only, no waiting for
buttons. state.cpp records per run the plateau changes (seconds from the end of the last point to
the first point at the new speed, with Δv and whether the wheel is on the drum), the duration of
every point (as km/h · s), braking to rest and the wizard spin-up; run.cpp the warm-up. Warm-up page (2026-11-29): graph of W and Crr over the elapsed time — minute means of the stand, live trace of the browser, the settle band. Load arm on its stop (2026-11-29, `live.cpp`, `calc/armcheck.h`): at steady speed the raw cell torque is compared with kt·I_motor in `ARM_WINDOW_MS` windows; outside `ARM_RATIO_MIN`…`ARM_RATIO_MAX` → W25 and a red line in warm-up and plateaus, measuring points outside the band invalid; the run goes on (the arm can be freed while it runs). Every window as `event arm` in the raw log. At the end
of a completed run the per-key means go into a window of the last three runs (NVS key
`run_timing`, one write per run, drum still) and to `/vmrr/timing.md` on the SD. Start values
`RT_*` in config.h, measured from the console logs of 2026-11-28 (`analysis/run_timing.py`).

**STOP and FAULT** end only the current step (`stepStop`, W23); see
[07-safety](07-safety.md) §4.y.

**Automatic pressure series** (2026-12-03): step 16 `S_BLEED`, decisions in `calc/bleed.h` (host tests
`test_bleed_*`), servo in `bleeder.cpp`, console `V<us>` / `V0`; entries `Rmf` end pressure, `Rmg`
step, `Rmj` window. Procedure [05-test-procedure](05-test-procedure.md) §B9b, events `bleed`, `bleed_model` and `bleed_giveup`.

*Servo positions* (2026-12-07): settings `bleedZeroUs` / `bleedPressUs` (NVS keys `bl_zero`, `bl_press`,
with time stamps, cleared by a settings reset; defaults `BLEED_ZERO_US` / `BLEED_PRESS_US`, 0 = not
taught). Commands, parsed by `calc::bleedServoParse`: `V<us>` moves (`V0` signal off), `Vz<us>` /
`Vp<us>` store rest / press and move there (0 forgets; since 2026-12-09), range `BLEED_US_MIN` … `BLEED_US_MAX`; full control also while the drum turns
(builder 2026-12-09), all but `V0` refused only while the run's `S_BLEED` or the bleed test doses ([07-safety](07-safety.md) §4.x);
`Vo` (Manual → AirSpy *Bleed*): with the wheel turning one valve pass timed from the magnet, as a dose makes it; standing, open and close at once straight on the servo, `BLEED_MANUAL_MS` (builder 2026-12-11;
`bleeder::blip`); any position but rest is
held with the signal on. They need the
control lease. `/api/state` `valve`: `usMin`, `usMax`, `usStep`, `usCoarse`, `at` (pulse last driven), `zero`, `press`, `sh` (Manual Bleed under way); stamps `bl_zero`, `bl_press` in `chg`. *Setup → Valve servo*
(right under *Wheel lift*): buttons −50 −10 Mid +10 +50 µs for **Rest** and **Press** change the stored position and move the servo there live
(`Vz` / `Vp`; Mid = middle of the range; builder 2026-12-09: sliders were jerky, no separate store), *Activate* drives to the
stored position without changing it (`V<us>`), *active* marks the position last driven to. *Bleed test* (builder 2026-12-09, `bleedtest.cpp`; a whole series since 2026-12-12): one pressure
series' letting-down **with the run's parameters and order**, without measuring: start (empty = the tire as it is), end,
step (default `BLEED_STEP_BAR`) and window (default `BLEED_WIN_BAR`) as in the run form, checked by `calc::bleedPlanError`
as the run checks them. *Test* (`Vb<start>,<end>,<step>,<win>`) runs the drum to `BLEED_KMH` with `state::startHold`
(with the lift: up, spin, down at `LIFT_LOWER_KMH`), lets the tire down to the start pressure first when it is above its
window (as `run.cpp startFirst`), then stage by stage (`calc::bleedNext`) to the end with the **same dosing loop as the
run** (`bleeder::Doser`, shared with `S_BLEED`; air volume from the ETRTO of the last run inputs; the valve constant from
the probe dose carried from stage to stage as in a series), then stops the drum; *Stop* (`Vx`) or the stand's STOP end it.
Unlike a run there is no warm-up and no measurement between the stages (the tire stays cool). **Every test is recorded**
(builder 2026-12-12): a raw log of its own unless one runs already, with the AirSpy readings and wheel edges, and as
note lines `event bleedtest start|stage|reached|done|stop|giveup`, every judgement (`event bleedtest try=… out=… c=…
cdose=… drop=… settle_ms=…`, `bleeder::Doser::log`, the same line as the run's `event bleed`) and every valve pass and
push (`event valve_pass` with period and window, `valve press`, `valve zero`, `valve_pass_end`; from `bleeder.cpp`, in
a run's raw log too); the test's lines also go into `events.log`. State JSON `valve.bt` = [phase 0 idle 1 spin 2 dose,
doser phase, target bar, default step, km/h, default window, end bar, stages done, 1 = going to the start pressure].
**A dose of n turns is n valve passes one after the other** (2026-12-10; one pass per dose from 2026-12-09): each
`bleeder::passStart` times the push from the
wheel magnet: valve angle after the magnet (Setup, `Va<deg>`, empty = not set: one whole turn from a pulse) and servo
latency (`Vl<ms>`, default `BLEED_LEAD_MS`) give the window from `BLEED_PASS_HALF_DEG` before the valve minus the
latency to `BLEED_PASS_HALF_DEG` after it (`calc::bleedPassWin`), with the period of the last turn, so it scales with
wheel size and speed. `valve.pa` = [angle, latency ms, max, half
window, last pass from °, to °, latency °]; `valve.bs` = bleed test [start bar, doses, last drop bar, s since the last
dose]: Setup shows start, target, now, to go, doses and the wait.
Set (2026-12-09, NVS `bleed`, a settings reset restores the default): the valve constant is NOT kept (builder: every
valve and set-up differs), every series and test starts with a probe dose of `BLEED_PROBE_TURNS`; the wait for the AirSpy after
a dose is set in Setup (`Vw<s>`, `BLEED_WAIT_SET_MIN_MS` … `MAX_MS`, default `BLEED_WAIT_MIN_MS`; the give-up moves
alike), and the AirSpy lag of the last dose (dose end to steady value, `calc::Bleed::settleMs`) is shown next to it;
`valve.bc` = [wait s, lag s, range s]. **Failures**, run and test alike (`bleeder::Doser`): no AirSpy value or no
steady one within the wait + 90 s, no drop after `BLEED_NO_DROP_MAX` doses, `BLEED_TRIES_MAX` doses, overshoot more than
`BLEED_UNDER_STEP` × the step below the window (less counts as reached) or below the floor (also while pushed), the AirSpy silent while the valve is pushed (released at once), no wheel pulse for `BLEED_PASS_FAILS_MAX` passes in a row (a failed pass is repeated),
speed not reached, the drum stopped (STOP, fault, lift): valve to rest, drum stopped, URGENT push. The test pushes its
result too.

*Dose model* (2026-12-07, `calc/bleed.h`, host tests `test_bleed_etrto_volume`, `_model_dose`,
`_learns_c`, `_fallback`, `_model_run`). The end pressure is at least `BLEED_MIN_END_BAR` gauge, so
the flow through the pushed valve is always choked and the air let out per push is proportional to
the absolute pressure p = p_gauge + `ATM_BAR`. With the air volume V and a valve constant c
[m³ per wheel turn] that belongs to valve and bleeder, not to the tire, one turn gives
Δp = −c p / V, so p(n) = p₀ exp(−n c / V).

- V from the run's ETRTO size `w-bsd` as a torus, V = 2π² R r², r = w/2, R = BSD/2 + w/2
  (40-622: 2.61 l); NAN for anything that does not parse or lies outside `BLEED_VOL_MIN_M3` …
  `BLEED_VOL_MAX_M3`. The torus is too large (the rim takes the inner part); only V/c enters a dose,
  so the error cancels within one tire and only carries over between tire sizes.
- Dose: n = ⌊(V / c) ln(p_now / p_aim)⌋ with p_aim = p_now − gain (bar − target), at least 1, at most
  `BLEED_TURNS_MAX`. After the probe the first planned dose of a change uses `BLEED_GAIN_FIRST` (50 % in
  one go), the second `BLEED_GAIN_SECOND` (80 % of the rest), every later one `BLEED_GAIN` (the rest,
  rounded down; builder 2026-12-10: 80 % at once after a one-pass probe overshot, the passes of a long
  dose let out 1.65 × the probe's rate); each dose after a measured one at most `BLEED_RAMP` × its passes
  (builder 2026-12-11: probe 1, then 2, 4, …, nothing large unmeasured); after a dose without effect
  `BLEED_GROW` × the last one.
- Learning: after every dose with a drop ≥ `BLEED_MIN_DROP_BAR`, c_dose = (V / turns) ln(p_before /
  p_after); within `BLEED_C_MIN_M3` … `BLEED_C_MAX_M3` it is blended into the series' c with weight
  `BLEED_C_LEARN_W` (the first one is taken as it is), and the next dose uses that.
- **c is learned per series, never stored** (builder 2026-12-07): valves and set-ups differ, and even
  the same tire differs between attempts because the slider is re-adjusted each time. A c from an
  earlier series would plan a wrong first dose, so every series starts with a probe dose of `BLEED_PROBE_TURNS`
  and learns from its own doses. Within the series (set-up untouched) c goes on from stage to stage
  in the run record (`seriesCM3`): the first dose of stage 2, 3, … comes from the model with
  `BLEED_GAIN_SECOND` (c learned from whole doses, no 50 % guard), capped only by `BLEED_TURNS_MAX`. A drop too small to count is followed by a
  dose of `BLEED_GROW` × the last one, one much larger ends at the floor check as before.
- Fallback without V or without any c: first the probe, then the drop per turn of the last dose,
  scaled to today's pressure by p_now / p_before (the earlier code took it unscaled).
- Event `bleed_model vol= c= cdose=` after every decision (raw log and event log); the protocol's
  series line gives the stage's air volume (l) and the series' valve constant (cm³ per turn), for
  comparing set-ups later.

**Events** in the console (`# event ...`) and as notes in the raw log: `plateau`, `settled` /
`settle_giveup` (with the plateau change time), `point_begin`, `point_end` (M, duration, load-cell values per second `sps`, longest loop round `loop_ms`; W30), `wheel_model` (with `m_cmp_nm` at `WHEEL_CMP_KMH`),
`step_stopped`, `step_repeat`, `step_back`, `jfit` (inertia the run-up measured, J in kg m²). Not through `logger::note`, which is the
UI's message line.

### 7.3 Wheel lift (2026-12-08)

Optional (*Setup → Wheel lift*: on, travel time end to end with margin, test
buttons raise / lower / stop (`Hj+`, `Hj-`, `H0`; also with the lift off, without a travel time until
stop or `LIFT_TRAVEL_MAX_S`; the relay's on-time shows as a stopwatch for the travel time, state JSON
`lift[6]`); NVS `lift`, survives a settings reset; console `Hs<on>,<travel>`,
`Ho`, `Ht`. The direction is fixed by the pin roles in config.h (`PIN_LIFT_UP` GPIO 42 since 2026-12-13,
builder: the direction run with the former *Reverse direction* checkbox ticked is the normal one; the
checkbox and `Hr` are gone). Hardware [04-hardware](04-hardware.md) §17,
relay logic `calc/lift.h` (host test `test_lift`), `lift.cpp`. Position by the clock: a move counts as
done after the travel time (one time since 2026-12-09, an old buffer is added to it once); a move stopped half-way leaves the position unknown. Contact:
with the drum at `LIFT_SEE_KMH` or more, the wheel rolls when it turns at a speed that makes a
plausible wheel of it (`WHEEL_CIRC_MIN_M` … `WHEEL_CIRC_MAX_M`).

When it is on, it is used everywhere:

- **No confirmations for lifting or lowering** (builder 2026-12-09): step 4 *Idle-loss model* starts the
  spin-up by itself when there is nothing to choose (no stored model usable; with one, *Measure new* /
  *Use stored* stays a choice), step 5 *Wheel down, load* the warm-up; both once the wheel is up and
  settled and the drum stands (`run.cpp` `liftReady`); the warm-up after the idle loss also while the drum
  still runs down (`flyingOk`, builder 2026-12-12): the next drive picks it up where it is instead of
  braking it to rest and starting again. A drive may start from COAST (`state.cpp`). Zero (step 3), the wheel-resting question, the
  lowering after the spin-down and the post-run zero needed none already. Still by hand: the pressure
  in a series without the servo.
- **Starting with the wheel on the drum** (warm-up, plateaus, wizard spin-up, valve; `state.cpp`
  `liftGate`): never from rest under load. Wheel up, drum to `LIFT_LOWER_KMH`, wheel down, on to the
  target once it rolls. Until then SPINUP and WIZ_SPINUP hold, the tire watch rests, the warm-up
  clock starts only afterwards. Events `lift stage=…` in the raw log.
- **Idle loss** (pre- and post-run, `m0`): waits until the wheel is up.
- **Spin-down wizard:** at `WIZ_KMH` the lift takes the wheel up; the spin-down and the idle loss begin
  only after the whole move (travel time and buffer) and once the wheel runs slower than the drum:
  the actuator is slower than a hand, the tire may brush the drum on the way.
- **Zero and post-run zero:** lifted, then started by themselves once settled (`RUN_TARE_SETTLE_MS`)
  and the drum stands.
- **AirSpy before the run:** with no fresh AirSpy value, *Next* in step 1 turns the wheel on the drum
  at `LIFT_LOWER_KMH` until one comes (at most `LIFT_AIRSPY_TIMEOUT_MS` counted from wheel contact,
  once per run), then lifts. The *Wake* button beside the AirSpy line (`Rw`) does the same any time
  in step 1 and returns to the form; meanwhile the line shows lift, wheel speed and seconds rolling.
  `events.log` gets `airspy wake ok|timeout|drive ended` with the seconds.
- **After the plateaus, at the end and on every stop of a step:** lifted. A cancelled run only when the drum
  turned in it (builder 2026-12-15): a cancel in step 1 leaves the lift where it is.
- **Learn drum:** lifts first, the first run-up waits for it.

UI: symbol at the wheel tile (↑ up, ↓ down, pulsing while moving or while a drive lowers it, ‖
stopped half-way, ? unknown, red ↓ when lowered but not rolling); Manual buttons ↑ ↓ ■ (console `H+`,
`H-`, `H0`; ↑ ↓ refused while a run is open). State JSON `lift`: [chosen, position, travel s, buffer s,
contact, lowering for a drive].

## 8 Inputs Before the Run

Via the serial console, single-line, and included in the CSV header.

| Command | Quantity | Example | Purpose |
|---|---|---|---|
| `l<N>` | Wheel load | `l416.9` | Crr outside a guided run. The UI has no entry for it since 2026-12-02: wheel load = load without wheel (`An<kg>`, *Setup → Measurement*) + weighed wheel of the profile; after a restart this applies again |
| `h<kmh>` / `h-<kmh>` | Add / remove measurement speed | `h28.8` | List in NVS, always sorted; the Measurement page shows exactly these points, *Measurement*/*Idle* run through them in order |
| `p<bar>` | Tire pressure | `p4.0` | report only |
| `r<m>` | Tire radius | `r0.339` | **fallback only**; normally measured from the speed ratio, L12 |
| `u` | **Spin-down + idle wizard** | `u` | The drum runs with the wheel resting on it to `WIZ_KMH` = 40 km/h; then lift the wheel off. If it turns slower than it would have to via the drum (`WIZ_SLIP_RATIO`), it is lifted off, and at the same time the wheel spin-down (A₁, B₁ from the pulses, J_wheel from mass and circumference) and the drum idle run over all plateaus (A₀, B₀ from the cell) begin. Both are stored. `uq` acknowledges the last step. In the web UI as a wizard under *Setup → Loss models*. Since 2026-11-23 |
| `y<kg>` | Wheel mass including tire | `y2.4` | J_wheel = `WHEEL_J_FACTOR` · m · r_wheel² |
| `w<A₁> <B₁>` | Wheel-loss model by hand | `w0.012 0.000071` | from the wheel spin-down |
| `n<A₀> <B₀>` | Idle-loss model by hand | `n0.004 0.000209` | the idle run `m0` fits and stores it itself since 2026-11-23; from the baseline run |
| `t` | static tare | | offset |
| `R` | **Guided measurement run** | `R`, then `Rk`/`Rs`/`Rn`/`Rx`, `Ra` (page *Next pressure*: automatic again, 2026-12-13), `Rm<k>=<v>` | Steps ([11-review](11-review.md) §3; since 2026-11-29 without the visual check and with the wheel-model page only when the model is missing, §7.2): create run, system check, zeroing, end stop and zero after it (check weight dropped 2026-11-28), idle-loss model (adopt, or since 2026-11-25 the spin-down wizard inside the run: wheel resting to 40 km/h, lift, wheel spin-down and idle pre-run together), wheel model, wheel resting; then on its own warm-up (`WARMUP_MS` at the reference speed, the selected one closest to `WARMUP_KMH`, live point every minute), plateaus with `RUN_POINTS_PER_PLATEAU` points, anchor point, stop; optional idle post-run; report `protocol.md` and data `points.csv` in the session directory `/vmrr/<id>/` (SD, else flash), retrievable in the file browser (§11.7). Numbered warnings in the report ([11-review](11-review.md) R10). In the web UI *Start measurement* on the Manual page (§7.2). Since 2026-11-23 |
| `Q` | AirSpy choice (tirepressure.h, airspybook.h) | `Q<name>`, `Q`, `Qx`, `Qs`, `Qd<name>` | Several sensors (2026-11-29): every `AIRSPY-*` heard is listed with serial and signal. `Q<name>` uses that one, `Q` automatic (the only one in range), `Qx` releases (none connects until one is chosen). `Qs` reads (2026-12-23, replaces `Qr`): listens `AIRSPY_PROBE_LISTEN_MS`, then connects each sensor heard meanwhile in turn for its pressure and battery (neither is in the advertisement); the stand holds one connection, so the measuring sensor drops meanwhile and connects again afterwards; refused during a run. `Qd<name>` deletes a sensor from the book of every sensor ever heard (`/vmrr/airspy.csv`, SD and mirrored in the flash; it comes back when heard again). **Never switches by itself**: in automatic mode only the sensor connected first is taken back. Web UI: Setup › AirSpy (the gear at the Manual tile leads there): *Read* (`Qs`), one table that never empties: every sensor ever heard, last heard on top, with battery, pressure ("?" once unheard for `AIRSPY_BOOK_VALUES_MS`), last heard (min / h / d), signal, *Use* / ×, status (*connected*, *waiting*) last; bold = in range, grey = not, as the sensors in Manual (builder 2026-12-23); *Use* connects another one, × deletes it from the book (`/api/airspy`, refetched when `pBook` changes). Run step 1 switches nothing: with a second sensor heard the connected one must be confirmed (*Right sensor*) before Next. System check: red with several and none chosen or released, orange when chosen but others are heard. |
| `V<us>`, `Vz<us>`, `Vp<us>` | Valve servo (bleeder.h) | `V1500`, `V0`, `Vz1180`, `Vp1640` | Move the bleeder servo (`V0` signal off), store the rest / press position (0 forgets). `Vo` one timed valve pass with the wheel turning, a short push straight on the servo with it standing (Manual). Any time except while a dosing loop runs. In the web UI *Setup → Valve servo*, *Manual → AirSpy → Bleed*. Since 2026-12-03, storing since 2026-12-07 (§7.2) |

### 8.1 Wheel profiles (since 2026-11-26)

As of 2026-12-13. `profiles.h`. Four lists — **tires** (with ETRTO), **tubes**, **rims**,
**hubs** — and the **profiles**, each one combination tire + tube + rim + hub. A profile
holds what belongs to exactly that wheel: the wheel model A₁, B₁ with its origin (run id,
pressure, date), the wheel circumference, the mass and the measured J_wheel. The wheel
model depends on all four parts (the hub bearings carry most of it), so it is never
carried over to another combination.

- **vmrr.de owns the list (since 2026-12-13, builder):** tires, tubes, rims, hubs and the wheels
  (parts, mass, bifilar pendulum readings, J computed from them with `calc/bifilar.h`) are edited
  at `https://vmrr.de/admin/parts` (form, HTTP Basic as the rest of `/admin`; the same form posts work
  as API with curl, `GET /api/parts` gives the list as JSON). The server keeps it in the file format
  of `/profiles.tsv`; the stand pulls `PARTS_PATH` (plain HTTP) with every release check
  (`OTA_PULL_CHECK_MS`) while no run is set up and takes it over whole when its CRC changed
  (`profiles::applyServer`). A wheel model the stand measured in a run the server has not had yet
  stays (newer, another run, and still fitting the entry's J and mass, `calc::wheelModelStale`).
  The server takes the wheel model from every published run that measured it (first pressure of a
  series only) and drops it when J or mass of the wheel change, as the stand did. The Setup pages
  for wheels (and with them the IMU pendulum form) are gone.
- **Step 1 of the run:** the complete wheels of the list, chosen in stages (builder 2026-12-23): tire size (ETRTO),
  then the tire's maker (first word of its name), then the wheel; and **Unknown wheel** (the default, always on top): a
  wheel not in the list yet, only tire width and bead seat diameter entered (ETRTO, `Rmr=<w>-<d>`
  before `Rmq=-2`, `profiles::UNKNOWN`). The run is named `unknown-<etrto>-<time>` (tire
  `UNKNOWN_TIRE`), wheel load and estimated J use `UNKNOWN_WHEEL_KG` as a placeholder, the wheel
  model is measured in step 6. On upload vmrr.de holds such a run back (not public, listed in
  `/admin` under *Waiting for the wheel*); once its wheel is complete in the list it is assigned
  there: the parts go into the head of `protocol.md`, `report_pdf --wheel-kg` (and `--j-wheel` with a
  measured J) re-evaluates load and wheel model, the run gets the id the stand would have given it
  and is published. `tools/sync_runs.py` leaves `unknown-*` runs to the server.
  Mass and J of a known wheel go into use; without a measured J none (estimated), never the J of the wheel before.
- **Step 6:** the wheel model is measured in every run. "Use stored" only if this
  profile has a model (pressure series on the same wheel); see [11-review](11-review.md) §3.
  Since 2026-11-30 also only if the stored idle-loss model was measured on the current stand
  revision and its pre-run covered every speed of this run (± `IDLE_ONE_SPEED_TOL_KMH`); a
  one-speed pre-run is stored too, for runs at that speed. Models from before carry no range and
  are never adopted (the one in the stand still came from drum 0.1). With the pre-run skipped the
  post-run is compared with the stored model per plateau: W08 and the idle-loss share of u work
  as with a pre-run (before, both silently came out as zero).
- **Storage:** `/profiles.tsv` in the flash (LittleFS), text, one record per line;
  written only at standstill (`storage::flashWritable()`), via a temporary file. No fixed
  number of entries; a line `S <crc>` holds the CRC of the list last taken from vmrr.de. HTTP:
  `GET /api/profiles` (read only since 2026-12-13); the run takes a profile with `Rmq=<index>`.
- **Mirror on the SD (since 2026-11-26):** lists and wheels as Markdown tables in
  `/vmrr/wheels.md`, read only since 2026-12-13 (edits there were taken over until then). Console:
  `P<T|U|R|H>| name | ... |` still changes one entry locally (overwritten by the next list from
  vmrr.de), `Dwheels.md` prints the file.
- **Speeds per run (since 2026-11-26):** step 1 ticks which Setup speeds this run measures
  (default only the reference speed `WARMUP_KMH` = 28.8 km/h since 2026-11-30, the others optional;
  all if no Setup speed is the reference; never none; meta key `Rmv=<bitmask>`). Pre-run idle loss, plateaus and
  post-run use the same list, so the pre/post comparison stays index for index. Since 2026-12-08 only
  these speeds are driven: warm-up and reference points run at the ticked speed closest to
  `WARMUP_KMH` (`calc::anchorFor`); the reference-run comparison of the warm-up only takes runs
  warmed up at the same speed (`/vmrr/refruns.csv` column `kmh`, older lines count as 28.8 km/h).
- **Reference speed only (since 2026-11-30):** if the run measures one speed alone (28.8 km/h until 2026-12-08, now any), there are no
  separate reference points; one block of `RUN_REF_ONLY_POINTS` points, its thirds serve as
  drift samples and anchor comparison (also in `tools/report_pdf --uniform`).
- **Test-wheel phantom pulses (since 2026-11-26):** an edge after less than
  `WHEEL_ECHO_PCT` of the last wheel interval is rejected (bit 7 in the raw log), and a
  spin-down fit is rejected if its residual exceeds `SPINDOWN_RESID_MAX_RADS`; a fit with
  A1 < 0 or B1 < 0 is repeated with that term at 0.
- **Stand build in every protocol (since 2026-11-26):** section "Stand build" with the firmware
  commit (`src/build_id.h`, generated by `web/embed_pio.py`, `-dirty` with uncommitted
  changes), drum, marks and where the revolution comes from, test-wheel pulses, load cell and HX711 with the rate
  measured over the run, cell arm, wheel-load lever, motor. Plus the stand
  revision, a free text in Setup → Stand (console `B<text>`), dated by its change stamp and
  kept through a settings reset. The raw-log header carries commit, revision, HX711 rate,
  cell capacity and lever.
- **Warm-up minute values (since 2026-11-26):** the mean of all valid live values of that
  minute, no longer the last snapshot; one console line per minute with M, P, Crr, tire
  temperature and the span the settle test sees.
- **Automatic zero by the drum motor (2026-11-27 to 2026-11-28):** dropped before it ran on
  the stand (builder 2026-11-28). Zeroing in the run is by hand again (nudge, tare), the post-run
  zero a single reading at rest. 2026-11-28 the spin zero came back as console `Z` only
  (never sets the tare, not used by calibration or run) for a comparison; it was judged bad
  (logbook). It stays (review 2026-12-06); its crawl drive is a drive like any other: shutdown
  criteria and dead-man check apply ([07-safety](07-safety.md), crawl section). The
  quarter-turn cross-reading after the tare (W13) and the end-stop step were dropped the same
  day; the end stop is checked on the live graph of the Manual page.
- **Relay pulse test (since 2026-11-26):** console `X<n>` lets the brake relays drop and pull
  in n times at standstill and prints per cycle the edges on all four inputs and the
  load-cell excursion, against a quiet window of the same length (`RELAYTEST_WIN_MS`).
- **Files over USB, compressed (since 2026-11-26):** `Gz<path> <offset> <len>` sends up to
  32 kB as a heatshrink stream (`lib/heatshrink`, window 2^10, lookahead 2^5), lines `=Z`;
  `=E` carries the SD read time and the total in ms. The SD reads about 48 kB/s over SPI
  and limits the transfer.
- **Files over USB (since 2026-11-26):** console `G?<dir>` lists, `G<path> <offset> <len>`
  sends up to 16 kB of a file below `/vmrr` as base64 lines with CRC32 (`=G`, end `=E`,
  refusal `=X`); only at standstill and outside a run, since one request holds the main
  loop for about 0.5 s. Client: `tools/console.py --get`, about 32 kB/s.

| | P | Requirement |
|---|---|---|
| E1 | M | Every input is in the CSV so that a wrongly set value shows up later. |
| E2 | S | The firmware fits `A₀/B₀` itself after the baseline run and offers them. |
| E3 | M | If an input is missing, the dependent quantity stays `--`; it is not estimated. |

## 9 Display

| | P | Requirement |
|---|---|---|
| Z1 | M | **4 × 20 characters**, HD44780 via PCF8574. |
| Z2 | M | If `LOADCELL_N_PER_COUNT` or `A₁/B₁` is missing, **`--`** is shown instead of Crr and watts. No value is better than a wrong one. |
| Z3 | M | One line always shows the **inputs** (wheel load, pressure) so that an error shows up before the run. |
| Z4 | M | Operating mode and progress are always visible. |

Draft of the Measurement page:

```
v 28.8 km/h  n 196
P 12.3 W     Crr .00370
N 417 N      p 4.0 bar
MEASURE  rev 7/10  ok
```

## 10 Open

| | Question |
|---|---|
| ? | **Mass of the calibration weight.** Presumed 500 g, which at the 80 mm hole gives only **10 % of the cell's full scale**, while measurement takes place at 13 to 64 %. See note below. |
| ? | **Pin assignment** is in [04-hardware](04-hardware.md) §4 and goes into `config.h` as soon as firmware work resumes. |
| ? | **Bypass switch for the brake relays.** N6 keeps the stand braked when unpowered; for turning by hand (D1, balancing, mark mounting) this must be switchable off. |

> **On the calibration weight.** 500 g at the 80 mm hole is 9.81 N at the cell, i.e. 10 % of
> full scale; measurement operation lies at 12 to 63 N. Extrapolating a calibration at 10 % to 64 %
> relies entirely on linearity. Better: several masses up to
> about **4 kg** at the 80 mm hole (= 90 % FS), but at least three points over the
> range used.

## 11 Storage and Raw Log

As of 2026-11-27. Code: `storage.cpp`, `rawlog.cpp`, format in `calc/rawlog.h`, PC
decoder `tools/rawlog.py`. Wiring of the card: [04-hardware](04-hardware.md) §15.
Constants: [03-parameters](03-parameters.md) §10.

### 11.1 Two media

| Medium | File system | Size | Holds |
|---|---|---|---|
| microSD | FAT12/16/32, mounted by ESP-IDF (`esp_vfs_fat_sdspi_mount`) at `/sd`; **no exFAT** (FatFs in the Arduino core 2.0.14 is built with `FF_FS_EXFAT 0`), long file names on | card | `/vmrr/<session>/`: raw log (**only here**), run protocol and points; `/vmrr/wheels.md` mirror of the wheel-part lists |
| internal flash | NVS (settings, calibration) and LittleFS, partition `spiffs` | 3.4 MB | `/profiles.tsv`; `/vmrr/<session>/` protocols only when no card is ready at the end of a run |

**Layout (since 2026-11-26), the same on both media:** one directory per run or manual
raw log, `/vmrr/<session>/`, `<session>` = run id. A guided run since 2026-11-28 is named after
tire type, date and time, `schwalbe-sx-r-42-406-2026-11-28-1319` (`calc/runid.h`, §12); a manual
raw log keeps local time `YYYY-MM-DD-HHMMSS` (`up<seconds since boot>` while the browser has not
set the clock). In it the raw log as three files
`raw_<session>.csv` (the stream), `raw_<session>.json` (metadata) and `raw_<session>.md`
(legend), §11.4 (`raw_<session>-b.*` … after a name clash, never overwritten), and
`protocol.md`, `points.csv` of a run. Raw files written before 2026-11-27 are in an older
binary format; the firmware and `tools/rawlog.py` no longer read them (builder 2026-11-27:
no compatibility layer). Files from
before 2026-11-26 stay in `/raw` and `/runs` and are reachable in the file browser.
The file system type (FAT32 …, LittleFS) is shown next to the medium under Setup >
Storage, in `/api/state` (`sto.sdFs`, `sto.flFs`) and by `D` on the console.

**The flash holds only what is written rarely and at standstill** (decision
2026-11-26): settings and calibration in NVS, and — without a card — the run protocols
written at the end of a run. Running data never goes there (§11.5). Every persisted
setting carries the local time of its last change (NVS key `t_<key>`), shown next to the
value under Setup (`chg` in `/api/state`). Since 2026-12-06 a setter changes only the value in
RAM; `settings::service()` in the main loop writes what changed to NVS once the drum stands
(`storage::flashWritable()`, `RAWLOG_FLASH_IDLE_MS`). The wheel circumference measured while
driving, for instance, is stored after the run; a power cut before that loses it.

One task on core 0 (`storage`) mounts both, polls the card every `STORAGE_CHECK_MS`
(CMD13 while mounted, a mount attempt otherwise — there is no card-detect contact),
recomputes the usage every `STORAGE_STATS_MS` and writes the raw log and the event log. The
main loop never waits for a file system: it writes only at the end of a run (the report) and
at standstill (wheel profiles, calibration book), and takes the SD lock only with
`storage::tryLockSd()` — held elsewhere (a web ZIP, formatting), the profiles and the book try
again in the next round, the report goes to the flash. While the card is formatted its state is
*absent* and `storage::fs()` offers no file system (since 2026-12-06).

Files replaced as a whole (`/profiles.tsv`, `/vmrr/wheels.md`, `/vmrr/calibration.md`) go
through `storage::replaceFile()`: written to a `.tmp` first, then renamed over the old file.
LittleFS does that atomically; FatFs refuses a rename onto an existing file, so on the SD the
old one is removed first, and a power cut in that window leaves only the complete `.tmp` —
readers rename it back first (`storage::recoverTmp()`). The wheel-part mirror `wheels.md` is
never written from profiles that did not load.

State per medium, shown under **Setup > Storage** and by `i` on the console:

| State | SD | Flash |
|---|---|---|
| absent | no card answers | — |
| ready | mounted, write probe succeeded | mounted |
| read-only | mounted, write probe failed | — |
| unreadable | card answers, no FAT (unformatted, exFAT, damaged) | LittleFS does not mount |

Next to it the usage in % as a bar. **Format:** the SD card also when readable (since
2026-11-26: a fresh FAT card on demand), from the file browser after a confirmation
dialog; refused while a run is active or a raw log is written to it. The flash only when
*unreadable* (it holds the wheel profiles), and only at standstill. Console: `Fs` / `Ff`,
without a question.

Until 2026-11-25 `run.cpp` called `LittleFS.begin(true)`, which formats silently when
mounting fails. That is gone: an unreadable flash is reported and waits for the
operator.

### 11.2 Partition table

`default_16MB.csv`, unchanged. A custom table with an 11.9 MB LittleFS was planned on
2026-11-25 for raw data on the flash; it was dropped on 2026-11-26 together with the
flash fallback of the raw log, before it was ever flashed. LittleFS (3.4 MB) is
plenty for protocols.

### 11.3 What is recorded

Everything the sensors deliver, as raw values, with a timestamp in **µs** (`micros()`,
the finest unit the ISRs and the main loop share; the ISR latency is of the same
order):

| Type | Source | Rate | Content |
|---|---|---|---|
| `D` `W` `H` | Hall ISRs, `speed::rawEdges` | every edge | one type per channel: drum marks, test wheel, motor Hall; `echo` 1 = rejected as echo. `I` (drum index) was never written and was dropped on 2026-12-07 |
| `T` | `torque::update` | 80 /s | raw count of cell 1 (24 bit) |
| `M` | each values packet | 5 /s (`VESC_POLL_MS`) | ERPM, tachometer, duty, motor and input current, voltage, both temperatures, fault, status — in the controller's own resolution |
| `P` | AirSpy / manual entry | on each new value | pressure, temperature, battery |
| `B` | Pendulum IMU (§13) | 104 Hz while connected | XIAO time stamp, gyro and accelerometer counts |
| `C` | `speedctl`, `brake`, `state` | on change and with each `S` | target speed, duty command, brake, phase |
| `N` | `logger` notes | on each note | text |
| `S` | — | every `RAWLOG_SYNC_MS` | `micros()` and local Unix time |
| `G` | — | after an overflow | bytes dropped |

Derived quantities (speed, force, Crr) are **not** recorded; they come from the
evaluation. The metadata file `raw_<session>.json` carries the constants needed for it (§11.4).

Volume of the binary format version 1 (until 2026-11-26), measured on run `2026-11-26-1651` (1515 s,
80 SPS): about 0.9 kB/s without the text notes, roughly 3.4 MB per hour. By record type: load cell 812 kB, controller 210 kB,
control 195 kB, edges 145 kB. In that file a repeated note (W18, 42 029 copies, since
fixed in `main.cpp`) made up 4.2 MB of the 5.6 MB, overflowed the ring and dropped data
between 117 and 206 s (GAP records; `G` lines today).

Volume of the CSV stream (since 2026-11-27), **estimate, not yet measured**: the record
rates of that run (load cell 80 /s, edges about 19 /s, control about 14 /s, controller
about 4.6 /s, from bytes per type divided by the binary record size) times the line
lengths (`T` 20, edge 15, `C` 31, `M` 62 B with a 10-digit `t_us`) give about
2.6 kB/s, about three times the binary format; more edges at higher speed raise it.
Planning figure 2.5–3.5 kB/s, about 4–5 MB per 25-minute run. The ring
(`RAWLOG_BUF_BYTES`, 1 MB) then bridges about 5 to 6.5 min.

### 11.4 Format: CSV stream, metadata, legend

As of 2026-11-27 (format `vmrr-raw` version 3; until 2026-11-26 a binary format, version 1).
Builder 2026-11-27: one CSV stream for everything with the sensor type in front, legend in
Markdown, the metadata as a separate JSON instead of a header; a timestamp on every record;
the type a single letter ("D=drum, W=wheel, T=torque etc."), the edge channel in the type. Code:
`src/calc/rawlog.h` (namespace `calc::rawcsv`), counterpart on the PC `tools/rawlog.py`.
Three files per raw log, all in the session directory:

**`raw_<session>.csv`, the stream.** One record per line, comma-separated, decimal point,
`\n` at the end, **no header line**. Every line is `type,t_us,fields` with a single-letter
type; the number of fields depends on the type (that is intended):

| Type | Fields after t_us | Content |
|---|---|---|
| `S` | unix_s (s, local wall clock), micros (µs, `micros()` of the ESP32) | sync: time anchor, first line, then every `RAWLOG_SYNC_MS` |
| `D` | echo (1 = rejected as echo, 2 = withdrawn as crosstalk from a wheel edge, `MARK_WHEEL_COUPLE_US`, since 2026-12-08; a late withdrawal repeats the `t_us` of the accepted line) | drum mark edge (`marks_per_rev` per drum revolution) |
| `W` | echo (3/4 = arm pendulum: magnet arrives/leaves, since 2026-12-16) | test wheel edge (`wheel_marks_per_rev` per revolution) |
| `H` | echo | motor Hall edge (`motor_pole_pairs` per motor revolution) |
| `T` | raw_counts (HX711 counts) | torque load cell, HX711 raw |
| `M` | erpm (1/min electrical), tacho (steps), duty (0..1), i_motor_A (A), i_in_A (A), v_in_V (V), t_fet_C (°C), t_motor_C (°C), fault (code), status (code) | motor controller (VESC) packet as received |
| `C` | target_kmh (km/h), duty_cmd (0..1), brake (1 = relays dropped out), phase (index into `ctrl_phases`) | control: speed controller, on change and with every sync |
| `P` | p_tire_bar (bar), t_tire_C (°C), battery_pct (%) | tire pressure sensor, empty = unknown |
| `B` | imu_us (µs), gx, gy, gz, ax, ay, az (counts) | pendulum IMU; t_us = packet received, imu_us = sample taken |
| `G` | dropped_bytes (B) | gap: ring buffer was full, bytes of records dropped before this line |
| `N` | text (CSV-quoted, `""` for a quote, line breaks become spaces) | note: message of the firmware |
| `L` | | axle load cells (planned): reserved, not yet written |

```
S,0,1764000000,4294967040
M,1000,-12345,678,-0.250,12.34,-0.56,36.1,25.4,-1.5,0,2
D,400,1
H,1500,0
T,2000,-8388608
C,2000,15.50,-0.0123,1,4
P,70000000,4.250,-3.5,87
P,70000000,,,
N,70000001,"a""b\c, d e"
G,70000002,99
```

(Lines of the host test `test_rawcsv_records`, values made up.) `t_us` is on **every line**:
µs since the start of the recording, from `micros()` extended to 64 bit, so the 71-minute
wrap of `micros()` does not matter, and no line needs the lines before it. Edges from the
ISRs reach the main loop only on its next round and can carry a `t_us` a little *before*
the line above them: sort by `t_us` where order matters. Fixed-point fields are written
with the decimals the source delivers (no float formatting), so the values are exactly what
was recorded; km/h and bar appear only in the fields named so. After an overflow of the
ring, the next line that fits is preceded by a `G` line with the bytes dropped.

One type: `grep '^T,' raw_<session>.csv`. In pandas:
`d = pd.read_csv(f, header=None, names=range(12))` (12 = the longest line, `M`), then
filter on column 0 (`d[d[0] == "T"]`). One CSV per type with column names (the edges in
one `edges.csv` with a channel column drum/wheel/motor): `tools/rawlog.py` or *CSV .zip* in
the file browser (§11.6).

**`raw_<session>.json`, the metadata**, written once at the start before the stream:

| Key | Content |
|---|---|
| `file`, `legend` | the stream and the legend next to it (with collision suffix) |
| `format`, `version` | `"vmrr-raw"`, `3` |
| `firmware`, `commit` | build date and time, git commit (`-dirty` with uncommitted changes) |
| `stand_rev` | stand revision text (Setup) |
| `start_local`, `unix_start_local` | local wall clock at the start (0 = clock not set) |
| `run_id` | id of the guided run, `null` for a manual raw log |
| `layout`, `time` | the line layout and the meaning of `t_us` in words |
| `columns` | per letter the columns in file order after the type, each `[name, unit]`, `t_us` first |
| `types`, `echo`, `ctrl_phases` | per letter `name` and `description` (with the reserved `L`), the echo flag of the edges, names of the `C` phase numbers (`state.h`) |
| `setup` | `marks_per_rev`, `wheel_marks_per_rev`, `motor_pole_pairs`, `hall_glitch_filter_us` (since 2026-12-10, 0 = off), `drum_circumference_m`, `torque_arm_m`, `direction_sign`, `vesc_poll_ms`, `hx711_rate_sps`, `hx711_gain_pulses`, `loadcell_capacity_n`, `load_empty_kg`, `load_weight_kg`, `load_arm_m`, `wheel_circumference_m`, `sync_ms` |
| `calibration` | `loadcell_n_per_count` (`null` while TBD), `tare_offset_counts`, `validity` (1 valid, 0 conditions unknown, −1 not valid; `calib::validity`) and `validity_text`, `record` = the stored calibration record (`ver`, `gain_pulses`, `sps`, `epoch_local`, `npc`, `arm_m`, `lcal_m` (ver 1 only), `sps_meas`, `lin_pct_fs`, `lin_pct_load` (since 2026-11-28), `hyst_pct_fs`, `zero_pct_fs`, `n_loads`, `n_points`, `method`) or `null`. `calib_arm_m` in `setup` was dropped on 2026-11-28 with the direct calibration; older files still carry it. |

A value that is not known (NaN in the firmware) is written as `null`, never as a number.
Top-level keys one per line. About 3.5 to 4 kB; `HEADER_MAX` = 5 kB.

**`raw_<session>.md`, the legend**, for every raw log (run or manual): what the file is,
how it was started, the type table above, the `grep` and pandas lines. Generated by
`calc::rawcsv::legend()`.

A stream cut off by a power failure loses at most its last line, which then has no `\n`;
every line before it is valid. The viewer, the CSV split and `tools/rawlog.py` take a line
only if its type is known and the field count matches, take the last line only with its
`\n`, and report the end as *truncated* (only the last line) or *bad*. A raw stream is
recognised by its first line, an `S` record; ordinary CSVs such as `points.csv` stay
ordinary.

### 11.5 Path of the data and the flash rule

Main loop → encoder → ring in PSRAM (`RAWLOG_BUF_BYTES`) → storage task → file in
`RAWLOG_CHUNK_BYTES` pieces, committed every `RAWLOG_FLUSH_MS`. If the ring is full,
lines are dropped and a `G` line notes how many bytes.

**Raw data goes to the SD only.** While the ESP32 erases or writes its flash, cache and
every interrupt not in IRAM are locked on *both* cores — including the Hall ISRs
(`attachInterrupt` does not use `ESP_INTR_FLAG_IRAM`). A sector erase takes tens of
milliseconds; edges would arrive late or merge, the main loop would stand. Until
2026-11-26 the raw log fell back to the flash and wrote it only at standstill; that
fallback is gone. Without a ready card there is no raw log, and the run checklist says
so (row *Storage*, yellow). The SD hangs on SPI2 and locks nothing; it is written
continuously. The ring (1 MB, about 5 minutes at the estimated rate, §11.3) only has to bridge the card's own
pauses. Flash usage and formatting still wait for `RAWLOG_FLASH_IDLE_MS` of standstill.
Requirement: [01-requirements](01-requirements.md) F8a.

Reading from the flash (downloads in the file browser) also briefly locks the cache per access —
shorter, but large downloads belong to standstill as well.

### 11.6 Operation

- **Automatic** while a guided run is active **from step 2 on** (since 2026-11-26; step 1
  only creates the run, and *Measure* alone must not start a recording), on the
  SD. Without a ready card: no raw log, the run still works.
  The whole run is recorded continuously, waiting times between steps included. Every
  step change writes an `N` (note) line `run <step>.<sub>` into the file, and the results of
  the standstill readings follow as `N` lines next to their samples (`tare raw_counts=… sigma_counts=… pp_counts=…`, `check_weight raw_above_tare=…`,
  `check_weight_after_stop …`, `zero_after_stop …`), so each window can be cut out of
  `_loadcell.csv` by time. The protocol names the raw file.
- **By hand:** the button *Turn recording on* / *Stop recording* under Manual (since 2026-11-26; it was under Setup >
  Storage), console `L1` / `L0` (refused without a ready card). A run's own recording
  cannot be switched off there.
- **Protocols** (`/vmrr/<id>/protocol.md`, `points.csv`) go to the SD if it is ready at
  the end of the run, otherwise to the flash.
- File names: `/vmrr/<session>/raw_<session>.csv`, `.json`, `.md` (§11.1, §11.4). An existing file is never overwritten.
- **Download:** in the file browser (§11.7); per raw file *Download* and *CSV .zip*.
  The zip is converted while sending: one CSV per record type
  (`_loadcell.csv`, `_edges.csv`, `_vesc.csv`, `_control.csv`, `_tire.csv`,
  `_events.csv`), each with a column header row, plus the `.json` and `.md` of the log and
  `_info.txt` with the row counts and whether the stream ends cleanly. Streamed
  zip with data descriptors over HTTP chunked — one read pass per CSV, no intermediate
  file. If the first line is not an `S` record, the zip contains the file unchanged.
  While a download streams, the web task serves nothing else.
- **On the PC:** `python3 tools/rawlog.py raw_<session>.csv` gives the same CSVs (cross-checked
  on the lines of the host test: identical).

### 11.7 File browser

Setup > Storage > *Files on SD card and flash* opens a page of its own (since 2026-11-26):
SD / Flash switch, *↑ Back* and the path as breadcrumbs, directories newest first, per file
size and time. A tap on icon or name opens a directory or views a file; *Download*, *.zip* and
*CSV* sit right-aligned. No Refresh button: the listing reloads by itself while a raw log is
written and when recording starts or stops (nothing else changes it while it is open).
Viewing: (`.md` rendered, `.csv`/`.txt` as text, `raw_*.csv` as an overview: start, duration, size, complete or cut off, dropped bytes, lines per type with rate, bytes and fields, edges per channel, header, setup and calibration from the `.json`, events), *Download*, for raw files *CSV .zip*,
per directory *.zip*. *Format SD card* small at the very bottom, with a spinner and the elapsed seconds while the stand formats (FatFs reports no progress), then a fresh listing, then *Formatted in n s* or the reason (`sto.sdFmtRes`). The UI waits for the counter of finished formats (`sto.sdFmtN`), not for the short *formatting* phase, which a poll can miss; file requests get 503 while formatting, so they never stall the web task on the SD lock. Formatting a readable card runs FatFs `f_mkfs` (FAT type by size); until 2026-11-26 it only re-mounted with `format_if_mount_failed`, which does nothing on a readable card. *Close* at the top leaves the browser, *↑ Back* next to the path goes one step back. Navigation runs through the URL
hash (`#fb:sd/vmrr/<session>`, `#fv:<url>`), so the browser's back button walks back
through directories and closes the viewer; *Back* in the bar does the same. The Setup
tab itself is kept as `#setup`, so a refresh stays there.

| Endpoint | Delivers |
|---|---|
| `GET /api/files?m=sd\|flash&p=<dir>` | the directory as JSON: `d` = [{n, dir, s, t}], `fs`, `state`, `rec` (file being recorded) |
| `GET /fs/<medium><path>` | the file, `application/octet-stream`, name `<session>_<file>` |
| `…?view=1` | the same as `text/plain` inline (the viewer) |
| `…?csv=1` | a raw file converted to one CSV per record type, as streamed ZIP |
| `…?zip=1` | all files of a directory (not recursive) as streamed ZIP |
| `…?info=1` | overview of a raw file as JSON: time span, records and bytes per type, edges per channel (echo rejected), dropped bytes, `bad` lines, the `.json` next to it as `hdr`, first 30 and last 10 `N` notes; shown by the viewer |

**Reference runs in the warm-up (2026-12-05).** Below the settle line the warm-up lists earlier
runs of the same tire (name and ETRTO) at the same cold pressure (± `REFRUN_BAR_TOL`): start,
drum revision, cold pressure and the last warm-up minute in W, newest first, at most `REFRUN_MAX`.
`GET /api/refs` delivers them for the open run (`{"r": [[start, drum, bar, W], …]}`); the source
is the index `REFRUN_FILE` on the card, one line per run (calc/refruns.h), appended at the end of
every run and built once from the protocols when a card is mounted without it. Drum = stand
revision up to its `:`; empty for runs before it was entered (drum 0.1).

The flags need a value (`?zip=1`, not `?zip`): the Arduino WebServer drops query
arguments without `=` (`Parsing.cpp`), which made every *.zip* answer 404 until
2026-11-26.

SD access (corrected 2026-12-06): the SD lock keeps the storage task's insertion check (CMD13,
sent past FatFs) out of a multi-block read. The raw log and the event log are written by the
storage task itself, the same task as that check, and take no lock; FatFs serialises its own
calls (`FF_FS_REENTRANT`). A plain download takes the lock per 1.4 kB chunk. The two ZIP
variants hold it for the whole file and are refused (409) while a run or a raw log is active
on that medium: the report at the end of the run would find the card locked and go to the
flash (the main loop never waits for the lock, §11.1), a file still being written would be cut
off in the archive, and the long read shares the SPI bus with the raw log writer. The old pages
`/runs` and `/raw` are gone.

### 11.8 Event log

`evlog.h` (2026-11-30): what the stand does and suffers, readable afterwards without
anyone watching the console. One line per event in `/vmrr/events.log` on the SD, e.g.
`2026-11-30 10:41:07 up=612.3 wlan lost reason=200 rssi=-81` (wall clock once set, `-`
before; `up` = s since boot).

| What | Lines |
|---|---|
| Start | `boot reset=<power-on / panic / brownout / task watchdog …> fw=<commit>` |
| Crash | after a crash, once (2026-12-10): `crash task= pc= cause= vaddr= elf=` and `crash bt <addresses>` from the core dump the SDK writes to the `coredump` partition; the image is erased afterwards. Decode with `tools/crash_decode.py <elf of the fw= before it> "<lines>"` |
| WLAN | `wlan joining`, `wlan home ip= rssi=`, `wlan lost` / `wlan join failed reason=<wifi_err_reason_t> rssi=`, `wlan home not found` / `home gone, access point`, `wlan access point … ok/FAILED` |
| Internet | `ntp wall clock set`, `upload start / published / connect failed / …`, `push no connection / <HTTP status>` |
| SD | `sd mounted`, `sd removed`, `sd formatted` |
| Stand | every `fail …` message, the run's `event …` lines |
| Heartbeat | every `EVLOG_HEARTBEAT_MS`: `alive heap= min_heap= psram= link= rssi= ip= dropped=`; the last one before a `boot` dates a crash or power loss |

Every line also goes to the console as `# <text>`. `add()` works from any task; the lines
wait in a RAM ring (`EVLOG_RING_BYTES`, newest kept without a card) and the storage task
appends them every `EVLOG_FLUSH_MS`. Above `EVLOG_MAX_BYTES` the file becomes
`events-old.log`. Fetched with the SD mirror (`console.py --get /vmrr/events.log`).

### 11.9 Open

| | Question |
|---|---|
| ? | **Deleting raw files** from the UI. Not yet. |
| ? | **Second load cell** (wheel load) — gets its own record type once it is fitted. |
| ? | **First test with a card.** Firmware builds and the format is host-tested; insert/remove detection, the write probe and formatting have not run on the stand. |

## 12 Test Report PDF and Online Copy

As of 2026-11-28. Code: `calc/pdfw.h` (PDF writer), `calc/pdffont.h` (Helvetica widths),
`calc/report_pdf.h` (layout), `calc/runid.h` (run id), `lib/qrcodegen` (Nayuki, MIT, v1.8.0);
filled by `tools/report_pdf` on the PC; the stand's `writePdf()` was removed 2026-12-06.

- **Run id** (builder 2026-11-28): tire type, ETRTO, date and time, lower case with dashes,
  e.g. `schwalbe-sx-r-42-406-2026-11-28-1319`. Set when step 1 is confirmed, so the session
  directory and the raw log already carry it. Without the browser clock the old time stamp.
- **report.pdf** is made on the PC when the run is pulled off the card (`tools/report_pdf`) and
  lies next to the run in `data/reports/`. The stand wrote it itself for one run only
  (2026-11-28): `calc::report::write()` needs about 5.4 KB of stack and overflowed the 8 KB
  loopTask at the end of run `schwalbe-sx-r-42-406-2026-11-28-1806`, after protocol and points
  were written; dropped on the stand by the builder's decision. Two A4 pages, data only, no interpretation: tire and conditions, power at the tire
  (P = F_roll · v) and Crr at the reference speed with u (k = 1 and 2), both over speed,
  result per plateau, repeatability of the reference speed, warm-up, uncertainty budget with
  the same terms as `plateauStat()`, noise and fluctuation, idle loss before and after,
  measurement chain, warnings, files. A QR code links the online copy.
- **PDF without a library:** standard fonts Helvetica, Helvetica-Bold and Symbol (not
  embedded), vector graphics only, no compression; about 50 KB. Only the current page's
  content is in memory.
- **Host tool** `tools/report_pdf` builds the same PDF from `protocol.md` + `points.csv` of a
  run copied off the card (`tools/report_pdf/build.sh`), for runs from before this firmware and
  to check the layout without flashing. It has no sync residual (not in `points.csv`) and
  recomputes u from the parts.
- **Uniform evaluation R3** (2026-11-30, review of vmrr.de, [11-review](11-review.md) §8):
  `report_pdf --uniform` evaluates a run with the constants of `config.h` as they are now —
  inertia correction with `CELL_INERTIA_KGM2`, idle loss at one speed where the pre-run had one
  (W12), drift normalisation from the reference points of `points.csv` (also `anchor_mid`),
  the full type B budget with `UNC_REMOUNT_REL` and `UNC_DRIFT_FRAC`, ν_eff — and writes
  revision.md in the protocol's column layout (k drift, Crr norm., ν_eff) with the tool's commit.
  `--hub <text>` corrects a wrong hub entry. `tools/sync_runs.py` runs it for every completed
  run; aborted runs are published without a PDF. On 1157 it reproduces the stand's k 0.9736
  and Crr norm. 0.00514.
- **Protocol since 2026-11-30:** column ν_eff in "Result per plateau", the plateau result in the
  stand's PDF normalised as on vmrr.de, "Stand build" shows the measured drum inertia, the AirSpy
  temperature is called what it is ("AirSpy temperature start · end · after warm-up", column
  "T AirSpy"), W26 when the firmware is not committed.
- **Online:** `REPORT_URL_BASE` + id, i.e. `https://vmrr.de/logs/<id>`; the line `Online:` in
  `protocol.md`. `tools/publish_run.sh <run dir> [<id>]` uploads `protocol.md`, `points.csv`
  and `report.pdf` (no raw data). The site (hosts repo, `sites/vmrr.de/logs.html`) renders
  the overview `/logs/` and each run from the uploaded `protocol.md` in the browser.
- **Automatic upload** (2026-11-30, `net.h`, `upload.h`): in the home WLAN the stand pushes
  every run (aborted ones too since 2026-12-12) by itself over HTTPS to `vmrr.de/api/runs/<id>` (Bearer token from
  `secrets.h`); `tools/vmrr_api` on the server builds `report.pdf` and the zip with
  `tools/build_run.sh`, the same script `publish_run.sh` uses, and publishes at once. Deployed
  with `tools/vmrr_api/deploy.sh`. Constants and rules in
  [04-hardware](04-hardware.md) §13.1. While it sends, the page shows "Upload n %" on the left of
  the version line (2026-12-02): bytes of the current run, all files; at 100 % the server builds
  the report. Otherwise always one of "All data synced" (card searched since boot, nothing pending, no
  error; the run in progress does not count), "Upload: n
  pending", "Not synced: reason", "Sync not checked", "Upload off".

## 13 IMU Pendulum

As of 2026-12-02. Builds and passes the host tests; **not yet tried on hardware** (XIAO ordered).

- **XIAO** (`pendulum/xiao`, `pendulum/build.sh [upload]`): Seeed XIAO nRF52840 Sense on the hub of
  the hanging wheel. Streams raw gyro and accelerometer samples with time stamps over BLE (own
  service; battery level also in the standard Battery Service 0x180F). Battery on BAT+/BAT−,
  charged over USB-C. P0.14 is held LOW at all times (Seeed wiki: HIGH can overload P0.31).
- **Stand** (`src/pendulum.cpp`, `calc/pendulum.h`): Setup → profile → IMU. The stand has one BLE
  connection, so the AirSpy is off meanwhile; not during a run. It finds the swings, fits the period
  over the amplitude and shows T₀ at zero amplitude; "Use" puts n and n·T₀ into the profile form.
- **Raw data:** type `B` in the raw stream, recorded automatically while the XIAO is connected.
- **Open:** the swing is drawn live in Setup, not yet in the test report. The added mass of board
  and battery is not corrected.

## 13a Arm Pendulum

As of 2026-12-16. Builds and passes the host tests; **not yet tried on the stand**. Theory:
[09-measurement-theory](09-measurement-theory.md) §9.2a.

- **Stand** (`src/armpend.cpp`, `calc/armpend.h`, `GET /api/parm`): while asked for (`PEND_REQ_TIMEOUT_MS`), only
  outside a run or in step 1, the wheel input takes both edges (`speed::armCapture`) instead of counting wheel
  revolutions. Passes → swings → the bifilar pendulum's measurement (`calc::pend::Auto` with `calc::arm::LIMITS`).
- **Setup → Pendulum arm:** scale reading g and its distance mm (arm horizontal), "Swing" measures the empty arm,
  "Use" stores its T₀ (NVS, survives a reset); J_arm follows from the current scale entry.
- **Wheels page** (tab right of Setup, builder 2026-12-21; until then a J switch Bifilar / Arm in step 1): all
  complete wheels, those without a measured J first, then J from the vmrr.de list only, then those with a J measured
  on the stand, oldest first. A wheel shows its J history as a table (date, J ± u, J of valve up / down alone, radio for
  the J in use, default the newest; empty without entries). "New measurement" opens Valve up (left) and Valve
  down (right); a button starts its position with the instruction, live status and dots, greys out once done,
  Retry on no result. With both: J ± u and the up/down difference, Use (into the history, back to the list or
  the run) or Retry (both anew); builder 2026-12-21. Nothing is saved without Use (`GET /api/wheelj?op=save`, every J kept in `/jhist.tsv`, profiles.h). A tubeless tire's sealant is entered in ml beside Use (`&seal=`, builder 2026-12-23): the pendulum does not see it (a puddle that only damps), so its J as a ring at the tread's inside (`calc::arm::sealantJ`, from the tire's ETRTO) is added, half of it to the uncertainty. The
  history chooses the J in use (`op=sel`): the newest by default, or the list's. A wheel model fitted with another
  J is left out, step 6 measures a new one. The protocol names the J's source ("arm pendulum <date>"); vmrr.de
  takes such a J into its list together with the run's wheel model (`learn_model`).
- **Step 1:** a wheel without J shows "No J · Pendulum": the link parks the run, opens the wheel page on that wheel
  and returns to step 1 with it once the J is saved. The bifilar panel is no longer in the UI (`/api/pend` stays).
- **Raw data:** wheel edges `W` with echo 3 (magnet arrives) / 4 (leaves), recorded in a run's log or a manual one.

## 14 Firmware Update over WLAN

As of 2026-12-02. First update on the stand 2026-12-02 15:35: 1.58 MB in 11 s, restarted, confirmed
(`events.log`). The fall back to the previous firmware is **not yet tried on the stand**.

- **Once over USB:** set `OTA_KEY` in `firmware/src/secrets.h` (at least 16 random characters, e.g.
  `openssl rand -hex 24`), then `cd firmware && pio run -e esp32s3 -t upload`. The partition table
  (`default_16MB.csv`, two slots of 6.25 MB) stays; settings and reports are kept.
- **From then on:** `python3 tools/flash_wlan.py` builds, sends, waits for the restart and confirms.
  `--check` shows what is running, `--no-build` sends the last build, `--host <ip>` if `tire.local`
  does not resolve.
- **Transport:** own TCP port `OTA_PORT`, protocol in `firmware/src/ota.h`, line parsing in
  `calc/otaline.h` (host test). The web server's library cannot take raw bodies. Bluetooth is off
  during the transfer. Between the blocks the web task answers the web UI, which shows "Updating"
  with a bar for the transfer (received bytes, `ota::json`) and one for the restart (time,
  `OTA_REBOOT_MS`). No answer for `OTA_CONFIRM_MS`: the overlay goes, "Link lost" stays.
  **Cancel** (`POST /api/ota-cancel`, no key) stops the transfer: the image is dropped, the running firmware
  stays, the tool says "refused: cancelled". Once the image is complete there is no way to cancel.
- **Build date:** `FW_BUILD` (`web/embed_pio.py`, `src/build_id.h`) is one for the whole firmware and moves only
  when sources or commit change. Web UI (next to the link dot), protocol and raw log use it; a page
  from another build reloads itself.
- **Refusals** come with the reason ("run open", "drum turning", "recording", ...). Safety rules:
  [07-safety](07-safety.md) §4.z.
- **After a fall back** settings written by the newer firmware stay in NVS.

### 14.1 Pull from vmrr.de (2026-12-05)

Not yet tried on the stand. Besides the push above, the stand fetches releases itself:

- **Release:** `python3 tools/release_fw.py` from a committed tree: builds, signs the image with
  `OTA_KEY` (HMAC-SHA256 over `PULL:<version>:<size>:<sha256>`, `calc/otapull.h`, host test), tags
  the commit `fw-YYYY-MM-DD` and pushes the tag, uploads image, `index.json`, the page and last
  `latest.json` to vmrr.de/firmware. One release per day: a second one the same day replaces the
  first (archive and tag). Release note = subjects of the commits that touched `firmware/` since
  the previous tag. `--dry-run` shows it without tagging or sending.
- **Version:** `FW_EPOCH` = build time in Unix seconds (`build_id.h`). The stand takes a release only
  when it is newer than its own, so a firmware sent by hand after the release stays until the next one.
- **Check:** right after joining the home WLAN and every `OTA_PULL_CHECK_MS` while the stand is idle
  (drive off, no run, upload or update; since 2026-12-23 only in plain manual mode, builder: no calibration, run wizard, learning, direction detection, pendulum, tare or AirSpy read in progress), `GET http://vmrr.de/firmware/latest.json`. Plain HTTP on
  purpose: the signature protects the image, and without TLS a check needs no Bluetooth pause.
  Pull task on core 0 (`ota.cpp`); the event log gets a reason once, not every check.
- **Update:** newer and signed right: the same grant by the main loop as for the push, the same
  overlay with transfer and restart bar, Cancel works the same. Size and SHA-256 are checked
  before the slot is switched.
- **Confirmation:** a pulled (or pushed) firmware confirms itself once it reaches vmrr.de again with
  the controller answering: it can be updated again. Otherwise the bootloader falls back after
  `OTA_CONFIRM_MS`, and the old firmware notes that release as bad (NVS `ota/bad`) and never takes
  it again, so a broken release cannot loop.

### 14.2 The web UI alone (2026-12-13)

Not yet tried on the stand. A change of look or display only, without a firmware release and restart
(builder 2026-12-13):

- **Release:** `python3 tools/release_fw.py --ui` from a committed tree: `firmware/web/index.html`,
  gzip as `embed.py` bakes it, signed with `OTA_KEY` over `UI:<fw>:<version>:<size>:<sha256>`
  (`calc/otapull.h`, host test), uploaded as `ui-<version>.html.gz`, last `UI_PULL_JSON`. Pushes the
  branch, no tag. Refused when `firmware/` changed since the released firmware's commit in more than
  `index.html` and `webui_html.h`: then the UI may need JSON that firmware does not send.
- **Binding:** `fw` = `FW_EPOCH` of the firmware release in `latest.json`. The stand takes the UI
  only when it runs exactly that build; with the next firmware release its embedded UI is the newest
  again and the pulled one is dropped at boot. No API number to keep up to date.
- **Pull:** with the release check (§14.1) when no newer firmware is due. Signature, size and
  SHA-256 checked, written to `UI_FILE` (temporary file, then renamed), NVS `ui` holds fw, version,
  SHA-256 and build. The web task switches to it at once (`uifile.cpp`); the state JSON's `build`
  then reads `<firmware build> · UI <ui build>`, and every open page reloads itself.
- **Boot:** the stored UI is served only if NVS names this firmware and the file's SHA-256 matches;
  otherwise the embedded one. `UI_EMBEDDED_PATH` always serves the embedded one.
