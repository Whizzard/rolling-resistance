# Measurement run schwalbe-sx-r-42-406-2026-11-30-1135

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1435 g · J_wheel 0.0400 kg·m² (bifilar) · Pressure cold: 6.14 bar · after warm-up: 6.12 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 13.0 °C · after warm-up: 13.0 °C · start 2026-11-30 11:35 · end 2026-11-30 11:50 · duration 15 min · firmware Nov 30 2026 11:33:02 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Retest after fixing drum with different pressure
Raw data: /vmrr/schwalbe-sx-r-42-406-2026-11-30-1135/raw_schwalbe-sx-r-42-406-2026-11-30-1135.csv (sd)
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-11-30-1135  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 9dcf1608-dirty, built Nov 30 2026 11:33:02 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.820 kg·m² (measured from the ramps; calculated 1.940) |
| Drum marks | 8 per revolution, 9 seen, revolution from intermediate magnet, echo filter 35 % |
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
| Load cell | ok | responding · 1.5 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 0 s ago |
| Wheel Hall | ok | pulse 0 s ago |
| AirSpy | ok | AIRSPY-14203 · 6.14 bar · 13.0 °C · battery 18 % |
| Zeroing, wheel lifted | ok | tare 332983 counts · peak-to-peak 8393 counts (0.0374 N) · noise σ = 0.0126 N on F_roll (2830 counts) |
| Zero point after the run | ok | 0.019 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 332983 counts | step 4 of this run |
| A0 / B0 | 0.11593 Nm / 0.0000000 | pre-run of this run, before 0.03885 / 0.0002493 |
| A1 / B1 / J_wheel | 0.00958 / 0.00002107 / 0.0400 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.00966 / 0.00002163 | Schwalbe SX-R · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 4.08 bar, run 2026-11-30-1101, same wheel |
| Wheel circumference | 1.5293 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.8 | 0.1175 | 0.1249 | 0.0074 | 0.0118 |
| 28.9 | 0.1143 | 0.1235 | 0.0092 | 0.0118 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.8433 | 14.9 | 0.00382 | 6.12 | 13.1 |
| 2 | 0.8778 | 15.6 | 0.00397 | 6.12 | 13.0 |
| 3 | 0.8721 | 15.5 | 0.00395 | 6.12 | 13.0 |
| 4 | 0.8712 | 15.4 | 0.00394 | 6.12 | 13.0 |
| 5 | 0.8693 | 15.4 | 0.00394 | 6.12 | 13.0 |
| 6 | 0.8677 | 15.4 | 0.00393 | 6.12 | 13.0 |
| 7 | 0.8667 | 15.4 | 0.00392 | 6.12 | 13.0 |
| 8 | 0.8661 | 15.3 | 0.00392 | 6.12 | 13.0 |
| 9 | 0.8647 | 15.3 | 0.00391 | 6.12 | 13.0 |
| 10 | 0.8653 | 15.3 | 0.00392 | 6.12 | 13.0 |

Change in the last 5 min: -0.5 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.86 | 1 | 1.0436 | 1.0427 | -0.0009 | -0.001 | 0.0151 | 0.326 | 2.64 | 41.9 | 6.12 | 13.0 | yes |
| Reference before | 28.87 | 2 | 1.0398 | 1.0414 | 0.0016 | 0.001 | 0.0071 | 0.353 | 2.64 | 41.8 | 6.12 | 13.0 | yes |
| Reference before | 28.87 | 3 | 1.0387 | 1.0434 | 0.0047 | 0.004 | 0.0112 | 0.338 | 2.64 | 41.8 | 6.12 | 13.0 | yes |
| Plateau | 28.86 | 1 | 1.0422 | 1.0438 | 0.0016 | 0.001 | 0.0113 | 0.328 | 2.64 | 41.8 | 6.12 | 13.0 | yes |
| Plateau | 28.87 | 2 | 1.0409 | 1.0414 | 0.0005 | 0.000 | 0.0108 | 0.339 | 2.64 | 41.8 | 6.12 | 13.0 | yes |
| Plateau | 28.87 | 3 | 1.0375 | 1.0385 | 0.0010 | 0.001 | 0.0079 | 0.277 | 2.63 | 41.8 | 6.12 | 13.0 | yes |
| Reference after | 28.86 | 1 | 1.0457 | 1.0390 | -0.0067 | -0.006 | 0.0114 | 0.291 | 2.63 | 41.8 | 6.12 | 13.0 | yes |
| Reference after | 28.86 | 2 | 1.0412 | 1.0453 | 0.0041 | 0.003 | 0.0068 | 0.316 | 2.65 | 41.8 | 6.12 | 13.0 | yes |
| Reference after | 28.87 | 3 | 1.0393 | 1.0395 | 0.0002 | 0.000 | 0.0062 | 0.287 | 2.63 | 41.8 | 6.12 | 13.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 3/3 | 1.0402 | 0.0024 | 1.910 | 0.00471 | 0.00391 | ± 0.00008 | 2 | 0.16 % | 1.0006 | 0.00391 | 10 |

## Anchor 28.8 km/h
ΔM 0.0014 Nm · ΔCrr 0.00001 · 0.003 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 786 | 1.911 | 1.0000 |
| 812 | 1.910 | 1.0006 |
| 837 | 1.914 | 0.9984 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1159 | 0.0032 | 0.1082 | 0.0018 | 0.017 |

## Warnings
- W26 Firmware 9dcf1608-dirty not committed: source of this run not reproducible
- W12 Idle loss from one speed (28.9 km/h): 0.1159 Nm, valid only there

## Raw data
/vmrr/schwalbe-sx-r-42-406-2026-11-30-1135/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
