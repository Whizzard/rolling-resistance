# Measurement run vittoria-veloce-44-406-2026-12-12-1618

Tire: Vittoria Veloce · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 3.03 bar · after warm-up: 3.06 bar · Wheel load: 34.4 kg (337.3 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.400 kg, weighed  
AirSpy temperature start: 14.0 °C · end: 14.0 °C · after warm-up: 14.0 °C · start 2026-12-12 16:18 · end 2026-12-12 16:28 · duration 9 min · firmware 2026-12-12 11:02:13 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series vittoria-veloce-44-406-2026-12-12-1527: pressure 6 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: let out by the valve servo at 15.0 km/h, nominal 3.00 bar, wheel not lifted, air volume 2.15 l, valve 9.844 cm³ per turn. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/vittoria-veloce-44-406-2026-12-12-1527/raw_vittoria-veloce-44-406-2026-12-12-1527.csv (sd)
Online: https://vmrr.de/logs/vittoria-veloce-44-406-2026-12-12-1618  

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit a63f4045, built 2026-12-12 11:02:13 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.565 kg·m² (learned in 124 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.0 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 42.0 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 20.8 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-14203 · 8.08 bar · 15.0 °C · battery 27 % |
| Zeroing, wheel lifted | ok | tare 266431 counts · peak-to-peak 3073 counts (0.0133 N) · noise σ = 0.0033 N on F_roll (765 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.04 (limit 0.95), cell up to 87 % FS |
| Zero point after the run | DRIFT (W14) | -0.673 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.565 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 266431 counts | step 4 of this run |
| A0 / B0 | 0.02799 Nm / 0.0002219 | pre-run of this run, before 0.01089 / 0.0002241 |
| A1 / B1 / J_wheel | 0.01877 / 0.00004757 / 0.0708 kg·m² | pre-run of this run (wheel spin-down), J ESTIMATED (WHEEL_J_FACTOR) |
| A1 / B1 before | 0.01901 / 0.00004842 | Vittoria Veloce · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 7.81 bar, run vittoria-veloce-44-406-2026-12-12-1344, same wheel |
| Wheel circumference | 1.5329 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0350 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0430 | 0.0419 | -0.0011 | 0.0144 |
| 15.0 | 0.0357 | 0.0345 | -0.0012 | 0.0220 |
| 28.8 | 0.0916 | 0.0841 | -0.0076 | 0.0155 |
| 28.8 | 0.1009 | 0.0905 | -0.0105 | 0.0234 |
| 40.0 | 0.1601 | 0.1500 | -0.0101 | 0.0096 |
| 40.0 | 0.1587 | 0.1475 | -0.0112 | 0.0127 |
| 65.0 | 0.3557 | 0.3671 | 0.0114 | 0.0225 |
| 65.0 | 0.3590 | 0.3548 | -0.0042 | 0.0196 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 0.5 | 0.7704 | 13.2 | 0.00489 | 3.06 | 14.0 |
| 1.0 | 0.7591 | 13.0 | 0.00482 | 3.06 | 14.0 |
| 1.5 | 0.7524 | 12.9 | 0.00478 | 3.06 | 14.0 |
| 2.0 | 0.7494 | 12.8 | 0.00476 | 3.06 | 14.0 |

Ended after 2.0 min: settled (last 4 values of M, every 30 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.80 | 1 | 0.9757 | 0.9780 | 0.0023 | 0.002 | 0.0316 | 0.295 | 2.52 | 41.9 | 3.06 | 14.0 | yes |
| Reference before | 28.81 | 2 | 0.9699 | 0.9691 | -0.0008 | -0.001 | 0.0259 | 0.235 | 2.51 | 41.9 | 3.06 | 14.0 | yes |
| Reference before | 28.79 | 3 | 0.9749 | 0.9732 | -0.0017 | -0.002 | 0.0248 | 0.235 | 2.52 | 41.9 | 3.06 | 14.0 | yes |
| Plateau | 15.00 | 1 | 0.7801 | 0.7783 | -0.0017 | -0.002 | 0.0167 | 0.407 | 2.05 | 41.9 | 3.06 | 14.0 | yes |
| Plateau | 15.00 | 2 | 0.7805 | 0.7813 | 0.0008 | 0.001 | 0.0214 | 0.474 | 2.05 | 41.9 | 3.06 | 14.0 | yes |
| Plateau | 14.99 | 3 | 0.7820 | 0.7823 | 0.0003 | 0.000 | 0.0102 | 0.431 | 2.05 | 41.9 | 3.06 | 14.0 | yes |
| Plateau | 28.80 | 1 | 0.9805 | 0.9753 | -0.0052 | -0.005 | 0.0181 | 0.200 | 2.52 | 41.9 | 3.06 | 14.0 | yes |
| Plateau | 28.79 | 2 | 0.9787 | 0.9751 | -0.0036 | -0.003 | 0.0150 | 0.211 | 2.52 | 41.9 | 3.06 | 14.0 | yes |
| Plateau | 28.79 | 3 | 0.9770 | 0.9811 | 0.0041 | 0.004 | 0.0284 | 0.245 | 2.53 | 41.9 | 3.06 | 14.0 | yes |
| Plateau | 40.01 | 1 | 1.1429 | 1.1376 | -0.0052 | -0.005 | 0.0115 | 0.358 | 2.89 | 41.8 | 3.08 | 14.1 | yes |
| Plateau | 40.00 | 2 | 1.1418 | 1.1399 | -0.0019 | -0.002 | 0.0123 | 0.354 | 2.90 | 41.8 | 3.08 | 14.1 | yes |
| Plateau | 40.00 | 3 | 1.1430 | 1.1422 | -0.0008 | -0.001 | 0.0119 | 0.350 | 2.91 | 41.8 | 3.08 | 14.1 | yes |
| Plateau | 65.12 | 1 | 1.5766 | 1.5587 | -0.0179 | -0.018 | 0.0149 | 0.561 | 3.83 | 41.7 | 3.10 | 14.0 | yes |
| Plateau | 65.09 | 2 | 1.5782 | 1.5603 | -0.0180 | -0.018 | 0.0125 | 0.637 | 3.83 | 41.7 | 3.10 | 14.0 | yes |
| Plateau | 65.06 | 3 | 1.5769 | 1.5530 | -0.0239 | -0.024 | 0.0098 | 0.600 | 3.81 | 41.7 | 3.10 | 14.0 | no |
| Reference between | 28.81 | 1 | 0.9667 | 0.9648 | -0.0018 | -0.002 | 0.0228 | 0.264 | 2.49 | 41.9 | 3.08 | 14.1 | yes |
| Reference between | 28.81 | 2 | 0.9700 | 0.9712 | 0.0012 | 0.001 | 0.0207 | 0.225 | 2.52 | 41.9 | 3.08 | 14.1 | yes |
| Reference between | 28.80 | 3 | 0.9659 | 0.9640 | -0.0019 | -0.002 | 0.0182 | 0.243 | 2.49 | 41.9 | 3.08 | 14.1 | yes |
| Reference after | 28.80 | 1 | 0.9467 | 0.9463 | -0.0004 | -0.000 | 0.0224 | 0.275 | 2.46 | 41.9 | 3.10 | 14.0 | yes |
| Reference after | 28.80 | 2 | 0.9532 | 0.9548 | 0.0016 | 0.002 | 0.0216 | 0.258 | 2.48 | 41.9 | 3.10 | 14.0 | yes |
| Reference after | 28.80 | 3 | 0.9524 | 0.9504 | -0.0020 | -0.002 | 0.0247 | 0.230 | 2.47 | 41.9 | 3.10 | 14.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.7808 | 0.0010 | 1.441 | 0.00496 | 0.00427 | ± 0.00019 | 7 | 0.10 % | 0.9966 | 0.00426 | 248 |
| 28.8 | 3/3 | 0.9787 | 0.0017 | 1.610 | 0.00621 | 0.00477 | ± 0.00021 | 7 | 0.09 % | 0.9929 | 0.00474 | 225 |
| 40.0 | 3/3 | 1.1425 | 0.0006 | 1.636 | 0.00725 | 0.00485 | ± 0.00021 | 7 | 0.09 % | 1.0018 | 0.00486 | 219 |
| 65.0 | 2/3 | 1.5774 | 0.0011 | 1.457 | 0.01001 | 0.00432 | ± 0.00020 | 7 | 0.12 % | 1.0220 | 0.00441 | 274 |

## Anchor 28.8 km/h
ΔM -0.0227 Nm · ΔCrr -0.00014 · 0.049 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 142 | 1.599 | 1.0000 |
| 231 | 1.610 | 0.9929 |
| 299 | 1.586 | 1.0081 |
| 385 | 1.550 | 1.0314 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0393 | 0.0073 | 0.0336 | 0.0003 | 0.012 |
| 28.8 | 0.0963 | 0.0093 | 0.0857 | 0.0010 | 0.023 |
| 40.0 | 0.1594 | 0.0013 | 0.1470 | 0.0017 | 0.026 |
| 65.0 | 0.3573 | 0.0033 | 0.3416 | 0.0004 | 0.034 |

## Warnings
- W03 Point 65.1 km/h #3 invalid: net dv/dt -0.024 km/h/s
- W04 Anchor drift 0.049 N on F_roll between reference point before and after the plateaus
- W14 Zero point shifted by -0.673 N on F_roll after the run: drift of cell, cable or preload

## Raw data
/vmrr/vittoria-veloce-44-406-2026-12-12-1618/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
