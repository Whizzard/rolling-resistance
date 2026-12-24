# Measurement run continental-gp5000-s-tr-30-584-2026-12-24-0938

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0756 kg·m² (arm pendulum 2026-12-24 08:53) · Pressure cold: 5.09 bar · after warm-up: 5.10 bar · Wheel load: 34.1 kg (334.2 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.080 kg, weighed  
AirSpy temperature start: 15.0 °C · end: 15.0 °C · after warm-up: 15.0 °C · start 2026-12-24 09:38 · end 2026-12-24 09:47 · duration 9 min · firmware 2026-12-23 19:42:55 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: New drum 
Pressure series continental-gp5000-s-tr-30-584-2026-12-24-0908: pressure 3 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 4.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: let out by the valve servo at 15.0 km/h, nominal 5.06 bar, wheel not lifted, air volume 1.36 l, valve 2.438 cm³ per turn. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-24-0908/raw_continental-gp5000-s-tr-30-584-2026-12-24-0908.csv (sd)
Raw data dropped: 0 bytes (W31)  
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-24-0938  

## Stand build
Stand revision: Stand 0.5: drum 2.0, wheel load by four constant-force springs instead of the 10 kg weight (2026-12-20)

| Item | Value |
|---|---|
| Firmware | commit ed200809, built 2026-12-23 19:42:55 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.689 kg·m² (learned in 361 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.8 values/s over the run, lowest point 83.6 values/s (0 of 21 points below 79.6), longest loop round in a point 5 ms, longest section state 3 ms |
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
| End-stop test, spin-ups | ok | cell/motor at least 1.07 (limit 0.95), cell up to 92 % FS |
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
| 0.5 | 0.7643 | 13.1 | 0.00490 | 5.09 | 15.0 |
| 1.0 | 0.7507 | 12.9 | 0.00481 | 5.09 | 15.0 |
| 1.5 | 0.7482 | 12.8 | 0.00479 | 5.09 | 15.0 |
| 2.0 | 0.7452 | 12.8 | 0.00477 | 5.10 | 15.0 |

Ended after 2.0 min: settled (last 4 values of M, every 30 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.79 | 1 | 0.9447 | 0.9412 | -0.0035 | -0.003 | 0.0193 | 0.402 | 2.36 | 41.9 | 5.10 | 15.0 | yes |
| Reference before | 28.79 | 2 | 0.9509 | 0.9558 | 0.0050 | 0.005 | 0.0222 | 0.438 | 2.40 | 41.9 | 5.10 | 15.0 | yes |
| Reference before | 28.80 | 3 | 0.9502 | 0.9533 | 0.0031 | 0.003 | 0.0196 | 0.495 | 2.40 | 41.9 | 5.10 | 15.0 | yes |
| Plateau | 15.00 | 1 | 0.7923 | 0.7899 | -0.0024 | -0.002 | 0.0151 | 0.478 | 1.98 | 41.9 | 5.10 | 15.0 | yes |
| Plateau | 15.00 | 2 | 0.7955 | 0.7970 | 0.0014 | 0.001 | 0.0094 | 0.457 | 2.00 | 41.9 | 5.10 | 15.0 | yes |
| Plateau | 14.99 | 3 | 0.7951 | 0.7939 | -0.0012 | -0.001 | 0.0175 | 0.474 | 1.99 | 41.9 | 5.10 | 15.0 | yes |
| Plateau | 28.81 | 1 | 0.9508 | 0.9568 | 0.0060 | 0.006 | 0.0267 | 0.377 | 2.40 | 41.9 | 5.10 | 15.0 | yes |
| Plateau | 28.81 | 2 | 0.9486 | 0.9442 | -0.0044 | -0.004 | 0.0314 | 0.447 | 2.37 | 41.9 | 5.10 | 15.0 | yes |
| Plateau | 28.80 | 3 | 0.9508 | 0.9568 | 0.0059 | 0.006 | 0.0178 | 0.404 | 2.41 | 41.8 | 5.10 | 15.0 | yes |
| Plateau | 39.99 | 1 | 1.1019 | 1.1039 | 0.0020 | 0.002 | 0.0122 | 0.425 | 2.72 | 41.8 | 5.10 | 15.0 | yes |
| Plateau | 39.99 | 2 | 1.1079 | 1.1123 | 0.0044 | 0.004 | 0.0067 | 0.742 | 2.74 | 41.8 | 5.10 | 15.0 | yes |
| Plateau | 39.99 | 3 | 1.1165 | 1.1068 | -0.0097 | -0.009 | 0.0174 | 0.638 | 2.72 | 41.8 | 5.10 | 15.0 | yes |
| Plateau | 65.09 | 1 | 1.5217 | 1.5250 | 0.0033 | 0.003 | 0.1040 | 1.088 | 3.66 | 41.7 | 5.10 | 15.0 | yes |
| Plateau | 65.08 | 2 | 1.5165 | 1.5032 | -0.0133 | -0.013 | 0.0143 | 1.024 | 3.61 | 41.7 | 5.10 | 15.0 | yes |
| Plateau | 65.06 | 3 | 1.5206 | 1.5083 | -0.0123 | -0.012 | 0.0079 | 0.958 | 3.62 | 41.7 | 5.12 | 15.0 | yes |
| Reference between | 28.81 | 1 | 0.9550 | 0.9377 | -0.0173 | -0.016 | 0.0333 | 0.449 | 2.37 | 41.9 | 5.10 | 15.0 | yes |
| Reference between | 28.78 | 2 | 0.9510 | 0.9535 | 0.0026 | 0.002 | 0.0278 | 0.490 | 2.40 | 41.9 | 5.10 | 15.0 | yes |
| Reference between | 28.80 | 3 | 0.9518 | 0.9517 | -0.0001 | -0.000 | 0.0168 | 0.421 | 2.40 | 41.9 | 5.10 | 15.0 | yes |
| Reference after | 28.80 | 1 | 0.9387 | 0.9348 | -0.0040 | -0.004 | 0.0148 | 0.476 | 2.34 | 41.9 | 5.12 | 15.0 | yes |
| Reference after | 28.79 | 2 | 0.9421 | 0.9386 | -0.0035 | -0.003 | 0.0159 | 0.441 | 2.35 | 41.9 | 5.12 | 15.0 | yes |
| Reference after | 28.80 | 3 | 0.9406 | 0.9452 | 0.0046 | 0.005 | 0.0175 | 0.403 | 2.38 | 41.9 | 5.12 | 15.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one stand revision), forces above the largest calibration load (calibration book). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.7943 | 0.0018 | 1.447 | 0.00509 | 0.00433 | ± 0.00012 | 8 | 0.35 % | 0.9991 | 0.00433 | 33 |
| 28.8 | 3/3 | 0.9501 | 0.0013 | 1.597 | 0.00609 | 0.00478 | ± 0.00012 | 8 | 0.31 % | 0.9981 | 0.00477 | 27 |
| 40.0 | 3/3 | 1.1087 | 0.0073 | 1.702 | 0.00710 | 0.00509 | ± 0.00013 | 8 | 0.30 % | 0.9962 | 0.00507 | 24 |
| 65.0 | 3/3 | 1.5196 | 0.0027 | 1.779 | 0.00974 | 0.00532 | ± 0.00013 | 8 | 0.28 % | 1.0049 | 0.00535 | 22 |

## Anchor 28.8 km/h
ΔM -0.0081 Nm · ΔCrr -0.00005 · 0.017 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 142 | 1.594 | 1.0000 |
| 231 | 1.597 | 0.9981 |
| 295 | 1.602 | 0.9947 |
| 385 | 1.576 | 1.0110 |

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
/vmrr/continental-gp5000-s-tr-30-584-2026-12-24-0938/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
