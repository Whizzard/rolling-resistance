# Measurement run vittoria-veloce-44-406-2026-12-12-1344

Tire: Vittoria Veloce · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 7.81 bar · after warm-up: 7.76 bar · Wheel load: 34.4 kg (337.3 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.400 kg, weighed  
AirSpy temperature start: 17.0 °C · end: 14.9 °C · after warm-up: 14.1 °C · start 2026-12-12 13:44 · end 2026-12-12 14:04 · duration 23 min · firmware 2026-12-12 11:02:13 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series vittoria-veloce-44-406-2026-12-12-1344: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: set by hand. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/vittoria-veloce-44-406-2026-12-12-1344/raw_vittoria-veloce-44-406-2026-12-12-1344.csv (sd)
Online: https://vmrr.de/logs/vittoria-veloce-44-406-2026-12-12-1344  

**ABORTED: aborted by operator**

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit a63f4045, built 2026-12-12 11:02:13 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.684 kg·m² (learned in 92 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.5 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 20.9 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-14203 · 7.81 bar · 17.0 °C · battery 29 % |
| Zeroing, wheel lifted | ok | tare 271590 counts · peak-to-peak 18644 counts (0.0804 N) · noise σ = 0.0212 N on F_roll (4923 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.04 (limit 0.95), cell up to 87 % FS |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.684 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 271590 counts | step 4 of this run |
| A0 / B0 | 0.01089 Nm / 0.0002241 | pre-run of this run, before 0.04804 / 0.0002211 |
| A1 / B1 / J_wheel | 0.01901 / 0.00004842 / 0.0737 kg·m² | pre-run of this run (wheel spin-down), J ESTIMATED (WHEEL_J_FACTOR) |
| Wheel circumference | 1.5636 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0350 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0293 | 0.0251 | -0.0042 | 0.0181 |
| 15.0 | 0.0239 | 0.0215 | -0.0023 | 0.0252 |
| 28.8 | 0.0746 | 0.0703 | -0.0043 | 0.0202 |
| 28.8 | 0.0764 | 0.0696 | -0.0067 | 0.0158 |
| 40.0 | 0.1405 | 0.1316 | -0.0089 | 0.0104 |
| 40.0 | 0.1452 | 0.1384 | -0.0068 | 0.0158 |
| 65.0 | 0.3443 | 0.3404 | -0.0039 | 0.0136 |
| 65.0 | 0.3446 | 0.3395 | -0.0051 | 0.0136 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1.0 | 0.5248 | 9.0 | 0.00333 | 7.76 | 15.1 |
| 2.0 | 0.5097 | 8.7 | 0.00324 | 7.76 | 15.0 |
| 3.0 | 0.5079 | 8.7 | 0.00322 | 7.76 | 15.0 |
| 4.0 | 0.5076 | 8.7 | 0.00322 | 7.78 | 15.0 |
| 5.0 | 0.5073 | 8.7 | 0.00322 | 7.71 | 15.0 |
| 6.0 | 0.5073 | 8.7 | 0.00322 | 7.76 | 15.0 |
| 7.0 | 0.5074 | 8.7 | 0.00322 | 7.76 | 14.8 |
| 8.0 | 0.5074 | 8.7 | 0.00322 | 7.76 | 14.3 |
| 9.0 | 0.5080 | 8.7 | 0.00322 | 7.76 | 14.1 |
| 10.0 | 0.5076 | 8.7 | 0.00322 | 7.76 | 14.1 |

Change in the last 5.0 min: 0.1 %

Ended after 10.0 min: settled (last 5 values of M, every 60 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.78 | 1 | 0.7122 | 0.7223 | 0.0101 | 0.009 | 0.0243 | 0.360 | 1.98 | 41.7 | 7.74 | 14.3 | yes |
| Reference before | 28.82 | 2 | 0.7153 | 0.7165 | 0.0012 | 0.001 | 0.0207 | 0.432 | 1.99 | 41.7 | 7.71 | 14.4 | yes |
| Reference before | 28.80 | 3 | 0.7185 | 0.7094 | -0.0091 | -0.008 | 0.0212 | 0.350 | 1.96 | 41.7 | 7.71 | 14.4 | yes |
| Plateau | 15.01 | 1 | 0.5308 | 0.5328 | 0.0020 | 0.002 | 0.0214 | 0.365 | 1.51 | 41.8 | 7.74 | 15.0 | yes |
| Plateau | 15.01 | 2 | 0.5340 | 0.5365 | 0.0025 | 0.002 | 0.0303 | 0.430 | 1.51 | 41.8 | 7.74 | 14.9 | yes |
| Plateau | 15.00 | 3 | 0.5319 | 0.5323 | 0.0004 | 0.000 | 0.0187 | 0.350 | 1.51 | 41.8 | 7.76 | 14.8 | yes |
| Plateau | 28.80 | 1 | 0.7238 | 0.7286 | 0.0048 | 0.004 | 0.0409 | 0.408 | 1.99 | 41.6 | 7.76 | 14.8 | yes |
| Plateau | 28.81 | 2 | 0.7237 | 0.7080 | -0.0157 | -0.014 | 0.0412 | 0.386 | 1.97 | 41.7 | 7.74 | 14.8 | yes |
| Plateau | 28.81 | 3 | 0.7225 | 0.7304 | 0.0078 | 0.007 | 0.0385 | 0.425 | 2.00 | 41.6 | 7.76 | 14.7 | yes |
| Plateau | 40.05 | 1 | 0.8294 | 0.8013 | -0.0281 | -0.024 | 0.0093 | 0.262 | 2.16 | 41.4 | 7.74 | 14.9 | no |
| Plateau | 40.01 | 2 | 0.8284 | 0.8174 | -0.0111 | -0.010 | 0.0067 | 0.303 | 2.20 | 41.4 | 7.74 | 14.8 | yes |
| Plateau | 39.99 | 3 | 0.8296 | 0.8229 | -0.0067 | -0.006 | 0.0107 | 0.287 | 2.21 | 41.4 | 7.74 | 14.8 | yes |
| Reference between | 28.79 | 1 | 0.7159 | 0.7025 | -0.0133 | -0.012 | 0.0204 | 0.410 | 1.94 | 41.5 | 7.74 | 14.6 | yes |
| Reference between | 28.81 | 2 | 0.7125 | 0.7325 | 0.0200 | 0.017 | 0.0296 | 0.425 | 2.01 | 41.5 | 7.76 | 14.5 | yes |
| Reference between | 28.81 | 3 | 0.7018 | 0.6949 | -0.0069 | -0.006 | 0.0284 | 0.364 | 1.93 | 41.6 | 7.76 | 14.4 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.5322 | 0.0016 | 0.947 | 0.00338 | 0.00281 | ± 0.00016 | 5 | 0.15 % | 0.9930 | 0.00279 | 633 |
| 28.8 | 3/3 | 0.7233 | 0.0007 | 1.107 | 0.00459 | 0.00328 | ± 0.00018 | 5 | 0.13 % | 0.9846 | 0.00323 | 480 |
| 40.0 | 2/3 | 0.8290 | 0.0008 | 1.016 | 0.00526 | 0.00301 | ± 0.00017 | 5 | 0.18 % | 0.9961 | 0.00300 | 545 |
| 65.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % | — | — | — |

## Anchor 28.8 km/h
no valid comparison (reference before or after missing)

| t s | F_roll N | k |
|---|---|---|
| 1061 | 1.090 | 1.0000 |
| 1144 | 1.107 | 0.9846 |
| 1211 | 1.079 | 1.0106 |

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W03 Point 40.1 km/h #1 invalid: net dv/dt -0.024 km/h/s
- W23 Step 10 stopped: FAULT: tire pressure drop
- W06 Run aborted in step 10: aborted by operator

## Raw data
/vmrr/vittoria-veloce-44-406-2026-12-12-1344/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
