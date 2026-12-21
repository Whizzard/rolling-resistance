# Rolling-resistance test stand for bicycle and velomobile tires

A drum test stand that measures the rolling resistance of bicycle tires the way the
published databases do, but at home, for the wheels a velomobile or recumbent actually
runs: **349 mm (Brompton), 406 mm (velomobile front, recumbent), 584 mm and 622 mm
(velomobile rear)**, at a selectable wheel load and over a wide speed range, with
metrology that is calibrated and self-checking, and a measurement run that the
firmware carries out on its own.

**Results:** every test report is published at **https://vmrr.de/logs/** (power and Crr per
plateau, PDF, raw points); the overview of all tires and pressures is on **https://vmrr.de/**.

## Goals

| Goal | How |
|---|---|
| **Reproducible tests of my own** | Fixed procedure (SOP), reference tire before and after each candidate (A/B/A), every run leaves a report with all inputs, calibration state, scatter and an uncertainty per point |
| **Any wheel size** | Swing arm with a vertical slider for the axle height (349 to 622 mm), 12 mm thru-axle with adapter bushings, hubs for 19 mm axles; the wheel is lifted and lowered by a linear actuator |
| **Selectable wheel load** | Lever balance, loaded by constant-force springs since 2026-12-20; the load is weighed at the axle. 417 N (42.5 kg) is the standard of the published Crr database; the stand runs lighter, closer to a velomobile's tire load |
| **Wide speed range** | Direct-drive hub motor on the drum shaft, plateaus from 10 to 65 km/h in use, limit 100 km/h at the surface |
| **Proper metrology** | Reaction torque at the motor stator via lever arm and load cell (no motor efficiency map needed); the speed does not enter the force at all. Idle-loss curve before and after each series, wheel-loss model from a spin-down, inertia correction per point, two zero checks, error budget per plateau |
| **Automated run** | ESP32-S3 (Arduino framework) runs the whole sequence: system checks, tare, check weight, baseline, warm-up, reference point, plateaus, reference point, zero check, post-run baseline, report. The operator lifts and lowers the wheel and hangs a weight; everything else runs alone |
| **Few manual steps** | Tire pressure from a BLE sensor on the valve; a servo on the valve lets air out for an automatic pressure series; report and raw data go to the SD card and up to vmrr.de on their own; firmware updates come from vmrr.de |

## Measuring principle in one line

The hub motor's stator is held only by a lever arm against a load cell. Its reaction
torque is the torque the drum needs to turn, and from it the tangential force at the
contact patch follows **without** any knowledge of speed:

```
F_roll = F_cell · L / r_drum
Crr    = (F_roll − F_roll,idle) / F_load
```

Rotor-stator friction and cogging torque cancel exactly. What is measured besides the
tire is the drum's aerodynamic drag and its two shaft bearings (the drum runs on its own
15 mm shaft in two pillow blocks, the motor is only flanged on) and the test wheel's own
losses. The first two are taken out by the idle-loss curve (learned from coast-downs with
the wheel lifted), the third by a spin-down model of the wheel, which scales with the wheel's
moment of inertia J_wheel. Details:
[docs/09-measurement-theory.md](docs/09-measurement-theory.md).

## Status

As of 2026-12-21. **In use: runs measured, reported and published.** The guided run
went through end to end for the first time on 2026-11-25; since 2026-11-28 every run
leaves a test report on vmrr.de. Tires so far in 406 and one in 584
(GP5000 30-584), among them pressure series of up to six pressures.

The stand is at **revision 0.5 on drum 2.0** (springs instead of the weight, 2026-12-20) (vmrr.de/stand): since 2026-12-07 a new
drum of 15 mm film-faced plywood, milled true and balanced, replaces the aluminium drum
with tread plate (1.x), whose plate waved and made the stand resonate. Values from
different revisions are not comparable. Since 2026-12-08 the firmware learns the drum's
inertia, idle loss and marks per revolution itself; only the circumference is set.

Recent changes:

- Wheel load by four constant-force springs instead of a 10 kg weight; 33.14 kg at the
  axle on the crane scale (2026-12-20).
- Calibration with a weight on a string at the drum edge, drum held by a stop on the
  torque arm (2026-12-20).
- Automatic pressure series with a servo valve bleeder; wheel lift by linear actuator
  (2026-12-09 to 2026-12-12).
- Stand on the home WLAN: uploads its runs and pulls signed firmware releases from vmrr.de.

Open: J_wheel quickly and reliably (arm pendulum, fw-2026-12-16, not yet tried on the
stand; an estimated J overcorrects at high speed, see 2026-12-13); the zero shift of about
−0.63 N after a run on revision 0.4; interference of the lift actuator on the Hall inputs,
held off by the counters' glitch filter, suppression at the source pending. Day by day:
[docs/12-logbook.md](docs/12-logbook.md).

## Key data

| | |
|---|---|
| Drum | Drum 2.0 since 2026-12-07: Ø 933.9 mm, circumference 2.934 m, 15 mm film-faced plywood, running surface milled true, balanced; 14.4 kg without its 15 mm chromoly axle; J with the motor rotor learned in the run-ups, 1.56 to 2.06 kg·m² so far (1.565 after 124 run-ups, 2026-12-12) |
| Speed | 10 to 65 km/h in use (limit 100 km/h at the surface), 28.8 km/h is the reference point of the published database |
| Drive | Hoverboard hub motor 6.5″, 36 V / 350 W, direct drive, FSESC 4.20 controller over UART, phase-short relays on the emergency stop |
| Torque | 5 kg load cell on an 85 mm lever arm, HX711 at 80 SPS, calibrated directly at the cell up to 2 kg (2026-12-02); since 2026-12-20 also by a weight on a string at the drum edge |
| Wheel load | Lever balance with constant-force springs, 33.14 kg at the axle (crane scale, 2026-12-20) |
| Tire pressure and temperature | SKS AirSpy on the valve, read over BLE, per measurement point; servo valve bleeder for pressure series |
| Speed and revolutions | Hall sensor at the drum marks (count learned), motor controller (ERPM / 15 pole pairs), wheel Hall for the wheel's spin-down |
| Wheel J | Bifilar pendulum, or the arm pendulum in the stand (fw-2026-12-16, untried) |
| Controller | ESP32-S3-DevKitC-1 with microSD, web UI at http://tire.local over the home WLAN or its own WLAN `Pruefstand`; runs go up to vmrr.de, firmware comes from vmrr.de/firmware |
| Resolution target | ΔCrr = 0.0005 between two tires (0.21 N at 42.5 kg); error budget 0.029 N per point with all checks in place |

## Documents

| File | Content |
|---|---|
| [docs/01-requirements.md](docs/01-requirements.md) | Requirements and non-goals |
| [docs/03-parameters.md](docs/03-parameters.md) | Every constant with origin and calibration rule, mirror of `config.h` |
| [docs/04-hardware.md](docs/04-hardware.md) | Block diagram, parts, wiring, printed parts, controller, WLAN |
| [docs/05-test-procedure.md](docs/05-test-procedure.md) | The SOP: calibration blocks A0 to A5, measurement blocks B0 to B10 |
| [docs/06-open-questions.md](docs/06-open-questions.md) | Decision list |
| [docs/07-safety.md](docs/07-safety.md) | Hazards, protective measures, braking, checklist |
| [docs/08-stand.md](docs/08-stand.md) | Stand: dimension chain, drum bearings, lever balance, torque pickup, wheel inertia |
| [docs/09-measurement-theory.md](docs/09-measurement-theory.md) | Formulas, error budget, sensors, calibration, measurement matrix, procedure |
| [docs/10-firmware.md](docs/10-firmware.md) | Firmware requirements |
| [docs/11-review.md](docs/11-review.md) | Consolidated review of setup, run and methodology: status of every finding, target sequence, report format, bench-day findings; clickable prototype [11-run-prototype.html](docs/11-run-prototype.html) |
| [docs/12-logbook.md](docs/12-logbook.md) | Logbook: what happened at the stand, day by day |

There is no 02: the earlier measurement concept was merged into 09. Everything in the
repository is in English, including firmware comments and the web UI (since 2026-11-26).

## Repository layout

| Path | |
|---|---|
| `firmware/` | PlatformIO project for the ESP32-S3: state machine, guided run, VESC driver, load cell, speed sources, BLE pressure sensor, web UI (`web/index.html` is baked into the binary) |
| `analysis/` | `crr.py` evaluates a run record the same way the firmware does; `check_params.py` and `check_links.py` keep docs and code consistent |
| `hardware/` | FreeCAD generators and exports of the printed parts, wiring and schematic generators, VESC configuration backups |
| `logo/` | The vmrr logo (mark, favicon, app icons) |
| `tools/` | Host-side tools: test-stand console over USB, run sync and report PDFs, firmware release and flashing over WLAN, VESC console and backup; see [tools/README.md](tools/README.md) |
| `data/` | `sd/vmrr/` mirrors the stand's SD card (run records, protocols, raw 80 SPS streams), `reports/` the test-report PDFs and their corrections; never edited, evaluations write new files |

## Quickstart

```sh
# WLAN password lives outside the repo
cp firmware/src/secrets.example.h firmware/src/secrets.h   # then set the password

# Build and flash (PlatformIO fetches NimBLE for the pressure sensor)
cd firmware && pio run -e esp32s3
pio run -t upload && pio device monitor -b 115200   # USB
python3 tools/flash_wlan.py                          # or over WLAN
python3 tools/release_fw.py                          # release on vmrr.de, the stand pulls it

# Evaluate a run record
python3 analysis/crr.py data/sd/vmrr/<run>/points.csv

# Consistency checks: every constant documented, every link valid
python3 analysis/check_params.py
python3 analysis/check_links.py
```

## Conventions

SI units internally (N, Nm, W, m, m/s, rad/s); km/h, bar and rpm only at the output.
Every physical constant lives in `firmware/src/config.h` and has a row in
`docs/03-parameters.md` with its origin. Unknown values are `TBD` with the method to
determine them, never a plausible placeholder. Working rules: [CLAUDE.md](CLAUDE.md).

## Safety

Open build without a guard, operated only by the builder and under supervision. The
drum stores about 1.3 kJ at 60 km/h and 3.7 kJ at 100 km/h; there is no mechanical brake, braking goes through the
controller or the phase-short relays of the emergency stop. Read
[docs/07-safety.md](docs/07-safety.md) before switching on.

## License

Code: MIT, see [LICENSE](LICENSE). Measurement data (`data/`) and test reports (PDF,
protocol, vmrr.de/logs): [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), credit
"vmrr.de" (2026-11-29).
