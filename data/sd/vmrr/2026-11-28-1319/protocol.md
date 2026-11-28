# Measurement run 2026-11-28-1319

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 5.14 bar · after warm-up: 5.15 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 13.0 °C · tire temperature after warm-up: 12.9 °C · start 2026-11-28 13:19 · end 2026-11-28 13:41 · duration 21 min · firmware Nov 28 2026 13:14:22 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Test #4 
Raw data: /vmrr/2026-11-28-1319/raw_2026-11-28-1319.csv (sd)

## Stand build
Stand revision: not entered (Setup)

| Item | Value |
|---|---|
| Firmware | commit f071aa37-dirty, built Nov 28 2026 13:14:22 |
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
| Load cell | ok | responding · 0.9 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Cell arm | ok | 85.0 mm |
| Revolutions | ok | drum marks, 8 per revolution (source while turning in the header) |
| Tire pressure | ok | AIRSPY-14203 · 5.15 bar · 13.0 °C · battery 16 % |
| Plateaus | ok | 15.0 · 28.8 · 40.0 · 60.0 km/h, reference 28.8 before and after |
| Wheel load | ok | 488.4 N |
| Storage | ok | SD 0 % used · report and raw data |
| Zeroing, wheel lifted | ok | tare 316125 counts · peak-to-peak 3957 counts (0.0176 N) · noise σ = 0.0038 N on F_roll (858 counts) |
| Zero point after the run | ok | 0.003 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.940 kg·m² ± 5 % | config.h, calculated; inertia correction per point |
| Tare | 316125 counts | step 4 of this run |
| A0 / B0 | 0.07702 Nm / 0.0002513 | pre-run of this run, before 0.07007 / 0.0002570 |
| A1 / B1 / J_wheel | 0.01547 / 0.00003745 / 0.0700 kg·m² | pre-run of this run (wheel spin-down), J ESTIMATED (WHEEL_J_FACTOR) |
| A1 / B1 before | 0.02085 / 0.00003692 | Schwalbe SX-R · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 4.97 bar, run 2026-11-26-1651, same wheel |
| Wheel circumference | 1.5242 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0350 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.1 | 0.0971 | 0.0798 | -0.0173 | 0.0088 |
| 15.0 | 0.0947 | 0.0946 | -0.0001 | 0.0071 |
| 28.7 | 0.1563 | 0.1964 | 0.0401 | 0.0151 |
| 28.9 | 0.1567 | 0.1962 | 0.0395 | 0.0148 |
| 40.0 | 0.2326 | 0.2844 | 0.0518 | 0.0128 |
| 40.1 | 0.2315 | 0.2750 | 0.0435 | 0.0129 |
| 60.0 | 0.4163 | 0.4437 | 0.0274 | 0.0140 |
| 60.0 | 0.4177 | 0.4588 | 0.0411 | 0.0114 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 0.8982 | 15.9 | 0.00407 | 5.14 | 13.0 |
| 2 | 1.0816 | 19.2 | 0.00490 | 5.14 | 13.0 |
| 3 | 1.0650 | 18.9 | 0.00482 | 5.17 | 13.0 |
| 4 | 1.0617 | 18.8 | 0.00481 | 5.14 | 12.9 |
| 5 | 1.0594 | 18.8 | 0.00480 | 5.17 | 12.9 |
| 6 | 1.0566 | 18.7 | 0.00478 | 5.15 | 12.9 |
| 7 | 1.0556 | 18.7 | 0.00478 | 5.17 | 12.9 |
| 8 | 1.0517 | 18.6 | 0.00476 | 5.17 | 12.9 |
| 9 | 1.0514 | 18.6 | 0.00476 | 5.17 | 12.9 |
| 10 | 1.0491 | 18.6 | 0.00475 | 5.15 | 12.9 |

Change in the last 5 min: -1.0 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending, then the same reference point (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.86 | 1 | 1.3074 | 1.3071 | -0.0003 | -0.000 | 0.0090 | 0.449 | 3.15 | 41.8 | 5.17 | 12.9 | yes |
| Reference before | 28.86 | 2 | 1.3070 | 1.3087 | 0.0017 | 0.001 | 0.0104 | 0.419 | 3.15 | 41.8 | 5.14 | 12.9 | yes |
| Reference before | 28.86 | 3 | 1.3130 | 1.3078 | -0.0052 | -0.004 | 0.0092 | 0.428 | 3.15 | 41.8 | 5.14 | 12.9 | yes |
| Plateau | 14.98 | 1 | 1.1299 | 1.1569 | 0.0270 | 0.020 | 0.0131 | 0.482 | 2.78 | 41.9 | 5.15 | 13.0 | yes |
| Plateau | 15.06 | 2 | 1.1365 | 1.1382 | 0.0017 | 0.001 | 0.0099 | 0.434 | 2.74 | 41.9 | 5.15 | 13.0 | yes |
| Plateau | 15.04 | 3 | 1.1372 | 1.1296 | -0.0076 | -0.006 | 0.0053 | 0.406 | 2.72 | 41.9 | 5.15 | 13.0 | yes |
| Plateau | 28.98 | 1 | 1.3201 | 1.3039 | -0.0162 | -0.012 | 0.0111 | 0.417 | 3.14 | 41.8 | 5.15 | 13.0 | yes |
| Plateau | 28.91 | 2 | 1.3189 | 1.2825 | -0.0365 | -0.027 | 0.0098 | 0.409 | 3.10 | 41.8 | 5.15 | 13.0 | yes |
| Plateau | 28.84 | 3 | 1.3205 | 1.3074 | -0.0131 | -0.010 | 0.0126 | 0.401 | 3.14 | 41.8 | 5.15 | 13.0 | yes |
| Plateau | 40.22 | 1 | 1.4870 | 1.5165 | 0.0295 | 0.022 | 0.0184 | 0.411 | 3.63 | 41.8 | 5.17 | 13.0 | yes |
| Plateau | 40.21 | 2 | 1.4912 | 1.4662 | -0.0250 | -0.019 | 0.0099 | 0.358 | 3.53 | 41.8 | 5.17 | 13.0 | yes |
| Plateau | 40.14 | 3 | 1.4925 | 1.4514 | -0.0412 | -0.031 | 0.0110 | 0.348 | 3.49 | 41.8 | 5.15 | 13.0 | yes |
| Plateau | 60.06 | 1 | 1.8357 | 1.8165 | -0.0191 | -0.014 | 0.0126 | 0.602 | 4.28 | 41.7 | 5.15 | 13.0 | yes |
| Plateau | 60.05 | 2 | 1.8287 | 1.8315 | 0.0028 | 0.002 | 0.0107 | 0.578 | 4.32 | 41.7 | 5.17 | 13.0 | yes |
| Plateau | 60.07 | 3 | 1.8257 | 1.8467 | 0.0210 | 0.016 | 0.0086 | 0.663 | 4.35 | 41.7 | 5.17 | 13.0 | yes |
| Reference after | 28.74 | 1 | 1.3026 | 1.3332 | 0.0306 | 0.023 | 0.0167 | 0.423 | 3.19 | 41.8 | 5.17 | 13.0 | yes |
| Reference after | 28.85 | 2 | 1.2947 | 1.3367 | 0.0420 | 0.031 | 0.0126 | 0.479 | 3.21 | 41.8 | 5.17 | 13.0 | yes |
| Reference after | 28.91 | 3 | 1.3020 | 1.3123 | 0.0104 | 0.008 | 0.0149 | 0.488 | 3.16 | 41.8 | 5.17 | 13.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.1345 | 0.0040 | 2.181 | 0.00514 | 0.00447 | ± 0.00017 | 8 | 0.21 % |
| 28.8 | 3/3 | 1.3198 | 0.0008 | 2.340 | 0.00597 | 0.00479 | ± 0.00018 | 8 | 0.20 % |
| 40.0 | 3/3 | 1.4903 | 0.0029 | 2.395 | 0.00675 | 0.00490 | ± 0.00019 | 8 | 0.19 % |
| 60.0 | 3/3 | 1.8300 | 0.0051 | 2.326 | 0.00828 | 0.00476 | ± 0.00018 | 8 | 0.20 % |

## Anchor 28.8 km/h
ΔM -0.0094 Nm · ΔCrr -0.00004 · 0.021 N on F_roll (limit 0.03 N), after minus before

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0959 | 0.0023 | 0.0884 | 0.0067 | 0.017 |
| 28.8 | 0.1565 | 0.0004 | 0.1507 | 0.0003 | 0.013 |
| 40.0 | 0.2320 | 0.0011 | 0.2293 | 0.0025 | 0.006 |
| 60.0 | 0.4170 | 0.0014 | 0.4088 | 0.0027 | 0.018 |

## Warnings
none

## Raw data
/vmrr/2026-11-28-1319/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
