# Measurement run 2026-11-30-1101

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1435 g · J_wheel 0.0400 kg·m² (bifilar) · Pressure cold: 4.08 bar · after warm-up: 4.10 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.1 °C · end: 13.0 °C · after warm-up: 12.9 °C · start 2026-11-30 11:01 · end 2026-11-30 11:25 · duration 25 min · firmware Nov 30 2026 10:51:39 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Retest after fixing drum with different pressure
Raw data: /vmrr/2026-11-30-110025/raw_2026-11-30-110025.csv (sd)
Online: https://vmrr.de/logs/2026-11-30-1101  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 9dcf1608-dirty, built Nov 30 2026 10:51:39 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.820 kg·m² (measured from the ramps; calculated 1.940) |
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
| Load cell | ok | responding · 1.4 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 0 s ago |
| Wheel Hall | ok | pulse 0 s ago |
| AirSpy | ok | AIRSPY-14203 · 4.08 bar · 13.6 °C · battery 33 % |
| Zeroing, wheel lifted | ok | tare 330771 counts · peak-to-peak 7562 counts (0.0337 N) · noise σ = 0.0076 N on F_roll (1707 counts) |
| Zero point after the run | ok | 0.007 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 330771 counts | step 4 of this run |
| A0 / B0 | 0.04849 Nm / 0.0002523 | pre-run of this run, before 0.12528 / 0.0002466 |
| A1 / B1 / J_wheel | 0.00966 / 0.00002163 / 0.0400 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.00948 / 0.00002122 | Schwalbe SX-R · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 4.95 bar, run schwalbe-sx-r-42-406-2026-11-29-1911, same wheel |
| Wheel circumference | 1.5143 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0652 | 0.0680 | 0.0027 | 0.0044 |
| 15.0 | 0.0657 | 0.0668 | 0.0011 | 0.0062 |
| 28.9 | 0.1270 | 0.1331 | 0.0061 | 0.0100 |
| 28.9 | 0.1299 | 0.1322 | 0.0023 | 0.0090 |
| 40.1 | 0.2073 | 0.2149 | 0.0076 | 0.0105 |
| 40.1 | 0.2089 | 0.2148 | 0.0059 | 0.0062 |
| 60.1 | 0.3880 | 0.3912 | 0.0032 | 0.0106 |
| 60.1 | 0.3911 | 0.3944 | 0.0033 | 0.0048 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.9426 | 16.7 | 0.00427 | 4.08 | 13.1 |
| 2 | 0.9792 | 17.3 | 0.00443 | 4.10 | 13.0 |
| 3 | 0.9735 | 17.2 | 0.00441 | 4.10 | 13.0 |
| 4 | 0.9708 | 17.2 | 0.00439 | 4.10 | 13.0 |
| 5 | 0.9729 | 17.2 | 0.00440 | 4.10 | 13.0 |
| 6 | 0.9736 | 17.3 | 0.00441 | 4.10 | 13.0 |
| 7 | 0.9704 | 17.2 | 0.00439 | 4.10 | 13.0 |
| 8 | 0.9705 | 17.2 | 0.00439 | 4.08 | 13.0 |
| 9 | 0.9693 | 17.2 | 0.00439 | 4.10 | 13.0 |
| 10 | 0.9686 | 17.2 | 0.00438 | 4.10 | 12.9 |

Change in the last 5 min: -0.4 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.86 | 1 | 1.1611 | 1.1629 | 0.0019 | 0.002 | 0.0108 | 0.242 | 2.90 | 41.8 | 4.08 | 12.9 | yes |
| Reference before | 28.86 | 2 | 1.1607 | 1.1615 | 0.0007 | 0.001 | 0.0091 | 0.271 | 2.90 | 41.9 | 4.08 | 12.9 | yes |
| Reference before | 28.87 | 3 | 1.1592 | 1.1594 | 0.0002 | 0.000 | 0.0088 | 0.297 | 2.90 | 41.9 | 4.08 | 12.9 | yes |
| Plateau | 15.03 | 1 | 0.9796 | 1.0024 | 0.0228 | 0.019 | 0.0128 | 0.344 | 2.52 | 41.9 | 4.08 | 13.0 | yes |
| Plateau | 15.05 | 2 | 0.9847 | 0.9763 | -0.0084 | -0.007 | 0.0060 | 0.324 | 2.46 | 41.9 | 4.08 | 13.0 | yes |
| Plateau | 15.03 | 3 | 0.9834 | 0.9851 | 0.0017 | 0.001 | 0.0065 | 0.322 | 2.47 | 41.9 | 4.10 | 13.0 | yes |
| Plateau | 28.83 | 1 | 1.1646 | 1.1762 | 0.0115 | 0.010 | 0.0208 | 0.268 | 2.92 | 41.8 | 4.08 | 13.0 | yes |
| Plateau | 28.86 | 2 | 1.1629 | 1.1727 | 0.0098 | 0.008 | 0.0090 | 0.279 | 2.92 | 41.8 | 4.08 | 13.0 | yes |
| Plateau | 28.88 | 3 | 1.1625 | 1.1657 | 0.0032 | 0.003 | 0.0095 | 0.276 | 2.90 | 41.8 | 4.08 | 13.0 | yes |
| Plateau | 40.10 | 1 | 1.3348 | 1.3302 | -0.0046 | -0.004 | 0.0265 | 0.323 | 3.29 | 41.8 | 4.10 | 13.0 | yes |
| Plateau | 40.09 | 2 | 1.3347 | 1.3282 | -0.0065 | -0.005 | 0.0085 | 0.306 | 3.29 | 41.8 | 4.10 | 13.0 | yes |
| Plateau | 40.07 | 3 | 1.3354 | 1.3313 | -0.0041 | -0.003 | 0.0106 | 0.342 | 3.29 | 41.8 | 4.10 | 13.0 | yes |
| Plateau | 60.12 | 1 | 1.6788 | 1.6727 | -0.0061 | -0.005 | 0.0172 | 0.500 | 4.05 | 41.7 | 4.10 | 13.0 | yes |
| Plateau | 60.12 | 2 | 1.6802 | 1.6745 | -0.0057 | -0.005 | 0.0134 | 0.527 | 4.06 | 41.7 | 4.10 | 13.0 | yes |
| Plateau | 60.11 | 3 | 1.6782 | 1.6748 | -0.0034 | -0.003 | 0.0100 | 0.526 | 4.05 | 41.7 | 4.10 | 13.0 | yes |
| Reference between | 28.87 | 1 | 1.1610 | 1.1512 | -0.0098 | -0.008 | 0.0089 | 0.282 | 2.87 | 41.8 | 4.10 | 13.0 | yes |
| Reference between | 28.85 | 2 | 1.1585 | 1.1577 | -0.0008 | -0.001 | 0.0059 | 0.279 | 2.89 | 41.8 | 4.10 | 13.0 | yes |
| Reference between | 28.86 | 3 | 1.1570 | 1.1647 | 0.0078 | 0.006 | 0.0100 | 0.297 | 2.90 | 41.8 | 4.10 | 13.0 | yes |
| Reference after | 28.85 | 1 | 1.1478 | 1.1532 | 0.0054 | 0.004 | 0.0082 | 0.264 | 2.87 | 41.8 | 4.10 | 13.0 | yes |
| Reference after | 28.87 | 2 | 1.1508 | 1.1575 | 0.0067 | 0.006 | 0.0108 | 0.262 | 2.89 | 41.8 | 4.10 | 13.0 | yes |
| Reference after | 28.87 | 3 | 1.1528 | 1.1483 | -0.0045 | -0.004 | 0.0093 | 0.269 | 2.86 | 41.8 | 4.12 | 13.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.9826 | 0.0027 | 1.950 | 0.00445 | 0.00399 | ± 0.00010 | 8 | 0.10 % | 0.9984 | 0.00399 | 19 |
| 28.8 | 3/3 | 1.1633 | 0.0011 | 2.150 | 0.00527 | 0.00440 | ± 0.00010 | 8 | 0.09 % | 0.9968 | 0.00439 | 16 |
| 40.0 | 3/3 | 1.3350 | 0.0004 | 2.274 | 0.00604 | 0.00466 | ± 0.00011 | 8 | 0.09 % | 0.9996 | 0.00466 | 15 |
| 60.0 | 3/3 | 1.6791 | 0.0011 | 2.374 | 0.00760 | 0.00486 | ± 0.00011 | 8 | 0.08 % | 1.0072 | 0.00490 | 15 |

## Anchor 28.8 km/h
ΔM -0.0099 Nm · ΔCrr -0.00004 · 0.022 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 965 | 2.143 | 1.0000 |
| 1056 | 2.150 | 0.9968 |
| 1141 | 2.140 | 1.0015 |
| 1258 | 2.122 | 1.0103 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0654 | 0.0005 | 0.0586 | 0.0011 | 0.015 |
| 28.8 | 0.1285 | 0.0029 | 0.1147 | 0.0051 | 0.030 |
| 40.0 | 0.2081 | 0.0016 | 0.1960 | 0.0004 | 0.027 |
| 60.0 | 0.3895 | 0.0031 | 0.3768 | 0.0000 | 0.028 |

## Warnings
- W26 Firmware 9dcf1608-dirty not committed: source of this run not reproducible
- W08 Idle-loss drift 0.030 N above 0.02 N: discard series

## Raw data
/vmrr/2026-11-30-1101/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
