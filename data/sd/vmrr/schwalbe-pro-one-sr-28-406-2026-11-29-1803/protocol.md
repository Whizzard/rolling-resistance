# Measurement run schwalbe-pro-one-sr-28-406-2026-11-29-1803

Tire: Schwalbe Pro One SR · ETRTO: 28-406 · Tube: Tubeless · Rim: Schwer · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material tubeless · rim inner width 28 mm, BSD 406 mm · Wheel mass 1245 g · J_wheel 0.0279 kg·m² (bifilar) · Pressure cold: 6.09 bar · after warm-up: 6.14 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 12.0 °C · end: 12.0 °C · tire temperature after warm-up: 12.0 °C · start 2026-11-29 18:03 · end 2026-11-29 18:18 · duration 15 min · firmware Nov 29 2026 17:53:05 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Retest after fixing drum
Raw data: /vmrr/schwalbe-pro-one-sr-28-406-2026-11-29-1803/raw_schwalbe-pro-one-sr-28-406-2026-11-29-1803.csv (sd)
Online: https://vmrr.de/logs/schwalbe-pro-one-sr-28-406-2026-11-29-1803  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit a90a6d59-dirty, built Nov 29 2026 17:53:05 |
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
| Load cell | ok | responding · 0.7 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 4 s ago |
| Wheel Hall | ok | pulse 9 s ago |
| AirSpy | ok | AIRSPY-25680 · 6.09 bar · 12.0 °C · battery 100 % |
| Zeroing, wheel lifted | ok | tare 332541 counts · peak-to-peak 19474 counts (0.0867 N) · noise σ = 0.0183 N on F_roll (4104 counts) |
| Zero point after the run | ok | -0.007 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 332541 counts | step 4 of this run |
| A0 / B0 | — Nm / — | pre-run of this run, before 0.12528 / 0.0002466 |
| A1 / B1 / J_wheel | 0.01858 / 0.00001739 / 0.0279 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.01779 / 0.00001887 | Schwalbe Pro One SR · Tubeless · Schwer · Sturmey Archer 90, 6.02 bar, run schwalbe-pro-one-sr-28-406-2026-11-28-2119, same wheel |
| Wheel circumference | 1.4559 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.9 | 0.1282 | 0.1275 | -0.0007 | 0.0089 |
| 28.9 | 0.1287 | 0.1262 | -0.0025 | 0.0073 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 0.9978 | 17.7 | 0.00452 | 6.09 | 12.0 |
| 2 | 1.0316 | 18.3 | 0.00467 | 6.12 | 12.0 |
| 3 | 1.0229 | 18.1 | 0.00463 | 6.12 | 12.0 |
| 4 | 1.0134 | 18.0 | 0.00459 | 6.19 | 12.0 |
| 5 | 1.0092 | 17.9 | 0.00457 | 6.11 | 12.0 |
| 6 | 1.0064 | 17.8 | 0.00456 | 6.14 | 12.0 |
| 7 | 1.0040 | 17.8 | 0.00454 | 6.14 | 12.0 |
| 8 | 1.0002 | 17.7 | 0.00453 | 6.14 | 12.0 |
| 9 | 0.9994 | 17.7 | 0.00452 | 6.14 | 12.0 |
| 10 | 0.9996 | 17.7 | 0.00453 | 6.14 | 12.0 |

Change in the last 5 min: -0.9 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.87 | 1 | 1.2805 | 1.2773 | -0.0032 | -0.003 | 0.0129 | 0.351 | 3.16 | 41.8 | 6.14 | 12.0 | yes |
| Reference before | 28.87 | 2 | 1.2752 | 1.2771 | 0.0018 | 0.002 | 0.0096 | 0.343 | 3.16 | 41.9 | 6.14 | 12.0 | yes |
| Reference before | 28.87 | 3 | 1.2778 | 1.2769 | -0.0009 | -0.001 | 0.0070 | 0.435 | 3.16 | 41.8 | 6.14 | 12.0 | yes |
| Plateau | 28.86 | 1 | 1.2810 | 1.2795 | -0.0015 | -0.001 | 0.0089 | 0.315 | 3.16 | 41.8 | 6.14 | 12.0 | yes |
| Plateau | 28.86 | 2 | 1.2794 | 1.2795 | 0.0001 | 0.000 | 0.0084 | 0.385 | 3.17 | 41.8 | 6.14 | 12.0 | yes |
| Plateau | 28.86 | 3 | 1.2750 | 1.2778 | 0.0028 | 0.002 | 0.0074 | 0.315 | 3.16 | 41.8 | 6.14 | 12.0 | yes |
| Reference after | 28.87 | 1 | 1.2789 | 1.2776 | -0.0013 | -0.001 | 0.0077 | 0.343 | 3.16 | 41.8 | 6.14 | 12.0 | yes |
| Reference after | 28.87 | 2 | 1.2783 | 1.2760 | -0.0023 | -0.002 | 0.0078 | 0.302 | 3.16 | 41.8 | 6.14 | 12.0 | yes |
| Reference after | 28.85 | 3 | 1.2754 | 1.2695 | -0.0059 | -0.005 | 0.0141 | 0.375 | 3.14 | 41.8 | 6.14 | 12.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion. Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 3/3 | 1.2785 | 0.0031 | 2.657 | 0.00579 | 0.00544 | ± 0.00008 | 2 | 0.15 % | 0.9994 | 0.00544 |

## Anchor 28.8 km/h
ΔM -0.0003 Nm · ΔCrr -0.00000 · 0.001 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 765 | 2.655 | 1.0000 |
| 791 | 2.657 | 0.9994 |
| 816 | 2.654 | 1.0003 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1285 | 0.0005 | 0.1234 | 0.0033 | 0.011 |

## Warnings
- W12 Idle-loss model not determinable from the pre-run

## Raw data
/vmrr/schwalbe-pro-one-sr-28-406-2026-11-29-1803/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
