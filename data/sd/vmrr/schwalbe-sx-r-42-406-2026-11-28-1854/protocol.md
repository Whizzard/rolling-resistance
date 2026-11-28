# Measurement run schwalbe-sx-r-42-406-2026-11-28-1854

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1435 g · J_wheel 0.0400 kg·m² (bifilar) · Pressure cold: 4.07 bar · after warm-up: 4.08 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 12.0 °C · tire temperature after warm-up: 12.0 °C · start 2026-11-28 18:54 · end 2026-11-28 19:15 · duration 21 min · firmware Nov 28 2026 18:50:03 · controller FW 7.1 · speed source marks
Tire state: not stated · thickness not measured  
Note: ReTest with 4 Bar After fixes 
Raw data: /vmrr/schwalbe-sx-r-42-406-2026-11-28-1854/raw_schwalbe-sx-r-42-406-2026-11-28-1854.csv (sd)
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-11-28-1854  

## Stand build
Stand revision: not entered (Setup)

| Item | Value |
|---|---|
| Firmware | commit 2d95ceb1-dirty, built Nov 28 2026 18:50:03 |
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
| Controller | ok | FW 7.01 · 42.0 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 0.7 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Cell arm | ok | 85.0 mm |
| Revolutions | ok | drum marks, 8 per revolution (source while turning in the header) |
| Tire pressure | ok | AIRSPY-14203 · 4.07 bar · 12.8 °C · battery 16 % |
| Plateaus | ok | 15.0 · 28.8 · 40.0 · 60.0 km/h, reference 28.8 before and after |
| Wheel load | ok | 488.4 N |
| Storage | ok | SD 0 % used · report and raw data |
| Zeroing, wheel lifted | ok | tare 332912 counts · peak-to-peak 2833 counts (0.0126 N) · noise σ = 0.0030 N on F_roll (673 counts) |
| Zero point after the run | ok | -0.069 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.940 kg·m² ± 5 % | config.h, calculated; inertia correction per point |
| Tare | 332912 counts | step 4 of this run |
| A0 / B0 | 0.03944 Nm / 0.0002480 | pre-run of this run, before 0.00577 / 0.0002497 |
| A1 / B1 / J_wheel | 0.00967 / 0.00002110 / 0.0400 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.01983 / 0.00004198 | Schwalbe SX-R · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 5.07 bar, run schwalbe-sx-r-42-406-2026-11-28-1806, same wheel |
| Wheel circumference | 1.5126 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.1 | 0.0561 | 0.0483 | -0.0078 | 0.0073 |
| 15.0 | 0.0578 | 0.0538 | -0.0039 | 0.0113 |
| 28.7 | 0.1179 | 0.1619 | 0.0440 | 0.0125 |
| 28.9 | 0.1179 | 0.1532 | 0.0353 | 0.0096 |
| 39.9 | 0.1951 | 0.2336 | 0.0385 | 0.0103 |
| 40.0 | 0.1932 | 0.2420 | 0.0488 | 0.0095 |
| 59.9 | 0.3748 | 0.4062 | 0.0314 | 0.0161 |
| 60.0 | 0.3725 | 0.4267 | 0.0543 | 0.0086 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 1.1275 | 20.0 | 0.00510 | 4.08 | 12.5 |
| 2 | 1.1675 | 20.7 | 0.00529 | 4.08 | 12.2 |
| 3 | 1.1622 | 20.6 | 0.00526 | 4.08 | 12.1 |
| 4 | 1.1596 | 20.6 | 0.00525 | 4.10 | 12.0 |
| 5 | 1.1579 | 20.5 | 0.00524 | 4.08 | 12.0 |
| 6 | 1.1550 | 20.5 | 0.00523 | 4.10 | 12.0 |
| 7 | 1.1541 | 20.5 | 0.00522 | 4.08 | 12.0 |
| 8 | 1.1528 | 20.4 | 0.00522 | 4.05 | 12.0 |
| 9 | 1.1538 | 20.5 | 0.00522 | 4.10 | 11.9 |
| 10 | 1.1521 | 20.4 | 0.00522 | 4.08 | 12.0 |

Change in the last 5 min: -0.5 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending, then the same reference point (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.87 | 1 | 1.3331 | 1.3331 | 0.0001 | 0.000 | 0.0136 | 0.351 | 3.29 | 41.8 | 4.08 | 12.0 | yes |
| Reference before | 28.87 | 2 | 1.3339 | 1.3323 | -0.0016 | -0.001 | 0.0081 | 0.380 | 3.28 | 41.8 | 4.08 | 12.0 | yes |
| Reference before | 28.86 | 3 | 1.3353 | 1.3279 | -0.0074 | -0.006 | 0.0099 | 0.376 | 3.28 | 41.8 | 4.08 | 12.0 | yes |
| Plateau | 14.98 | 1 | 1.1479 | 1.1776 | 0.0297 | 0.023 | 0.0072 | 0.612 | 2.91 | 41.9 | 4.08 | 12.0 | yes |
| Plateau | 15.07 | 2 | 1.1520 | 1.1521 | 0.0001 | 0.000 | 0.0138 | 0.654 | 2.85 | 41.9 | 4.08 | 12.0 | yes |
| Plateau | 15.03 | 3 | 1.1546 | 1.1495 | -0.0051 | -0.004 | 0.0093 | 0.633 | 2.85 | 41.9 | 4.08 | 12.0 | yes |
| Plateau | 28.93 | 1 | 1.3395 | 1.3116 | -0.0280 | -0.022 | 0.0076 | 0.313 | 3.24 | 41.8 | 4.08 | 12.0 | yes |
| Plateau | 28.87 | 2 | 1.3398 | 1.3175 | -0.0223 | -0.017 | 0.0093 | 0.337 | 3.25 | 41.8 | 4.08 | 12.0 | yes |
| Plateau | 28.83 | 3 | 1.3353 | 1.3321 | -0.0033 | -0.003 | 0.0135 | 0.398 | 3.28 | 41.8 | 4.08 | 12.0 | yes |
| Plateau | 40.04 | 1 | 1.5170 | 1.5210 | 0.0041 | 0.003 | 0.0141 | 0.401 | 3.73 | 41.8 | 4.08 | 12.0 | yes |
| Plateau | 40.06 | 2 | 1.5156 | 1.5301 | 0.0145 | 0.011 | 0.0062 | 0.351 | 3.75 | 41.8 | 4.08 | 12.0 | yes |
| Plateau | 40.08 | 3 | 1.5164 | 1.5266 | 0.0102 | 0.008 | 0.0094 | 0.445 | 3.74 | 41.8 | 4.08 | 12.0 | yes |
| Plateau | 60.04 | 1 | 1.8558 | 1.8525 | -0.0033 | -0.003 | 0.0153 | 0.467 | 4.46 | 41.7 | 4.12 | 12.0 | yes |
| Plateau | 60.06 | 2 | 1.8530 | 1.8694 | 0.0164 | 0.013 | 0.0095 | 0.457 | 4.49 | 41.7 | 4.12 | 12.0 | yes |
| Plateau | 60.08 | 3 | 1.8514 | 1.8759 | 0.0245 | 0.019 | 0.0077 | 0.435 | 4.52 | 41.7 | 4.12 | 12.0 | yes |
| Reference after | 28.73 | 1 | 1.3189 | 1.3487 | 0.0298 | 0.023 | 0.0197 | 0.344 | 3.31 | 41.8 | 4.10 | 11.9 | yes |
| Reference after | 28.85 | 2 | 1.3139 | 1.3539 | 0.0400 | 0.031 | 0.0134 | 0.372 | 3.33 | 41.8 | 4.10 | 11.9 | yes |
| Reference after | 28.91 | 3 | 1.3214 | 1.3319 | 0.0105 | 0.008 | 0.0112 | 0.349 | 3.28 | 41.8 | 4.10 | 11.9 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.1515 | 0.0034 | 2.345 | 0.00521 | 0.00480 | ± 0.00007 | 8 | 0.13 % |
| 28.8 | 3/3 | 1.3382 | 0.0025 | 2.561 | 0.00606 | 0.00524 | ± 0.00008 | 8 | 0.12 % |
| 40.0 | 3/3 | 1.5163 | 0.0007 | 2.706 | 0.00686 | 0.00554 | ± 0.00008 | 8 | 0.11 % |
| 60.0 | 3/3 | 1.8534 | 0.0023 | 2.803 | 0.00839 | 0.00574 | ± 0.00009 | 8 | 0.11 % |

## Anchor 28.8 km/h
ΔM -0.0160 Nm · ΔCrr -0.00007 · 0.035 N on F_roll (limit 0.03 N), after minus before

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0569 | 0.0017 | 0.0514 | 0.0102 | 0.012 |
| 28.8 | 0.1179 | 0.0000 | 0.1110 | 0.0017 | 0.015 |
| 40.0 | 0.1942 | 0.0019 | 0.1893 | 0.0007 | 0.011 |
| 60.0 | 0.3736 | 0.0023 | 0.3696 | 0.0016 | 0.009 |

## Warnings
- W04 Anchor drift 0.035 N on F_roll between reference point before and after the plateaus

## Raw data
/vmrr/schwalbe-sx-r-42-406-2026-11-28-1854/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
