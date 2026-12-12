# Measurement run continental-contact-speed-28-406-2026-12-12-1959

Reconstructed: pressure 2 of series continental-contact-speed-28-406-2026-12-12-1937, cancelled after a pressure drop at a later pressure; the stand dropped the finished pressures (W27)

Tire: Continental Contact Speed · ETRTO: 28-406 · Tube: Ginkgo Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 6.06 bar · after warm-up: 6.09 bar · Wheel load: 34.4 kg (337.3 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.400 kg, weighed  
AirSpy temperature start: 14.0 °C · end: 14.0 °C · after warm-up: 14.0 °C · start 2026-12-12 19:59 · end 2026-12-12 20:07 · duration 8 min · firmware 2026-12-12 18:44:02 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series continental-contact-speed-28-406-2026-12-12-1937: pressure 2 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar.
Raw data: /vmrr/continental-contact-speed-28-406-2026-12-12-1937/raw_continental-contact-speed-28-406-2026-12-12-1937.csv (sd)
Online: https://vmrr.de/logs/continental-contact-speed-28-406-2026-12-12-1959  


## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit 728eb8b9, built 2026-12-12 18:44:02 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.555 kg·m² (learned in 155 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.8 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 21.5 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-14203 · 7.01 bar · 15.0 °C · battery 21 % |
| Zeroing, wheel lifted | ok | tare 246098 counts · peak-to-peak 1174 counts (0.0051 N) · noise σ = 0.0016 N on F_roll (362 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.09 (limit 0.95), cell up to 89 % FS |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.555 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 246098 counts | step 4 of this run |
| A0 / B0 | 0.05985 Nm / 0.0002232 | pre-run of this run, before 0.01799 / 0.0002211 |
| A1 / B1 / J_wheel | 0.02241 / 0.00003988 / 0.0612 kg·m² | pre-run of this run (wheel spin-down), J ESTIMATED (WHEEL_J_FACTOR) |
| A1 / B1 before | 0.02224 / 0.00004156 | Continental Contact Speed · Ginkgo Latex · Alexrims MD25 · Sturmey Archer 90, 6.61 bar, run continental-contact-speed-28-406-2026-12-12-, same wheel |
| Wheel circumference | 1.4251 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0350 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0753 | 0.0724 | -0.0030 | 0.0169 |
| 15.0 | 0.0786 | 0.0786 | 0.0000 | 0.0145 |
| 28.8 | 0.1255 | 0.1233 | -0.0022 | 0.0294 |
| 28.8 | 0.1234 | 0.1351 | 0.0117 | 0.0260 |
| 40.0 | 0.1880 | 0.1957 | 0.0077 | 0.0098 |
| 40.0 | 0.1889 | 0.1926 | 0.0037 | 0.0126 |
| 65.0 | 0.3928 | 0.3957 | 0.0030 | 0.0180 |
| 65.0 | 0.3930 | 0.3879 | -0.0051 | 0.0136 |

## Result per plateau
Computed from the points by tools/report_pdf (revision).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % |
| 28.8 | 0/0 | — | — | — | — | — | ± — | 0 | — % |
| 40.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % |
| 65.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % |

## Idle loss pre/post
Post-run not driven (the series was cancelled).

## Warnings
- W04 Anchor drift 0.046 N on F_roll between reference point before and after the plateaus
