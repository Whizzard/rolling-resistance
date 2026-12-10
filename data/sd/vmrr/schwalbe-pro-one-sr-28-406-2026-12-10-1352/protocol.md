# Measurement run schwalbe-pro-one-sr-28-406-2026-12-10-1352

Tire: Schwalbe Pro One SR · ETRTO: 28-406 · Tube: Tubeless · Rim: Kinlin TL-21 · Hub: Sturmey Archer 90/36 (36 spokes, 15 mm thru-axle, brake drum without cooling fins, no drive, silver) · tube material tubeless · rim inner width 21 mm, BSD 406 mm · Wheel mass 1245 g · J_wheel 0.0279 kg·m² (bifilar) · Pressure cold: 8.26 bar · after warm-up: 8.26 bar · Wheel load: 49.0 kg (480.2 N) = 47.72 kg without wheel, measured 2026-12-02-1732 + wheel 1.245 kg, weighed  
AirSpy temperature start: 15.0 °C · end: 15.0 °C · after warm-up: 15.0 °C · start 2026-12-10 13:52 · end 2026-12-10 14:01 · duration 8 min · firmware 2026-12-10 13:31:20 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series schwalbe-pro-one-sr-28-406-2026-12-10-1352: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: set by hand. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/schwalbe-pro-one-sr-28-406-2026-12-10-1352/raw_schwalbe-pro-one-sr-28-406-2026-12-10-1352.csv (sd)
Online: https://vmrr.de/logs/schwalbe-pro-one-sr-28-406-2026-12-10-1352  

**ABORTED: aborted by operator**

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit 17ed6d2e, built 2026-12-10 13:31:20 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 2.064 kg·m² (learned in 18 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.7 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 19.2 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-25680 · 8.26 bar · 15.0 °C · battery 24 % |
| Zeroing, wheel lifted | ok | tare 252709 counts · peak-to-peak 8294 counts (0.0358 N) · noise σ = 0.0107 N on F_roll (2491 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.03 (limit 0.95), cell up to 91 % FS |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 2.064 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 252709 counts | step 4 of this run |
| A0 / B0 | 0.11544 Nm / 0.0000000 | pre-run of this run, before 0.03161 / 0.0000000 |
| A1 / B1 / J_wheel | 0.01319 / 0.00001876 / 0.0279 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.01115 / 0.00001883 | Schwalbe Pro One SR · Tubeless · Kinlin TL-21 · Sturmey Archer 90/36, 8.04 bar, run schwalbe-pro-one-sr-28-406-2026-12-08-1219, same wheel |
| Wheel circumference | 1.4620 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.8 | 0.1147 | 0.1189 | 0.0041 | 0.0203 |
| 28.8 | 0.1162 | 0.1169 | 0.0007 | 0.0188 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.8656 | 14.8 | 0.00386 | 8.26 | 15.0 |
| 2 | 0.8390 | 14.4 | 0.00374 | 8.26 | 15.0 |

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.79 | 1 | 1.0228 | 1.0260 | 0.0032 | 0.002 | 0.0247 | 0.266 | 2.59 | 41.4 | 8.26 | 15.0 | yes |
| Plateau | 28.81 | 2 | 1.0168 | 1.0130 | -0.0039 | -0.003 | 0.0124 | 0.236 | 2.56 | 41.4 | 8.26 | 15.0 | yes |
| Plateau | 28.80 | 3 | 1.0151 | 1.0093 | -0.0058 | -0.005 | 0.0274 | 0.234 | 2.56 | 41.5 | 8.26 | 15.0 | yes |
| Plateau | 28.80 | 4 | 1.0104 | 1.0160 | 0.0055 | 0.004 | 0.0269 | 0.254 | 2.58 | 41.4 | 8.26 | 15.0 | yes |
| Plateau | 28.80 | 5 | 1.0146 | 1.0125 | -0.0020 | -0.002 | 0.0235 | 0.222 | 2.55 | 41.4 | 8.26 | 15.0 | yes |
| Plateau | 28.80 | 6 | 1.0168 | 1.0174 | 0.0006 | 0.000 | 0.0260 | 0.263 | 2.58 | 41.4 | 8.26 | 15.0 | yes |
| Plateau | 28.80 | 7 | 1.0066 | 1.0083 | 0.0017 | 0.001 | 0.0221 | 0.266 | 2.55 | 41.4 | 8.26 | 15.0 | yes |
| Plateau | 28.79 | 8 | 1.0166 | 1.0173 | 0.0007 | 0.001 | 0.0200 | 0.278 | 2.56 | 41.4 | 8.26 | 15.0 | yes |
| Plateau | 28.80 | 9 | 1.0094 | 1.0111 | 0.0016 | 0.001 | 0.0202 | 0.295 | 2.56 | 41.4 | 8.26 | 15.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.0144 | 0.0049 | 1.773 | 0.00452 | 0.00369 | ± 0.00011 | 8 | 0.20 % | 1.0052 | 0.00371 | 41 |

## Anchor 28.8 km/h
ΔM -0.0074 Nm · ΔCrr -0.00003 · 0.016 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 338 | 1.781 | 1.0000 |
| 349 | 1.772 | 1.0052 |
| 360 | 1.766 | 1.0089 |

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W12 Idle loss from one speed (28.8 km/h): 0.1154 Nm, valid only there
- W11 Warm-up cut short after 2 min
- W28 Automatic pressure change given up: too much air let out (6.56 bar, target 7.26)
- W06 Run aborted in step 15: aborted by operator

## Raw data
/vmrr/schwalbe-pro-one-sr-28-406-2026-12-10-1352/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
