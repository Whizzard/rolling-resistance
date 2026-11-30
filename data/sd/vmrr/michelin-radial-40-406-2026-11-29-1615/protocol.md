# Measurement run michelin-radial-40-406-2026-11-29-1615

Tire: Michelin Radial · ETRTO: 40-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1835 g · J_wheel 0.0558 kg·m² (bifilar) · Pressure cold: 6.99 bar · after warm-up: 6.97 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 12.9 °C · end: 13.0 °C · tire temperature after warm-up: 13.0 °C · start 2026-11-29 16:15 · end 2026-11-29 16:33 · duration 20 min · firmware Nov 29 2026 11:55:21 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Retest after fixing drum 
Raw data: /vmrr/michelin-radial-40-406-2026-11-29-1615/raw_michelin-radial-40-406-2026-11-29-1615.csv (sd)
Online: https://vmrr.de/logs/michelin-radial-40-406-2026-11-29-1615  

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
| Load cell | ok | responding · 1.2 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 2 s ago |
| Wheel Hall | ok | pulse 2 s ago |
| AirSpy | ok | AIRSPY-14203 · 6.99 bar · 13.0 °C · battery 24 % |
| Zeroing, wheel lifted | ok | tare 354526 counts · peak-to-peak 37269 counts (0.1660 N) · noise σ = 0.0519 N on F_roll (11664 counts) |
| Zero point after the run | ok | -0.090 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 354526 counts | step 4 of this run |
| A0 / B0 | — Nm / — | pre-run of this run, before 0.12528 / 0.0002466 |
| A1 / B1 / J_wheel | 0.00916 / 0.00001936 / 0.0558 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.00937 / 0.00002047 | Michelin Radial · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 7.02 bar, run michelin-radial-40-406-2026-11-29-1157, same wheel |
| Wheel circumference | 1.4963 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.9 | 0.0925 | 0.0891 | -0.0034 | 0.0164 |
| 28.9 | 0.0899 | 0.0913 | 0.0014 | 0.0065 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 0.6488 | 11.5 | 0.00294 | 6.96 | 13.0 |
| 2 | 0.6635 | 11.8 | 0.00300 | 6.99 | 13.0 |
| 3 | 0.6538 | 11.6 | 0.00296 | 6.97 | 13.0 |
| 4 | 0.6531 | 11.6 | 0.00296 | 6.97 | 13.0 |
| 5 | 0.6588 | 11.7 | 0.00298 | 6.99 | 13.0 |
| 6 | 0.8072 | 14.3 | 0.00365 | 6.97 | 12.9 |
| 7 | 0.8038 | 14.2 | 0.00364 | 6.99 | 13.0 |
| 8 | 0.8011 | 14.2 | 0.00363 | 6.97 | 13.0 |
| 9 | 0.7943 | 14.1 | 0.00360 | 6.97 | 13.0 |
| 10 | 0.8098 | 14.3 | 0.00367 | 6.97 | 13.0 |

Change in the last 5 min: 22.9 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.87 | 1 | 1.0810 | 1.0749 | -0.0061 | -0.005 | 0.0079 | 0.403 | 2.82 | 41.9 | 6.97 | 13.0 | yes |
| Reference before | 28.86 | 2 | 1.0766 | 1.0737 | -0.0029 | -0.002 | 0.0098 | 0.457 | 2.83 | 41.9 | 6.97 | 13.0 | yes |
| Reference before | 28.86 | 3 | 1.0754 | 1.0717 | -0.0037 | -0.003 | 0.0105 | 0.428 | 2.82 | 41.9 | 6.97 | 13.0 | yes |
| Plateau | 28.86 | 1 | 1.0777 | 1.0784 | 0.0007 | 0.001 | 0.0079 | 0.413 | 2.83 | 41.9 | 6.97 | 13.0 | yes |
| Plateau | 28.86 | 2 | 1.0742 | 1.0723 | -0.0018 | -0.001 | 0.0073 | 0.468 | 2.82 | 41.9 | 6.97 | 13.0 | yes |
| Plateau | 28.87 | 3 | 1.0759 | 1.0761 | 0.0002 | 0.000 | 0.0104 | 0.468 | 2.83 | 41.9 | 6.97 | 13.0 | yes |
| Reference after | 28.87 | 1 | 1.0710 | 1.0790 | 0.0080 | 0.006 | 0.0131 | 0.449 | 2.83 | 41.9 | 6.97 | 13.0 | yes |
| Reference after | 28.88 | 2 | 1.0710 | 1.0745 | 0.0036 | 0.003 | 0.0086 | 0.500 | 2.83 | 41.9 | 6.97 | 13.0 | yes |
| Reference after | 28.87 | 3 | 1.0732 | 1.0714 | -0.0018 | -0.001 | 0.0099 | 0.442 | 2.81 | 41.9 | 6.97 | 13.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion. Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 3/3 | 1.0759 | 0.0018 | 2.248 | 0.00487 | 0.00460 | ± 0.00008 | 2 | 0.10 % | 1.0017 | 0.00461 |

## Anchor 28.8 km/h
ΔM -0.0059 Nm · ΔCrr -0.00003 · 0.013 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 1066 | 2.252 | 1.0000 |
| 1092 | 2.248 | 1.0017 |
| 1117 | 2.239 | 1.0059 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.0912 | 0.0026 | 0.0826 | 0.0047 | 0.019 |

## Warnings
- W12 Idle-loss model not determinable from the pre-run
- W23 Step 9 stopped: STOP pressed

## Raw data
/vmrr/michelin-radial-40-406-2026-11-29-1615/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
