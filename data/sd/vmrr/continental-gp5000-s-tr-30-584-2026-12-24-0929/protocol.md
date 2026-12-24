# Measurement run continental-gp5000-s-tr-30-584-2026-12-24-0929

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0756 kg·m² (arm pendulum 2026-12-24 08:53) · Pressure cold: 6.12 bar · after warm-up: 6.14 bar · Wheel load: 34.1 kg (334.2 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.080 kg, weighed  
AirSpy temperature start: 15.0 °C · end: 15.0 °C · after warm-up: 14.9 °C · start 2026-12-24 09:29 · end 2026-12-24 09:38 · duration 8 min · firmware 2026-12-23 19:42:55 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: New drum 
Pressure series continental-gp5000-s-tr-30-584-2026-12-24-0908: pressure 2 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 4.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: let out by the valve servo at 15.0 km/h, nominal 6.06 bar, wheel not lifted, air volume 1.36 l, valve 2.471 cm³ per turn. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-24-0908/raw_continental-gp5000-s-tr-30-584-2026-12-24-0908.csv (sd)
Raw data dropped: 0 bytes (W31)  
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-24-0929  

## Stand build
Stand revision: Stand 0.5: drum 2.0, wheel load by four constant-force springs instead of the 10 kg weight (2026-12-20)

| Item | Value |
|---|---|
| Firmware | commit ed200809, built 2026-12-23 19:42:55 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.689 kg·m² (learned in 361 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.8 values/s over the run, lowest point 83.2 values/s (0 of 21 points below 79.6), longest loop round in a point 5 ms, longest section state 4 ms |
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
| End-stop test, spin-ups | ok | cell/motor at least 1.05 (limit 0.95), cell up to 89 % FS |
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
| 0.5 | 0.7360 | 12.6 | 0.00472 | 6.12 | 15.0 |
| 1.0 | 0.7143 | 12.2 | 0.00458 | 6.14 | 15.0 |
| 1.5 | 0.7110 | 12.2 | 0.00456 | 6.14 | 15.0 |
| 2.0 | 0.7095 | 12.2 | 0.00455 | 6.14 | 15.0 |
| 2.5 | 0.7068 | 12.1 | 0.00453 | 6.14 | 14.9 |

Change in the last 2.0 min: -4.2 %

Ended after 2.5 min: settled (last 4 values of M, every 30 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.80 | 1 | 0.9075 | 0.9033 | -0.0042 | -0.004 | 0.0170 | 0.514 | 2.29 | 41.6 | 6.14 | 14.9 | yes |
| Reference before | 28.80 | 2 | 0.9095 | 0.9128 | 0.0033 | 0.003 | 0.0172 | 0.575 | 2.31 | 41.6 | 6.14 | 14.9 | yes |
| Reference before | 28.80 | 3 | 0.9108 | 0.9067 | -0.0041 | -0.004 | 0.0159 | 0.554 | 2.29 | 41.6 | 6.14 | 14.9 | yes |
| Plateau | 15.01 | 1 | 0.7597 | 0.7557 | -0.0040 | -0.004 | 0.0166 | 0.520 | 1.91 | 41.7 | 6.12 | 14.9 | yes |
| Plateau | 15.00 | 2 | 0.7560 | 0.7533 | -0.0027 | -0.002 | 0.0104 | 0.502 | 1.90 | 41.7 | 6.14 | 14.9 | yes |
| Plateau | 15.00 | 3 | 0.7565 | 0.7564 | -0.0001 | -0.000 | 0.0116 | 0.530 | 1.91 | 41.7 | 6.14 | 14.9 | yes |
| Plateau | 28.80 | 1 | 0.9105 | 0.9147 | 0.0042 | 0.004 | 0.0155 | 0.557 | 2.31 | 41.6 | 6.11 | 14.9 | yes |
| Plateau | 28.81 | 2 | 0.9112 | 0.9177 | 0.0064 | 0.006 | 0.0191 | 0.588 | 2.33 | 41.6 | 6.11 | 14.9 | yes |
| Plateau | 28.81 | 3 | 0.9080 | 0.8996 | -0.0084 | -0.007 | 0.0165 | 0.556 | 2.28 | 41.6 | 6.11 | 14.9 | yes |
| Plateau | 40.03 | 1 | 1.0591 | 1.0360 | -0.0232 | -0.021 | 0.0142 | 0.748 | 2.56 | 41.8 | 6.14 | 14.9 | yes |
| Plateau | 40.01 | 2 | 1.0518 | 1.0461 | -0.0057 | -0.005 | 0.0126 | 0.880 | 2.60 | 41.8 | 6.14 | 14.9 | yes |
| Plateau | 39.99 | 3 | 1.0524 | 1.0456 | -0.0068 | -0.006 | 0.0107 | 0.443 | 2.59 | 41.8 | 6.14 | 14.8 | yes |
| Plateau | 65.10 | 1 | 1.4719 | 1.4713 | -0.0006 | -0.001 | 0.0283 | 1.084 | 3.55 | 41.7 | 6.14 | 14.7 | yes |
| Plateau | 65.08 | 2 | 1.4725 | 1.4518 | -0.0207 | -0.020 | 0.0226 | 1.149 | 3.50 | 41.7 | 6.14 | 14.7 | yes |
| Plateau | 65.05 | 3 | 1.4690 | 1.4568 | -0.0122 | -0.012 | 0.0155 | 0.920 | 3.51 | 41.7 | 6.14 | 14.7 | yes |
| Reference between | 28.82 | 1 | 0.8954 | 0.8976 | 0.0023 | 0.002 | 0.0206 | 0.470 | 2.27 | 41.8 | 6.14 | 14.7 | yes |
| Reference between | 28.80 | 2 | 0.9014 | 0.8950 | -0.0064 | -0.006 | 0.0232 | 0.590 | 2.27 | 41.8 | 6.14 | 14.7 | yes |
| Reference between | 28.80 | 3 | 0.8976 | 0.8962 | -0.0013 | -0.001 | 0.0138 | 0.550 | 2.27 | 41.8 | 6.14 | 14.7 | yes |
| Reference after | 28.82 | 1 | 0.8892 | 0.8980 | 0.0087 | 0.008 | 0.0237 | 0.549 | 2.28 | 41.9 | 6.14 | 14.7 | yes |
| Reference after | 28.80 | 2 | 0.8985 | 0.8894 | -0.0091 | -0.009 | 0.0189 | 0.478 | 2.24 | 41.9 | 6.14 | 14.6 | yes |
| Reference after | 28.79 | 3 | 0.8986 | 0.8982 | -0.0004 | -0.000 | 0.0251 | 0.540 | 2.27 | 41.9 | 6.14 | 14.6 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one stand revision), forces above the largest calibration load (calibration book). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.7574 | 0.0020 | 1.368 | 0.00485 | 0.00409 | ± 0.00012 | 8 | 0.24 % | 0.9996 | 0.00409 | 37 |
| 28.8 | 3/3 | 0.9099 | 0.0017 | 1.511 | 0.00583 | 0.00452 | ± 0.00012 | 8 | 0.21 % | 0.9992 | 0.00452 | 29 |
| 40.0 | 3/3 | 1.0544 | 0.0041 | 1.585 | 0.00676 | 0.00474 | ± 0.00013 | 8 | 0.20 % | 1.0080 | 0.00478 | 28 |
| 65.0 | 3/3 | 1.4711 | 0.0019 | 1.675 | 0.00943 | 0.00501 | ± 0.00014 | 8 | 0.19 % | 1.0186 | 0.00511 | 31 |

## Anchor 28.8 km/h
ΔM -0.0138 Nm · ΔCrr -0.00009 · 0.030 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 172 | 1.509 | 1.0000 |
| 256 | 1.511 | 0.9992 |
| 315 | 1.485 | 1.0162 |
| 402 | 1.480 | 1.0201 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0784 | 0.0015 | 0.0732 | 0.0040 | 0.011 |
| 28.8 | 0.1356 | 0.0008 | 0.1218 | 0.0020 | 0.029 |
| 40.0 | 0.1952 | 0.0018 | 0.1831 | 0.0006 | 0.026 |
| 65.0 | 0.3930 | 0.0009 | 0.3810 | 0.0009 | 0.026 |

## Warnings
- W14 Zero point shifted by -0.580 N on F_roll over the rest of the series

## Raw data
/vmrr/continental-gp5000-s-tr-30-584-2026-12-24-0929/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
