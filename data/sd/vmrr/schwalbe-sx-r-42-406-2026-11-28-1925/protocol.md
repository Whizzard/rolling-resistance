# Measurement run schwalbe-sx-r-42-406-2026-11-28-1925

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1435 g · J_wheel 0.0400 kg·m² (bifilar) · Pressure cold: 6.07 bar · after warm-up: 6.07 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 12.0 °C · end: 12.0 °C · tire temperature after warm-up: 11.9 °C · start 2026-11-28 19:25 · end 2026-11-28 19:46 · duration 22 min · firmware Nov 28 2026 19:21:40 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Test 6 Bar
Raw data: /vmrr/schwalbe-sx-r-42-406-2026-11-28-1925/raw_schwalbe-sx-r-42-406-2026-11-28-1925.csv (sd)
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-11-28-1925  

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
| Load cell | ok | responding · 0.2 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Cell arm | ok | 85.0 mm |
| Revolutions | ok | drum marks, 8 per revolution (source while turning in the header) |
| Tire pressure | ok | AIRSPY-14203 · 6.07 bar · 12.0 °C · battery 14 % |
| Plateaus | ok | 15.0 · 28.8 · 40.0 · 60.0 km/h, reference 28.8 before and after |
| Wheel load | ok | 488.4 N |
| Storage | ok | SD 0 % used · report and raw data |
| Zeroing, wheel lifted | ok | tare 338618 counts · peak-to-peak 5349 counts (0.0238 N) · noise σ = 0.0057 N on F_roll (1291 counts) |
| Zero point after the run | ok | 0.001 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.940 kg·m² ± 5 % | config.h, calculated; inertia correction per point |
| Tare | 338618 counts | step 4 of this run |
| A0 / B0 | 0.02450 Nm / 0.0002488 | pre-run of this run, before 0.03303 / 0.0002495 |
| A1 / B1 / J_wheel | 0.01003 / 0.00002101 / 0.0400 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.00967 / 0.00002110 | Schwalbe SX-R · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 4.07 bar, run schwalbe-sx-r-42-406-2026-11-28-1854, same wheel |
| Wheel circumference | 1.5255 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.1 | 0.0446 | 0.0278 | -0.0168 | 0.0159 |
| 15.0 | 0.0422 | 0.0379 | -0.0043 | 0.0093 |
| 28.7 | 0.1040 | 0.1550 | 0.0510 | 0.0147 |
| 28.9 | 0.0983 | 0.1372 | 0.0389 | 0.0186 |
| 39.9 | 0.1811 | 0.2235 | 0.0424 | 0.0149 |
| 40.0 | 0.1790 | 0.2296 | 0.0506 | 0.0082 |
| 59.9 | 0.3606 | 0.3977 | 0.0371 | 0.0107 |
| 60.0 | 0.3593 | 0.4183 | 0.0589 | 0.0073 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 1.0086 | 17.8 | 0.00457 | 6.07 | 12.1 |
| 2 | 1.0430 | 18.5 | 0.00472 | 6.09 | 12.0 |
| 3 | 1.0378 | 18.4 | 0.00470 | 6.09 | 12.0 |
| 4 | 1.0344 | 18.3 | 0.00468 | 6.09 | 12.0 |
| 5 | 1.0350 | 18.3 | 0.00469 | 6.09 | 12.0 |
| 6 | 1.0336 | 18.3 | 0.00468 | 6.09 | 12.0 |
| 7 | 1.0317 | 18.3 | 0.00467 | 6.07 | 12.0 |
| 8 | 1.0300 | 18.3 | 0.00466 | 6.07 | 12.0 |
| 9 | 1.0310 | 18.3 | 0.00467 | 6.07 | 12.0 |
| 10 | 1.0294 | 18.2 | 0.00466 | 6.07 | 11.9 |

Change in the last 5 min: -0.5 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending, then the same reference point (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.86 | 1 | 1.1871 | 1.1917 | 0.0045 | 0.004 | 0.0129 | 0.487 | 3.00 | 41.8 | 6.07 | 11.9 | yes |
| Reference before | 28.86 | 2 | 1.1932 | 1.1921 | -0.0011 | -0.001 | 0.0097 | 0.570 | 3.00 | 41.8 | 6.07 | 11.9 | yes |
| Reference before | 28.86 | 3 | 1.1973 | 1.1978 | 0.0005 | 0.000 | 0.0111 | 0.589 | 3.01 | 41.8 | 6.07 | 11.9 | yes |
| Plateau | 14.99 | 1 | 1.0152 | 1.0374 | 0.0222 | 0.017 | 0.0087 | 0.589 | 2.62 | 41.9 | 6.07 | 12.0 | yes |
| Plateau | 15.06 | 2 | 1.0174 | 1.0193 | 0.0019 | 0.001 | 0.0119 | 0.601 | 2.59 | 41.9 | 6.07 | 12.0 | yes |
| Plateau | 15.03 | 3 | 1.0203 | 1.0149 | -0.0054 | -0.004 | 0.0074 | 0.562 | 2.58 | 41.9 | 6.07 | 12.0 | yes |
| Plateau | 28.98 | 1 | 1.1999 | 1.1891 | -0.0108 | -0.008 | 0.0161 | 0.604 | 3.00 | 41.8 | 6.07 | 12.0 | yes |
| Plateau | 28.91 | 2 | 1.2023 | 1.1644 | -0.0379 | -0.030 | 0.0110 | 0.556 | 2.94 | 41.8 | 6.07 | 12.0 | yes |
| Plateau | 28.84 | 3 | 1.1985 | 1.1797 | -0.0188 | -0.015 | 0.0110 | 0.497 | 2.97 | 41.8 | 6.07 | 12.0 | yes |
| Plateau | 40.14 | 1 | 1.3707 | 1.3742 | 0.0035 | 0.003 | 0.0120 | 0.354 | 3.44 | 41.8 | 6.07 | 12.0 | yes |
| Plateau | 40.13 | 2 | 1.3694 | 1.3570 | -0.0124 | -0.010 | 0.0119 | 0.369 | 3.41 | 41.8 | 6.07 | 12.0 | yes |
| Plateau | 40.10 | 3 | 1.3703 | 1.3554 | -0.0149 | -0.012 | 0.0098 | 0.366 | 3.40 | 41.8 | 6.07 | 12.0 | yes |
| Plateau | 60.06 | 1 | 1.6891 | 1.6747 | -0.0144 | -0.011 | 0.0286 | 0.676 | 4.09 | 41.7 | 6.09 | 11.9 | yes |
| Plateau | 60.05 | 2 | 1.6842 | 1.6886 | 0.0044 | 0.003 | 0.0076 | 0.616 | 4.12 | 41.7 | 6.09 | 11.9 | yes |
| Plateau | 60.07 | 3 | 1.6840 | 1.7014 | 0.0173 | 0.014 | 0.0071 | 0.579 | 4.16 | 41.7 | 6.07 | 11.9 | yes |
| Reference after | 28.89 | 1 | 1.1857 | 1.2007 | 0.0150 | 0.012 | 0.0131 | 0.516 | 3.02 | 41.8 | 6.09 | 12.0 | yes |
| Reference after | 28.89 | 2 | 1.1874 | 1.1878 | 0.0004 | 0.000 | 0.0109 | 0.568 | 2.99 | 41.8 | 6.09 | 12.0 | yes |
| Reference after | 28.87 | 3 | 1.1931 | 1.1863 | -0.0068 | -0.005 | 0.0073 | 0.551 | 2.98 | 41.8 | 6.09 | 12.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.0176 | 0.0026 | 2.082 | 0.00461 | 0.00426 | ± 0.00007 | 8 | 0.13 % |
| 28.8 | 3/3 | 1.2002 | 0.0020 | 2.290 | 0.00543 | 0.00469 | ± 0.00007 | 8 | 0.12 % |
| 40.0 | 3/3 | 1.3701 | 0.0007 | 2.417 | 0.00620 | 0.00495 | ± 0.00008 | 8 | 0.12 % |
| 60.0 | 3/3 | 1.6858 | 0.0029 | 2.475 | 0.00763 | 0.00507 | ± 0.00008 | 8 | 0.11 % |

## Anchor 28.8 km/h
ΔM -0.0038 Nm · ΔCrr -0.00002 · 0.008 N on F_roll (limit 0.03 N), after minus before

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0434 | 0.0024 | 0.0366 | 0.0085 | 0.015 |
| 28.8 | 0.1011 | 0.0057 | 0.0993 | 0.0018 | 0.004 |
| 40.0 | 0.1801 | 0.0021 | 0.1773 | 0.0036 | 0.006 |
| 60.0 | 0.3600 | 0.0012 | 0.3565 | 0.0077 | 0.008 |

## Warnings
none

## Raw data
/vmrr/schwalbe-sx-r-42-406-2026-11-28-1925/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
