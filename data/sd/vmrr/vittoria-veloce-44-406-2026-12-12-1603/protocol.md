# Measurement run vittoria-veloce-44-406-2026-12-12-1603

Tire: Vittoria Veloce · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 4.99 bar · after warm-up: 5.05 bar · Wheel load: 34.4 kg (337.3 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.400 kg, weighed  
AirSpy temperature start: 14.0 °C · end: 14.0 °C · after warm-up: 14.0 °C · start 2026-12-12 16:03 · end 2026-12-12 16:11 · duration 7 min · firmware 2026-12-12 11:02:13 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series vittoria-veloce-44-406-2026-12-12-1527: pressure 4 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: let out by the valve servo at 15.0 km/h, nominal 5.00 bar, wheel not lifted, air volume 2.15 l, valve 8.421 cm³ per turn. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/vittoria-veloce-44-406-2026-12-12-1527/raw_vittoria-veloce-44-406-2026-12-12-1527.csv (sd)
Online: https://vmrr.de/logs/vittoria-veloce-44-406-2026-12-12-1603  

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
| 0.5 | 0.6151 | 10.6 | 0.00390 | 5.02 | 14.0 |
| 1.0 | 0.6004 | 10.3 | 0.00381 | 5.04 | 14.0 |
| 1.5 | 0.5976 | 10.2 | 0.00379 | 5.04 | 14.0 |
| 2.0 | 0.5936 | 10.2 | 0.00377 | 5.05 | 14.0 |

Ended after 2.0 min: settled (last 4 values of M, every 30 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.80 | 1 | 0.8161 | 0.8201 | 0.0040 | 0.004 | 0.0236 | 0.250 | 2.18 | 41.8 | 5.05 | 14.0 | yes |
| Reference before | 28.80 | 2 | 0.8174 | 0.8097 | -0.0076 | -0.007 | 0.0209 | 0.198 | 2.16 | 41.8 | 5.05 | 14.0 | yes |
| Reference before | 28.81 | 3 | 0.8176 | 0.8234 | 0.0058 | 0.005 | 0.0165 | 0.224 | 2.18 | 41.8 | 5.05 | 14.0 | yes |
| Plateau | 15.01 | 1 | 0.6420 | 0.6423 | 0.0003 | 0.000 | 0.0138 | 0.374 | 1.74 | 41.9 | 5.05 | 14.0 | yes |
| Plateau | 15.00 | 2 | 0.6452 | 0.6453 | 0.0001 | 0.000 | 0.0145 | 0.380 | 1.74 | 41.9 | 5.05 | 14.0 | yes |
| Plateau | 15.00 | 3 | 0.6439 | 0.6435 | -0.0005 | -0.000 | 0.0163 | 0.466 | 1.74 | 41.9 | 5.05 | 14.0 | yes |
| Plateau | 28.79 | 1 | 0.8212 | 0.8245 | 0.0033 | 0.003 | 0.0208 | 0.243 | 2.19 | 41.8 | 5.05 | 14.0 | yes |
| Plateau | 28.79 | 2 | 0.8191 | 0.8227 | 0.0035 | 0.003 | 0.0126 | 0.241 | 2.18 | 41.8 | 5.05 | 14.0 | yes |
| Plateau | 28.80 | 3 | 0.8213 | 0.8212 | -0.0001 | -0.000 | 0.0167 | 0.212 | 2.18 | 41.8 | 5.05 | 14.0 | yes |
| Plateau | 40.00 | 1 | 0.9698 | 0.9698 | 0.0000 | 0.000 | 0.0133 | 0.357 | 2.53 | 41.7 | 5.05 | 14.0 | yes |
| Plateau | 40.00 | 2 | 0.9710 | 0.9714 | 0.0004 | 0.000 | 0.0129 | 0.332 | 2.53 | 41.7 | 5.05 | 14.0 | yes |
| Plateau | 40.00 | 3 | 0.9679 | 0.9678 | -0.0001 | -0.000 | 0.0078 | 0.274 | 2.52 | 41.7 | 5.05 | 14.0 | yes |
| Plateau | 65.14 | 1 | 1.3779 | 1.3665 | -0.0114 | -0.011 | 0.0165 | 0.621 | 3.41 | 41.7 | 5.05 | 14.0 | yes |
| Plateau | 65.11 | 2 | 1.3731 | 1.3553 | -0.0177 | -0.017 | 0.0161 | 0.572 | 3.38 | 41.7 | 5.05 | 14.0 | yes |
| Plateau | 65.07 | 3 | 1.3757 | 1.3504 | -0.0253 | -0.024 | 0.0241 | 0.608 | 3.36 | 41.7 | 5.05 | 14.0 | no |
| Reference between | 28.81 | 1 | 0.8090 | 0.8129 | 0.0039 | 0.004 | 0.0214 | 0.213 | 2.17 | 41.8 | 5.05 | 14.0 | yes |
| Reference between | 28.79 | 2 | 0.8162 | 0.8128 | -0.0033 | -0.003 | 0.0188 | 0.193 | 2.16 | 41.8 | 5.05 | 14.0 | yes |
| Reference between | 28.80 | 3 | 0.8172 | 0.8193 | 0.0021 | 0.002 | 0.0179 | 0.188 | 2.17 | 41.8 | 5.05 | 14.0 | yes |
| Reference after | 28.80 | 1 | 0.8034 | 0.7985 | -0.0049 | -0.005 | 0.0285 | 0.222 | 2.13 | 41.9 | 5.05 | 14.0 | yes |
| Reference after | 28.81 | 2 | 0.8009 | 0.8038 | 0.0029 | 0.003 | 0.0187 | 0.229 | 2.14 | 41.9 | 5.05 | 14.0 | yes |
| Reference after | 28.81 | 3 | 0.8047 | 0.8107 | 0.0060 | 0.006 | 0.0195 | 0.203 | 2.15 | 41.9 | 5.05 | 14.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.6437 | 0.0016 | 1.147 | 0.00409 | 0.00340 | ± 0.00017 | 7 | 0.20 % | 0.9973 | 0.00339 | 329 |
| 28.8 | 3/3 | 0.8205 | 0.0012 | 1.271 | 0.00521 | 0.00377 | ± 0.00018 | 7 | 0.18 % | 0.9940 | 0.00375 | 288 |
| 40.0 | 3/3 | 0.9696 | 0.0016 | 1.266 | 0.00615 | 0.00375 | ± 0.00018 | 7 | 0.18 % | 0.9999 | 0.00375 | 287 |
| 65.0 | 2/3 | 1.3755 | 0.0034 | 1.023 | 0.00873 | 0.00303 | ± 0.00016 | 7 | 0.28 % | 1.0162 | 0.00308 | 414 |

## Anchor 28.8 km/h
ΔM -0.0140 Nm · ΔCrr -0.00009 · 0.030 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 142 | 1.264 | 1.0000 |
| 225 | 1.271 | 0.9940 |
| 288 | 1.257 | 1.0048 |
| 367 | 1.234 | 1.0244 |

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
- W04 Anchor drift 0.030 N on F_roll between reference point before and after the plateaus
- W14 Zero point shifted by -0.673 N on F_roll over the rest of the series

## Raw data
/vmrr/vittoria-veloce-44-406-2026-12-12-1603/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
