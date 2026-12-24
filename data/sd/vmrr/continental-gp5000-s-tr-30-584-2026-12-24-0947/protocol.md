# Measurement run continental-gp5000-s-tr-30-584-2026-12-24-0947

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0756 kg·m² (arm pendulum 2026-12-24 08:53) · Pressure cold: 4.07 bar · after warm-up: 4.08 bar · Wheel load: 34.1 kg (334.2 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.080 kg, weighed  
AirSpy temperature start: 15.0 °C · end: 15.0 °C · after warm-up: 15.0 °C · start 2026-12-24 09:47 · end 2026-12-24 09:57 · duration 9 min · firmware 2026-12-23 19:42:55 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: New drum 
Pressure series continental-gp5000-s-tr-30-584-2026-12-24-0908: pressure 4 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 4.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: let out by the valve servo at 15.0 km/h, nominal 4.00 bar, wheel not lifted, air volume 1.36 l, valve 2.089 cm³ per turn. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-24-0908/raw_continental-gp5000-s-tr-30-584-2026-12-24-0908.csv (sd)
Raw data dropped: 0 bytes (W31)  
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-24-0947  

## Stand build
Stand revision: Stand 0.5: drum 2.0, wheel load by four constant-force springs instead of the 10 kg weight (2026-12-20)

| Item | Value |
|---|---|
| Firmware | commit ed200809, built 2026-12-23 19:42:55 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.689 kg·m² (learned in 361 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.5 values/s over the run, lowest point 83.3 values/s (0 of 29 points below 79.6), longest loop round in a point 18 ms, longest section run 17 ms |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 19.0 % of full scale |
| Calibration | ok | 23.573 µN/count · 2026-12-23 17:26, drum |
| AirSpy | ok | AIRSPY-10660 · 7.06 bar · 16.0 °C · battery 26 % |
| Zeroing, wheel lifted | ok | tare 240052 counts · peak-to-peak 3957 counts (0.0170 N) · noise σ = 0.0054 N on F_roll (1255 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.09 (limit 0.95), cell up to 87 % FS |
| Zero point after the run | DRIFT (W14) | -0.580 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002357 N/count | calibration of 2026-12-23 17:26 |
| Calibration record | 2026-12-23 17:26, drum, 3 load(s), linearity 0.024 % FS / 0.109 % of load, hysteresis 0.037 % FS, zero return 0.037 % FS, HX711 80 SPS gain pulses 1, cell arm 85.0 mm, drum lever 467.66 mm (string 1.40 mm) | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.689 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 240052 counts | step 4 of this run |
| A0 / B0 | 0.06696 Nm / 0.0002194 | pre-run of this run, before 0.00921 / 0.0002192 |
| A1 / B1 / J_wheel | 0.01334 / 0.00005761 / 0.0756 kg·m² | pre-run of this run (wheel spin-down), J measured (arm pendulum 2026-12-24 08:53) |
| Wheel circumference | 1.9981 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0791 | 0.0774 | -0.0018 | 0.0163 |
| 15.0 | 0.0776 | 0.0771 | -0.0005 | 0.0235 |
| 28.8 | 0.1360 | 0.1088 | -0.0271 | 0.0183 |
| 28.8 | 0.1352 | 0.1318 | -0.0034 | 0.0259 |
| 40.0 | 0.1961 | 0.1834 | -0.0127 | 0.0061 |
| 40.0 | 0.1943 | 0.1902 | -0.0041 | 0.0064 |
| 65.0 | 0.3926 | 0.3945 | 0.0020 | 0.0096 |
| 65.0 | 0.3935 | 0.3874 | -0.0060 | 0.0097 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 0.5 | 0.8215 | 14.1 | 0.00526 | 4.07 | 15.0 |
| 1.0 | 0.8108 | 13.9 | 0.00520 | 4.07 | 15.0 |
| 1.5 | 0.8066 | 13.8 | 0.00517 | 4.08 | 15.0 |
| 2.0 | 0.8049 | 13.8 | 0.00516 | 4.08 | 15.0 |

Ended after 2.0 min: settled (last 4 values of M, every 30 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.80 | 1 | 1.0054 | 1.0118 | 0.0064 | 0.006 | 0.0147 | 0.333 | 2.52 | 41.8 | 4.08 | 15.0 | yes |
| Reference before | 28.79 | 2 | 1.0025 | 1.0012 | -0.0013 | -0.001 | 0.0209 | 0.395 | 2.50 | 41.9 | 4.08 | 15.0 | yes |
| Reference before | 28.79 | 3 | 1.0066 | 1.0080 | 0.0014 | 0.001 | 0.0243 | 0.396 | 2.52 | 41.9 | 4.08 | 15.0 | yes |
| Plateau | 15.00 | 1 | 0.8491 | 0.8487 | -0.0004 | -0.000 | 0.0160 | 0.434 | 2.12 | 41.9 | 4.08 | 15.0 | yes |
| Plateau | 15.00 | 2 | 0.8458 | 0.8466 | 0.0009 | 0.001 | 0.0084 | 0.500 | 2.11 | 41.9 | 4.08 | 14.9 | yes |
| Plateau | 15.00 | 3 | 0.8487 | 0.8473 | -0.0015 | -0.001 | 0.0166 | 0.461 | 2.12 | 41.9 | 4.08 | 14.9 | yes |
| Plateau | 28.80 | 1 | 1.0065 | 1.0007 | -0.0058 | -0.005 | 0.0127 | 0.386 | 2.50 | 41.8 | 4.08 | 15.0 | yes |
| Plateau | 28.79 | 2 | 1.0054 | 1.0035 | -0.0019 | -0.002 | 0.0128 | 0.326 | 2.50 | 41.8 | 4.08 | 15.0 | yes |
| Plateau | 28.80 | 3 | 1.0086 | 1.0118 | 0.0031 | 0.003 | 0.0279 | 0.419 | 2.53 | 41.8 | 4.08 | 15.0 | yes |
| Plateau | 40.00 | 1 | 1.1622 | 1.1583 | -0.0039 | -0.004 | 0.0179 | 0.422 | 2.85 | 41.8 | 4.08 | 15.0 | yes |
| Plateau | 40.00 | 2 | 1.1564 | 1.1594 | 0.0030 | 0.003 | 0.0116 | 0.462 | 2.85 | 41.8 | 4.08 | 15.0 | yes |
| Plateau | 40.00 | 3 | 1.1613 | 1.1614 | 0.0000 | 0.000 | 0.0134 | 0.479 | 2.86 | 41.8 | 4.08 | 15.0 | yes |
| Plateau | 65.09 | 1 | 1.5860 | 1.5757 | -0.0103 | -0.010 | 0.0154 | 0.660 | 3.78 | 41.7 | 4.08 | 15.0 | yes |
| Plateau | 65.07 | 2 | 1.5863 | 1.5735 | -0.0129 | -0.012 | 0.0144 | 0.938 | 3.77 | 41.7 | 4.08 | 15.0 | yes |
| Plateau | 65.04 | 3 | 1.5881 | 1.5692 | -0.0189 | -0.018 | 0.0213 | 0.668 | 3.76 | 41.7 | 4.08 | 15.0 | yes |
| Reference between | 28.81 | 1 | 1.0062 | 0.9972 | -0.0091 | -0.008 | 0.0225 | 0.401 | 2.49 | 41.9 | 4.07 | 15.0 | yes |
| Reference between | 28.80 | 2 | 1.0081 | 1.0049 | -0.0032 | -0.003 | 0.0215 | 0.370 | 2.50 | 41.8 | 4.07 | 15.0 | yes |
| Reference between | 28.80 | 3 | 1.0091 | 1.0131 | 0.0040 | 0.004 | 0.0222 | 0.422 | 2.53 | 41.8 | 4.07 | 15.0 | yes |
| Reference after | 28.81 | 1 | 0.9991 | 0.9982 | -0.0009 | -0.001 | 0.0263 | 0.405 | 2.49 | 41.9 | 4.10 | 15.0 | yes |
| Reference after | 28.80 | 2 | 1.0020 | 0.9947 | -0.0073 | -0.007 | 0.0256 | 0.399 | 2.47 | 41.9 | 4.10 | 15.0 | yes |
| Reference after | 28.79 | 3 | 0.9969 | 1.0019 | 0.0050 | 0.005 | 0.0156 | 0.348 | 2.51 | 41.9 | 4.10 | 15.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one stand revision), forces above the largest calibration load (calibration book). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.8479 | 0.0018 | 1.562 | 0.00543 | 0.00467 | ± 0.00012 | 8 | 0.16 % | 0.9988 | 0.00467 | 27 |
| 28.8 | 3/3 | 1.0069 | 0.0016 | 1.718 | 0.00645 | 0.00514 | ± 0.00013 | 8 | 0.15 % | 0.9975 | 0.00513 | 23 |
| 40.0 | 3/3 | 1.1600 | 0.0032 | 1.811 | 0.00743 | 0.00542 | ± 0.00013 | 8 | 0.14 % | 0.9968 | 0.00540 | 21 |
| 65.0 | 3/3 | 1.5868 | 0.0012 | 1.923 | 0.01017 | 0.00576 | ± 0.00014 | 8 | 0.13 % | 1.0029 | 0.00577 | 19 |

## Anchor 28.8 km/h
ΔM -0.0055 Nm · ΔCrr -0.00004 · 0.012 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 142 | 1.714 | 1.0000 |
| 231 | 1.718 | 0.9975 |
| 300 | 1.720 | 0.9964 |
| 390 | 1.702 | 1.0069 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0784 | 0.0015 | 0.0732 | 0.0040 | 0.011 |
| 28.8 | 0.1356 | 0.0008 | 0.1218 | 0.0020 | 0.029 |
| 40.0 | 0.1952 | 0.0018 | 0.1831 | 0.0006 | 0.026 |
| 65.0 | 0.3930 | 0.0009 | 0.3810 | 0.0009 | 0.026 |

## Warnings
- W14 Zero point shifted by -0.580 N on F_roll after the run: drift of cell, cable or preload

## Raw data
/vmrr/continental-gp5000-s-tr-30-584-2026-12-24-0947/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
