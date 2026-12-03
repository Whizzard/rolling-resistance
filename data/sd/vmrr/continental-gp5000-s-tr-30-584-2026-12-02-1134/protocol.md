# Measurement run continental-gp5000-s-tr-30-584-2026-12-02-1134

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0705 kg·m² (bifilar) · Pressure cold: 6.06 bar · after warm-up: 6.07 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 12.0 °C · after warm-up: 12.1 °C · start 2026-12-02 11:34 · end 2026-12-02 11:58 · duration 24 min · firmware Nov 30 2026 20:57:51 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Real wheel 
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-02-1134/raw_continental-gp5000-s-tr-30-584-2026-12-02-1134.csv (sd)
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-02-1134  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 5a5ceba0-dirty, built Nov 30 2026 20:57:51 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.820 kg·m² (measured from the ramps; calculated 1.940) |
| Drum marks | 8 per revolution, 8 seen, revolution from counting only (no index), echo filter 35 % |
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
| Load cell | ok | responding · 0.1 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| AirSpy | ok | AIRSPY-25680 · 6.06 bar · 13.0 °C · battery 37 % |
| Zeroing, wheel lifted | ok | tare 327058 counts · peak-to-peak 5635 counts (0.0251 N) · noise σ = 0.0061 N on F_roll (1371 counts) |
| Zero point after the run | ok | 0.023 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 327058 counts | step 4 of this run |
| A0 / B0 | 0.05699 Nm / 0.0002535 | pre-run of this run, before 0.11502 / 0.0000000 |
| A1 / B1 / J_wheel | 0.00865 / 0.00003910 / 0.0705 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| Wheel circumference | 2.0121 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0727 | 0.0801 | 0.0074 | 0.0068 |
| 15.0 | 0.0741 | 0.0714 | -0.0027 | 0.0051 |
| 28.9 | 0.1362 | 0.1409 | 0.0047 | 0.0094 |
| 28.9 | 0.1407 | 0.1355 | -0.0052 | 0.0106 |
| 40.1 | 0.2180 | 0.2230 | 0.0050 | 0.0085 |
| 40.1 | 0.2159 | 0.2174 | 0.0015 | 0.0117 |
| 60.1 | 0.4007 | 0.4053 | 0.0046 | 0.0091 |
| 60.1 | 0.3988 | 0.4023 | 0.0035 | 0.0100 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.9368 | 16.6 | 0.00424 | 6.07 | 12.4 |
| 2 | 0.9731 | 17.2 | 0.00441 | 6.07 | 12.0 |
| 3 | 0.9634 | 17.1 | 0.00436 | 6.02 | 12.3 |
| 4 | 0.9640 | 17.1 | 0.00436 | 6.02 | 12.3 |
| 5 | 0.9679 | 17.2 | 0.00438 | 6.07 | 12.4 |
| 6 | 0.9720 | 17.2 | 0.00440 | 6.07 | 12.4 |
| 7 | 0.9761 | 17.3 | 0.00442 | 6.07 | 12.1 |
| 8 | 0.9815 | 17.4 | 0.00444 | 6.07 | 12.0 |
| 9 | 0.9831 | 17.4 | 0.00445 | 6.07 | 12.0 |
| 10 | 0.9832 | 17.4 | 0.00445 | 6.07 | 12.1 |

Change in the last 5 min: 1.5 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.85 | 1 | 1.1694 | 1.1634 | -0.0061 | -0.005 | 0.0112 | 0.446 | 2.89 | 41.9 | 6.07 | 12.0 | yes |
| Reference before | 28.87 | 2 | 1.1641 | 1.1706 | 0.0065 | 0.005 | 0.0102 | 0.451 | 2.91 | 41.9 | 6.07 | 12.0 | yes |
| Reference before | 28.88 | 3 | 1.1648 | 1.1674 | 0.0026 | 0.002 | 0.0124 | 0.538 | 2.90 | 41.9 | 6.07 | 12.0 | yes |
| Plateau | 15.05 | 1 | 0.9994 | 1.0187 | 0.0193 | 0.016 | 0.0142 | 0.447 | 2.54 | 41.9 | 6.07 | 12.0 | yes |
| Plateau | 15.04 | 2 | 1.0013 | 0.9911 | -0.0102 | -0.008 | 0.0085 | 0.409 | 2.47 | 41.9 | 6.07 | 12.0 | yes |
| Plateau | 15.02 | 3 | 0.9990 | 0.9984 | -0.0006 | -0.001 | 0.0045 | 0.438 | 2.49 | 41.9 | 6.07 | 12.1 | yes |
| Plateau | 28.85 | 1 | 1.1789 | 1.1877 | 0.0088 | 0.007 | 0.0140 | 0.446 | 2.94 | 41.9 | 6.07 | 12.1 | yes |
| Plateau | 28.87 | 2 | 1.1806 | 1.1823 | 0.0016 | 0.001 | 0.0129 | 0.433 | 2.93 | 41.9 | 6.07 | 12.1 | yes |
| Plateau | 28.87 | 3 | 1.1844 | 1.1800 | -0.0044 | -0.004 | 0.0104 | 0.450 | 2.92 | 41.9 | 6.07 | 12.1 | yes |
| Plateau | 40.08 | 1 | 1.3424 | 1.3390 | -0.0034 | -0.003 | 0.0113 | 0.525 | 3.27 | 41.9 | 6.07 | 12.0 | yes |
| Plateau | 40.08 | 2 | 1.3386 | 1.3445 | 0.0059 | 0.005 | 0.0104 | 0.520 | 3.29 | 41.9 | 6.07 | 12.0 | yes |
| Plateau | 40.10 | 3 | 1.3308 | 1.3372 | 0.0063 | 0.005 | 0.0127 | 0.433 | 3.27 | 41.9 | 6.07 | 12.0 | yes |
| Plateau | 60.10 | 1 | 1.6656 | 1.6760 | 0.0104 | 0.009 | 0.0111 | 0.539 | 4.02 | 41.8 | 6.07 | 12.0 | yes |
| Plateau | 60.11 | 2 | 1.6650 | 1.6741 | 0.0091 | 0.008 | 0.0086 | 0.538 | 4.02 | 41.8 | 6.07 | 12.0 | yes |
| Plateau | 60.13 | 3 | 1.6632 | 1.6749 | 0.0116 | 0.010 | 0.0060 | 0.530 | 4.02 | 41.8 | 6.07 | 12.0 | yes |
| Reference between | 28.86 | 1 | 1.1799 | 1.1699 | -0.0100 | -0.008 | 0.0113 | 0.440 | 2.90 | 41.9 | 6.07 | 12.1 | yes |
| Reference between | 28.84 | 2 | 1.1768 | 1.1754 | -0.0014 | -0.001 | 0.0148 | 0.471 | 2.91 | 41.9 | 6.07 | 12.1 | yes |
| Reference between | 28.86 | 3 | 1.1784 | 1.1892 | 0.0108 | 0.009 | 0.0112 | 0.390 | 2.94 | 41.9 | 6.07 | 12.0 | yes |
| Reference after | 28.87 | 1 | 1.1660 | 1.1567 | -0.0093 | -0.008 | 0.0075 | 0.465 | 2.87 | 41.9 | 6.07 | 12.0 | yes |
| Reference after | 28.85 | 2 | 1.1725 | 1.1735 | 0.0009 | 0.001 | 0.0158 | 0.475 | 2.90 | 41.9 | 6.07 | 12.0 | yes |
| Reference after | 28.86 | 3 | 1.1707 | 1.1718 | 0.0011 | 0.001 | 0.0117 | 0.425 | 2.91 | 41.9 | 6.07 | 12.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.9999 | 0.0012 | 1.989 | 0.00453 | 0.00407 | ± 0.00009 | 8 | 0.22 % | 0.9922 | 0.00404 | 16 |
| 28.8 | 3/3 | 1.1813 | 0.0028 | 2.206 | 0.00535 | 0.00452 | ± 0.00010 | 8 | 0.20 % | 0.9848 | 0.00445 | 17 |
| 40.0 | 3/3 | 1.3372 | 0.0059 | 2.316 | 0.00605 | 0.00474 | ± 0.00011 | 8 | 0.19 % | 0.9863 | 0.00468 | 15 |
| 60.0 | 3/3 | 1.6646 | 0.0012 | 2.431 | 0.00754 | 0.00498 | ± 0.00011 | 8 | 0.18 % | 0.9931 | 0.00494 | 12 |

## Anchor 28.8 km/h
ΔM 0.0036 Nm · ΔCrr 0.00002 · 0.008 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 938 | 2.172 | 1.0000 |
| 1032 | 2.206 | 0.9848 |
| 1105 | 2.200 | 0.9876 |
| 1206 | 2.181 | 0.9962 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0734 | 0.0014 | 0.0672 | 0.0002 | 0.014 |
| 28.8 | 0.1385 | 0.0046 | 0.1292 | 0.0007 | 0.020 |
| 40.0 | 0.2169 | 0.0021 | 0.2067 | 0.0010 | 0.023 |
| 60.0 | 0.3997 | 0.0019 | 0.3876 | 0.0001 | 0.027 |

## Warnings
- W26 Firmware 5a5ceba0-dirty not committed: source of this run not reproducible

## Raw data
/vmrr/continental-gp5000-s-tr-30-584-2026-12-02-1134/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
