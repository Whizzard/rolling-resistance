# Measurement run schwalbe-sx-r-42-406-2026-11-29-1911

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1435 g · J_wheel 0.0400 kg·m² (bifilar) · Pressure cold: 4.95 bar · after warm-up: 4.97 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 13.0 °C · tire temperature after warm-up: 13.0 °C · start 2026-11-29 19:11 · end 2026-11-29 19:27 · duration 15 min · firmware Nov 29 2026 19:08:50 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Retest after fixing drum
Raw data: /vmrr/schwalbe-sx-r-42-406-2026-11-29-1911/raw_schwalbe-sx-r-42-406-2026-11-29-1911.csv (sd)
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-11-29-1911  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit a90a6d59-dirty, built Nov 29 2026 19:08:50 |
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
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 0.2 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 3 s ago |
| Wheel Hall | ok | pulse 2 s ago |
| AirSpy | due, done | AIRSPY-14203 · 4.95 bar · +1 other in range |
| Zeroing, wheel lifted | ok | tare 326494 counts · peak-to-peak 3691 counts (0.0164 N) · noise σ = 0.0046 N on F_roll (1023 counts) |
| Zero point after the run | ok | 0.034 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 326494 counts | step 4 of this run |
| A0 / B0 | — Nm / — | pre-run of this run, before 0.12528 / 0.0002466 |
| A1 / B1 / J_wheel | 0.00947 / 0.00002122 / 0.0400 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.00996 / 0.00002125 | Schwalbe SX-R · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 5.04 bar, run schwalbe-sx-r-42-406-2026-11-29-1857, same wheel |
| Wheel circumference | 1.5210 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.9 | 0.1343 | 0.1421 | 0.0078 | 0.0058 |
| 28.9 | 0.1350 | 0.1348 | -0.0002 | 0.0107 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 0.8271 | 14.6 | 0.00374 | 4.97 | 13.0 |
| 2 | 0.8609 | 15.3 | 0.00390 | 4.97 | 13.0 |
| 3 | 0.8588 | 15.2 | 0.00389 | 4.97 | 13.0 |
| 4 | 0.8557 | 15.2 | 0.00387 | 4.97 | 13.0 |
| 5 | 0.8537 | 15.1 | 0.00386 | 4.97 | 13.0 |
| 6 | 0.8507 | 15.1 | 0.00385 | 4.97 | 13.0 |
| 7 | 0.8513 | 15.1 | 0.00385 | 4.97 | 13.0 |
| 8 | 0.8504 | 15.1 | 0.00385 | 4.97 | 13.0 |
| 9 | 0.8503 | 15.1 | 0.00385 | 4.97 | 13.0 |
| 10 | 0.8491 | 15.0 | 0.00384 | 4.97 | 13.0 |

Change in the last 5 min: -0.5 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.86 | 1 | 1.1149 | 1.1166 | 0.0017 | 0.001 | 0.0133 | 0.285 | 2.78 | 41.9 | 4.97 | 13.0 | yes |
| Reference before | 28.87 | 2 | 1.1095 | 1.1120 | 0.0025 | 0.002 | 0.0100 | 0.307 | 2.78 | 41.9 | 4.97 | 13.0 | yes |
| Reference before | 28.86 | 3 | 1.1118 | 1.1093 | -0.0025 | -0.002 | 0.0123 | 0.291 | 2.76 | 41.8 | 4.97 | 13.0 | yes |
| Plateau | 28.87 | 1 | 1.1127 | 1.1130 | 0.0003 | 0.000 | 0.0072 | 0.354 | 2.77 | 41.8 | 4.97 | 13.0 | yes |
| Plateau | 28.87 | 2 | 1.1112 | 1.1138 | 0.0025 | 0.002 | 0.0071 | 0.327 | 2.78 | 41.8 | 4.97 | 13.0 | yes |
| Plateau | 28.88 | 3 | 1.1113 | 1.1097 | -0.0016 | -0.001 | 0.0084 | 0.337 | 2.77 | 41.9 | 4.97 | 13.0 | yes |
| Reference after | 28.86 | 1 | 1.1127 | 1.1136 | 0.0009 | 0.001 | 0.0075 | 0.309 | 2.78 | 41.9 | 4.97 | 13.0 | yes |
| Reference after | 28.87 | 2 | 1.1150 | 1.1186 | 0.0036 | 0.003 | 0.0107 | 0.334 | 2.79 | 41.8 | 4.97 | 13.0 | yes |
| Reference after | 28.88 | 3 | 1.1127 | 1.1095 | -0.0032 | -0.003 | 0.0079 | 0.359 | 2.77 | 41.8 | 4.99 | 12.9 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion. Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 3/3 | 1.1117 | 0.0009 | 2.322 | 0.00503 | 0.00476 | ± 0.00007 | 2 | 0.05 % | 1.0003 | 0.00476 |

## Anchor 28.8 km/h
ΔM 0.0014 Nm · ΔCrr 0.00001 · 0.003 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 796 | 2.323 | 1.0000 |
| 821 | 2.322 | 1.0003 |
| 847 | 2.326 | 0.9987 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1347 | 0.0007 | 0.1317 | 0.0002 | 0.007 |

## Warnings
- W12 Idle-loss model not determinable from the pre-run

## Raw data
/vmrr/schwalbe-sx-r-42-406-2026-11-29-1911/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
