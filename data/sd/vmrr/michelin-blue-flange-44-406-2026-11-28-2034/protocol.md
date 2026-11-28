# Measurement run michelin-blue-flange-44-406-2026-11-28-2034

Tire: Michelin Blue Flange · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1360 g · J_wheel 0.0335 kg·m² (bifilar) · Pressure cold: 5.05 bar · after warm-up: 4.97 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 12.0 °C · end: 12.0 °C · tire temperature after warm-up: 11.8 °C · start 2026-11-28 20:34 · end 2026-11-28 20:55 · duration 21 min · firmware Nov 28 2026 19:21:40 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Test 5 Bar
Raw data: /vmrr/michelin-blue-flange-44-406-2026-11-28-2034/raw_michelin-blue-flange-44-406-2026-11-28-2034.csv (sd)
Online: https://vmrr.de/logs/michelin-blue-flange-44-406-2026-11-28-2034  

## Stand build
Stand revision: not entered (Setup)

| Item | Value |
|---|---|
| Firmware | commit 2d95ceb1-dirty, built Nov 28 2026 19:21:40 |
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
| Load cell | ok | responding · 1.0 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Cell arm | ok | 85.0 mm |
| Revolutions | ok | drum marks, 8 per revolution (source while turning in the header) |
| Tire pressure | ok | AIRSPY-14203 · 5.05 bar · 12.0 °C · battery 13 % |
| Plateaus | ok | 15.0 · 28.8 · 40.0 · 60.0 km/h, reference 28.8 before and after |
| Wheel load | ok | 488.4 N |
| Storage | ok | SD 0 % used · report and raw data |
| Zeroing, wheel lifted | ok | tare 340212 counts · peak-to-peak 5241 counts (0.0233 N) · noise σ = 0.0053 N on F_roll (1179 counts) |
| Zero point after the run | ok | 0.024 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.940 kg·m² ± 5 % | config.h, calculated; inertia correction per point |
| Tare | 340212 counts | step 4 of this run |
| A0 / B0 | 0.01270 Nm / 0.0002517 | pre-run of this run, before 0.06018 / 0.0002487 |
| A1 / B1 / J_wheel | 0.00941 / 0.00001923 / 0.0335 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.00893 / 0.00002065 | Michelin Blue Flange · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 3.98 bar, run michelin-blue-flange-44-406-2026-11-28-2011, same wheel |
| Wheel circumference | 1.5455 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.1 | 0.0407 | 0.0236 | -0.0171 | 0.0098 |
| 15.0 | 0.0367 | 0.0401 | 0.0034 | 0.0086 |
| 28.7 | 0.0980 | 0.1394 | 0.0414 | 0.0156 |
| 28.9 | 0.0602 | 0.1275 | 0.0673 | 0.1163 |
| 39.9 | 0.1768 | 0.2136 | 0.0369 | 0.0165 |
| 40.0 | 0.1710 | 0.2263 | 0.0553 | 0.0093 |
| 59.9 | 0.3553 | 0.3935 | 0.0382 | 0.0137 |
| 60.0 | 0.3497 | 0.4143 | 0.0646 | 0.0091 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 0.9164 | 16.2 | 0.00415 | 5.02 | 12.0 |
| 2 | 0.9510 | 16.9 | 0.00431 | 5.02 | 12.0 |
| 3 | 0.9473 | 16.8 | 0.00429 | 5.00 | 12.0 |
| 4 | 0.9458 | 16.8 | 0.00428 | 5.00 | 12.0 |
| 5 | 0.9450 | 16.8 | 0.00428 | 5.00 | 11.9 |
| 6 | 0.9442 | 16.7 | 0.00427 | 5.00 | 12.0 |
| 7 | 0.9417 | 16.7 | 0.00426 | 5.00 | 12.0 |
| 8 | 0.9427 | 16.7 | 0.00427 | 4.99 | 12.0 |
| 9 | 0.9401 | 16.7 | 0.00426 | 4.97 | 12.0 |
| 10 | 0.9417 | 16.7 | 0.00426 | 4.97 | 11.8 |

Change in the last 5 min: -0.4 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending, then the same reference point (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.86 | 1 | 1.0866 | 1.0873 | 0.0007 | 0.001 | 0.0103 | 0.256 | 2.77 | 41.8 | 4.97 | 11.8 | yes |
| Reference before | 28.86 | 2 | 1.0892 | 1.0888 | -0.0004 | -0.000 | 0.0061 | 0.284 | 2.78 | 41.8 | 4.99 | 11.6 | yes |
| Reference before | 28.86 | 3 | 1.0883 | 1.0888 | 0.0006 | 0.000 | 0.0100 | 0.234 | 2.78 | 41.8 | 4.99 | 11.6 | yes |
| Plateau | 14.98 | 1 | 0.9198 | 0.9379 | 0.0180 | 0.014 | 0.0096 | 0.565 | 2.41 | 41.9 | 4.97 | 12.0 | yes |
| Plateau | 15.06 | 2 | 0.9218 | 0.9263 | 0.0045 | 0.004 | 0.0085 | 0.721 | 2.39 | 41.9 | 4.97 | 12.0 | yes |
| Plateau | 15.04 | 3 | 0.9237 | 0.9175 | -0.0062 | -0.005 | 0.0061 | 0.690 | 2.37 | 41.9 | 4.97 | 12.0 | yes |
| Plateau | 28.98 | 1 | 1.0877 | 1.0728 | -0.0149 | -0.012 | 0.0133 | 0.263 | 2.75 | 41.8 | 4.97 | 12.0 | yes |
| Plateau | 28.88 | 2 | 1.0902 | 1.0529 | -0.0373 | -0.030 | 0.0160 | 0.249 | 2.70 | 41.8 | 4.97 | 12.0 | yes |
| Plateau | 28.83 | 3 | 1.0884 | 1.0835 | -0.0049 | -0.004 | 0.0185 | 0.294 | 2.76 | 41.8 | 4.97 | 12.0 | yes |
| Plateau | 40.19 | 1 | 1.2525 | 1.2311 | -0.0213 | -0.017 | 0.0129 | 0.441 | 3.15 | 41.8 | 4.97 | 11.8 | yes |
| Plateau | 40.13 | 2 | 1.2562 | 1.2252 | -0.0310 | -0.025 | 0.0079 | 0.447 | 3.13 | 41.8 | 4.97 | 11.9 | yes |
| Plateau | 40.08 | 3 | 1.2540 | 1.2356 | -0.0184 | -0.015 | 0.0121 | 0.468 | 3.15 | 41.8 | 4.97 | 11.9 | yes |
| Plateau | 60.33 | 1 | 1.5715 | 1.6082 | 0.0366 | 0.029 | 0.0181 | 0.534 | 3.98 | 41.7 | 4.95 | 11.8 | yes |
| Plateau | 60.33 | 2 | 1.5757 | 1.5563 | -0.0194 | -0.015 | 0.0168 | 0.702 | 3.86 | 41.7 | 4.97 | 11.8 | yes |
| Plateau | 60.28 | 3 | 1.5773 | 1.5248 | -0.0526 | -0.042 | 0.0131 | 0.570 | 3.78 | 41.7 | 4.97 | 11.8 | yes |
| Reference after | 28.89 | 1 | 1.0803 | 1.0880 | 0.0077 | 0.006 | 0.0189 | 0.228 | 2.78 | 41.8 | 4.97 | 12.0 | yes |
| Reference after | 28.88 | 2 | 1.0813 | 1.0729 | -0.0084 | -0.007 | 0.0109 | 0.235 | 2.74 | 41.8 | 4.97 | 12.0 | yes |
| Reference after | 28.86 | 3 | 1.0785 | 1.0710 | -0.0075 | -0.006 | 0.0087 | 0.240 | 2.74 | 41.8 | 4.97 | 12.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.9218 | 0.0019 | 1.902 | 0.00417 | 0.00389 | ± 0.00010 | 8 | 0.14 % |
| 28.8 | 3/3 | 1.0888 | 0.0013 | 2.082 | 0.00493 | 0.00426 | ± 0.00011 | 8 | 0.13 % |
| 40.0 | 3/3 | 1.2542 | 0.0019 | 2.208 | 0.00568 | 0.00452 | ± 0.00011 | 8 | 0.12 % |
| 60.0 | 3/3 | 1.5749 | 0.0030 | 2.289 | 0.00713 | 0.00469 | ± 0.00011 | 8 | 0.12 % |

## Anchor 28.8 km/h
ΔM -0.0080 Nm · ΔCrr -0.00004 · 0.018 N on F_roll (limit 0.03 N), after minus before

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0387 | 0.0040 | 0.0357 | 0.0121 | 0.007 |
| 28.8 | 0.0791 | 0.0378 | 0.0982 | 0.0010 | 0.042 |
| 40.0 | 0.1739 | 0.0058 | 0.1743 | 0.0060 | 0.001 |
| 60.0 | 0.3525 | 0.0055 | 0.3572 | 0.0045 | 0.010 |

## Warnings
- W08 Idle-loss drift 0.042 N above 0.02 N: discard series

## Raw data
/vmrr/michelin-blue-flange-44-406-2026-11-28-2034/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
