# Measurement run continental-contact-speed-28-406-2026-12-12-1904

Tire: Continental Contact Speed · ETRTO: 28-406 · Tube: Ginkgo Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 6.61 bar · after warm-up: 6.59 bar · Wheel load: 34.4 kg (337.3 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.400 kg, weighed  
AirSpy temperature start: 15.0 °C · end: 14.9 °C · after warm-up: 14.0 °C · start 2026-12-12 19:04 · end 2026-12-12 19:35 · duration 30 min · firmware 2026-12-12 18:44:02 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series continental-contact-speed-28-406-2026-12-12-1904: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: set by hand. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/continental-contact-speed-28-406-2026-12-12-1904/raw_continental-contact-speed-28-406-2026-12-12-1904.csv (sd)
Online: https://vmrr.de/logs/continental-contact-speed-28-406-2026-12-12-1904  

**ABORTED: aborted by operator**

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit 728eb8b9, built 2026-12-12 18:44:02 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.769 kg·m² (learned in 136 run-ups, drum and motor rotor) |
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
| Load cell | ok | responding · 20.8 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-14203 · 6.61 bar · 15.0 °C · battery 24 % |
| Zeroing, wheel lifted | ok | tare 269521 counts · peak-to-peak 2327 counts (0.0100 N) · noise σ = 0.0031 N on F_roll (708 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.03 (limit 0.95), cell up to 88 % FS |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.769 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 269521 counts | step 4 of this run |
| A0 / B0 | 0.01799 Nm / 0.0002211 | pre-run of this run, before 0.05302 / 0.0002209 |
| A1 / B1 / J_wheel | 0.02224 / 0.00004156 / 0.0629 kg·m² | pre-run of this run (wheel spin-down), J ESTIMATED (WHEEL_J_FACTOR) |
| A1 / B1 before | 0.02028 / 0.00004087 | Continental Contact Speed · Ginkgo Latex · Alexrims MD25 · Sturmey Archer 90, 6.52 bar, run continental-contact-speed-28-406-2026-12-12-, same wheel |
| Wheel circumference | 1.4447 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0350 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0279 | 0.0391 | 0.0112 | 0.0150 |
| 15.0 | 0.0312 | 0.0300 | -0.0012 | 0.0182 |
| 28.8 | 0.0884 | 0.0850 | -0.0034 | 0.0169 |
| 28.8 | 0.0848 | 0.0839 | -0.0009 | 0.0152 |
| 40.0 | 0.1481 | 0.1367 | -0.0115 | 0.0137 |
| 40.0 | 0.1473 | 0.1422 | -0.0051 | 0.0088 |
| 65.0 | 0.3507 | 0.3441 | -0.0066 | 0.0128 |
| 65.0 | 0.3422 | 0.3511 | 0.0090 | 0.0140 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1.0 | 0.9206 | 15.8 | 0.00584 | 6.61 | 14.9 |
| 2.0 | 0.8927 | 15.3 | 0.00567 | 6.61 | 14.9 |
| 3.0 | 0.8823 | 15.1 | 0.00560 | 6.61 | 14.8 |
| 4.0 | 0.8777 | 15.0 | 0.00557 | 6.62 | 14.8 |
| 5.0 | 0.8750 | 15.0 | 0.00555 | 6.61 | 14.7 |
| 6.0 | 0.8724 | 14.9 | 0.00554 | 6.61 | 14.5 |
| 7.0 | 0.8722 | 14.9 | 0.00554 | 6.59 | 14.2 |
| 8.0 | 0.8710 | 14.9 | 0.00553 | 6.59 | 14.0 |
| 9.0 | 0.8696 | 14.9 | 0.00552 | 6.59 | 14.0 |
| 10.0 | 0.8693 | 14.9 | 0.00552 | 6.59 | 14.0 |

Change in the last 5.0 min: -0.7 %

Ended after 10.0 min: settled (last 5 values of M, every 60 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.79 | 1 | 1.1000 | 1.1097 | 0.0097 | 0.008 | 0.0229 | 0.383 | 2.84 | 41.8 | 6.59 | 14.0 | yes |
| Reference before | 28.80 | 2 | 1.1002 | 1.1012 | 0.0010 | 0.001 | 0.0168 | 0.376 | 2.83 | 41.8 | 6.59 | 14.0 | yes |
| Reference before | 28.80 | 3 | 1.0930 | 1.0889 | -0.0041 | -0.003 | 0.0200 | 0.346 | 2.79 | 41.8 | 6.59 | 14.0 | yes |
| Plateau | 15.01 | 1 | 0.9393 | 0.9294 | -0.0100 | -0.008 | 0.0073 | 0.432 | 2.40 | 41.9 | 6.59 | 14.0 | yes |
| Plateau | 15.00 | 2 | 0.9322 | 0.9334 | 0.0012 | 0.001 | 0.0169 | 0.469 | 2.41 | 41.9 | 6.57 | 14.0 | yes |
| Plateau | 15.00 | 3 | 0.9364 | 0.9420 | 0.0055 | 0.004 | 0.0139 | 0.442 | 2.43 | 41.9 | 6.59 | 14.0 | yes |
| Plateau | 28.79 | 1 | 1.0957 | 1.0951 | -0.0006 | -0.000 | 0.0230 | 0.345 | 2.80 | 41.4 | 6.57 | 14.0 | yes |
| Plateau | 28.79 | 2 | 1.0995 | 1.1006 | 0.0012 | 0.001 | 0.0261 | 0.395 | 2.82 | 41.4 | 6.57 | 14.0 | yes |
| Plateau | 28.80 | 3 | 1.1119 | 1.1209 | 0.0089 | 0.007 | 0.0177 | 0.384 | 2.86 | 41.4 | 6.57 | 14.0 | yes |
| Plateau | 40.05 | 1 | 1.2420 | 1.2237 | -0.0183 | -0.015 | 0.0111 | 0.437 | 3.08 | 41.3 | 6.57 | 14.0 | yes |
| Plateau | 40.01 | 2 | 1.2461 | 1.2321 | -0.0139 | -0.012 | 0.0133 | 0.331 | 3.09 | 41.3 | 6.57 | 14.0 | yes |
| Plateau | 39.99 | 3 | 1.2456 | 1.2365 | -0.0091 | -0.008 | 0.0113 | 0.404 | 3.10 | 41.3 | 6.57 | 14.0 | yes |
| Reference between | 28.82 | 1 | 1.0938 | 1.0919 | -0.0018 | -0.002 | 0.0273 | 0.345 | 2.80 | 41.4 | 6.57 | 14.0 | yes |
| Reference between | 28.81 | 2 | 1.0857 | 1.0836 | -0.0021 | -0.002 | 0.0283 | 0.360 | 2.78 | 41.4 | 6.57 | 14.0 | yes |
| Reference between | 28.79 | 3 | 1.0999 | 1.0975 | -0.0024 | -0.002 | 0.0184 | 0.367 | 2.80 | 41.4 | 6.57 | 14.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.9360 | 0.0036 | 1.772 | 0.00594 | 0.00525 | ± 0.00024 | 6 | 0.38 % | 0.9975 | 0.00524 | 241 |
| 28.8 | 3/3 | 1.1024 | 0.0085 | 1.868 | 0.00700 | 0.00554 | ± 0.00025 | 6 | 0.36 % | 0.9946 | 0.00551 | 230 |
| 40.0 | 3/3 | 1.2446 | 0.0022 | 1.839 | 0.00790 | 0.00545 | ± 0.00024 | 6 | 0.37 % | 1.0003 | 0.00545 | 232 |
| 65.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % | — | — | — |

## Anchor 28.8 km/h
no valid comparison (reference before or after missing)

| t s | F_roll N | k |
|---|---|---|
| 898 | 1.858 | 1.0000 |
| 987 | 1.868 | 0.9946 |
| 1046 | 1.848 | 1.0055 |

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W23 Step 10 stopped: FAULT: tire pressure drop
- W06 Run aborted in step 10: aborted by operator

## Raw data
/vmrr/continental-contact-speed-28-406-2026-12-12-1904/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
