# Measurement run continental-gp5000-s-tr-30-584-2026-12-03-1303

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0705 kg·m² (bifilar) · Pressure cold: 6.07 bar · after warm-up: 6.12 bar · Wheel load: 48.8 kg (478.6 N) = 47.72 kg without wheel, measured 2026-12-02-1732 + wheel 1.080 kg, weighed  
AirSpy temperature start: 10.9 °C · end: 14.0 °C · after warm-up: 13.8 °C · start 2026-12-03 13:03 · end 2026-12-03 13:42 · duration 39 min · firmware 2026-12-03 11:52:09 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Real wheel
Pressure series continental-gp5000-s-tr-30-584-2026-12-03-1303: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-03-1303/raw_continental-gp5000-s-tr-30-584-2026-12-03-1303.csv (sd)
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-03-1303  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit f28b0877-dirty, built 2026-12-03 11:52:09 |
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
| Load cell | ok | responding · 0.8 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-25680 · 6.07 bar · 10.7 °C · battery 33 % |
| Zeroing, wheel lifted | ok | tare 330903 counts · peak-to-peak 19365 counts (0.0862 N) · noise σ = 0.0231 N on F_roll (5194 counts) |
| End-stop test, warm-up run-up | ok | cell/motor at least 1.02 (limit 0.95), cell up to 95 % FS |
| Zero point after the run | ok | 0.175 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 330903 counts | step 4 of this run |
| A0 / B0 | 0.13456 Nm / 0.0000000 | adopted (W02), before 0.13456 / 0.0000000 |
| A1 / B1 / J_wheel | 0.00872 / 0.00003802 / 0.0705 kg·m² | stored, same wheel (Continental GP5000 S TR · Tubeless · Kinlin TL-21 584 · Drive hub 32, 5.05 bar, run continental-gp5000-s-tr-30-584-2026-12-02-1547), J measured (bifilar) |
| Wheel circumference | 1.9864 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.9118 | 16.1 | 0.00421 | 6.09 | 13.4 |
| 2 | 0.9463 | 16.8 | 0.00437 | 6.11 | 13.9 |
| 3 | 0.9402 | 16.7 | 0.00434 | 6.11 | 14.0 |
| 4 | 0.9335 | 16.5 | 0.00431 | 6.11 | 14.0 |
| 5 | 0.9322 | 16.5 | 0.00431 | 6.11 | 14.0 |
| 6 | 0.9316 | 16.5 | 0.00430 | 6.11 | 14.0 |
| 7 | 0.9294 | 16.5 | 0.00429 | 6.11 | 13.9 |
| 8 | 0.9268 | 16.4 | 0.00428 | 6.11 | 13.7 |
| 9 | 0.9276 | 16.4 | 0.00429 | 6.11 | 13.7 |
| 10 | 0.9301 | 16.5 | 0.00430 | 6.12 | 13.8 |

Change in the last 5 min: -0.2 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.85 | 1 | 1.1088 | 1.1036 | -0.0051 | -0.004 | 0.0165 | 0.404 | 2.77 | 41.8 | 6.12 | 13.8 | yes |
| Plateau | 28.85 | 2 | 1.1118 | 1.1126 | 0.0008 | 0.001 | 0.0086 | 0.419 | 2.79 | 41.8 | 6.12 | 13.8 | yes |
| Plateau | 28.86 | 3 | 1.1097 | 1.1125 | 0.0028 | 0.002 | 0.0057 | 0.429 | 2.80 | 41.8 | 6.12 | 13.8 | yes |
| Plateau | 28.87 | 4 | 1.1045 | 1.1070 | 0.0025 | 0.002 | 0.0101 | 0.435 | 2.78 | 41.8 | 6.11 | 13.9 | yes |
| Plateau | 28.87 | 5 | 1.1059 | 1.1070 | 0.0011 | 0.001 | 0.0074 | 0.413 | 2.78 | 41.8 | 6.11 | 13.9 | yes |
| Plateau | 28.87 | 6 | 1.1097 | 1.1107 | 0.0011 | 0.001 | 0.0099 | 0.449 | 2.78 | 41.8 | 6.11 | 13.9 | yes |
| Plateau | 28.88 | 7 | 1.1079 | 1.1048 | -0.0031 | -0.003 | 0.0110 | 0.431 | 2.78 | 41.8 | 6.11 | 13.9 | yes |
| Plateau | 28.87 | 8 | 1.1086 | 1.1061 | -0.0025 | -0.002 | 0.0111 | 0.348 | 2.77 | 41.8 | 6.11 | 13.9 | yes |
| Plateau | 28.86 | 9 | 1.1076 | 1.1046 | -0.0030 | -0.002 | 0.0135 | 0.378 | 2.77 | 41.8 | 6.11 | 13.9 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.1083 | 0.0022 | 2.048 | 0.00512 | 0.00428 | ± 0.00010 | 8 | 0.08 % | 1.0037 | 0.00429 | 17 |

## Anchor 28.8 km/h
ΔM -0.0021 Nm · ΔCrr -0.00001 · 0.005 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 664 | 2.052 | 1.0000 |
| 674 | 2.044 | 1.0037 |
| 685 | 2.047 | 1.0023 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.
Pre-run skipped: "pre" is the stored idle-loss model at the plateau speed.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1346 | — | 0.1210 | 0.0000 | 0.030 |

## Warnings
- W26 Firmware f28b0877-dirty not committed: source of this run not reproducible
- W02 Idle-loss model of unknown age adopted

## Raw data
/vmrr/continental-gp5000-s-tr-30-584-2026-12-03-1303/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
