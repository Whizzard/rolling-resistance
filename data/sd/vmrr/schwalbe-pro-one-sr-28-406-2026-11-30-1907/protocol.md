# Measurement run schwalbe-pro-one-sr-28-406-2026-11-30-1907

Tire: Schwalbe Pro One SR · ETRTO: 28-406 · Tube: Tubeless · Rim: Schwer · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material tubeless · rim inner width 28 mm, BSD 406 mm · Wheel mass 1245 g · J_wheel 0.0279 kg·m² (bifilar) · Pressure cold: 8.09 bar · after warm-up: 8.14 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 12.6 °C · end: 12.8 °C · after warm-up: 12.3 °C · start 2026-11-30 19:07 · end 2026-11-30 19:21 · duration 14 min · firmware Nov 30 2026 13:24:03 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Retest after fixing drum with different pressure, new bearings
Raw data: /vmrr/schwalbe-pro-one-sr-28-406-2026-11-30-1907/raw_schwalbe-pro-one-sr-28-406-2026-11-30-1907.csv (sd)
Online: https://vmrr.de/logs/schwalbe-pro-one-sr-28-406-2026-11-30-1907  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit b095d5fc, built Nov 30 2026 13:24:03 |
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
| Load cell | ok | responding · 0.2 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 3 s ago |
| Wheel Hall | ok | pulse 13 s ago |
| AirSpy | ok | AIRSPY-25680 · 8.09 bar · 12.8 °C · battery 100 % |
| Zeroing, wheel lifted | ok | tare 325929 counts · peak-to-peak 3744 counts (0.0167 N) · noise σ = 0.0045 N on F_roll (1003 counts) |
| Zero point after the run | ok | 0.060 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 325929 counts | step 4 of this run |
| A0 / B0 | 0.13500 Nm / 0.0000000 | pre-run of this run, before 0.11593 / 0.0000000 |
| A1 / B1 / J_wheel | 0.01265 / 0.00002223 / 0.0279 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.01858 / 0.00001739 | Schwalbe Pro One SR · Tubeless · Schwer · Sturmey Archer 90, 6.09 bar, run schwalbe-pro-one-sr-28-406-2026-11-29-1803, same wheel |
| Wheel circumference | 1.4651 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.8 | 0.1352 | 0.1419 | 0.0067 | 0.0100 |
| 28.9 | 0.1348 | 0.1410 | 0.0062 | 0.0064 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.9442 | 16.7 | 0.00427 | 8.08 | 13.0 |
| 2 | 0.9798 | 17.4 | 0.00444 | 8.13 | 13.0 |
| 3 | 0.9701 | 17.2 | 0.00439 | 8.13 | 13.0 |
| 4 | 0.9669 | 17.1 | 0.00438 | 8.14 | 13.0 |
| 5 | 0.9629 | 17.1 | 0.00436 | 8.14 | 13.0 |
| 6 | 0.9618 | 17.0 | 0.00435 | 8.14 | 12.9 |
| 7 | 0.9584 | 17.0 | 0.00434 | 8.14 | 12.7 |
| 8 | 0.9573 | 17.0 | 0.00433 | 8.14 | 12.8 |
| 9 | 0.9561 | 16.9 | 0.00433 | 8.14 | 12.3 |
| 10 | 0.9547 | 16.9 | 0.00432 | 8.14 | 12.3 |

Change in the last 5 min: -0.9 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.86 | 1 | 1.1628 | 1.1567 | -0.0061 | -0.005 | 0.0086 | 0.363 | 2.88 | 41.9 | 8.16 | 12.5 | yes |
| Plateau | 28.85 | 2 | 1.1624 | 1.1611 | -0.0013 | -0.001 | 0.0106 | 0.305 | 2.89 | 41.9 | 8.16 | 12.6 | yes |
| Plateau | 28.86 | 3 | 1.1630 | 1.1653 | 0.0022 | 0.002 | 0.0071 | 0.391 | 2.90 | 41.9 | 8.16 | 12.6 | yes |
| Plateau | 28.86 | 4 | 1.1598 | 1.1576 | -0.0022 | -0.002 | 0.0087 | 0.329 | 2.88 | 41.9 | 8.16 | 12.6 | yes |
| Plateau | 28.86 | 5 | 1.1581 | 1.1609 | 0.0028 | 0.002 | 0.0074 | 0.360 | 2.88 | 41.9 | 8.16 | 12.7 | yes |
| Plateau | 28.86 | 6 | 1.1601 | 1.1582 | -0.0019 | -0.002 | 0.0116 | 0.339 | 2.89 | 41.9 | 8.14 | 12.7 | yes |
| Plateau | 28.86 | 7 | 1.1578 | 1.1583 | 0.0005 | 0.000 | 0.0101 | 0.310 | 2.88 | 41.9 | 8.16 | 12.7 | yes |
| Plateau | 28.86 | 8 | 1.1560 | 1.1547 | -0.0013 | -0.001 | 0.0061 | 0.345 | 2.87 | 41.9 | 8.14 | 12.7 | yes |
| Plateau | 28.86 | 9 | 1.1556 | 1.1601 | 0.0045 | 0.004 | 0.0119 | 0.300 | 2.88 | 41.9 | 8.16 | 12.6 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.1595 | 0.0028 | 2.098 | 0.00525 | 0.00430 | ± 0.00009 | 8 | 0.10 % | 1.0036 | 0.00431 | 9 |

## Anchor 28.8 km/h
ΔM -0.0063 Nm · ΔCrr -0.00003 · 0.014 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 762 | 2.105 | 1.0000 |
| 773 | 2.098 | 1.0036 |
| 784 | 2.091 | 1.0066 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1350 | 0.0004 | 0.1276 | 0.0008 | 0.016 |

## Warnings
- W12 Idle loss from one speed (28.8 km/h): 0.1350 Nm, valid only there

## Raw data
/vmrr/schwalbe-pro-one-sr-28-406-2026-11-30-1907/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
