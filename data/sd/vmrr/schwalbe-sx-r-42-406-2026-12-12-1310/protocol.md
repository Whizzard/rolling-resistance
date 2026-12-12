# Measurement run schwalbe-sx-r-42-406-2026-12-12-1310

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Schwalbe 6A · Rim: Alexrims MD25 · Hub: Black hub, cooling towers (32 spokes, 15 mm thru-axle, brake cooling towers, no drive, black) · tube material butyl · rim inner width 25 mm, BSD 406 mm · Wheel mass 1445 g · J_wheel 0.0345 kg·m² (bifilar) · Pressure cold: 4.03 bar · after warm-up: 4.07 bar · Wheel load: 34.4 kg (337.8 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.445 kg, weighed  
AirSpy temperature start: 15.0 °C · end: 15.0 °C · after warm-up: 15.0 °C · start 2026-12-12 13:10 · end 2026-12-12 13:18 · duration 7 min · firmware 2026-12-12 11:02:13 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series schwalbe-sx-r-42-406-2026-12-12-1250: pressure 2 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: let out by the valve servo at 15.0 km/h, nominal 4.00 bar, wheel not lifted, air volume 1.95 l, valve 10.970 cm³ per turn. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/schwalbe-sx-r-42-406-2026-12-12-1250/raw_schwalbe-sx-r-42-406-2026-12-12-1250.csv (sd)
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-12-12-1310  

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
| End-stop test, spin-ups | ok | cell/motor at least 1.08 (limit 0.95), cell up to 86 % FS |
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
| 0.5 | 0.6016 | 10.3 | 0.00381 | 4.05 | 15.0 |
| 1.0 | 0.5796 | 9.9 | 0.00367 | 4.05 | 15.0 |
| 1.5 | 0.5775 | 9.9 | 0.00366 | 4.05 | 15.0 |
| 2.0 | 0.5752 | 9.9 | 0.00365 | 4.05 | 15.0 |
| 2.5 | 0.5758 | 9.9 | 0.00365 | 4.07 | 15.0 |

Change in the last 2.0 min: -4.5 %

Ended after 2.5 min: settled (last 4 values of M, every 30 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.80 | 1 | 0.7591 | 0.7595 | 0.0004 | 0.000 | 0.0198 | 0.364 | 1.98 | 41.9 | 4.02 | 15.0 | yes |
| Reference before | 28.80 | 2 | 0.7570 | 0.7575 | 0.0004 | 0.000 | 0.0382 | 0.357 | 1.98 | 41.9 | 4.07 | 15.0 | yes |
| Reference before | 28.80 | 3 | 0.7547 | 0.7612 | 0.0066 | 0.006 | 0.0353 | 0.345 | 1.99 | 41.9 | 4.07 | 15.0 | yes |
| Plateau | 15.01 | 1 | 0.6055 | 0.6039 | -0.0016 | -0.001 | 0.0097 | 0.378 | 1.58 | 41.9 | 4.05 | 15.0 | yes |
| Plateau | 15.00 | 2 | 0.6085 | 0.6091 | 0.0005 | 0.000 | 0.0159 | 0.389 | 1.59 | 41.9 | 4.05 | 15.0 | yes |
| Plateau | 15.00 | 3 | 0.6070 | 0.6071 | 0.0002 | 0.000 | 0.0163 | 0.379 | 1.59 | 41.9 | 4.03 | 15.0 | yes |
| Plateau | 28.80 | 1 | 0.7631 | 0.7578 | -0.0053 | -0.005 | 0.0311 | 0.331 | 1.98 | 41.9 | 4.07 | 15.0 | yes |
| Plateau | 28.80 | 2 | 0.7558 | 0.7528 | -0.0030 | -0.003 | 0.0164 | 0.285 | 1.97 | 41.9 | 4.07 | 15.0 | yes |
| Plateau | 28.79 | 3 | 0.7586 | 0.7648 | 0.0062 | 0.006 | 0.0208 | 0.302 | 1.99 | 41.9 | 4.07 | 15.0 | yes |
| Plateau | 39.99 | 1 | 0.8997 | 0.9039 | 0.0042 | 0.004 | 0.0158 | 0.305 | 2.30 | 41.8 | 4.07 | 15.0 | yes |
| Plateau | 40.01 | 2 | 0.8955 | 0.8902 | -0.0053 | -0.005 | 0.0121 | 0.306 | 2.27 | 41.8 | 4.07 | 15.0 | yes |
| Plateau | 40.00 | 3 | 0.8974 | 0.9010 | 0.0036 | 0.003 | 0.0074 | 0.315 | 2.29 | 41.8 | 4.07 | 15.0 | yes |
| Plateau | 65.14 | 1 | 1.2946 | 1.2929 | -0.0017 | -0.002 | 0.0240 | 0.656 | 3.17 | 41.3 | 4.07 | 15.0 | yes |
| Plateau | 65.11 | 2 | 1.2954 | 1.2692 | -0.0262 | -0.025 | 0.0137 | 0.612 | 3.12 | 41.4 | 4.07 | 15.0 | no |
| Plateau | 65.07 | 3 | 1.2949 | 1.2784 | -0.0165 | -0.016 | 0.0156 | 0.575 | 3.13 | 41.3 | 4.07 | 15.0 | yes |
| Reference between | 28.80 | 1 | 0.7585 | 0.7581 | -0.0005 | -0.000 | 0.0301 | 0.330 | 1.98 | 41.9 | 4.07 | 15.0 | yes |
| Reference between | 28.79 | 2 | 0.7644 | 0.7630 | -0.0014 | -0.001 | 0.0277 | 0.355 | 1.99 | 41.9 | 4.07 | 15.0 | yes |
| Reference between | 28.80 | 3 | 0.7573 | 0.7500 | -0.0073 | -0.007 | 0.0229 | 0.322 | 1.96 | 41.9 | 4.07 | 15.0 | yes |
| Reference after | 28.81 | 1 | 0.7503 | 0.7411 | -0.0092 | -0.009 | 0.0209 | 0.298 | 1.94 | 41.8 | 4.07 | 15.0 | yes |
| Reference after | 28.79 | 2 | 0.7495 | 0.7522 | 0.0027 | 0.003 | 0.0133 | 0.239 | 1.97 | 41.8 | 4.07 | 15.0 | yes |
| Reference after | 28.79 | 3 | 0.7519 | 0.7520 | 0.0001 | 0.000 | 0.0154 | 0.305 | 1.96 | 41.8 | 4.07 | 15.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.6070 | 0.0015 | 1.078 | 0.00385 | 0.00319 | ± 0.00010 | 7 | 0.28 % | 0.9982 | 0.00318 | 47 |
| 28.8 | 3/3 | 0.7592 | 0.0037 | 1.227 | 0.00481 | 0.00363 | ± 0.00010 | 7 | 0.24 % | 0.9961 | 0.00362 | 34 |
| 40.0 | 3/3 | 0.8975 | 0.0021 | 1.297 | 0.00569 | 0.00384 | ± 0.00010 | 7 | 0.23 % | 0.9952 | 0.00382 | 31 |
| 65.0 | 2/3 | 1.2948 | 0.0003 | 1.375 | 0.00821 | 0.00407 | ± 0.00011 | 7 | 0.27 % | 1.0043 | 0.00409 | 27 |

## Anchor 28.8 km/h
ΔM -0.0064 Nm · ΔCrr -0.00004 · 0.014 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 172 | 1.222 | 1.0000 |
| 255 | 1.227 | 0.9961 |
| 322 | 1.229 | 0.9945 |
| 400 | 1.208 | 1.0113 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0646 | 0.0006 | 0.0622 | 0.0021 | 0.005 |
| 28.8 | 0.1217 | 0.0036 | 0.1147 | 0.0002 | 0.015 |
| 40.0 | 0.1882 | 0.0013 | 0.1763 | 0.0024 | 0.026 |
| 65.0 | 0.3862 | 0.0011 | 0.3774 | 0.0038 | 0.019 |

## Warnings
- W03 Point 65.1 km/h #2 invalid: net dv/dt -0.025 km/h/s
- W14 Zero point shifted by -0.625 N on F_roll over the rest of the series

## Raw data
/vmrr/schwalbe-sx-r-42-406-2026-12-12-1310/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
