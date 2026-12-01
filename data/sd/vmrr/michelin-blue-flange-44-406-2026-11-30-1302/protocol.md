# Measurement run michelin-blue-flange-44-406-2026-11-30-1302

Tire: Michelin Blue Flange · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1360 g · J_wheel 0.0335 kg·m² (bifilar) · Pressure cold: 5.00 bar · after warm-up: 4.94 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 14.0 °C · end: 13.0 °C · after warm-up: 13.0 °C · start 2026-11-30 13:02 · end 2026-11-30 13:14 · duration 13 min · firmware Nov 30 2026 12:47:49 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Retest after fixing drum with different pressure
Raw data: /vmrr/michelin-blue-flange-44-406-2026-11-30-1302/raw_michelin-blue-flange-44-406-2026-11-30-1302.csv (sd)
Online: https://vmrr.de/logs/michelin-blue-flange-44-406-2026-11-30-1302  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 7b698ba7-dirty, built Nov 30 2026 12:47:49 |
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
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 1.0 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 2 s ago |
| Wheel Hall | ok | pulse 0 s ago |
| AirSpy | ok | AIRSPY-14203 · 5.00 bar · 14.0 °C · battery 22 % |
| Zeroing, wheel lifted | ok | tare 339102 counts · peak-to-peak 19964 counts (0.0889 N) · noise σ = 0.0299 N on F_roll (6723 counts) |
| Zero point after the run | ok | -0.002 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 339102 counts | step 4 of this run |
| A0 / B0 | 0.11593 Nm / 0.0000000 | adopted (W02), before 0.11593 / 0.0000000 |
| A1 / B1 / J_wheel | 0.00598 / 0.00001923 / 0.0335 kg·m² | stored, same wheel (Michelin Blue Flange · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 4.03 bar, run michelin-blue-flange-44-406-2026-11-29-1830), J measured (bifilar) |
| Wheel circumference | 1.5477 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.7520 | 13.3 | 0.00340 | 4.99 | 14.0 |
| 2 | 0.7843 | 13.9 | 0.00355 | 4.97 | 14.0 |
| 3 | 0.7783 | 13.8 | 0.00352 | 4.97 | 14.0 |
| 4 | 0.7747 | 13.7 | 0.00351 | 4.95 | 13.9 |
| 5 | 0.7719 | 13.7 | 0.00349 | 4.95 | 13.7 |
| 6 | 0.7723 | 13.7 | 0.00350 | 4.94 | 13.0 |
| 7 | 0.7727 | 13.7 | 0.00350 | 4.94 | 13.0 |
| 8 | 0.7710 | 13.7 | 0.00349 | 4.94 | 13.0 |
| 9 | 0.7709 | 13.7 | 0.00349 | 4.94 | 13.0 |
| 10 | 0.7665 | 13.6 | 0.00347 | 4.94 | 13.0 |

Change in the last 5 min: -0.7 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.85 | 1 | 0.9310 | 0.9295 | -0.0015 | -0.001 | 0.0099 | 0.258 | 2.41 | 41.8 | 4.94 | 13.0 | yes |
| Plateau | 28.86 | 2 | 0.9305 | 0.9369 | 0.0064 | 0.005 | 0.0096 | 0.301 | 2.42 | 41.8 | 4.94 | 13.0 | yes |
| Plateau | 28.88 | 3 | 0.9288 | 0.9305 | 0.0017 | 0.001 | 0.0110 | 0.329 | 2.40 | 41.8 | 4.94 | 13.0 | yes |
| Plateau | 28.87 | 4 | 0.9262 | 0.9260 | -0.0001 | -0.000 | 0.0089 | 0.351 | 2.40 | 41.8 | 4.94 | 13.0 | yes |
| Plateau | 28.87 | 5 | 0.9332 | 0.9311 | -0.0021 | -0.002 | 0.0119 | 0.308 | 2.40 | 41.8 | 4.94 | 13.0 | yes |
| Plateau | 28.87 | 6 | 0.9294 | 0.9299 | 0.0005 | 0.000 | 0.0138 | 0.299 | 2.41 | 41.8 | 4.94 | 13.0 | yes |
| Plateau | 28.86 | 7 | 0.9274 | 0.9252 | -0.0022 | -0.002 | 0.0117 | 0.309 | 2.40 | 41.8 | 4.94 | 13.0 | yes |
| Plateau | 28.85 | 8 | 0.9307 | 0.9284 | -0.0022 | -0.002 | 0.0089 | 0.288 | 2.39 | 41.8 | 4.94 | 13.0 | yes |
| Plateau | 28.86 | 9 | 0.9350 | 0.9410 | 0.0060 | 0.005 | 0.0070 | 0.272 | 2.42 | 41.8 | 4.94 | 13.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 0.9302 | 0.0027 | 1.693 | 0.00421 | 0.00347 | ± 0.00010 | 8 | 0.12 % | 1.0007 | 0.00347 | 39 |

## Anchor 28.8 km/h
ΔM 0.0009 Nm · ΔCrr 0.00000 · 0.002 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 663 | 1.693 | 1.0000 |
| 674 | 1.692 | 1.0007 |
| 684 | 1.695 | 0.9988 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.
Pre-run skipped: "pre" is the stored idle-loss model at the plateau speed.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1159 | — | 0.0989 | 0.0015 | 0.038 |

## Warnings
- W26 Firmware 7b698ba7-dirty not committed: source of this run not reproducible
- W02 Idle-loss model of unknown age adopted

## Raw data
/vmrr/michelin-blue-flange-44-406-2026-11-30-1302/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
