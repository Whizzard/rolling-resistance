# Measurement run schwalbe-sx-r-42-406-2026-11-28-1806

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 5.07 bar · after warm-up: 5.09 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 12.0 °C · tire temperature after warm-up: 11.8 °C · start 2026-11-28 18:06 · end 2026-11-28 18:29 · duration 22 min · firmware Nov 28 2026 17:32:03 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: ReTest with 4 Bar
Raw data: /vmrr/schwalbe-sx-r-42-406-2026-11-28-1806/raw_schwalbe-sx-r-42-406-2026-11-28-1806.csv (sd)
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-11-28-1806  

## Stand build
Stand revision: not entered (Setup)

| Item | Value |
|---|---|
| Firmware | commit 2d95ceb1-dirty, built Nov 28 2026 17:32:03 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.940 kg·m² (calculated) |
| Drum marks | 8 per revolution, 9 seen, revolution from intermediate magnet, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.9 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | FW 7.01 · 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 1.5 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Cell arm | ok | 85.0 mm |
| Revolutions | ok | drum marks, 8 per revolution (source while turning in the header) |
| Tire pressure | ok | AIRSPY-14203 · 5.07 bar · 13.0 °C · battery 13 % |
| Plateaus | ok | 15.0 · 28.8 · 40.0 · 60.0 km/h, reference 28.8 before and after |
| Wheel load | ok | 488.4 N |
| Storage | ok | SD 0 % used · report and raw data |
| Zeroing, wheel lifted | ok | tare 347366 counts · peak-to-peak 3104 counts (0.0138 N) · noise σ = 0.0032 N on F_roll (711 counts) |
| Zero point after the run | ok | -0.133 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.940 kg·m² ± 5 % | config.h, calculated; inertia correction per point |
| Tare | 347366 counts | step 4 of this run |
| A0 / B0 | 0.01325 Nm / 0.0002499 | pre-run of this run, before 0.08131 / 0.0002253 |
| A1 / B1 / J_wheel | 0.01983 / 0.00004198 / 0.0700 kg·m² | pre-run of this run (wheel spin-down), J ESTIMATED (WHEEL_J_FACTOR) |
| A1 / B1 before | 0.01547 / 0.00003745 | Schwalbe SX-R · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 5.14 bar, run 2026-11-28-1319, same wheel |
| Wheel circumference | 1.5243 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0350 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.1 | 0.0305 | 0.0163 | -0.0141 | 0.0120 |
| 15.0 | 0.0318 | 0.0306 | -0.0012 | 0.0093 |
| 28.7 | 0.0913 | 0.1450 | 0.0537 | 0.0139 |
| 28.9 | 0.0926 | 0.1274 | 0.0347 | 0.0169 |
| 39.9 | 0.1699 | 0.2061 | 0.0361 | 0.0100 |
| 40.0 | 0.1684 | 0.2117 | 0.0433 | 0.0101 |
| 60.0 | 0.3500 | 0.3895 | 0.0396 | 0.0095 |
| 60.0 | 0.3507 | 0.3979 | 0.0472 | 0.0074 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 1.0060 | 17.8 | 0.00455 | 5.05 | 12.4 |
| 2 | 1.0425 | 18.5 | 0.00472 | 5.07 | 12.3 |
| 3 | 1.0365 | 18.4 | 0.00469 | 5.09 | 12.1 |
| 4 | 1.0331 | 18.3 | 0.00468 | 5.07 | 12.0 |
| 5 | 1.0324 | 18.3 | 0.00467 | 5.09 | 12.0 |
| 6 | 1.0303 | 18.3 | 0.00466 | 5.05 | 12.0 |
| 7 | 1.0282 | 18.2 | 0.00465 | 5.09 | 12.0 |
| 8 | 1.0286 | 18.2 | 0.00466 | 5.14 | 12.0 |
| 9 | 1.0248 | 18.2 | 0.00464 | 5.09 | 12.0 |
| 10 | 1.0243 | 18.1 | 0.00464 | 5.09 | 11.8 |

Change in the last 5 min: -0.9 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending, then the same reference point (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.87 | 1 | 1.2361 | 1.2373 | 0.0012 | 0.001 | 0.0086 | 0.477 | 3.14 | 41.8 | 5.07 | 11.7 | yes |
| Reference before | 28.86 | 2 | 1.2383 | 1.2366 | -0.0017 | -0.001 | 0.0076 | 0.609 | 3.13 | 41.8 | 5.09 | 11.7 | yes |
| Reference before | 28.87 | 3 | 1.2391 | 1.2431 | 0.0040 | 0.003 | 0.0076 | 0.549 | 3.15 | 41.8 | 5.09 | 11.7 | yes |
| Plateau | 14.99 | 1 | 1.0530 | 1.0764 | 0.0234 | 0.017 | 0.0096 | 0.589 | 2.75 | 41.9 | 5.07 | 11.8 | yes |
| Plateau | 15.05 | 2 | 1.0596 | 1.0592 | -0.0004 | -0.000 | 0.0063 | 0.534 | 2.71 | 41.9 | 5.07 | 11.8 | yes |
| Plateau | 15.03 | 3 | 1.0592 | 1.0572 | -0.0020 | -0.001 | 0.0069 | 0.525 | 2.71 | 41.9 | 5.07 | 11.7 | yes |
| Plateau | 28.98 | 1 | 1.2515 | 1.2312 | -0.0203 | -0.015 | 0.0139 | 0.493 | 3.13 | 41.8 | 5.07 | 11.9 | yes |
| Plateau | 28.91 | 2 | 1.2465 | 1.2141 | -0.0324 | -0.024 | 0.0080 | 0.528 | 3.09 | 41.8 | 5.05 | 11.9 | yes |
| Plateau | 28.84 | 3 | 1.2475 | 1.2353 | -0.0122 | -0.009 | 0.0111 | 0.555 | 3.12 | 41.8 | 5.07 | 11.9 | yes |
| Plateau | 40.12 | 1 | 1.4198 | 1.4270 | 0.0072 | 0.005 | 0.0077 | 0.431 | 3.60 | 41.8 | 5.07 | 11.8 | yes |
| Plateau | 40.12 | 2 | 1.4229 | 1.4132 | -0.0098 | -0.007 | 0.0105 | 0.438 | 3.56 | 41.8 | 5.07 | 11.8 | yes |
| Plateau | 40.10 | 3 | 1.4216 | 1.4107 | -0.0109 | -0.008 | 0.0104 | 0.460 | 3.56 | 41.8 | 5.07 | 11.8 | yes |
| Plateau | 60.05 | 1 | 1.7493 | 1.7339 | -0.0154 | -0.011 | 0.0268 | 0.648 | 4.27 | 41.7 | 5.09 | 12.0 | yes |
| Plateau | 60.05 | 2 | 1.7482 | 1.7516 | 0.0034 | 0.003 | 0.0121 | 0.736 | 4.31 | 41.7 | 5.09 | 12.0 | yes |
| Plateau | 60.07 | 3 | 1.7478 | 1.7667 | 0.0190 | 0.014 | 0.0082 | 0.617 | 4.33 | 41.7 | 5.09 | 12.0 | yes |
| Reference after | 28.75 | 1 | 1.2268 | 1.2448 | 0.0180 | 0.013 | 0.0297 | 0.533 | 3.15 | 41.8 | 5.09 | 12.0 | yes |
| Reference after | 28.84 | 2 | 1.2219 | 1.2604 | 0.0385 | 0.029 | 0.0121 | 0.447 | 3.19 | 41.8 | 5.09 | 12.0 | yes |
| Reference after | 28.91 | 3 | 1.2288 | 1.2371 | 0.0083 | 0.006 | 0.0171 | 0.492 | 3.14 | 41.8 | 5.09 | 12.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.0573 | 0.0037 | 2.128 | 0.00479 | 0.00436 | ± 0.00017 | 8 | 0.15 % |
| 28.8 | 3/3 | 1.2485 | 0.0027 | 2.285 | 0.00565 | 0.00468 | ± 0.00018 | 8 | 0.14 % |
| 40.0 | 3/3 | 1.4214 | 0.0015 | 2.331 | 0.00643 | 0.00477 | ± 0.00018 | 8 | 0.13 % |
| 60.0 | 3/3 | 1.7484 | 0.0008 | 2.185 | 0.00792 | 0.00447 | ± 0.00017 | 8 | 0.14 % |

## Anchor 28.8 km/h
ΔM -0.0120 Nm · ΔCrr -0.00005 · 0.026 N on F_roll (limit 0.03 N), after minus before

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0311 | 0.0013 | 0.0222 | 0.0045 | 0.020 |
| 28.8 | 0.0920 | 0.0014 | 0.0856 | 0.0066 | 0.014 |
| 40.0 | 0.1692 | 0.0015 | 0.1631 | 0.0013 | 0.013 |
| 60.0 | 0.3503 | 0.0008 | 0.3420 | 0.0007 | 0.018 |

## Warnings
none

## Raw data
/vmrr/schwalbe-sx-r-42-406-2026-11-28-1806/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
