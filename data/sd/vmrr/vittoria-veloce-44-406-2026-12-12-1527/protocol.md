# Measurement run vittoria-veloce-44-406-2026-12-12-1527

Tire: Vittoria Veloce · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 8.08 bar · after warm-up: 8.04 bar · Wheel load: 34.4 kg (337.3 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.400 kg, weighed  
AirSpy temperature start: 15.0 °C · end: 14.0 °C · after warm-up: 14.0 °C · start 2026-12-12 15:27 · end 2026-12-12 15:47 · duration 20 min · firmware 2026-12-12 11:02:13 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series vittoria-veloce-44-406-2026-12-12-1527: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: set by hand. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/vittoria-veloce-44-406-2026-12-12-1527/raw_vittoria-veloce-44-406-2026-12-12-1527.csv (sd)
Online: https://vmrr.de/logs/vittoria-veloce-44-406-2026-12-12-1527  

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
| 1.0 | 0.5378 | 9.2 | 0.00341 | 8.04 | 15.0 |
| 2.0 | 0.5184 | 8.9 | 0.00329 | 8.04 | 15.0 |
| 3.0 | 0.5154 | 8.8 | 0.00327 | 8.04 | 14.6 |
| 4.0 | 0.5140 | 8.8 | 0.00326 | 8.04 | 14.2 |
| 5.0 | 0.5130 | 8.8 | 0.00326 | 8.04 | 14.1 |
| 6.0 | 0.5117 | 8.8 | 0.00325 | 8.04 | 14.0 |
| 7.0 | 0.5111 | 8.8 | 0.00324 | 8.04 | 14.0 |
| 8.0 | 0.5104 | 8.7 | 0.00324 | 8.04 | 14.0 |
| 9.0 | 0.5101 | 8.7 | 0.00324 | 8.04 | 14.0 |
| 10.0 | 0.5092 | 8.7 | 0.00323 | 8.04 | 14.0 |

Change in the last 5.0 min: -0.8 %

Ended after 10.0 min: settled (last 5 values of M, every 60 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.82 | 1 | 0.7259 | 0.7205 | -0.0054 | -0.004 | 0.0260 | 0.400 | 1.97 | 41.7 | 8.04 | 14.0 | yes |
| Reference before | 28.79 | 2 | 0.7187 | 0.7145 | -0.0042 | -0.003 | 0.0261 | 0.381 | 1.96 | 41.7 | 8.04 | 14.0 | yes |
| Reference before | 28.80 | 3 | 0.7392 | 0.7458 | 0.0066 | 0.006 | 0.0527 | 0.557 | 2.03 | 41.7 | 8.04 | 14.1 | yes |
| Plateau | 15.01 | 1 | 0.5414 | 0.5395 | -0.0019 | -0.002 | 0.0193 | 0.398 | 1.51 | 41.8 | 8.03 | 14.0 | yes |
| Plateau | 15.00 | 2 | 0.5421 | 0.5426 | 0.0004 | 0.000 | 0.0125 | 0.467 | 1.51 | 41.8 | 8.04 | 14.0 | yes |
| Plateau | 15.00 | 3 | 0.5465 | 0.5443 | -0.0021 | -0.002 | 0.0166 | 0.375 | 1.52 | 41.8 | 8.04 | 14.1 | yes |
| Plateau | 28.79 | 1 | 0.7410 | 0.7276 | -0.0134 | -0.011 | 0.0253 | 0.389 | 1.99 | 41.7 | 8.04 | 14.0 | yes |
| Plateau | 28.80 | 2 | 0.7209 | 0.7310 | 0.0101 | 0.009 | 0.0323 | 0.451 | 1.99 | 41.7 | 8.04 | 14.0 | yes |
| Plateau | 28.80 | 3 | 0.7265 | 0.7283 | 0.0017 | 0.001 | 0.0226 | 0.401 | 1.99 | 41.7 | 8.04 | 14.0 | yes |
| Plateau | 40.05 | 1 | 0.8404 | 0.8144 | -0.0261 | -0.022 | 0.0079 | 0.250 | 2.17 | 41.7 | 8.03 | 14.0 | no |
| Plateau | 40.01 | 2 | 0.8397 | 0.8304 | -0.0093 | -0.008 | 0.0114 | 0.314 | 2.20 | 41.7 | 8.03 | 14.0 | yes |
| Plateau | 40.00 | 3 | 0.8391 | 0.8371 | -0.0020 | -0.002 | 0.0167 | 0.330 | 2.21 | 41.7 | 8.04 | 14.0 | yes |
| Plateau | 65.00 | 1 | 1.2379 | 1.2390 | 0.0012 | 0.001 | 0.0191 | 0.631 | 3.12 | 41.7 | 8.04 | 14.0 | yes |
| Plateau | 65.00 | 2 | 1.2360 | 1.2366 | 0.0005 | 0.000 | 0.0242 | 0.770 | 3.12 | 41.7 | 8.04 | 14.0 | yes |
| Plateau | 65.00 | 3 | 1.2356 | 1.2349 | -0.0007 | -0.001 | 0.0099 | 0.697 | 3.10 | 41.7 | 8.04 | 14.0 | yes |
| Reference between | 28.79 | 1 | 0.7368 | 0.7257 | -0.0111 | -0.010 | 0.0342 | 0.480 | 1.98 | 41.7 | 8.04 | 14.0 | yes |
| Reference between | 28.81 | 2 | 0.7208 | 0.7321 | 0.0114 | 0.010 | 0.0302 | 0.467 | 2.00 | 41.7 | 8.03 | 14.0 | yes |
| Reference between | 28.80 | 3 | 0.7338 | 0.7234 | -0.0104 | -0.009 | 0.0232 | 0.422 | 1.97 | 41.7 | 8.04 | 14.0 | yes |
| Reference after | 28.80 | 1 | 0.7146 | 0.7273 | 0.0127 | 0.012 | 0.0320 | 0.395 | 1.97 | 41.8 | 8.04 | 14.0 | yes |
| Reference after | 28.78 | 2 | 0.7234 | 0.7116 | -0.0118 | -0.011 | 0.0252 | 0.395 | 1.94 | 41.8 | 8.04 | 14.0 | yes |
| Reference after | 28.80 | 3 | 0.7305 | 0.7442 | 0.0137 | 0.013 | 0.0347 | 0.474 | 2.02 | 41.8 | 8.04 | 14.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.5433 | 0.0027 | 0.932 | 0.00345 | 0.00276 | ± 0.00015 | 7 | 0.77 % | 0.9986 | 0.00276 | 467 |
| 28.8 | 3/3 | 0.7295 | 0.0104 | 1.076 | 0.00463 | 0.00319 | ± 0.00016 | 7 | 0.66 % | 0.9968 | 0.00318 | 368 |
| 40.0 | 2/3 | 0.8394 | 0.0004 | 0.987 | 0.00533 | 0.00293 | ± 0.00015 | 7 | 0.89 % | 0.9957 | 0.00291 | 421 |
| 65.0 | 3/3 | 1.2365 | 0.0012 | 0.733 | 0.00785 | 0.00217 | ± 0.00013 | 7 | 0.97 % | 1.0048 | 0.00218 | 748 |

## Anchor 28.8 km/h
ΔM -0.0051 Nm · ΔCrr -0.00003 · 0.011 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 886 | 1.073 | 1.0000 |
| 970 | 1.076 | 0.9968 |
| 1028 | 1.078 | 0.9948 |
| 1121 | 1.062 | 1.0101 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0393 | 0.0073 | 0.0336 | 0.0003 | 0.012 |
| 28.8 | 0.0963 | 0.0093 | 0.0857 | 0.0010 | 0.023 |
| 40.0 | 0.1594 | 0.0013 | 0.1470 | 0.0017 | 0.026 |
| 65.0 | 0.3573 | 0.0033 | 0.3416 | 0.0004 | 0.034 |

## Warnings
- W03 Point 40.1 km/h #1 invalid: net dv/dt -0.022 km/h/s
- W14 Zero point shifted by -0.673 N on F_roll over the rest of the series

## Raw data
/vmrr/vittoria-veloce-44-406-2026-12-12-1527/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
