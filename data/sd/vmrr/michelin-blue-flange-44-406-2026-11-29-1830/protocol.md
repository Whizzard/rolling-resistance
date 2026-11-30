# Measurement run michelin-blue-flange-44-406-2026-11-29-1830

Tire: Michelin Blue Flange · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1360 g · J_wheel 0.0335 kg·m² (bifilar) · Pressure cold: 4.03 bar · after warm-up: 4.02 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 13.0 °C · tire temperature after warm-up: 13.0 °C · start 2026-11-29 18:30 · end 2026-11-29 18:45 · duration 15 min · firmware Nov 29 2026 18:06:37 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Retest after fixing drum
Raw data: /vmrr/michelin-blue-flange-44-406-2026-11-29-1830/raw_michelin-blue-flange-44-406-2026-11-29-1830.csv (sd)
Online: https://vmrr.de/logs/michelin-blue-flange-44-406-2026-11-29-1830  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit a90a6d59-dirty, built Nov 29 2026 18:06:37 |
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
| Load cell | ok | responding · 3.3 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 1 s ago |
| Wheel Hall | ok | pulse 0 s ago |
| AirSpy | due, done | AIRSPY-14203 · 4.03 bar · +1 other in range |
| Zeroing, wheel lifted | ok | tare 337732 counts · peak-to-peak 12026 counts (0.0536 N) · noise σ = 0.0129 N on F_roll (2907 counts) |
| Zero point after the run | ok | -0.022 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 337732 counts | step 4 of this run |
| A0 / B0 | — Nm / — | pre-run of this run, before 0.12528 / 0.0002466 |
| A1 / B1 / J_wheel | 0.00598 / 0.00001923 / 0.0335 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.00941 / 0.00001923 | Michelin Blue Flange · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 5.05 bar, run michelin-blue-flange-44-406-2026-11-28-2034, same wheel |
| Wheel circumference | 1.5392 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.9 | 0.1163 | 0.1130 | -0.0033 | 0.0099 |
| 28.9 | 0.1149 | 0.1134 | -0.0015 | 0.0109 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 0.7511 | 13.3 | 0.00340 | 4.03 | 13.0 |
| 2 | 0.7815 | 13.8 | 0.00354 | 4.02 | 13.0 |
| 3 | 0.7764 | 13.8 | 0.00351 | 4.03 | 13.0 |
| 4 | 0.7713 | 13.7 | 0.00349 | 4.03 | 13.0 |
| 5 | 0.7707 | 13.7 | 0.00349 | 4.03 | 13.0 |
| 6 | 0.7690 | 13.6 | 0.00348 | 4.02 | 13.0 |
| 7 | 0.7684 | 13.6 | 0.00348 | 4.02 | 13.0 |
| 8 | 0.7734 | 13.7 | 0.00350 | 4.02 | 13.0 |
| 9 | 0.7654 | 13.6 | 0.00346 | 4.02 | 13.0 |
| 10 | 0.7630 | 13.5 | 0.00345 | 4.02 | 13.0 |

Change in the last 5 min: -1.0 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.86 | 1 | 1.0133 | 1.0156 | 0.0023 | 0.002 | 0.0120 | 0.275 | 2.61 | 41.9 | 4.02 | 13.0 | yes |
| Reference before | 28.86 | 2 | 1.0188 | 1.0170 | -0.0018 | -0.002 | 0.0106 | 0.256 | 2.61 | 41.9 | 4.02 | 13.0 | yes |
| Reference before | 28.87 | 3 | 1.0116 | 1.0186 | 0.0071 | 0.006 | 0.0118 | 0.277 | 2.62 | 41.9 | 4.02 | 13.0 | yes |
| Plateau | 28.86 | 1 | 1.0144 | 1.0146 | 0.0003 | 0.000 | 0.0089 | 0.246 | 2.60 | 41.9 | 4.02 | 13.0 | yes |
| Plateau | 28.87 | 2 | 1.0135 | 1.0152 | 0.0018 | 0.001 | 0.0128 | 0.284 | 2.61 | 41.9 | 4.02 | 13.0 | yes |
| Plateau | 28.86 | 3 | 1.0150 | 1.0153 | 0.0003 | 0.000 | 0.0089 | 0.268 | 2.60 | 41.9 | 4.02 | 13.0 | yes |
| Reference after | 28.87 | 1 | 1.0137 | 1.0170 | 0.0033 | 0.003 | 0.0079 | 0.214 | 2.61 | 41.9 | 4.02 | 13.0 | yes |
| Reference after | 28.87 | 2 | 1.0187 | 1.0161 | -0.0026 | -0.002 | 0.0118 | 0.227 | 2.61 | 41.9 | 4.02 | 13.0 | yes |
| Reference after | 28.86 | 3 | 1.0115 | 1.0086 | -0.0030 | -0.003 | 0.0115 | 0.214 | 2.60 | 41.9 | 4.02 | 13.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion. Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 3/3 | 1.0143 | 0.0008 | 2.134 | 0.00459 | 0.00437 | ± 0.00006 | 2 | 0.05 % | 1.0003 | 0.00437 |

## Anchor 28.8 km/h
ΔM 0.0001 Nm · ΔCrr 0.00000 · 0.000 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 819 | 2.134 | 1.0000 |
| 844 | 2.134 | 1.0003 |
| 870 | 2.135 | 0.9999 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1156 | 0.0014 | 0.1119 | 0.0042 | 0.008 |

## Warnings
- W12 Idle-loss model not determinable from the pre-run

## Raw data
/vmrr/michelin-blue-flange-44-406-2026-11-29-1830/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
