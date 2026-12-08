# Measurement run schwalbe-pro-one-sr-28-406-2026-12-08-1219

Tire: Schwalbe Pro One SR · ETRTO: 28-406 · Tube: Tubeless · Rim: Schwer · Hub: Sturmey Archer 90/36 (36 spokes, 15 mm thru-axle, brake drum without cooling fins, no drive, silver) · tube material tubeless · rim inner width 28 mm, BSD 406 mm · Wheel mass 1245 g · J_wheel 0.0279 kg·m² (bifilar) · Pressure cold: 8.04 bar · after warm-up: 8.09 bar · Wheel load: 49.0 kg (480.2 N) = 47.72 kg without wheel, measured 2026-12-02-1732 + wheel 1.245 kg, weighed  
AirSpy temperature start: 12.0 °C · end: 13.0 °C · after warm-up: 12.2 °C · start 2026-12-08 12:19 · end 2026-12-08 12:34 · duration 15 min · firmware 2026-12-08 10:59:45 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2
Raw data: /vmrr/schwalbe-pro-one-sr-28-406-2026-12-08-1219/raw_schwalbe-pro-one-sr-28-406-2026-12-08-1219.csv (sd)
Online: https://vmrr.de/logs/schwalbe-pro-one-sr-28-406-2026-12-08-1219  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 2400cd54, built 2026-12-08 10:59:45 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.765 kg·m² (learned in 13 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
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
| Load cell | ok | responding · 17.3 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-25680 · 8.04 bar · 12.0 °C · battery 35 % |
| Zeroing, wheel lifted | ok | tare 237569 counts · peak-to-peak 5030 counts (0.0217 N) · noise σ = 0.0055 N on F_roll (1272 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.00 (limit 0.95), cell up to 88 % FS |
| Zero point after the run | ok | -0.115 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.765 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 237569 counts | step 4 of this run |
| A0 / B0 | 0.15348 Nm / 0.0000000 | pre-run of this run, before 0.07758 / 0.0000000 |
| A1 / B1 / J_wheel | 0.01115 / 0.00001883 / 0.0279 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.01070 / 0.00001841 | Schwalbe Pro One SR · Tubeless · Schwer · Sturmey Archer 90/36, 7.89 bar, run schwalbe-pro-one-sr-28-406-2026-12-07-1937, same wheel |
| Wheel circumference | 1.4635 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.8 | 0.1521 | 0.1490 | -0.0030 | 0.0254 |
| 28.8 | 0.1549 | 0.1533 | -0.0016 | 0.0234 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.9305 | 15.9 | 0.00415 | 8.06 | 12.1 |
| 2 | 0.8988 | 15.4 | 0.00401 | 8.08 | 12.0 |
| 3 | 0.8867 | 15.2 | 0.00395 | 8.08 | 12.0 |
| 4 | 0.8819 | 15.1 | 0.00393 | 8.08 | 12.1 |
| 5 | 0.8749 | 15.0 | 0.00390 | 8.09 | 12.0 |
| 6 | 0.8725 | 15.0 | 0.00389 | 8.09 | 12.0 |
| 7 | 0.8661 | 14.8 | 0.00386 | 8.09 | 12.0 |
| 8 | 0.8659 | 14.8 | 0.00386 | 8.09 | 12.0 |
| 9 | 0.8641 | 14.8 | 0.00385 | 8.09 | 12.1 |
| 10 | 0.8622 | 14.8 | 0.00385 | 8.09 | 12.2 |

Change in the last 5 min: -1.5 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.82 | 1 | 1.1077 | 1.0921 | -0.0156 | -0.014 | 0.0327 | 0.366 | 2.69 | 41.8 | 8.11 | 12.5 | yes |
| Plateau | 28.82 | 2 | 1.0728 | 1.0785 | 0.0058 | 0.005 | 0.0341 | 0.358 | 2.65 | 41.8 | 8.11 | 12.5 | yes |
| Plateau | 28.81 | 3 | 1.0828 | 1.0858 | 0.0030 | 0.003 | 0.0340 | 0.358 | 2.69 | 41.8 | 8.11 | 12.6 | yes |
| Plateau | 28.81 | 4 | 1.0859 | 1.0854 | -0.0006 | -0.001 | 0.0279 | 0.264 | 2.67 | 41.8 | 8.11 | 12.6 | yes |
| Plateau | 28.79 | 5 | 1.1068 | 1.0897 | -0.0171 | -0.016 | 0.0808 | 0.510 | 2.65 | 41.8 | 8.09 | 12.6 | yes |
| Plateau | 28.81 | 6 | 1.0964 | 1.0848 | -0.0116 | -0.011 | 0.0472 | 0.377 | 2.70 | 41.8 | 8.09 | 12.6 | yes |
| Plateau | 28.80 | 7 | 1.0865 | 1.0830 | -0.0035 | -0.003 | 0.0216 | 0.228 | 2.67 | 41.8 | 8.09 | 12.6 | yes |
| Plateau | 28.80 | 8 | 1.1218 | 1.0880 | -0.0338 | -0.031 | 0.0328 | 0.331 | 2.67 | 41.8 | 8.09 | 12.6 | no |
| Plateau | 28.80 | 9 | 1.0859 | 1.0862 | 0.0003 | 0.000 | 0.0226 | 0.251 | 2.68 | 41.8 | 8.09 | 12.6 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 8/9 | 1.0906 | 0.0121 | 1.864 | 0.00486 | 0.00388 | ± 0.00008 | 7 | 0.49 % | 0.9913 | 0.00385 | 10 |

## Anchor 28.8 km/h
ΔM -0.0015 Nm · ΔCrr -0.00001 · 0.003 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 835 | 1.857 | 1.0000 |
| 846 | 1.876 | 0.9901 |
| 857 | 1.854 | 1.0017 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1535 | 0.0028 | 0.1476 | 0.0013 | 0.012 |

## Warnings
- W12 Idle loss from one speed (28.8 km/h): 0.1535 Nm, valid only there
- W03 Point 28.8 km/h #8 invalid: net dv/dt -0.031 km/h/s

## Raw data
/vmrr/schwalbe-pro-one-sr-28-406-2026-12-08-1219/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
