# Measurement run schwalbe-sx-r-42-406-2026-12-12-1318

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Schwalbe 6A · Rim: Alexrims MD25 · Hub: Black hub, cooling towers (32 spokes, 15 mm thru-axle, brake cooling towers, no drive, black) · tube material butyl · rim inner width 25 mm, BSD 406 mm · Wheel mass 1445 g · J_wheel 0.0345 kg·m² (bifilar) · Pressure cold: 3.01 bar · after warm-up: 3.05 bar · Wheel load: 34.4 kg (337.8 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.445 kg, weighed  
AirSpy temperature start: 15.0 °C · end: 15.0 °C · after warm-up: 15.0 °C · start 2026-12-12 13:18 · end 2026-12-12 13:28 · duration 9 min · firmware 2026-12-12 11:02:13 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series schwalbe-sx-r-42-406-2026-12-12-1250: pressure 3 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: let out by the valve servo at 15.0 km/h, nominal 3.00 bar, wheel not lifted, air volume 1.95 l, valve 11.648 cm³ per turn. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/schwalbe-sx-r-42-406-2026-12-12-1250/raw_schwalbe-sx-r-42-406-2026-12-12-1250.csv (sd)
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-12-12-1318  

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit a63f4045, built 2026-12-12 11:02:13 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.649 kg·m² (learned in 86 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.5 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 42.0 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 21.6 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-14203 · 5.20 bar · 15.0 °C · battery 31 % |
| Zeroing, wheel lifted | ok | tare 252987 counts · peak-to-peak 494 counts (0.0021 N) · noise σ = 0.0005 N on F_roll (120 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.06 (limit 0.95), cell up to 87 % FS |
| Zero point after the run | DRIFT (W14) | -0.625 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.649 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 252987 counts | step 4 of this run |
| A0 / B0 | 0.05358 Nm / 0.0002244 | pre-run of this run, before 0.01996 / 0.0002197 |
| A1 / B1 / J_wheel | 0.00997 / 0.00002204 / 0.0345 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.00338 / 0.00001751 | Schwalbe SX-R · Schwalbe 6A · Alexrims MD25 · Black hub, cooling towers, 5.05 bar, run schwalbe-sx-r-42-406-2026-12-01-1442, same wheel |
| Wheel circumference | 1.5092 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0643 | 0.0618 | -0.0025 | 0.0190 |
| 15.0 | 0.0649 | 0.0702 | 0.0053 | 0.0175 |
| 28.8 | 0.1199 | 0.1271 | 0.0072 | 0.0083 |
| 28.8 | 0.1235 | 0.1227 | -0.0008 | 0.0171 |
| 40.0 | 0.1889 | 0.1731 | -0.0158 | 0.0112 |
| 40.0 | 0.1875 | 0.1835 | -0.0041 | 0.0132 |
| 65.0 | 0.3868 | 0.3875 | 0.0006 | 0.0228 |
| 65.0 | 0.3857 | 0.3831 | -0.0026 | 0.0154 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 0.5 | 0.6362 | 10.9 | 0.00403 | 3.05 | 15.0 |
| 1.0 | 0.6235 | 10.7 | 0.00395 | 3.03 | 15.0 |
| 1.5 | 0.6210 | 10.6 | 0.00394 | 3.05 | 15.0 |
| 2.0 | 0.6197 | 10.6 | 0.00393 | 3.05 | 15.0 |

Ended after 2.0 min: settled (last 4 values of M, every 30 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.80 | 1 | 0.8024 | 0.8038 | 0.0014 | 0.001 | 0.0217 | 0.292 | 2.08 | 41.8 | 3.05 | 15.0 | yes |
| Reference before | 28.81 | 2 | 0.8038 | 0.8054 | 0.0016 | 0.002 | 0.0210 | 0.335 | 2.08 | 41.8 | 3.05 | 15.0 | yes |
| Reference before | 28.80 | 3 | 0.8056 | 0.8048 | -0.0008 | -0.001 | 0.0172 | 0.322 | 2.08 | 41.8 | 3.05 | 14.9 | yes |
| Plateau | 15.00 | 1 | 0.6431 | 0.6415 | -0.0016 | -0.002 | 0.0176 | 0.374 | 1.67 | 41.8 | 3.05 | 15.0 | yes |
| Plateau | 15.00 | 2 | 0.6502 | 0.6519 | 0.0017 | 0.002 | 0.0125 | 0.375 | 1.69 | 41.8 | 3.05 | 15.0 | yes |
| Plateau | 15.00 | 3 | 0.6489 | 0.6491 | 0.0002 | 0.000 | 0.0126 | 0.401 | 1.69 | 41.8 | 3.05 | 15.0 | yes |
| Plateau | 28.80 | 1 | 0.8088 | 0.8092 | 0.0004 | 0.000 | 0.0226 | 0.324 | 2.09 | 41.8 | 3.05 | 15.0 | yes |
| Plateau | 28.81 | 2 | 0.8067 | 0.8056 | -0.0011 | -0.001 | 0.0210 | 0.312 | 2.09 | 41.8 | 3.05 | 15.0 | yes |
| Plateau | 28.80 | 3 | 0.8013 | 0.8042 | 0.0029 | 0.003 | 0.0274 | 0.382 | 2.08 | 41.8 | 3.05 | 15.0 | yes |
| Plateau | 40.00 | 1 | 0.9532 | 0.9518 | -0.0014 | -0.001 | 0.0086 | 0.316 | 2.41 | 41.7 | 3.05 | 15.0 | yes |
| Plateau | 39.99 | 2 | 0.9515 | 0.9513 | -0.0002 | -0.000 | 0.0092 | 0.307 | 2.40 | 41.7 | 3.05 | 15.0 | yes |
| Plateau | 40.00 | 3 | 0.9501 | 0.9557 | 0.0056 | 0.005 | 0.0074 | 0.266 | 2.42 | 41.7 | 3.05 | 15.0 | yes |
| Plateau | 65.11 | 1 | 1.3681 | 1.3436 | -0.0245 | -0.024 | 0.0373 | 0.636 | 3.28 | 41.7 | 3.06 | 15.0 | no |
| Plateau | 65.09 | 2 | 1.3576 | 1.3542 | -0.0035 | -0.003 | 0.0308 | 0.672 | 3.32 | 41.7 | 3.06 | 15.0 | yes |
| Plateau | 65.07 | 3 | 1.3611 | 1.3421 | -0.0190 | -0.019 | 0.0203 | 0.691 | 3.28 | 41.7 | 3.06 | 15.0 | yes |
| Reference between | 28.81 | 1 | 0.7981 | 0.7978 | -0.0002 | -0.000 | 0.0216 | 0.284 | 2.06 | 41.7 | 3.05 | 15.0 | yes |
| Reference between | 28.81 | 2 | 0.8044 | 0.8035 | -0.0010 | -0.001 | 0.0203 | 0.310 | 2.08 | 41.7 | 3.05 | 15.0 | yes |
| Reference between | 28.79 | 3 | 0.7978 | 0.7915 | -0.0064 | -0.006 | 0.0253 | 0.340 | 2.05 | 41.7 | 3.05 | 15.0 | yes |
| Reference after | 28.82 | 1 | 0.7925 | 0.7904 | -0.0021 | -0.002 | 0.0167 | 0.306 | 2.05 | 41.8 | 3.06 | 15.0 | yes |
| Reference after | 28.81 | 2 | 0.7901 | 0.7876 | -0.0025 | -0.002 | 0.0206 | 0.280 | 2.04 | 41.8 | 3.06 | 15.0 | yes |
| Reference after | 28.80 | 3 | 0.7920 | 0.7963 | 0.0043 | 0.004 | 0.0233 | 0.308 | 2.07 | 41.8 | 3.05 | 15.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.6474 | 0.0038 | 1.164 | 0.00410 | 0.00345 | ± 0.00010 | 7 | 0.33 % | 0.9988 | 0.00344 | 39 |
| 28.8 | 3/3 | 0.8056 | 0.0039 | 1.326 | 0.00511 | 0.00393 | ± 0.00010 | 7 | 0.29 % | 0.9972 | 0.00392 | 29 |
| 40.0 | 3/3 | 0.9516 | 0.0016 | 1.413 | 0.00603 | 0.00418 | ± 0.00011 | 7 | 0.27 % | 1.0021 | 0.00419 | 25 |
| 65.0 | 2/3 | 1.3594 | 0.0024 | 1.515 | 0.00862 | 0.00448 | ± 0.00012 | 7 | 0.31 % | 1.0148 | 0.00455 | 26 |

## Anchor 28.8 km/h
ΔM -0.0124 Nm · ΔCrr -0.00008 · 0.027 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 142 | 1.322 | 1.0000 |
| 225 | 1.326 | 0.9972 |
| 287 | 1.314 | 1.0062 |
| 366 | 1.296 | 1.0206 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0646 | 0.0006 | 0.0622 | 0.0021 | 0.005 |
| 28.8 | 0.1217 | 0.0036 | 0.1147 | 0.0002 | 0.015 |
| 40.0 | 0.1882 | 0.0013 | 0.1763 | 0.0024 | 0.026 |
| 65.0 | 0.3862 | 0.0011 | 0.3774 | 0.0038 | 0.019 |

## Warnings
- W03 Point 65.1 km/h #1 invalid: net dv/dt -0.024 km/h/s
- W14 Zero point shifted by -0.625 N on F_roll after the run: drift of cell, cable or preload

## Raw data
/vmrr/schwalbe-sx-r-42-406-2026-12-12-1318/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
