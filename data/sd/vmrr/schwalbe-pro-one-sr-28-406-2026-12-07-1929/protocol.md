# Measurement run schwalbe-pro-one-sr-28-406-2026-12-07-1929

Tire: Schwalbe Pro One SR · ETRTO: 28-406 · Tube: Tubeless · Rim: Schwer · Hub: Sturmey Archer 90/36 (36 spokes, 15 mm thru-axle, brake drum without cooling fins, no drive, silver) · tube material tubeless · rim inner width 28 mm, BSD 406 mm · Wheel mass 1245 g · J_wheel 0.0279 kg·m² (bifilar) · Pressure cold: 7.98 bar · after warm-up: — bar · Wheel load: 49.0 kg (480.2 N) = 47.72 kg without wheel, measured 2026-12-02-1732 + wheel 1.245 kg, weighed  
AirSpy temperature start: 16.0 °C · end: 14.2 °C · after warm-up: — °C · start 2026-12-07 19:29 · end 2026-12-07 19:33 · duration 4 min · firmware 2026-12-07 14:13:54 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2
Raw data: /vmrr/schwalbe-pro-one-sr-28-406-2026-12-07-1929/raw_schwalbe-pro-one-sr-28-406-2026-12-07-1929.csv (sd)
Online: https://vmrr.de/logs/schwalbe-pro-one-sr-28-406-2026-12-07-1929  

**ABORTED: aborted by operator**

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 907112ac, built 2026-12-07 14:13:54 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.820 kg·m² (measured from the ramps; calculated 1.940) |
| Drum marks | 8 per revolution, 8 seen, revolution from every 8th edge, echo filter 35 % |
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
| Load cell | ok | responding · 19.2 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-25680 · 7.98 bar · 16.0 °C · battery 35 % |
| Zeroing, wheel lifted | ok | tare 242317 counts · peak-to-peak 5426 counts (0.0242 N) · noise σ = 0.0057 N on F_roll (1288 counts) |
| End-stop test, spin-ups | LOW | cell/motor at least 0.81 (limit 0.95), cell up to 92 % FS |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 242317 counts | step 4 of this run |
| A0 / B0 | 0.14239 Nm / 0.0000000 | pre-run of this run, before 0.13456 / 0.0000000 |
| A1 / B1 / J_wheel | 0.01078 / 0.00001897 / 0.0279 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.01265 / 0.00002224 | Schwalbe Pro One SR · Tubeless · Schwer · Sturmey Archer 90/36, 8.09 bar, run schwalbe-pro-one-sr-28-406-2026-11-30-1907, same wheel |
| Wheel circumference | 1.4131 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.8 | 0.1430 | 0.1434 | 0.0004 | 0.0157 |
| 28.8 | 0.1418 | 0.1426 | 0.0009 | 0.0219 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | — | — | — | 7.93 | 15.0 |

## Anchor 28.8 km/h
no valid comparison (reference before or after missing)

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W12 Idle loss from one speed (28.8 km/h): 0.1424 Nm, valid only there
- W06 Run aborted in step 9: aborted by operator

## Raw data
/vmrr/schwalbe-pro-one-sr-28-406-2026-12-07-1929/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
