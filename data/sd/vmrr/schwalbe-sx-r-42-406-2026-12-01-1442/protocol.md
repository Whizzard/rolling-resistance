# Measurement run schwalbe-sx-r-42-406-2026-12-01-1442

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Schwalbe 6A · Rim: Alexrims MD25 · Hub: Black hub, cooling towers (32 spokes, 15 mm thru-axle, brake cooling towers, no drive, black) · tube material butyl · rim inner width 25 mm, BSD 406 mm · Wheel mass 1445 g · J_wheel 0.0345 kg·m² (bifilar) · Pressure cold: 5.05 bar · after warm-up: 5.07 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 12.3 °C · end: 12.9 °C · after warm-up: 12.1 °C · start 2026-12-01 14:42 · end 2026-12-01 14:54 · duration 13 min · firmware Nov 30 2026 20:57:51 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Butyl
Raw data: /vmrr/schwalbe-sx-r-42-406-2026-12-01-1442/raw_schwalbe-sx-r-42-406-2026-12-01-1442.csv (sd)
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-12-01-1442  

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
| Load cell | ok | responding · 0.0 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| AirSpy | ok | AIRSPY-25680 · 5.05 bar · 12.3 °C · battery 38 % |
| Zeroing, wheel lifted | ok | tare 333653 counts · peak-to-peak 10088 counts (0.0449 N) · noise σ = 0.0091 N on F_roll (2034 counts) |
| Zero point after the run | ok | -0.210 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 333653 counts | step 4 of this run |
| A0 / B0 | 0.11502 Nm / 0.0000000 | pre-run of this run, before 0.12278 / 0.0000000 |
| A1 / B1 / J_wheel | 0.00338 / 0.00001751 / 0.0345 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| Wheel circumference | 1.5168 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.9 | 0.1168 | 0.1261 | 0.0093 | 0.0067 |
| 28.9 | 0.1133 | 0.1213 | 0.0081 | 0.0097 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 1.0809 | 19.3 | 0.00489 | 5.05 | 13.0 |
| 2 | 1.0734 | 19.0 | 0.00486 | 5.07 | 12.4 |
| 3 | 1.0667 | 18.9 | 0.00483 | 5.07 | 12.0 |
| 4 | 1.0611 | 18.8 | 0.00480 | 5.07 | 12.0 |
| 5 | 1.0593 | 18.8 | 0.00480 | 5.07 | 12.0 |
| 6 | 1.0595 | 18.8 | 0.00480 | 5.07 | 12.1 |

Change in the last 5 min: -2.5 %

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.84 | 1 | 1.2109 | 1.2198 | 0.0089 | 0.007 | 0.0130 | 0.569 | 3.04 | 41.9 | 5.07 | 12.1 | yes |
| Plateau | 28.86 | 2 | 1.2143 | 1.2192 | 0.0049 | 0.004 | 0.0081 | 0.539 | 3.04 | 41.9 | 5.07 | 12.0 | yes |
| Plateau | 28.87 | 3 | 1.2132 | 1.2149 | 0.0017 | 0.001 | 0.0120 | 0.582 | 3.03 | 41.9 | 5.07 | 12.0 | yes |
| Plateau | 28.87 | 4 | 1.2090 | 1.2088 | -0.0002 | -0.000 | 0.0111 | 0.468 | 3.02 | 41.9 | 5.07 | 12.0 | yes |
| Plateau | 28.87 | 5 | 1.2117 | 1.2136 | 0.0019 | 0.002 | 0.0130 | 0.559 | 3.03 | 41.9 | 5.07 | 12.0 | yes |
| Plateau | 28.86 | 6 | 1.2155 | 1.2097 | -0.0058 | -0.005 | 0.0129 | 0.606 | 3.02 | 41.9 | 5.07 | 12.0 | yes |
| Plateau | 28.86 | 7 | 1.2135 | 1.2156 | 0.0021 | 0.002 | 0.0085 | 0.526 | 3.03 | 41.9 | 5.07 | 12.0 | yes |
| Plateau | 28.87 | 8 | 1.2099 | 1.2115 | 0.0016 | 0.001 | 0.0067 | 0.530 | 3.02 | 41.9 | 5.07 | 12.0 | yes |
| Plateau | 28.88 | 9 | 1.2097 | 1.2150 | 0.0054 | 0.004 | 0.0119 | 0.524 | 3.03 | 41.9 | 5.07 | 12.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.2120 | 0.0023 | 2.331 | 0.00549 | 0.00477 | ± 0.00009 | 8 | 0.07 % | 1.0007 | 0.00478 | 6 |

## Anchor 28.8 km/h
ΔM -0.0018 Nm · ΔCrr -0.00001 · 0.004 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 684 | 2.333 | 1.0000 |
| 694 | 2.331 | 1.0007 |
| 705 | 2.329 | 1.0017 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1150 | 0.0035 | 0.1154 | 0.0018 | 0.001 |

## Warnings
- W26 Firmware 5a5ceba0-dirty not committed: source of this run not reproducible
- W12 Idle loss from one speed (28.9 km/h): 0.1150 Nm, valid only there
- W11 Warm-up cut short after 6 min

## Raw data
/vmrr/schwalbe-sx-r-42-406-2026-12-01-1442/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
