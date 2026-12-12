# Measurement run vittoria-veloce-44-406-2026-12-12-1430

Tire: Vittoria Veloce · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 5.96 bar · after warm-up: 6.01 bar · Wheel load: 34.4 kg (337.3 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.400 kg, weighed  
AirSpy temperature start: 14.0 °C · end: 14.0 °C · after warm-up: 14.0 °C · start 2026-12-12 14:30 · end 2026-12-12 15:24 · duration 54 min · firmware 2026-12-12 11:02:13 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series vittoria-veloce-44-406-2026-12-12-1430: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: set by hand. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/vittoria-veloce-44-406-2026-12-12-1430/raw_vittoria-veloce-44-406-2026-12-12-1430.csv (sd)
Online: https://vmrr.de/logs/vittoria-veloce-44-406-2026-12-12-1430  

**ABORTED: aborted by operator**

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit a63f4045, built 2026-12-12 11:02:13 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.582 kg·m² (learned in 95 run-ups, drum and motor rotor) |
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
| Load cell | ok | responding · 20.6 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-14203 · 5.96 bar · 14.0 °C · battery 26 % |
| Zeroing, wheel lifted | ok | tare 249469 counts · peak-to-peak 2081 counts (0.0090 N) · noise σ = 0.0026 N on F_roll (605 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.09 (limit 0.95), cell up to 86 % FS |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.582 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 249469 counts | step 4 of this run |
| A0 / B0 | 0.01089 Nm / 0.0002241 | adopted (W02), before 0.01089 / 0.0002241 |
| A1 / B1 / J_wheel | 0.01901 / 0.00004842 / 0.0734 kg·m² | stored, same wheel (Vittoria Veloce · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 7.81 bar, run vittoria-veloce-44-406-2026-12-12-1344), J ESTIMATED (WHEEL_J_FACTOR) |
| Wheel circumference | 1.5602 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0350 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1.0 | 0.6311 | 10.8 | 0.00401 | 5.96 | 14.0 |
| 2.0 | 0.6107 | 10.5 | 0.00388 | 5.96 | 14.0 |
| 3.0 | 0.6056 | 10.4 | 0.00384 | 5.96 | 14.0 |
| 4.0 | 0.6038 | 10.3 | 0.00383 | 5.96 | 14.0 |
| 5.0 | 0.6016 | 10.3 | 0.00382 | 5.96 | 14.0 |
| 6.0 | 0.6006 | 10.3 | 0.00381 | 5.96 | 14.0 |
| 7.0 | 0.5992 | 10.3 | 0.00380 | 5.94 | 14.0 |
| 8.0 | 0.5990 | 10.3 | 0.00380 | 5.94 | 14.0 |
| 9.0 | 0.5991 | 10.3 | 0.00380 | 5.94 | 14.0 |
| 10.0 | 0.5993 | 10.3 | 0.00380 | 6.01 | 14.0 |

Change in the last 5.0 min: -0.4 %

Ended after 10.0 min: settled (last 5 values of M, every 60 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.81 | 1 | 0.8070 | 0.8088 | 0.0018 | 0.002 | 0.0226 | 0.246 | 2.08 | 41.9 | 5.94 | 14.0 | yes |
| Reference before | 28.81 | 2 | 0.8159 | 0.8018 | -0.0141 | -0.013 | 0.0310 | 0.273 | 2.08 | 41.9 | 5.94 | 14.0 | yes |
| Reference before | 28.80 | 3 | 0.8055 | 0.8072 | 0.0017 | 0.002 | 0.0256 | 0.263 | 2.09 | 41.9 | 5.94 | 14.0 | yes |
| Plateau | 15.01 | 1 | 0.6334 | 0.6332 | -0.0002 | -0.000 | 0.0253 | 0.392 | 1.65 | 41.9 | 5.92 | 14.0 | yes |
| Plateau | 15.00 | 2 | 0.6328 | 0.6353 | 0.0025 | 0.002 | 0.0106 | 0.417 | 1.65 | 41.9 | 5.92 | 14.0 | yes |
| Plateau | 15.00 | 3 | 0.6363 | 0.6369 | 0.0006 | 0.001 | 0.0210 | 0.408 | 1.66 | 41.9 | 5.92 | 14.0 | yes |
| Plateau | 28.80 | 1 | 0.8147 | 0.8251 | 0.0104 | 0.009 | 0.0199 | 0.259 | 2.12 | 41.9 | 5.92 | 14.0 | yes |
| Plateau | 28.81 | 2 | 0.8026 | 0.8056 | 0.0030 | 0.003 | 0.0286 | 0.239 | 2.09 | 41.9 | 5.92 | 14.0 | yes |
| Plateau | 28.80 | 3 | 0.8050 | 0.8076 | 0.0026 | 0.002 | 0.0306 | 0.288 | 2.08 | 41.9 | 5.92 | 14.0 | yes |
| Plateau | 39.99 | 1 | 0.9675 | 0.9660 | -0.0015 | -0.001 | 0.0152 | 0.305 | 2.43 | 41.9 | 5.67 | 14.0 | yes |
| Plateau | 40.00 | 2 | 0.9634 | 0.9681 | 0.0047 | 0.004 | 0.0088 | 0.284 | 2.44 | 41.9 | 5.64 | 14.0 | yes |
| Plateau | 39.99 | 3 | 0.9677 | 0.9636 | -0.0041 | -0.004 | 0.0084 | 0.330 | 2.42 | 41.9 | 5.60 | 14.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.6342 | 0.0019 | 1.165 | 0.00403 | 0.00345 | ± 0.00018 | 6 | 0.44 % | 1.0015 | 0.00346 | 424 |
| 28.8 | 3/3 | 0.8074 | 0.0064 | 1.286 | 0.00513 | 0.00381 | ± 0.00019 | 6 | 0.40 % | 1.0034 | 0.00382 | 361 |
| 40.0 | 3/3 | 0.9662 | 0.0024 | 1.307 | 0.00613 | 0.00387 | ± 0.00019 | 6 | 0.39 % | 1.0034 | 0.00389 | 352 |
| 65.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % | — | — | — |

## Anchor 28.8 km/h
no valid comparison (reference before or after missing)

| t s | F_roll N | k |
|---|---|---|
| 691 | 1.290 | 1.0000 |
| 774 | 1.286 | 1.0034 |

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W23 Step 10 stopped: FAULT: tire pressure drop
- W06 Run aborted in step 10: aborted by operator

## Raw data
/vmrr/vittoria-veloce-44-406-2026-12-12-1430/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
