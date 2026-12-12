# Measurement run schwalbe-sx-r-42-406-2026-12-12-1250

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Schwalbe 6A · Rim: Alexrims MD25 · Hub: Black hub, cooling towers (32 spokes, 15 mm thru-axle, brake cooling towers, no drive, black) · tube material butyl · rim inner width 25 mm, BSD 406 mm · Wheel mass 1445 g · J_wheel 0.0345 kg·m² (bifilar) · Pressure cold: 5.00 bar · after warm-up: 5.02 bar · Wheel load: 34.4 kg (337.8 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.445 kg, weighed  
AirSpy temperature start: 15.0 °C · end: 15.0 °C · after warm-up: 15.0 °C · start 2026-12-12 12:50 · end 2026-12-12 13:10 · duration 21 min · firmware 2026-12-12 11:02:13 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series schwalbe-sx-r-42-406-2026-12-12-1250: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: set by hand. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/schwalbe-sx-r-42-406-2026-12-12-1250/raw_schwalbe-sx-r-42-406-2026-12-12-1250.csv (sd)
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-12-12-1250  

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit a63f4045, built 2026-12-12 11:02:13 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.649 kg·m² (learned in 86 run-ups, drum and motor rotor) |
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
| Load cell | ok | responding · 21.6 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-14203 · 5.20 bar · 15.0 °C · battery 31 % |
| Zeroing, wheel lifted | ok | tare 252987 counts · peak-to-peak 494 counts (0.0021 N) · noise σ = 0.0005 N on F_roll (120 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.07 (limit 0.95), cell up to 86 % FS |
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
| 1.0 | 0.5641 | 9.7 | 0.00358 | 5.02 | 15.0 |
| 2.0 | 0.5507 | 9.4 | 0.00349 | 5.02 | 15.0 |
| 3.0 | 0.5546 | 9.5 | 0.00352 | 5.02 | 15.0 |
| 4.0 | 0.5515 | 9.4 | 0.00350 | 5.02 | 15.0 |
| 5.0 | 0.5497 | 9.4 | 0.00348 | 5.02 | 15.0 |
| 6.0 | 0.5496 | 9.4 | 0.00348 | 5.02 | 15.0 |
| 7.0 | 0.5483 | 9.4 | 0.00348 | 5.02 | 14.9 |
| 8.0 | 0.5469 | 9.4 | 0.00347 | 5.02 | 15.0 |
| 9.0 | 0.5454 | 9.3 | 0.00346 | 5.02 | 15.0 |
| 10.0 | 0.5457 | 9.3 | 0.00346 | 5.02 | 15.0 |

Change in the last 5.0 min: -0.7 %

Ended after 10.0 min: settled (last 5 values of M, every 60 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.79 | 1 | 0.7222 | 0.7250 | 0.0028 | 0.002 | 0.0340 | 0.308 | 1.91 | 41.7 | 5.02 | 15.0 | yes |
| Reference before | 28.79 | 2 | 0.7290 | 0.7380 | 0.0091 | 0.008 | 0.0217 | 0.266 | 1.93 | 41.7 | 5.02 | 15.0 | yes |
| Reference before | 28.79 | 3 | 0.7291 | 0.7308 | 0.0017 | 0.001 | 0.0308 | 0.289 | 1.92 | 41.7 | 5.02 | 15.0 | yes |
| Plateau | 15.00 | 1 | 0.5786 | 0.5800 | 0.0014 | 0.001 | 0.0182 | 0.421 | 1.53 | 41.8 | 5.02 | 15.0 | yes |
| Plateau | 15.00 | 2 | 0.5775 | 0.5767 | -0.0008 | -0.001 | 0.0082 | 0.379 | 1.52 | 41.8 | 5.02 | 15.0 | yes |
| Plateau | 15.00 | 3 | 0.5799 | 0.5790 | -0.0009 | -0.001 | 0.0201 | 0.429 | 1.54 | 41.8 | 5.02 | 15.0 | yes |
| Plateau | 28.80 | 1 | 0.7342 | 0.7366 | 0.0024 | 0.002 | 0.0158 | 0.271 | 1.94 | 41.8 | 5.02 | 15.0 | yes |
| Plateau | 28.80 | 2 | 0.7339 | 0.7293 | -0.0046 | -0.004 | 0.0159 | 0.262 | 1.92 | 41.8 | 5.02 | 15.0 | yes |
| Plateau | 28.79 | 3 | 0.7352 | 0.7283 | -0.0070 | -0.006 | 0.0183 | 0.313 | 1.91 | 41.8 | 5.02 | 15.0 | yes |
| Plateau | 40.06 | 1 | 0.8617 | 0.8348 | -0.0269 | -0.023 | 0.0124 | 0.352 | 2.15 | 41.8 | 5.02 | 15.0 | no |
| Plateau | 40.01 | 2 | 0.8648 | 0.8454 | -0.0193 | -0.016 | 0.0122 | 0.328 | 2.16 | 41.8 | 5.02 | 15.0 | yes |
| Plateau | 40.00 | 3 | 0.8574 | 0.8630 | 0.0056 | 0.005 | 0.0115 | 0.351 | 2.22 | 41.8 | 5.02 | 15.0 | yes |
| Plateau | 65.01 | 1 | 1.2458 | 1.2512 | 0.0054 | 0.005 | 0.0157 | 0.610 | 3.09 | 41.5 | 5.02 | 15.0 | yes |
| Plateau | 65.01 | 2 | 1.2482 | 1.2492 | 0.0010 | 0.001 | 0.0164 | 0.584 | 3.08 | 41.5 | 5.02 | 15.0 | yes |
| Plateau | 65.01 | 3 | 1.2478 | 1.2482 | 0.0005 | 0.000 | 0.0164 | 0.541 | 3.08 | 41.5 | 5.02 | 15.0 | yes |
| Reference between | 28.81 | 1 | 0.7264 | 0.7210 | -0.0055 | -0.005 | 0.0243 | 0.287 | 1.90 | 41.8 | 5.02 | 15.0 | yes |
| Reference between | 28.80 | 2 | 0.7270 | 0.7284 | 0.0014 | 0.001 | 0.0231 | 0.295 | 1.91 | 41.8 | 5.02 | 15.0 | yes |
| Reference between | 28.80 | 3 | 0.7223 | 0.7286 | 0.0064 | 0.005 | 0.0259 | 0.255 | 1.92 | 41.8 | 5.02 | 15.0 | yes |
| Reference after | 28.80 | 1 | 0.7207 | 0.7203 | -0.0005 | -0.000 | 0.0142 | 0.263 | 1.89 | 41.9 | 5.02 | 15.0 | yes |
| Reference after | 28.81 | 2 | 0.7231 | 0.7247 | 0.0016 | 0.001 | 0.0209 | 0.278 | 1.91 | 41.9 | 5.04 | 15.0 | yes |
| Reference after | 28.81 | 3 | 0.7206 | 0.7190 | -0.0016 | -0.002 | 0.0181 | 0.245 | 1.89 | 41.9 | 5.04 | 15.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.5787 | 0.0012 | 1.017 | 0.00367 | 0.00301 | ± 0.00009 | 7 | 0.27 % | 0.9933 | 0.00299 | 55 |
| 28.8 | 3/3 | 0.7344 | 0.0007 | 1.174 | 0.00466 | 0.00347 | ± 0.00010 | 7 | 0.23 % | 0.9861 | 0.00343 | 42 |
| 40.0 | 2/3 | 0.8611 | 0.0052 | 1.219 | 0.00546 | 0.00361 | ± 0.00010 | 7 | 0.28 % | 0.9950 | 0.00359 | 35 |
| 65.0 | 3/3 | 1.2472 | 0.0013 | 1.277 | 0.00791 | 0.00378 | ± 0.00010 | 7 | 0.21 % | 1.0077 | 0.00381 | 32 |

## Anchor 28.8 km/h
ΔM -0.0053 Nm · ΔCrr -0.00003 · 0.011 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 987 | 1.157 | 1.0000 |
| 1074 | 1.174 | 0.9861 |
| 1132 | 1.154 | 1.0031 |
| 1224 | 1.146 | 1.0102 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0646 | 0.0006 | 0.0622 | 0.0021 | 0.005 |
| 28.8 | 0.1217 | 0.0036 | 0.1147 | 0.0002 | 0.015 |
| 40.0 | 0.1882 | 0.0013 | 0.1763 | 0.0024 | 0.026 |
| 65.0 | 0.3862 | 0.0011 | 0.3774 | 0.0038 | 0.019 |

## Warnings
- W03 Point 40.1 km/h #1 invalid: net dv/dt -0.023 km/h/s
- W14 Zero point shifted by -0.625 N on F_roll over the rest of the series

## Raw data
/vmrr/schwalbe-sx-r-42-406-2026-12-12-1250/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
