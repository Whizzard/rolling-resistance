# Measurement run schwalbe-pro-one-sr-28-406-2026-11-28-2119

Tire: Schwalbe Pro One SR · ETRTO: 28-406 · Tube: Tubeless · Rim: Schwer · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material tubeless · rim inner width 28 mm, BSD 406 mm · Wheel mass 1245 g · J_wheel 0.0279 kg·m² (bifilar) · Pressure cold: 6.02 bar · after warm-up: 6.07 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 11.9 °C · end: 11.7 °C · tire temperature after warm-up: 11.7 °C · start 2026-11-28 21:19 · end 2026-11-28 21:40 · duration 21 min · firmware Nov 28 2026 19:21:40 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: ReTest 
Raw data: /vmrr/schwalbe-pro-one-sr-28-406-2026-11-28-2119/raw_schwalbe-pro-one-sr-28-406-2026-11-28-2119.csv (sd)
Online: https://vmrr.de/logs/schwalbe-pro-one-sr-28-406-2026-11-28-2119  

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
| Load cell | ok | responding · 1.1 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Cell arm | ok | 85.0 mm |
| Revolutions | ok | drum marks, 8 per revolution (source while turning in the header) |
| Tire pressure | ok | AIRSPY-25680 · 6.02 bar · 11.9 °C · battery 29 % |
| Plateaus | ok | 15.0 · 28.8 · 40.0 · 60.0 km/h, reference 28.8 before and after |
| Wheel load | ok | 488.4 N |
| Storage | ok | SD 0 % used · report and raw data |
| Zeroing, wheel lifted | ok | tare 330455 counts · peak-to-peak 3716 counts (0.0165 N) · noise σ = 0.0042 N on F_roll (952 counts) |
| Zero point after the run | ok | 0.029 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.940 kg·m² ± 5 % | config.h, calculated; inertia correction per point |
| Tare | 330455 counts | step 4 of this run |
| A0 / B0 | 0.04231 Nm / 0.0002483 | pre-run of this run, before 0.06189 / 0.0001904 |
| A1 / B1 / J_wheel | 0.01779 / 0.00001887 / 0.0279 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| Wheel circumference | 1.4541 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.1 | 0.0614 | 0.0478 | -0.0135 | 0.0157 |
| 15.0 | 0.0623 | 0.0534 | -0.0088 | 0.0109 |
| 28.7 | 0.1183 | 0.1699 | 0.0516 | 0.0118 |
| 28.9 | 0.1210 | 0.1572 | 0.0362 | 0.0109 |
| 39.9 | 0.1970 | 0.2374 | 0.0404 | 0.0149 |
| 40.0 | 0.1938 | 0.2487 | 0.0549 | 0.0097 |
| 59.9 | 0.3772 | 0.4144 | 0.0372 | 0.0098 |
| 60.0 | 0.3784 | 0.4342 | 0.0558 | 0.0097 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 1.2215 | 21.7 | 0.00553 | 6.06 | 11.6 |
| 2 | 1.2448 | 22.1 | 0.00564 | 6.06 | 11.1 |
| 3 | 1.2371 | 21.9 | 0.00560 | 6.07 | 11.7 |
| 4 | 1.2261 | 21.7 | 0.00555 | 6.07 | 12.0 |
| 5 | 1.2189 | 21.6 | 0.00552 | 6.07 | 11.9 |
| 6 | 1.2197 | 21.6 | 0.00552 | 6.07 | 11.8 |
| 7 | 1.2154 | 21.5 | 0.00550 | 6.07 | 11.9 |
| 8 | 1.2132 | 21.5 | 0.00549 | 6.09 | 11.9 |
| 9 | 1.2120 | 21.5 | 0.00549 | 6.09 | 11.9 |
| 10 | 1.2139 | 21.5 | 0.00550 | 6.07 | 11.7 |

Change in the last 5 min: -0.4 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending, then the same reference point (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.86 | 1 | 1.4124 | 1.4127 | 0.0003 | 0.000 | 0.0099 | 0.341 | 3.44 | 41.8 | 6.07 | 11.8 | yes |
| Reference before | 28.86 | 2 | 1.4152 | 1.4163 | 0.0011 | 0.001 | 0.0090 | 0.379 | 3.45 | 41.8 | 6.07 | 11.7 | yes |
| Reference before | 28.87 | 3 | 1.4095 | 1.4099 | 0.0004 | 0.000 | 0.0072 | 0.323 | 3.45 | 41.8 | 6.07 | 11.7 | yes |
| Plateau | 14.97 | 1 | 1.2187 | 1.2511 | 0.0325 | 0.026 | 0.0091 | 0.717 | 3.05 | 41.9 | 6.07 | 11.9 | yes |
| Plateau | 15.06 | 2 | 1.2263 | 1.2251 | -0.0012 | -0.001 | 0.0093 | 0.744 | 3.00 | 41.9 | 6.07 | 12.0 | yes |
| Plateau | 15.03 | 3 | 1.2253 | 1.2216 | -0.0037 | -0.003 | 0.0076 | 0.705 | 2.99 | 41.9 | 6.07 | 12.0 | yes |
| Plateau | 28.93 | 1 | 1.4214 | 1.4071 | -0.0144 | -0.011 | 0.0060 | 0.318 | 3.43 | 41.8 | 6.06 | 11.7 | yes |
| Plateau | 28.89 | 2 | 1.4248 | 1.4027 | -0.0221 | -0.018 | 0.0082 | 0.396 | 3.42 | 41.8 | 6.06 | 11.7 | yes |
| Plateau | 28.85 | 3 | 1.4216 | 1.4166 | -0.0050 | -0.004 | 0.0113 | 0.397 | 3.45 | 41.8 | 6.09 | 11.8 | yes |
| Plateau | 40.08 | 1 | 1.5958 | 1.6166 | 0.0208 | 0.017 | 0.0103 | 0.603 | 3.93 | 41.8 | 6.06 | 11.8 | yes |
| Plateau | 40.11 | 2 | 1.5902 | 1.6019 | 0.0117 | 0.009 | 0.0102 | 0.461 | 3.90 | 41.8 | 6.06 | 11.8 | yes |
| Plateau | 40.12 | 3 | 1.5961 | 1.5937 | -0.0023 | -0.002 | 0.0080 | 0.516 | 3.88 | 41.8 | 6.09 | 11.8 | yes |
| Plateau | 60.04 | 1 | 1.9353 | 1.9279 | -0.0074 | -0.006 | 0.0116 | 0.600 | 4.61 | 41.7 | 6.09 | 11.9 | yes |
| Plateau | 60.04 | 2 | 1.9349 | 1.9462 | 0.0113 | 0.009 | 0.0098 | 0.593 | 4.66 | 41.7 | 6.07 | 11.9 | yes |
| Plateau | 60.07 | 3 | 1.9285 | 1.9542 | 0.0257 | 0.020 | 0.0098 | 0.459 | 4.67 | 41.7 | 6.09 | 11.9 | yes |
| Reference after | 28.72 | 1 | 1.3929 | 1.4298 | 0.0369 | 0.029 | 0.0251 | 0.332 | 3.48 | 41.8 | 6.09 | 12.0 | yes |
| Reference after | 28.85 | 2 | 1.3947 | 1.4397 | 0.0449 | 0.036 | 0.0104 | 0.341 | 3.50 | 41.8 | 6.09 | 12.0 | yes |
| Reference after | 28.93 | 3 | 1.3959 | 1.3992 | 0.0033 | 0.003 | 0.0178 | 0.282 | 3.42 | 41.8 | 6.09 | 12.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.2234 | 0.0041 | 2.461 | 0.00554 | 0.00504 | ± 0.00008 | 8 | 0.18 % |
| 28.8 | 3/3 | 1.4226 | 0.0019 | 2.704 | 0.00644 | 0.00554 | ± 0.00008 | 8 | 0.16 % |
| 40.0 | 3/3 | 1.5940 | 0.0033 | 2.832 | 0.00722 | 0.00580 | ± 0.00009 | 8 | 0.15 % |
| 60.0 | 3/3 | 1.9329 | 0.0038 | 2.933 | 0.00875 | 0.00601 | ± 0.00009 | 8 | 0.15 % |

## Anchor 28.8 km/h
ΔM -0.0178 Nm · ΔCrr -0.00008 · 0.039 N on F_roll (limit 0.03 N), after minus before

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0618 | 0.0009 | 0.0557 | 0.0093 | 0.013 |
| 28.8 | 0.1197 | 0.0027 | 0.1166 | 0.0018 | 0.007 |
| 40.0 | 0.1954 | 0.0032 | 0.1941 | 0.0009 | 0.003 |
| 60.0 | 0.3778 | 0.0012 | 0.3746 | 0.0077 | 0.007 |

## Warnings
- W04 Anchor drift 0.039 N on F_roll between reference point before and after the plateaus

## Raw data
/vmrr/schwalbe-pro-one-sr-28-406-2026-11-28-2119/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
