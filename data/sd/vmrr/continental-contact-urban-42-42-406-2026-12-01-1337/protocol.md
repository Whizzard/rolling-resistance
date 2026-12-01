# Measurement run continental-contact-urban-42-42-406-2026-12-01-1337

Tire: Continental Contact Urban 42 · ETRTO: 42-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1535 g · J_wheel 0.0414 kg·m² (bifilar) · Pressure cold: 6.06 bar · after warm-up: 6.07 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 11.0 °C · end: 13.0 °C · after warm-up: 12.5 °C · start 2026-12-01 13:37 · end 2026-12-01 14:29 · duration 52 min · firmware Nov 30 2026 20:57:51 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Pressure series 
Pressure series continental-contact-urban-42-42-406-2026-12-01-1337: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Raw data: /vmrr/continental-contact-urban-42-42-406-2026-12-01-1337/raw_continental-contact-urban-42-42-406-2026-12-01-1337.csv (sd)
Online: https://vmrr.de/logs/continental-contact-urban-42-42-406-2026-12-01-1337  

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
| Controller | ok | 42.1 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 1.3 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| AirSpy | due, done | AIRSPY-14203 · 6.04 bar · +1 other in range |
| Zeroing, wheel lifted | ok | tare 336420 counts · peak-to-peak 10517 counts (0.0468 N) · noise σ = 0.0095 N on F_roll (2134 counts) |
| Zero point after the run | ok | -0.008 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 336420 counts | step 4 of this run |
| A0 / B0 | 0.12278 Nm / 0.0000000 | pre-run of this run, before 0.11244 / 0.0000000 |
| A1 / B1 / J_wheel | 0.01037 / 0.00001898 / 0.0414 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| Wheel circumference | 1.5224 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.8 | 0.1238 | 0.1382 | 0.0144 | 0.0073 |
| 28.9 | 0.1228 | 0.1252 | 0.0024 | 0.0092 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 1.3344 | 23.8 | 0.00604 | 6.06 | 12.0 |
| 2 | 1.3043 | 23.1 | 0.00590 | 6.07 | 12.0 |
| 3 | 1.2822 | 22.7 | 0.00580 | 6.09 | 12.0 |
| 4 | 1.2715 | 22.5 | 0.00576 | 6.09 | 12.0 |
| 5 | 1.2626 | 22.4 | 0.00572 | 6.09 | 12.0 |
| 6 | 1.2583 | 22.3 | 0.00570 | 6.09 | 12.0 |
| 7 | 1.2530 | 22.2 | 0.00567 | 6.09 | 12.0 |
| 8 | 1.2505 | 22.2 | 0.00566 | 6.09 | 12.0 |
| 9 | 1.2465 | 22.1 | 0.00564 | 6.09 | 12.3 |
| 10 | 1.2473 | 22.1 | 0.00565 | 6.07 | 12.5 |

Change in the last 5 min: -1.3 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.87 | 1 | 1.4228 | 1.4198 | -0.0030 | -0.003 | 0.0167 | 0.396 | 3.48 | 41.9 | 6.09 | 12.6 | yes |
| Plateau | 28.86 | 2 | 1.4245 | 1.4244 | -0.0001 | -0.000 | 0.0116 | 0.443 | 3.49 | 41.9 | 6.09 | 12.6 | yes |
| Plateau | 28.86 | 3 | 1.4246 | 1.4242 | -0.0004 | -0.000 | 0.0054 | 0.377 | 3.49 | 41.9 | 6.09 | 12.6 | yes |
| Plateau | 28.86 | 4 | 1.4199 | 1.4237 | 0.0039 | 0.003 | 0.0119 | 0.412 | 3.50 | 41.9 | 6.09 | 12.6 | yes |
| Plateau | 28.87 | 5 | 1.4212 | 1.4220 | 0.0008 | 0.001 | 0.0113 | 0.372 | 3.49 | 41.9 | 6.09 | 12.6 | yes |
| Plateau | 28.86 | 6 | 1.4247 | 1.4242 | -0.0005 | -0.000 | 0.0125 | 0.369 | 3.49 | 41.9 | 6.09 | 12.6 | yes |
| Plateau | 28.86 | 7 | 1.4257 | 1.4212 | -0.0045 | -0.004 | 0.0058 | 0.378 | 3.49 | 41.9 | 6.09 | 12.6 | yes |
| Plateau | 28.85 | 8 | 1.4193 | 1.4218 | 0.0025 | 0.002 | 0.0130 | 0.392 | 3.49 | 41.9 | 6.09 | 12.6 | yes |
| Plateau | 28.85 | 9 | 1.4245 | 1.4223 | -0.0022 | -0.002 | 0.0080 | 0.456 | 3.50 | 41.9 | 6.09 | 12.7 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.4230 | 0.0024 | 2.746 | 0.00644 | 0.00562 | ± 0.00012 | 8 | 0.06 % | 1.0016 | 0.00563 | 12 |

## Anchor 28.8 km/h
ΔM -0.0008 Nm · ΔCrr -0.00000 · 0.002 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 823 | 2.748 | 1.0000 |
| 834 | 2.744 | 1.0016 |
| 845 | 2.746 | 1.0006 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1233 | 0.0010 | 0.1090 | 0.0031 | 0.032 |

## Warnings
- W26 Firmware 5a5ceba0-dirty not committed: source of this run not reproducible
- W12 Idle loss from one speed (28.9 km/h): 0.1228 Nm, valid only there

## Raw data
/vmrr/continental-contact-urban-42-42-406-2026-12-01-1337/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
