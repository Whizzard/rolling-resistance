# Measurement run vittoria-veloce-44-406-2026-12-12-1611

Tire: Vittoria Veloce · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 4.00 bar · after warm-up: 4.02 bar · Wheel load: 34.4 kg (337.3 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.400 kg, weighed  
AirSpy temperature start: 14.0 °C · end: 14.0 °C · after warm-up: 14.0 °C · start 2026-12-12 16:11 · end 2026-12-12 16:18 · duration 7 min · firmware 2026-12-12 11:02:13 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series vittoria-veloce-44-406-2026-12-12-1527: pressure 5 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: let out by the valve servo at 15.0 km/h, nominal 4.00 bar, wheel not lifted, air volume 2.15 l, valve 9.134 cm³ per turn. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/vittoria-veloce-44-406-2026-12-12-1527/raw_vittoria-veloce-44-406-2026-12-12-1527.csv (sd)
Online: https://vmrr.de/logs/vittoria-veloce-44-406-2026-12-12-1611  

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit a63f4045, built 2026-12-12 11:02:13 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.565 kg·m² (learned in 124 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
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
| Load cell | ok | responding · 20.8 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-14203 · 8.08 bar · 15.0 °C · battery 27 % |
| Zeroing, wheel lifted | ok | tare 266431 counts · peak-to-peak 3073 counts (0.0133 N) · noise σ = 0.0033 N on F_roll (765 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.07 (limit 0.95), cell up to 86 % FS |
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
| 0.5 | 0.6745 | 11.6 | 0.00428 | 4.02 | 14.0 |
| 1.0 | 0.6658 | 11.4 | 0.00423 | 4.02 | 14.0 |
| 1.5 | 0.6629 | 11.4 | 0.00421 | 4.02 | 14.0 |
| 2.0 | 0.6589 | 11.3 | 0.00418 | 4.02 | 14.0 |

Ended after 2.0 min: settled (last 4 values of M, every 30 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.80 | 1 | 0.8792 | 0.8785 | -0.0007 | -0.001 | 0.0144 | 0.242 | 2.30 | 41.9 | 4.02 | 14.0 | yes |
| Reference before | 28.79 | 2 | 0.8831 | 0.8840 | 0.0008 | 0.001 | 0.0193 | 0.251 | 2.32 | 41.9 | 4.02 | 14.0 | yes |
| Reference before | 28.80 | 3 | 0.8865 | 0.8856 | -0.0008 | -0.001 | 0.0243 | 0.251 | 2.32 | 41.9 | 4.02 | 14.0 | yes |
| Plateau | 15.01 | 1 | 0.6964 | 0.6952 | -0.0012 | -0.001 | 0.0108 | 0.344 | 1.85 | 41.9 | 4.03 | 14.0 | yes |
| Plateau | 15.00 | 2 | 0.7004 | 0.7004 | 0.0001 | 0.000 | 0.0114 | 0.390 | 1.87 | 41.9 | 4.03 | 14.0 | yes |
| Plateau | 15.00 | 3 | 0.7002 | 0.6994 | -0.0009 | -0.001 | 0.0099 | 0.370 | 1.86 | 41.9 | 4.05 | 14.0 | yes |
| Plateau | 28.80 | 1 | 0.8852 | 0.8920 | 0.0068 | 0.006 | 0.0226 | 0.223 | 2.34 | 41.9 | 4.05 | 14.0 | yes |
| Plateau | 28.81 | 2 | 0.8897 | 0.8915 | 0.0017 | 0.002 | 0.0229 | 0.218 | 2.34 | 41.9 | 4.05 | 14.0 | yes |
| Plateau | 28.80 | 3 | 0.8813 | 0.8766 | -0.0047 | -0.004 | 0.0238 | 0.214 | 2.31 | 41.9 | 4.05 | 14.0 | yes |
| Plateau | 39.99 | 1 | 1.0433 | 1.0424 | -0.0009 | -0.001 | 0.0074 | 0.255 | 2.68 | 41.8 | 4.05 | 14.0 | yes |
| Plateau | 40.00 | 2 | 1.0410 | 1.0379 | -0.0032 | -0.003 | 0.0161 | 0.256 | 2.67 | 41.8 | 4.05 | 14.0 | yes |
| Plateau | 40.00 | 3 | 1.0414 | 1.0461 | 0.0047 | 0.004 | 0.0112 | 0.323 | 2.69 | 41.8 | 4.05 | 14.0 | yes |
| Plateau | 65.12 | 1 | 1.4564 | 1.4466 | -0.0098 | -0.010 | 0.0300 | 0.502 | 3.59 | 41.7 | 4.02 | 14.0 | yes |
| Plateau | 65.10 | 2 | 1.4572 | 1.4427 | -0.0145 | -0.014 | 0.0194 | 0.706 | 3.56 | 41.7 | 4.05 | 14.0 | yes |
| Plateau | 65.06 | 3 | 1.4585 | 1.4375 | -0.0209 | -0.021 | 0.0104 | 0.526 | 3.54 | 41.7 | 4.05 | 14.0 | no |
| Reference between | 28.80 | 1 | 0.8751 | 0.8687 | -0.0063 | -0.006 | 0.0195 | 0.222 | 2.28 | 41.9 | 4.05 | 14.0 | yes |
| Reference between | 28.80 | 2 | 0.8791 | 0.8810 | 0.0019 | 0.002 | 0.0200 | 0.213 | 2.31 | 41.9 | 4.05 | 14.0 | yes |
| Reference between | 28.80 | 3 | 0.8818 | 0.8821 | 0.0003 | 0.000 | 0.0245 | 0.269 | 2.31 | 41.9 | 4.05 | 14.0 | yes |
| Reference after | 28.81 | 1 | 0.8653 | 0.8607 | -0.0046 | -0.005 | 0.0231 | 0.199 | 2.26 | 41.9 | 4.05 | 14.0 | yes |
| Reference after | 28.79 | 2 | 0.8666 | 0.8628 | -0.0038 | -0.004 | 0.0220 | 0.255 | 2.27 | 41.9 | 4.05 | 14.0 | yes |
| Reference after | 28.80 | 3 | 0.8626 | 0.8655 | 0.0030 | 0.003 | 0.0218 | 0.231 | 2.28 | 41.9 | 4.05 | 14.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.6990 | 0.0022 | 1.265 | 0.00444 | 0.00375 | ± 0.00018 | 7 | 0.26 % | 0.9983 | 0.00374 | 289 |
| 28.8 | 3/3 | 0.8854 | 0.0042 | 1.410 | 0.00562 | 0.00418 | ± 0.00019 | 7 | 0.23 % | 0.9963 | 0.00416 | 255 |
| 40.0 | 3/3 | 1.0419 | 0.0012 | 1.421 | 0.00661 | 0.00421 | ± 0.00019 | 7 | 0.23 % | 1.0019 | 0.00422 | 252 |
| 65.0 | 2/3 | 1.4568 | 0.0004 | 1.198 | 0.00925 | 0.00355 | ± 0.00018 | 7 | 0.33 % | 1.0196 | 0.00362 | 337 |

## Anchor 28.8 km/h
ΔM -0.0181 Nm · ΔCrr -0.00011 · 0.039 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 142 | 1.405 | 1.0000 |
| 226 | 1.410 | 0.9963 |
| 289 | 1.396 | 1.0066 |
| 370 | 1.366 | 1.0284 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0393 | 0.0073 | 0.0336 | 0.0003 | 0.012 |
| 28.8 | 0.0963 | 0.0093 | 0.0857 | 0.0010 | 0.023 |
| 40.0 | 0.1594 | 0.0013 | 0.1470 | 0.0017 | 0.026 |
| 65.0 | 0.3573 | 0.0033 | 0.3416 | 0.0004 | 0.034 |

## Warnings
- W03 Point 65.1 km/h #3 invalid: net dv/dt -0.021 km/h/s
- W04 Anchor drift 0.039 N on F_roll between reference point before and after the plateaus
- W14 Zero point shifted by -0.673 N on F_roll over the rest of the series

## Raw data
/vmrr/vittoria-veloce-44-406-2026-12-12-1611/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
