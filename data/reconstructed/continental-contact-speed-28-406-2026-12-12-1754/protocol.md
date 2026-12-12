# Measurement run continental-contact-speed-28-406-2026-12-12-1754

Reconstructed: the measurement before the Repeat of run continental-contact-speed-28-406-2026-12-12-1754 (the Repeat threw its points away)

Tire: Continental Contact Speed · ETRTO: 28-406 · Tube: Ginkgo Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 6.52 bar · after warm-up: 6.49 bar · Wheel load: 34.4 kg (337.3 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.400 kg, weighed  
AirSpy temperature start: 16.0 °C · end: 14.0 °C · after warm-up: 14.6 °C · start 2026-12-12 17:54 · end 2026-12-12 18:12 · duration 18 min · firmware 2026-12-12 17:35:40 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series continental-contact-speed-28-406-2026-12-12-1754: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar.
Raw data: /vmrr/continental-contact-speed-28-406-2026-12-12-1754/raw_continental-contact-speed-28-406-2026-12-12-1754.csv (sd)
Online: https://vmrr.de/logs/continental-contact-speed-28-406-2026-12-12-1754  


## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit 9c607eea, built 2026-12-12 17:35:40 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.682 kg·m² (learned in 130 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.8 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 42.0 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 19.8 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-14203 · 6.52 bar · 16.0 °C · battery 22 % |
| Zeroing, wheel lifted | ok | tare 253611 counts · peak-to-peak 2850 counts (0.0123 N) · noise σ = 0.0032 N on F_roll (748 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.06 (limit 0.95), cell up to 87 % FS |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.682 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 253611 counts | step 4 of this run |
| A0 / B0 | 0.05302 Nm / 0.0002209 | pre-run of this run, before 0.02064 / 0.0002158 |
| A1 / B1 / J_wheel | 0.02028 / 0.00004087 / 0.0633 kg·m² | pre-run of this run (wheel spin-down), J ESTIMATED (WHEEL_J_FACTOR) |
| Wheel circumference | 1.4496 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0350 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0631 | 0.0695 | 0.0064 | 0.0108 |
| 15.0 | 0.0617 | 0.0600 | -0.0017 | 0.0137 |
| 28.8 | 0.1232 | 0.1235 | 0.0002 | 0.0238 |
| 28.8 | 0.1235 | 0.1179 | -0.0056 | 0.0217 |
| 40.0 | 0.1817 | 0.1760 | -0.0057 | 0.0092 |
| 40.0 | 0.1854 | 0.1821 | -0.0033 | 0.0148 |
| 65.0 | 0.3769 | 0.3866 | 0.0098 | 0.0202 |
| 65.0 | 0.3844 | 0.3794 | -0.0050 | 0.0138 |

## Idle loss pre/post
Post-run not driven (the series was cancelled).

## Result per plateau
Computed from the points by tools/report_pdf (revision).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % |
| 28.8 | 0/0 | — | — | — | — | — | ± — | 0 | — % |
| 40.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % |
| 65.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % |

## Warnings
- W03 Point 40.0 km/h #1 invalid: net dv/dt -0.022 km/h/s
