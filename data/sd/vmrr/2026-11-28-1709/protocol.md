# Measurement run 2026-11-28-1709

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 4.12 bar · after warm-up: 4.17 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 12.0 °C · end: 12.0 °C · tire temperature after warm-up: 11.3 °C · start 2026-11-28 17:09 · end 2026-11-28 17:28 · duration 20 min · firmware Nov 28 2026 13:14:22 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Test with 4 Bar
Raw data: /vmrr/2026-11-28-1709/raw_2026-11-28-1709.csv (sd)

## Stand build
Stand revision: not entered (Setup)

| Item | Value |
|---|---|
| Firmware | commit f071aa37-dirty, built Nov 28 2026 13:14:22 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.940 kg·m² (calculated) |
| Drum marks | 8 per revolution, 9 seen, revolution from intermediate magnet, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 84.0 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | FW 7.01 · 42.0 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 0.2 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Cell arm | ok | 85.0 mm |
| Revolutions | ok | drum marks, 8 per revolution (source while turning in the header) |
| Tire pressure | ok | AIRSPY-14203 · 4.12 bar · 12.0 °C · battery 16 % |
| Plateaus | ok | 15.0 · 28.8 · 40.0 · 60.0 · 100.0 km/h, reference 28.8 before and after |
| Wheel load | ok | 488.4 N |
| Storage | ok | SD 0 % used · report and raw data |
| Zeroing, wheel lifted | ok | tare 318028 counts · peak-to-peak 3409 counts (0.0152 N) · noise σ = 0.0034 N on F_roll (771 counts) |
| Zero point after the run | ok | 0.047 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.940 kg·m² ± 5 % | config.h, calculated; inertia correction per point |
| Tare | 318028 counts | step 4 of this run |
| A0 / B0 | 0.07136 Nm / 0.0002505 | adopted (W02), before 0.07136 / 0.0002505 |
| A1 / B1 / J_wheel | 0.01547 / 0.00003745 / 0.0693 kg·m² | stored, same wheel (Schwalbe SX-R · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 5.14 bar, run 2026-11-28-1319), J ESTIMATED (WHEEL_J_FACTOR) |
| Wheel circumference | 1.5159 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0350 | config.h |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 1.1449 | 20.4 | 0.00518 | 4.15 | 12.0 |
| 2 | 1.1533 | 20.4 | 0.00522 | 4.15 | 12.0 |
| 3 | 1.1435 | 20.3 | 0.00518 | 4.17 | 12.0 |
| 4 | 1.1402 | 20.2 | 0.00516 | 4.17 | 11.9 |
| 5 | 1.1368 | 20.1 | 0.00515 | 4.17 | 12.0 |
| 6 | 1.1349 | 20.1 | 0.00514 | 4.17 | 12.0 |
| 7 | 1.1328 | 20.1 | 0.00513 | 4.17 | 12.0 |
| 8 | 1.1291 | 20.0 | 0.00511 | 4.17 | 11.5 |
| 9 | 1.1284 | 20.0 | 0.00511 | 4.17 | 11.4 |
| 10 | 1.1251 | 19.9 | 0.00509 | 4.17 | 11.3 |

Change in the last 5 min: -1.0 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending, then the same reference point (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.87 | 1 | 1.3876 | 1.3854 | -0.0022 | -0.002 | 0.0122 | 0.439 | 3.35 | 41.9 | 4.15 | 11.3 | yes |
| Reference before | 28.87 | 2 | 1.3825 | 1.3780 | -0.0045 | -0.003 | 0.0100 | 0.488 | 3.34 | 41.9 | 4.15 | 11.4 | yes |
| Reference before | 28.85 | 3 | 1.3835 | 1.3839 | 0.0004 | 0.000 | 0.0108 | 0.455 | 3.34 | 41.9 | 4.15 | 11.4 | yes |
| Plateau | 14.99 | 1 | 1.1921 | 1.2250 | 0.0329 | 0.025 | 0.0087 | 0.518 | 2.95 | 41.9 | 4.15 | 11.6 | yes |
| Plateau | 15.07 | 2 | 1.1986 | 1.1994 | 0.0008 | 0.001 | 0.0096 | 0.511 | 2.90 | 41.9 | 4.15 | 11.6 | yes |
| Plateau | 15.03 | 3 | 1.2023 | 1.1942 | -0.0081 | -0.006 | 0.0071 | 0.490 | 2.88 | 41.9 | 4.15 | 11.8 | yes |
| Plateau | 28.96 | 1 | 1.3903 | 1.3855 | -0.0048 | -0.004 | 0.0108 | 0.453 | 3.35 | 41.9 | 4.15 | 11.9 | yes |
| Plateau | 28.91 | 2 | 1.3965 | 1.3603 | -0.0362 | -0.027 | 0.0105 | 0.453 | 3.29 | 41.9 | 4.15 | 11.9 | yes |
| Plateau | 28.84 | 3 | 1.3913 | 1.3790 | -0.0123 | -0.009 | 0.0119 | 0.527 | 3.33 | 41.9 | 4.15 | 12.0 | yes |
| Plateau | 40.27 | 1 | 1.5701 | 1.5872 | 0.0171 | 0.013 | 0.0228 | 0.398 | 3.82 | 41.8 | 4.15 | 11.8 | yes |
| Plateau | 40.23 | 2 | 1.5751 | 1.5288 | -0.0462 | -0.034 | 0.0126 | 0.377 | 3.68 | 41.8 | 4.15 | 11.8 | yes |
| Plateau | 40.13 | 3 | 1.5769 | 1.5217 | -0.0552 | -0.041 | 0.0054 | 0.390 | 3.66 | 41.8 | 4.15 | 11.8 | yes |
| Plateau | 59.49 | 1 | 1.6586 | 2.1964 | 0.5377 | 0.401 | 0.5828 | 2.144 | 5.60 | 41.7 | 4.18 | 11.8 | no |
| Plateau | 59.30 | 2 | 1.9382 | 1.6521 | -0.2861 | -0.213 | 0.1541 | 0.757 | 3.81 | 41.8 | 4.18 | 11.8 | no |
| Plateau | 59.17 | 3 | 1.9223 | 1.9485 | 0.0262 | 0.020 | 0.0659 | 0.652 | 4.55 | 41.7 | 4.15 | 11.8 | yes |
| Plateau | 77.52 | 1 | 2.0658 | 2.6585 | 0.5927 | 0.442 | 0.0318 | 0.687 | 6.59 | 41.6 | 4.17 | 11.9 | no |
| Plateau | 78.09 | 2 | 2.0954 | 2.6593 | 0.5639 | 0.421 | 0.0412 | 0.733 | 6.57 | 41.6 | 4.17 | 11.9 | no |
| Plateau | 78.62 | 3 | 2.1122 | 2.6527 | 0.5404 | 0.403 | 0.0223 | 0.772 | 6.54 | 41.6 | 4.17 | 11.9 | no |
| Reference after | 28.74 | 1 | 1.3625 | 1.3876 | 0.0251 | 0.019 | 0.0159 | 0.438 | 3.34 | 41.8 | 4.18 | 11.9 | yes |
| Reference after | 28.83 | 2 | 1.3604 | 1.3956 | 0.0353 | 0.026 | 0.0105 | 0.441 | 3.37 | 41.8 | 4.18 | 11.9 | yes |
| Reference after | 28.90 | 3 | 1.3609 | 1.3786 | 0.0177 | 0.013 | 0.0157 | 0.430 | 3.33 | 41.9 | 4.18 | 11.9 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.1977 | 0.0052 | 2.332 | 0.00542 | 0.00478 | ± 0.00018 | 6 | 0.22 % |
| 28.8 | 3/3 | 1.3927 | 0.0033 | 2.511 | 0.00630 | 0.00514 | ± 0.00019 | 6 | 0.21 % |
| 40.0 | 3/3 | 1.5740 | 0.0035 | 2.587 | 0.00713 | 0.00530 | ± 0.00020 | 6 | 0.20 % |
| 60.0 | 1/3 | 1.9223 | — | 2.577 | 0.00870 | 0.00528 | ± 0.00020 | 6 | 0.35 % |
| 100.0 | 0/3 | — | — | — | — | — | ± — | 0 | — % |

## Anchor 28.8 km/h
ΔM -0.0233 Nm · ΔCrr -0.00011 · 0.051 N on F_roll (limit 0.03 N), after minus before

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | — | — | 0.0848 | 0.0053 | — |
| 28.8 | — | — | 0.1483 | 0.0028 | — |
| 40.0 | — | — | 0.2260 | 0.0010 | — |
| 60.0 | — | — | 0.4057 | 0.0018 | — |
| 100.0 | — | — | 0.9300 | 0.0115 | — |

## Warnings
- W02 Idle-loss model of unknown age adopted
- W03 Point 59.5 km/h #1 invalid: net dv/dt 0.401 km/h/s
- W03 Point 59.3 km/h #2 invalid: net dv/dt -0.213 km/h/s
- W03 Point 77.5 km/h #1 invalid: net dv/dt 0.442 km/h/s
- W03 Point 78.1 km/h #2 invalid: net dv/dt 0.421 km/h/s
- W03 Point 78.6 km/h #3 invalid: net dv/dt 0.403 km/h/s
- W04 Anchor drift 0.051 N on F_roll between reference point before and after the plateaus

## Raw data
/vmrr/2026-11-28-1709/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
