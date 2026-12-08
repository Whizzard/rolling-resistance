# Measurement run continental-gp5000-s-tr-30-584-2026-12-03-1129

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0705 kg·m² (bifilar) · Pressure cold: 6.97 bar · after warm-up: 6.97 bar · Wheel load: 48.8 kg (478.6 N) = 47.72 kg without wheel, measured 2026-12-02-1732 + wheel 1.080 kg, weighed  
AirSpy temperature start: 14.0 °C · end: 14.0 °C · after warm-up: 14.0 °C · start 2026-12-03 11:29 · end 2026-12-03 11:42 · duration 14 min · firmware 2026-12-03 09:37:36 · controller FW 7.1 · speed source marks
Tire state: not stated · thickness not measured  
Note: Real wheel
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-03-1129/raw_continental-gp5000-s-tr-30-584-2026-12-03-1129.csv (sd)
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-03-1129  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit f28b0877-dirty, built 2026-12-03 09:37:36 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.820 kg·m² (measured from the ramps; calculated 1.940) |
| Drum marks | 8 per revolution, 8 seen, revolution from counting only (no index), echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.8 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 42.0 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 0.0 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-25680 · 6.97 bar · 14.0 °C · battery 33 % |
| Zeroing, wheel lifted | ok | tare 329853 counts · peak-to-peak 4357 counts (0.0194 N) · noise σ = 0.0049 N on F_roll (1092 counts) |
| Zero point after the run | ok | 0.003 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 329853 counts | step 4 of this run |
| A0 / B0 | 0.13456 Nm / 0.0000000 | adopted (W02), before 0.13456 / 0.0000000 |
| A1 / B1 / J_wheel | 0.00872 / 0.00003802 / 0.0705 kg·m² | stored, same wheel (Continental GP5000 S TR · Tubeless · Kinlin TL-21 584 · Drive hub 32, 5.05 bar, run continental-gp5000-s-tr-30-584-2026-12-02-1547), J measured (bifilar) |
| Wheel circumference | 2.0179 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.5759 | 10.2 | 0.00266 | 6.97 | 14.0 |
| 2 | 0.9260 | 16.4 | 0.00428 | 6.99 | 14.0 |
| 3 | 0.9283 | 16.4 | 0.00429 | 6.99 | 14.0 |
| 4 | 0.9285 | 16.5 | 0.00429 | 6.99 | 14.0 |
| 5 | 0.9183 | 16.3 | 0.00424 | 6.99 | 14.0 |
| 6 | 0.8948 | 15.9 | 0.00413 | 6.99 | 14.0 |
| 7 | 0.8973 | 15.9 | 0.00415 | 6.99 | 14.0 |
| 8 | 0.8908 | 15.8 | 0.00412 | 6.97 | 14.0 |
| 9 | 0.8920 | 15.8 | 0.00412 | 6.97 | 14.0 |
| 10 | 0.8955 | 15.9 | 0.00414 | 6.97 | 14.0 |

Change in the last 5 min: -2.5 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.87 | 1 | 1.0738 | 1.0727 | -0.0011 | -0.001 | 0.0086 | 0.429 | 2.69 | 41.8 | 6.97 | 14.0 | yes |
| Plateau | 28.86 | 2 | 1.0727 | 1.0712 | -0.0015 | -0.001 | 0.0084 | 0.486 | 2.70 | 41.8 | 6.97 | 14.0 | yes |
| Plateau | 28.87 | 3 | 1.0665 | 1.0712 | 0.0047 | 0.004 | 0.0147 | 0.449 | 2.70 | 41.8 | 6.97 | 14.0 | yes |
| Plateau | 28.87 | 4 | 1.0718 | 1.0683 | -0.0035 | -0.003 | 0.0080 | 0.450 | 2.69 | 41.8 | 6.97 | 14.0 | yes |
| Plateau | 28.86 | 5 | 1.0728 | 1.0729 | 0.0001 | 0.000 | 0.0114 | 0.388 | 2.70 | 41.8 | 6.99 | 14.0 | yes |
| Plateau | 28.86 | 6 | 1.0732 | 1.0679 | -0.0053 | -0.004 | 0.0097 | 0.620 | 2.69 | 41.8 | 6.97 | 14.0 | yes |
| Plateau | 28.86 | 7 | 1.0663 | 1.0722 | 0.0059 | 0.005 | 0.0109 | 0.413 | 2.70 | 41.8 | 6.97 | 14.0 | yes |
| Plateau | 28.87 | 8 | 1.0701 | 1.0700 | -0.0001 | -0.000 | 0.0123 | 0.453 | 2.69 | 41.8 | 6.97 | 14.0 | yes |
| Plateau | 28.87 | 9 | 1.0679 | 1.0699 | 0.0019 | 0.002 | 0.0128 | 0.393 | 2.69 | 41.8 | 6.97 | 14.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.0706 | 0.0030 | 1.968 | 0.00495 | 0.00411 | ± 0.00009 | 8 | 0.11 % | 0.9982 | 0.00411 | 14 |

## Anchor 28.8 km/h
ΔM -0.0029 Nm · ΔCrr -0.00001 · 0.006 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 763 | 1.969 | 1.0000 |
| 774 | 1.973 | 0.9982 |
| 785 | 1.963 | 1.0033 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.
Pre-run skipped: "pre" is the stored idle-loss model at the plateau speed.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1346 | — | 0.1229 | 0.0041 | 0.026 |

## Warnings
- W26 Firmware f28b0877-dirty not committed: source of this run not reproducible
- W02 Idle-loss model of unknown age adopted

## Raw data
/vmrr/continental-gp5000-s-tr-30-584-2026-12-03-1129/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
