# Measurement run michelin-radial-40-406-2026-11-29-1157

Tire: Michelin Radial · ETRTO: 40-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1835 g · J_wheel 0.0558 kg·m² (bifilar) · Pressure cold: 7.02 bar · after warm-up: 7.02 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 12.0 °C · tire temperature after warm-up: 12.0 °C · start 2026-11-29 11:57 · end 2026-11-29 12:22 · duration 25 min · firmware Nov 29 2026 11:55:21 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Raw data: /vmrr/michelin-radial-40-406-2026-11-29-1157/raw_michelin-radial-40-406-2026-11-29-1157.csv (sd)
Online: https://vmrr.de/logs/michelin-radial-40-406-2026-11-29-1157  

## Stand build
Stand revision: not entered (Setup)

| Item | Value |
|---|---|
| Firmware | commit a90a6d59, built Nov 29 2026 11:55:21 |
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
| Load cell | ok | responding · 1.6 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 0 s ago |
| Wheel Hall | ok | pulse 0 s ago |
| AirSpy | ok | AIRSPY-14203 · 7.02 bar · 13.0 °C · battery 33 % |
| Zeroing, wheel lifted | ok | tare 289398 counts · peak-to-peak 15522 counts (0.0691 N) · noise σ = 0.0207 N on F_roll (4640 counts) |
| Zero point after the run | ok | -0.024 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 289398 counts | step 4 of this run |
| A0 / B0 | 0.13259 Nm / 0.0002524 | pre-run of this run, before 0.03786 / 0.0002497 |
| A1 / B1 / J_wheel | 0.00937 / 0.00002047 / 0.0558 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| Wheel circumference | 1.4967 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.1491 | 0.1491 | -0.0000 | 0.0078 |
| 15.0 | 0.1505 | 0.1521 | 0.0016 | 0.0080 |
| 28.8 | 0.2129 | 0.2123 | -0.0007 | 0.0102 |
| 28.9 | 0.2125 | 0.2190 | 0.0065 | 0.0132 |
| 40.1 | 0.2916 | 0.2927 | 0.0011 | 0.0120 |
| 40.1 | 0.2915 | 0.2934 | 0.0019 | 0.0114 |
| 60.1 | 0.4740 | 0.4759 | 0.0019 | 0.0095 |
| 60.1 | 0.4740 | 0.4748 | 0.0008 | 0.0067 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T tire °C |
|---|---|---|---|---|---|
| 1 | 1.1945 | 21.3 | 0.00541 | 7.01 | 12.0 |
| 2 | 1.1925 | 21.1 | 0.00540 | 7.01 | 12.0 |
| 3 | 1.1766 | 20.8 | 0.00533 | 7.01 | 12.0 |
| 4 | 1.1675 | 20.7 | 0.00529 | 7.04 | 12.0 |
| 5 | 1.1604 | 20.6 | 0.00525 | 7.01 | 12.0 |
| 6 | 1.1515 | 20.4 | 0.00521 | 7.02 | 12.0 |
| 7 | 1.1462 | 20.3 | 0.00519 | 7.04 | 12.0 |
| 8 | 1.1431 | 20.3 | 0.00517 | 7.04 | 12.0 |
| 9 | 1.1385 | 20.2 | 0.00515 | 7.01 | 12.0 |
| 10 | 1.1361 | 20.1 | 0.00514 | 7.02 | 12.0 |

Change in the last 5 min: -2.1 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, tire temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T tire | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.87 | 1 | 1.4118 | 1.4044 | -0.0074 | -0.006 | 0.0126 | 1.133 | 3.25 | 41.9 | 7.04 | 12.0 | yes |
| Reference before | 28.86 | 2 | 1.4093 | 1.4011 | -0.0082 | -0.007 | 0.0122 | 0.974 | 3.24 | 41.9 | 7.02 | 12.0 | yes |
| Reference before | 28.86 | 3 | 1.4088 | 1.4109 | 0.0020 | 0.002 | 0.0129 | 1.053 | 3.26 | 41.9 | 7.04 | 12.0 | yes |
| Plateau | 15.03 | 1 | 1.1642 | 1.1846 | 0.0204 | 0.016 | 0.0131 | 0.527 | 2.74 | 41.9 | 7.02 | 12.1 | yes |
| Plateau | 15.05 | 2 | 1.1687 | 1.1633 | -0.0054 | -0.004 | 0.0060 | 0.596 | 2.69 | 41.9 | 7.01 | 12.1 | yes |
| Plateau | 15.03 | 3 | 1.1645 | 1.1645 | -0.0001 | -0.000 | 0.0089 | 0.567 | 2.69 | 41.9 | 7.04 | 12.0 | yes |
| Plateau | 28.86 | 1 | 1.4394 | 1.4456 | 0.0062 | 0.005 | 0.0309 | 0.869 | 3.34 | 41.8 | 7.06 | 12.0 | yes |
| Plateau | 28.86 | 2 | 1.4396 | 1.4436 | 0.0040 | 0.003 | 0.0161 | 0.864 | 3.33 | 41.8 | 7.02 | 12.0 | yes |
| Plateau | 28.87 | 3 | 1.4432 | 1.4432 | -0.0000 | -0.000 | 0.0083 | 0.898 | 3.34 | 41.8 | 7.02 | 12.0 | yes |
| Plateau | 40.05 | 1 | 1.6316 | 1.6484 | 0.0168 | 0.014 | 0.0089 | 0.706 | 3.80 | 41.8 | 7.02 | 12.0 | yes |
| Plateau | 40.08 | 2 | 1.6290 | 1.6401 | 0.0110 | 0.009 | 0.0141 | 0.766 | 3.79 | 41.8 | 7.02 | 12.0 | yes |
| Plateau | 40.10 | 3 | 1.6303 | 1.6364 | 0.0061 | 0.005 | 0.0094 | 0.719 | 3.77 | 41.8 | 7.02 | 12.0 | yes |
| Plateau | 60.13 | 1 | 1.9595 | 1.9551 | -0.0044 | -0.004 | 0.0960 | 0.996 | 4.48 | 41.7 | 7.02 | 12.0 | yes |
| Plateau | 60.12 | 2 | 1.9618 | 1.9587 | -0.0031 | -0.002 | 0.0152 | 0.959 | 4.48 | 41.7 | 7.02 | 12.0 | yes |
| Plateau | 60.12 | 3 | 1.9553 | 1.9529 | -0.0024 | -0.002 | 0.0158 | 0.916 | 4.47 | 41.7 | 7.02 | 12.0 | yes |
| Reference between | 28.86 | 1 | 1.4280 | 1.4159 | -0.0121 | -0.010 | 0.0131 | 0.821 | 3.28 | 41.8 | 7.02 | 12.0 | yes |
| Reference between | 28.86 | 2 | 1.4280 | 1.4268 | -0.0012 | -0.001 | 0.0146 | 0.898 | 3.29 | 41.8 | 7.02 | 12.0 | yes |
| Reference between | 28.86 | 3 | 1.4248 | 1.4245 | -0.0003 | -0.000 | 0.0111 | 0.870 | 3.29 | 41.8 | 7.02 | 12.0 | yes |
| Reference after | 28.89 | 1 | 1.3940 | 1.3882 | -0.0058 | -0.005 | 0.0108 | 0.882 | 3.21 | 41.9 | 7.02 | 12.0 | yes |
| Reference after | 28.87 | 2 | 1.3961 | 1.3845 | -0.0116 | -0.009 | 0.0102 | 0.939 | 3.20 | 41.9 | 7.06 | 12.0 | yes |
| Reference after | 28.86 | 3 | 1.3955 | 1.3951 | -0.0004 | -0.000 | 0.0087 | 0.966 | 3.21 | 41.9 | 7.02 | 12.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h, idle loss from the pre/post drift or the criterion. Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.1658 | 0.0025 | 2.171 | 0.00528 | 0.00445 | ± 0.00009 | 8 | 0.14 % | 0.9871 | 0.00439 |
| 28.8 | 3/3 | 1.4407 | 0.0021 | 2.580 | 0.00652 | 0.00528 | ± 0.00010 | 8 | 0.12 % | 0.9736 | 0.00514 |
| 40.0 | 3/3 | 1.6303 | 0.0013 | 2.746 | 0.00738 | 0.00562 | ± 0.00010 | 8 | 0.11 % | 0.9803 | 0.00551 |
| 60.0 | 3/3 | 1.9588 | 0.0033 | 2.815 | 0.00887 | 0.00576 | ± 0.00010 | 8 | 0.11 % | 1.0059 | 0.00580 |

## Anchor 28.8 km/h
ΔM -0.0148 Nm · ΔCrr -0.00007 · 0.033 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 973 | 2.512 | 1.0000 |
| 1070 | 2.580 | 0.9736 |
| 1150 | 2.550 | 0.9852 |
| 1276 | 2.479 | 1.0132 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.1498 | 0.0014 | 0.1432 | 0.0005 | 0.015 |
| 28.8 | 0.2127 | 0.0004 | 0.2033 | 0.0004 | 0.021 |
| 40.0 | 0.2915 | 0.0001 | 0.2792 | 0.0033 | 0.027 |
| 60.0 | 0.4740 | 0.0001 | 0.4597 | 0.0012 | 0.032 |

## Warnings
- W04 Anchor drift 0.033 N on F_roll between reference point before and after the plateaus
- W08 Idle-loss drift 0.032 N above 0.02 N: discard series

## Raw data
/vmrr/michelin-radial-40-406-2026-11-29-1157/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
