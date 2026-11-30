# Measurement run michelin-radial-40-406-2026-11-29-1724

Tire: Michelin Radial · ETRTO: 40-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1835 g · J_wheel 0.0558 kg·m² (bifilar) · Pressure cold: 7.06 bar · after warm-up: 7.09 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 12.2 °C · end: 12.9 °C · tire temperature after warm-up: 12.6 °C · start 2026-11-29 17:24 · end 2026-11-29 17:40 · duration 16 min · firmware Nov 29 2026 11:55:21 · controller FW 7.1 · speed source marks
Tire state: not stated · thickness not measured  
Note: Retest after fixing drum #2
Raw data: /vmrr/michelin-radial-40-406-2026-11-29-1724/raw_michelin-radial-40-406-2026-11-29-1724.csv (sd)
Online: https://vmrr.de/logs/michelin-radial-40-406-2026-11-29-1724  

## Stand build
Stand revision: not entered (Setup)

| Item | Value |
|---|---|
| Firmware | commit a90a6d59, built Nov 29 2026 11:55:21 |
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
| Controller | ok | 42.0 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 4.2 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 0 s ago |
| Wheel Hall | ok | pulse 19 s ago |
| AirSpy | ok | AIRSPY-14203 · 7.06 bar · 12.2 °C · battery 27 % |
| Zeroing, wheel lifted | ok | tare 332252 counts · peak-to-peak 10101 counts (0.0450 N) · noise σ = 0.0100 N on F_roll (2249 counts) |
| Zero point after the run | ok | -0.003 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 332252 counts | step 4 of this run |
| A0 / B0 | — Nm / — | pre-run of this run, before 0.12528 / 0.0002466 |
| A1 / B1 / J_wheel | 0.00926 / 0.00001979 / 0.0558 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.00915 / 0.00001936 | Michelin Radial · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 6.99 bar, run michelin-radial-40-406-2026-11-29-1615, same wheel |
| Wheel circumference | 1.4961 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.9 | 0.1345 | 0.1433 | 0.0088 | 0.0103 |
| 28.9 | 0.1333 | 0.1351 | 0.0019 | 0.0078 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 0.8728 | 15.5 | 0.00395 | 7.07 | 12.4 |
| 2 | 0.9056 | 16.1 | 0.00410 | 7.06 | 12.6 |
| 3 | 0.8884 | 15.7 | 0.00402 | 7.09 | 12.8 |
| 4 | 0.8788 | 15.6 | 0.00398 | 7.09 | 12.6 |
| 5 | 0.8722 | 15.5 | 0.00395 | 7.09 | 12.7 |
| 6 | 0.8676 | 15.4 | 0.00393 | 7.09 | 12.4 |
| 7 | 0.8619 | 15.3 | 0.00390 | 7.09 | 12.5 |
| 8 | 0.8611 | 15.3 | 0.00390 | 7.12 | 12.8 |
| 9 | 0.8574 | 15.2 | 0.00388 | 7.11 | 12.8 |
| 10 | 0.8566 | 15.2 | 0.00388 | 7.09 | 12.6 |

Change in the last 5 min: -1.8 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.88 | 1 | 1.1189 | 1.1188 | -0.0000 | -0.000 | 0.0119 | 0.544 | 2.82 | 41.9 | 7.11 | 12.7 | yes |
| Reference before | 28.88 | 2 | 1.1177 | 1.1156 | -0.0021 | -0.002 | 0.0116 | 0.547 | 2.81 | 41.9 | 7.11 | 12.7 | yes |
| Reference before | 28.87 | 3 | 1.1154 | 1.1114 | -0.0040 | -0.003 | 0.0118 | 0.553 | 2.81 | 41.9 | 7.11 | 12.7 | yes |
| Plateau | 28.87 | 1 | 1.1209 | 1.1172 | -0.0037 | -0.003 | 0.0116 | 0.561 | 2.82 | 41.9 | 7.09 | 12.8 | yes |
| Plateau | 28.87 | 2 | 1.1202 | 1.1147 | -0.0055 | -0.004 | 0.0112 | 0.578 | 2.81 | 41.9 | 7.09 | 12.8 | yes |
| Plateau | 28.86 | 3 | 1.1173 | 1.1159 | -0.0014 | -0.001 | 0.0096 | 0.607 | 2.81 | 41.9 | 7.09 | 12.8 | yes |
| Reference after | 28.87 | 1 | 1.1171 | 1.1199 | 0.0028 | 0.002 | 0.0101 | 0.545 | 2.82 | 41.9 | 7.09 | 12.8 | yes |
| Reference after | 28.88 | 2 | 1.1178 | 1.1171 | -0.0007 | -0.001 | 0.0103 | 0.517 | 2.82 | 41.9 | 7.11 | 12.7 | yes |
| Reference after | 28.87 | 3 | 1.1137 | 1.1111 | -0.0026 | -0.002 | 0.0113 | 0.559 | 2.81 | 41.9 | 7.09 | 12.7 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion. Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 3/3 | 1.1195 | 0.0019 | 2.342 | 0.00507 | 0.00480 | ± 0.00008 | 2 | 0.10 % | 0.9980 | 0.00479 |

## Anchor 28.8 km/h
ΔM -0.0011 Nm · ΔCrr -0.00001 · 0.003 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 840 | 2.337 | 1.0000 |
| 865 | 2.342 | 0.9980 |
| 891 | 2.335 | 1.0011 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1339 | 0.0012 | 0.1230 | 0.0004 | 0.024 |

## Warnings
- W12 Idle-loss model not determinable from the pre-run
- W08 Idle-loss drift 0.024 N above 0.02 N: discard series

## Raw data
/vmrr/michelin-radial-40-406-2026-11-29-1724/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
