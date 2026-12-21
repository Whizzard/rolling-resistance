# Measurement run continental-gp5000-s-tr-30-584-2026-12-09-1503

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0705 kg·m² (bifilar) · Pressure cold: 7.79 bar · after warm-up: 7.79 bar · Wheel load: 48.8 kg (478.6 N) = 47.72 kg without wheel, measured 2026-12-02-1732 + wheel 1.080 kg, weighed  
AirSpy temperature start: 14.1 °C · end: 14.8 °C · after warm-up: 14.7 °C · start 2026-12-09 15:03 · end 2026-12-09 15:09 · duration 6 min · firmware 2026-12-09 14:58:54 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Drum 2
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-09-1503/raw_continental-gp5000-s-tr-30-584-2026-12-09-1503.csv (sd)
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-09-1503  

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit ed63db61, built 2026-12-09 14:58:54 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 2.030 kg·m² (learned in 13 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.8 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 21.3 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-25680 · 7.79 bar · 14.2 °C · battery 30 % |
| Zeroing, wheel lifted | ok | tare 270503 counts · peak-to-peak 2310 counts (0.0100 N) · noise σ = 0.0026 N on F_roll (605 counts) |
| End-stop test, spin-ups | LOW | cell/motor at least 0.78 (limit 0.95), cell up to 92 % FS |
| Zero point after the run | ok | -0.247 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 2.030 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 270503 counts | step 4 of this run |
| A0 / B0 | 0.03161 Nm / 0.0000000 | pre-run of this run, before 0.10771 / 0.0000000 |
| A1 / B1 / J_wheel | 0.01226 / 0.00004174 / 0.0705 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.01036 / 0.00004285 | Continental GP5000 S TR · Tubeless · Kinlin TL-21 584 · Drive hub 32, 8.01 bar, run continental-gp5000-s-tr-30-584-2026-12-08-1650, same wheel |
| Wheel circumference | 2.0158 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0333 | 0.0365 | 0.0032 | 0.0204 |
| 15.0 | 0.0299 | 0.0315 | 0.0016 | 0.0282 |

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 15.00 | 1 | 0.7369 | 0.7342 | -0.0027 | -0.002 | 0.0240 | 0.497 | 1.97 | 41.9 | 7.81 | 14.7 | yes |
| Plateau | 15.00 | 2 | 0.7399 | 0.7472 | 0.0073 | 0.006 | 0.0262 | 0.557 | 2.00 | 41.9 | 7.81 | 14.6 | yes |
| Plateau | 15.01 | 3 | 0.7413 | 0.7465 | 0.0051 | 0.004 | 0.0270 | 0.496 | 2.00 | 41.9 | 7.81 | 14.5 | yes |
| Plateau | 15.01 | 4 | 0.7338 | 0.7354 | 0.0016 | 0.001 | 0.0172 | 0.527 | 1.98 | 41.9 | 7.81 | 14.4 | yes |
| Plateau | 15.00 | 5 | 0.7347 | 0.7335 | -0.0012 | -0.001 | 0.0232 | 0.455 | 1.97 | 41.9 | 7.81 | 14.3 | yes |
| Plateau | 14.99 | 6 | 0.7358 | 0.7349 | -0.0009 | -0.001 | 0.0210 | 0.477 | 1.98 | 41.9 | 7.81 | 14.2 | yes |
| Plateau | 14.99 | 7 | 0.7423 | 0.7450 | 0.0027 | 0.002 | 0.0169 | 0.482 | 2.00 | 41.9 | 7.81 | 14.1 | yes |
| Plateau | 15.00 | 8 | 0.7459 | 0.7441 | -0.0017 | -0.001 | 0.0208 | 0.496 | 2.00 | 41.9 | 7.81 | 14.1 | yes |
| Plateau | 14.99 | 9 | 0.7469 | 0.7491 | 0.0022 | 0.002 | 0.0106 | 0.458 | 2.00 | 41.9 | 7.81 | 14.1 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 9/9 | 0.7397 | 0.0048 | 1.456 | 0.00331 | 0.00304 | ± 0.00006 | 8 | 0.23 % | 1.0069 | 0.00306 | 9 |

## Anchor 15.0 km/h
ΔM 0.0056 Nm · ΔCrr 0.00003 · 0.012 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 275 | 1.456 | 1.0000 |
| 296 | 1.446 | 1.0069 |
| 317 | 1.468 | 0.9918 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0316 | 0.0034 | 0.0272 | 0.0035 | 0.010 |

## Warnings
- W12 Idle loss from one speed (15.0 km/h): 0.0316 Nm, valid only there
- W11 Warm-up cut short after 0 min

## Raw data
/vmrr/continental-gp5000-s-tr-30-584-2026-12-09-1503/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
