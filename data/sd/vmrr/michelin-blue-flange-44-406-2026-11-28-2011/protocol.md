# Measurement run michelin-blue-flange-44-406-2026-11-28-2011

Tire: Michelin Blue Flange · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1360 g · J_wheel 0.0335 kg·m² (bifilar) · Pressure cold: 3.98 bar · after warm-up: 3.95 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 12.0 °C · tire temperature after warm-up: 12.0 °C · start 2026-11-28 20:11 · end 2026-11-28 20:32 · duration 22 min · firmware Nov 28 2026 19:21:40 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Test 4 Bar
Raw data: /vmrr/michelin-blue-flange-44-406-2026-11-28-2011/raw_michelin-blue-flange-44-406-2026-11-28-2011.csv (sd)
Online: https://vmrr.de/logs/michelin-blue-flange-44-406-2026-11-28-2011  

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
| Tire pressure | ok | AIRSPY-14203 · 3.98 bar · 13.0 °C · battery 13 % |
| Plateaus | ok | 15.0 · 28.8 · 40.0 · 60.0 km/h, reference 28.8 before and after |
| Wheel load | ok | 488.4 N |
| Storage | ok | SD 0 % used · report and raw data |
| Zeroing, wheel lifted | ok | tare 318998 counts · peak-to-peak 3648 counts (0.0162 N) · noise σ = 0.0039 N on F_roll (866 counts) |
| Zero point after the run | ok | 0.055 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.940 kg·m² ± 5 % | config.h, calculated; inertia correction per point |
| Tare | 318998 counts | step 4 of this run |
| A0 / B0 | 0.06498 Nm / 0.0002482 | pre-run of this run, before 0.01985 / 0.0002500 |
| A1 / B1 / J_wheel | 0.00893 / 0.00002065 / 0.0335 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| Wheel circumference | 1.5356 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.1 | 0.0831 | 0.0655 | -0.0176 | 0.0118 |
| 15.0 | 0.0809 | 0.0797 | -0.0011 | 0.0072 |
| 28.7 | 0.1450 | 0.1936 | 0.0486 | 0.0156 |
| 28.9 | 0.1411 | 0.1853 | 0.0442 | 0.0115 |
| 39.9 | 0.2224 | 0.2616 | 0.0392 | 0.0124 |
| 40.0 | 0.2200 | 0.2709 | 0.0510 | 0.0100 |
| 60.0 | 0.3991 | 0.4333 | 0.0342 | 0.0149 |
| 60.0 | 0.3990 | 0.4508 | 0.0517 | 0.0053 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 1.0024 | 17.7 | 0.00454 | 3.97 | 12.0 |
| 2 | 1.0392 | 18.4 | 0.00470 | 3.97 | 12.0 |
| 3 | 1.0342 | 18.3 | 0.00468 | 3.97 | 12.0 |
| 4 | 1.0310 | 18.3 | 0.00467 | 3.97 | 12.0 |
| 5 | 1.0291 | 18.2 | 0.00466 | 3.97 | 12.0 |
| 6 | 1.0256 | 18.2 | 0.00464 | 3.97 | 12.0 |
| 7 | 1.0243 | 18.2 | 0.00464 | 3.97 | 12.0 |
| 8 | 1.0209 | 18.1 | 0.00462 | 3.95 | 12.0 |
| 9 | 1.0190 | 18.1 | 0.00461 | 3.95 | 12.0 |
| 10 | 1.0183 | 18.0 | 0.00461 | 3.95 | 12.0 |

Change in the last 5 min: -1.0 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending, then the same reference point (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.88 | 1 | 1.2166 | 1.2121 | -0.0046 | -0.004 | 0.0064 | 0.272 | 2.96 | 41.8 | 3.95 | 12.0 | yes |
| Reference before | 28.87 | 2 | 1.2129 | 1.2115 | -0.0014 | -0.001 | 0.0068 | 0.284 | 2.96 | 41.8 | 3.97 | 12.0 | yes |
| Reference before | 28.86 | 3 | 1.2149 | 1.2134 | -0.0015 | -0.001 | 0.0094 | 0.267 | 2.96 | 41.8 | 3.95 | 12.0 | yes |
| Plateau | 14.98 | 1 | 1.0483 | 1.0728 | 0.0244 | 0.019 | 0.0113 | 0.642 | 2.61 | 41.9 | 3.95 | 12.0 | yes |
| Plateau | 15.06 | 2 | 1.0512 | 1.0499 | -0.0013 | -0.001 | 0.0111 | 0.665 | 2.57 | 41.9 | 3.95 | 12.0 | yes |
| Plateau | 15.02 | 3 | 1.0529 | 1.0468 | -0.0061 | -0.005 | 0.0061 | 0.690 | 2.56 | 41.9 | 3.95 | 12.0 | yes |
| Plateau | 28.68 | 1 | 1.2184 | 1.2568 | 0.0384 | 0.030 | 0.0227 | 0.285 | 3.04 | 41.8 | 3.95 | 12.0 | yes |
| Plateau | 28.83 | 2 | 1.2147 | 1.2721 | 0.0574 | 0.045 | 0.0103 | 0.290 | 3.10 | 41.8 | 3.95 | 12.0 | yes |
| Plateau | 28.94 | 3 | 1.2147 | 1.2319 | 0.0172 | 0.014 | 0.0212 | 0.318 | 3.01 | 41.8 | 3.95 | 12.0 | yes |
| Plateau | 40.25 | 1 | 1.3867 | 1.3624 | -0.0242 | -0.019 | 0.0169 | 0.382 | 3.34 | 41.8 | 3.95 | 12.0 | yes |
| Plateau | 40.17 | 2 | 1.3873 | 1.3362 | -0.0511 | -0.040 | 0.0080 | 0.407 | 3.27 | 41.8 | 3.93 | 12.0 | yes |
| Plateau | 40.08 | 3 | 1.3836 | 1.3464 | -0.0372 | -0.029 | 0.0082 | 0.382 | 3.29 | 41.8 | 3.95 | 12.0 | yes |
| Plateau | 60.06 | 1 | 1.7074 | 1.6867 | -0.0207 | -0.016 | 0.0138 | 0.598 | 4.04 | 41.7 | 3.95 | 12.0 | yes |
| Plateau | 60.05 | 2 | 1.7057 | 1.7059 | 0.0002 | 0.000 | 0.0108 | 0.560 | 4.08 | 41.7 | 3.95 | 12.0 | yes |
| Plateau | 60.06 | 3 | 1.7054 | 1.7183 | 0.0129 | 0.010 | 0.0166 | 0.676 | 4.11 | 41.7 | 3.95 | 12.0 | yes |
| Reference after | 28.74 | 1 | 1.2040 | 1.2292 | 0.0252 | 0.020 | 0.0147 | 0.389 | 2.99 | 41.8 | 3.97 | 12.0 | yes |
| Reference after | 28.86 | 2 | 1.1993 | 1.2426 | 0.0433 | 0.034 | 0.0125 | 0.377 | 3.03 | 41.8 | 3.95 | 12.0 | yes |
| Reference after | 28.92 | 3 | 1.2052 | 1.2126 | 0.0075 | 0.006 | 0.0047 | 0.303 | 2.96 | 41.8 | 3.95 | 12.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.0508 | 0.0023 | 2.072 | 0.00476 | 0.00424 | ± 0.00006 | 8 | 0.12 % |
| 28.8 | 3/3 | 1.2160 | 0.0021 | 2.246 | 0.00550 | 0.00460 | ± 0.00007 | 8 | 0.11 % |
| 40.0 | 3/3 | 1.3859 | 0.0020 | 2.374 | 0.00627 | 0.00486 | ± 0.00007 | 8 | 0.10 % |
| 60.0 | 3/3 | 1.7062 | 0.0010 | 2.452 | 0.00772 | 0.00502 | ± 0.00007 | 8 | 0.10 % |

## Anchor 28.8 km/h
ΔM -0.0120 Nm · ΔCrr -0.00005 · 0.026 N on F_roll (limit 0.03 N), after minus before

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0820 | 0.0022 | 0.0772 | 0.0066 | 0.011 |
| 28.8 | 0.1431 | 0.0039 | 0.1394 | 0.0023 | 0.008 |
| 40.0 | 0.2212 | 0.0024 | 0.2163 | 0.0034 | 0.011 |
| 60.0 | 0.3991 | 0.0001 | 0.3954 | 0.0003 | 0.008 |

## Warnings
none

## Raw data
/vmrr/michelin-blue-flange-44-406-2026-11-28-2011/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
