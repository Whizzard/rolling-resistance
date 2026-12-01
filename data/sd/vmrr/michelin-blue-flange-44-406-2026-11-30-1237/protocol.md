# Measurement run michelin-blue-flange-44-406-2026-11-30-1237

Tire: Michelin Blue Flange · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1360 g · J_wheel 0.0335 kg·m² (bifilar) · Pressure cold: 3.08 bar · after warm-up: 3.08 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 13.2 °C · after warm-up: 13.7 °C · start 2026-11-30 12:37 · end 2026-11-30 12:50 · duration 13 min · firmware Nov 30 2026 12:35:43 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Retest after fixing drum with different pressure
Raw data: /vmrr/michelin-blue-flange-44-406-2026-11-30-1237/raw_michelin-blue-flange-44-406-2026-11-30-1237.csv (sd)
Online: https://vmrr.de/logs/michelin-blue-flange-44-406-2026-11-30-1237  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 7b698ba7, built Nov 30 2026 12:35:43 |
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
| Load cell | ok | responding · 0.9 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 48 s ago |
| Wheel Hall | ok | pulse 49 s ago |
| AirSpy | ok | AIRSPY-14203 · 3.08 bar · 13.0 °C · battery 21 % |
| Zeroing, wheel lifted | ok | tare 325458 counts · peak-to-peak 18670 counts (0.0831 N) · noise σ = 0.0265 N on F_roll (5952 counts) |
| Zero point after the run | ok | 0.062 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 325458 counts | step 4 of this run |
| A0 / B0 | 0.11593 Nm / 0.0000000 | adopted (W02), before 0.11593 / 0.0000000 |
| A1 / B1 / J_wheel | 0.00598 / 0.00001923 / 0.0335 kg·m² | stored, same wheel (Michelin Blue Flange · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 4.03 bar, run michelin-blue-flange-44-406-2026-11-29-1830), J measured (bifilar) |
| Wheel circumference | 1.5251 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.9022 | 16.0 | 0.00408 | 3.08 | 13.6 |
| 2 | 0.9403 | 16.7 | 0.00426 | 3.08 | 13.2 |
| 3 | 0.9381 | 16.6 | 0.00425 | 3.10 | 13.1 |
| 4 | 0.9383 | 16.6 | 0.00425 | 3.10 | 13.1 |
| 5 | 0.9312 | 16.5 | 0.00422 | 3.10 | 13.3 |
| 6 | 0.9323 | 16.5 | 0.00422 | 3.08 | 13.3 |
| 7 | 0.9326 | 16.5 | 0.00422 | 3.08 | 13.4 |
| 8 | 0.9302 | 16.5 | 0.00421 | 3.08 | 13.6 |
| 9 | 0.9305 | 16.5 | 0.00421 | 3.00 | 13.4 |
| 10 | 0.9271 | 16.4 | 0.00420 | 3.08 | 13.7 |

Change in the last 5 min: -0.4 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.88 | 1 | 1.0910 | 1.0940 | 0.0030 | 0.003 | 0.0212 | 0.300 | 2.73 | 41.8 | 3.08 | 13.7 | yes |
| Reference before | 28.88 | 2 | 1.0905 | 1.0908 | 0.0003 | 0.000 | 0.0159 | 0.247 | 2.72 | 41.8 | 3.08 | 13.7 | yes |
| Reference before | 28.87 | 3 | 1.0906 | 1.0878 | -0.0029 | -0.002 | 0.0156 | 0.246 | 2.71 | 41.8 | 3.08 | 13.7 | yes |
| Plateau | 28.87 | 1 | 1.0950 | 1.0935 | -0.0015 | -0.001 | 0.0155 | 0.262 | 2.72 | 41.8 | 3.08 | 13.6 | yes |
| Plateau | 28.87 | 2 | 1.0897 | 1.0908 | 0.0011 | 0.001 | 0.0149 | 0.279 | 2.72 | 41.8 | 3.08 | 13.7 | yes |
| Plateau | 28.87 | 3 | 1.0915 | 1.0935 | 0.0020 | 0.002 | 0.0149 | 0.318 | 2.73 | 41.8 | 3.08 | 13.7 | yes |
| Reference after | 28.86 | 1 | 1.0868 | 1.0883 | 0.0016 | 0.001 | 0.0160 | 0.309 | 2.72 | 41.8 | 3.08 | 13.7 | yes |
| Reference after | 28.87 | 2 | 1.0914 | 1.0963 | 0.0049 | 0.004 | 0.0143 | 0.293 | 2.73 | 41.8 | 3.08 | 13.8 | yes |
| Reference after | 28.87 | 3 | 1.0913 | 1.0896 | -0.0017 | -0.001 | 0.0145 | 0.278 | 2.72 | 41.8 | 3.08 | 13.8 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 3/3 | 1.0921 | 0.0027 | 2.047 | 0.00494 | 0.00419 | ± 0.00008 | 2 | 0.17 % | 0.9985 | 0.00419 | 10 |

## Anchor 28.8 km/h
ΔM -0.0009 Nm · ΔCrr -0.00000 · 0.002 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 675 | 2.044 | 1.0000 |
| 700 | 2.047 | 0.9985 |
| 726 | 2.042 | 1.0010 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.
Pre-run skipped: "pre" is the stored idle-loss model at the plateau speed.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1159 | — | 0.1240 | 0.0011 | 0.018 |

## Warnings
- W02 Idle-loss model of unknown age adopted

## Raw data
/vmrr/michelin-blue-flange-44-406-2026-11-30-1237/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
