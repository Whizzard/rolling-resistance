# Measurement run schwalbe-pro-one-sr-28-406-2026-11-30-1331

Tire: Schwalbe Pro One SR · ETRTO: 28-406 · Tube: Tubeless · Rim: Schwer · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material tubeless · rim inner width 28 mm, BSD 406 mm · Wheel mass 1245 g · J_wheel 0.0279 kg·m² (bifilar) · Pressure cold: 7.09 bar · after warm-up: 7.14 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 13.0 °C · after warm-up: 13.0 °C · start 2026-11-30 13:31 · end 2026-11-30 13:45 · duration 17 min · firmware Nov 30 2026 13:24:03 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Retest after fixing drum with different pressure, new bearings
Raw data: /vmrr/schwalbe-pro-one-sr-28-406-2026-11-30-1331/raw_schwalbe-pro-one-sr-28-406-2026-11-30-1331.csv (sd)
Online: https://vmrr.de/logs/schwalbe-pro-one-sr-28-406-2026-11-30-1331  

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
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 2.8 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 2 s ago |
| Wheel Hall | ok | pulse 0 s ago |
| AirSpy | due, done | AIRSPY-25680 · 7.09 bar · +1 other in range |
| Zeroing, wheel lifted | ok | tare 327457 counts · peak-to-peak 1974 counts (0.0088 N) · noise σ = 0.0025 N on F_roll (554 counts) |
| Zero point after the run | ok | 0.037 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 327457 counts | step 4 of this run |
| A0 / B0 | 0.11593 Nm / 0.0000000 | adopted (W02), before 0.11593 / 0.0000000 |
| A1 / B1 / J_wheel | 0.01858 / 0.00001739 / 0.0279 kg·m² | stored, same wheel (Schwalbe Pro One SR · Tubeless · Schwer · Sturmey Archer 90, 6.09 bar, run schwalbe-pro-one-sr-28-406-2026-11-29-1803), J measured (bifilar) |
| Wheel circumference | 1.4606 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.9985 | 17.7 | 0.00452 | 7.17 | 13.0 |
| 2 | 1.0342 | 18.3 | 0.00468 | 7.12 | 13.0 |
| 3 | 1.0193 | 18.1 | 0.00461 | 7.12 | 13.0 |
| 4 | 1.0170 | 18.0 | 0.00460 | 7.14 | 13.0 |
| 5 | 1.0121 | 17.9 | 0.00458 | 7.14 | 13.0 |
| 6 | 1.0108 | 17.9 | 0.00458 | 7.14 | 13.0 |
| 7 | 1.0096 | 17.9 | 0.00457 | 7.14 | 13.0 |
| 8 | 1.0097 | 17.9 | 0.00457 | 7.14 | 13.0 |
| 9 | 1.0100 | 17.9 | 0.00457 | 7.14 | 13.0 |
| 10 | 1.0110 | 17.9 | 0.00458 | 7.14 | 13.0 |

Change in the last 5 min: -0.2 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.87 | 1 | 1.2067 | 1.2053 | -0.0014 | -0.001 | 0.0194 | 0.397 | 2.98 | 41.8 | 7.14 | 13.0 | yes |
| Plateau | 28.87 | 2 | 1.2054 | 1.2026 | -0.0028 | -0.002 | 0.0095 | 0.336 | 2.98 | 41.8 | 7.14 | 13.0 | yes |
| Plateau | 28.86 | 3 | 1.2026 | 1.2002 | -0.0023 | -0.002 | 0.0100 | 0.370 | 2.98 | 41.8 | 7.14 | 13.0 | yes |
| Plateau | 28.86 | 4 | 1.2030 | 1.2024 | -0.0006 | -0.001 | 0.0083 | 0.355 | 2.98 | 41.8 | 7.14 | 13.0 | yes |
| Plateau | 28.86 | 5 | 1.2079 | 1.2115 | 0.0036 | 0.003 | 0.0102 | 0.361 | 3.00 | 41.8 | 7.14 | 13.0 | yes |
| Plateau | 28.87 | 6 | 1.2085 | 1.2099 | 0.0014 | 0.001 | 0.0077 | 0.405 | 3.00 | 41.8 | 7.14 | 13.0 | yes |
| Plateau | 28.87 | 7 | 1.2040 | 1.2001 | -0.0039 | -0.003 | 0.0123 | 0.386 | 2.98 | 41.8 | 7.14 | 13.0 | yes |
| Plateau | 28.86 | 8 | 1.2006 | 1.2030 | 0.0024 | 0.002 | 0.0107 | 0.383 | 2.98 | 41.8 | 7.14 | 13.0 | yes |
| Plateau | 28.86 | 9 | 1.2062 | 1.2047 | -0.0016 | -0.001 | 0.0078 | 0.391 | 2.98 | 41.8 | 7.14 | 13.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.2050 | 0.0026 | 2.239 | 0.00545 | 0.00458 | ± 0.00009 | 8 | 0.09 % | 0.9984 | 0.00458 | 8 |

## Anchor 28.8 km/h
ΔM -0.0013 Nm · ΔCrr -0.00001 · 0.003 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 893 | 2.239 | 1.0000 |
| 904 | 2.242 | 0.9984 |
| 914 | 2.236 | 1.0012 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.
Pre-run skipped: "pre" is the stored idle-loss model at the plateau speed.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1159 | — | 0.1217 | 0.0019 | 0.013 |

## Warnings
- W02 Idle-loss model of unknown age adopted

## Raw data
/vmrr/schwalbe-pro-one-sr-28-406-2026-11-30-1331/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
