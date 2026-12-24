# Measurement run continental-gp5000-s-tr-30-584-2026-12-24-0908

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0756 kg·m² (arm pendulum 2026-12-24 08:53) · Pressure cold: 7.06 bar · after warm-up: 7.02 bar · Wheel load: 34.1 kg (334.2 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.080 kg, weighed  
AirSpy temperature start: 16.0 °C · end: 15.0 °C · after warm-up: 15.0 °C · start 2026-12-24 09:08 · end 2026-12-24 09:29 · duration 22 min · firmware 2026-12-23 19:42:55 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: New drum 
Pressure series continental-gp5000-s-tr-30-584-2026-12-24-0908: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 4.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: set by hand. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-24-0908/raw_continental-gp5000-s-tr-30-584-2026-12-24-0908.csv (sd)
Raw data dropped: 0 bytes (W31)  
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-24-0908  

## Stand build
Stand revision: Stand 0.5: drum 2.0, wheel load by four constant-force springs instead of the 10 kg weight (2026-12-20)

| Item | Value |
|---|---|
| Firmware | commit ed200809, built 2026-12-23 19:42:55 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.689 kg·m² (learned in 361 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.8 values/s over the run, lowest point 83.5 values/s (0 of 29 points below 79.6), longest loop round in a point 17 ms, longest section run 15 ms |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 19.0 % of full scale |
| Calibration | ok | 23.573 µN/count · 2026-12-23 17:26, drum |
| AirSpy | ok | AIRSPY-10660 · 7.06 bar · 16.0 °C · battery 26 % |
| Zeroing, wheel lifted | ok | tare 240052 counts · peak-to-peak 3957 counts (0.0170 N) · noise σ = 0.0054 N on F_roll (1255 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.03 (limit 0.95), cell up to 89 % FS |
| Zero point after the run | DRIFT (W14) | -0.580 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002357 N/count | calibration of 2026-12-23 17:26 |
| Calibration record | 2026-12-23 17:26, drum, 3 load(s), linearity 0.024 % FS / 0.109 % of load, hysteresis 0.037 % FS, zero return 0.037 % FS, HX711 80 SPS gain pulses 1, cell arm 85.0 mm, drum lever 467.66 mm (string 1.40 mm) | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.689 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 240052 counts | step 4 of this run |
| A0 / B0 | 0.06696 Nm / 0.0002194 | pre-run of this run, before 0.00921 / 0.0002192 |
| A1 / B1 / J_wheel | 0.01334 / 0.00005761 / 0.0756 kg·m² | pre-run of this run (wheel spin-down), J measured (arm pendulum 2026-12-24 08:53) |
| Wheel circumference | 1.9981 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0791 | 0.0774 | -0.0018 | 0.0163 |
| 15.0 | 0.0776 | 0.0771 | -0.0005 | 0.0235 |
| 28.8 | 0.1360 | 0.1088 | -0.0271 | 0.0183 |
| 28.8 | 0.1352 | 0.1318 | -0.0034 | 0.0259 |
| 40.0 | 0.1961 | 0.1834 | -0.0127 | 0.0061 |
| 40.0 | 0.1943 | 0.1902 | -0.0041 | 0.0064 |
| 65.0 | 0.3926 | 0.3945 | 0.0020 | 0.0096 |
| 65.0 | 0.3935 | 0.3874 | -0.0060 | 0.0097 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1.0 | 0.7210 | 12.4 | 0.00462 | 7.02 | 16.0 |
| 2.0 | 0.7040 | 12.1 | 0.00451 | 7.02 | 15.1 |
| 3.0 | 0.7023 | 12.0 | 0.00450 | 7.02 | 15.0 |
| 4.0 | 0.7005 | 12.0 | 0.00449 | 7.02 | 15.0 |
| 5.0 | 0.6986 | 12.0 | 0.00448 | 7.02 | 15.0 |
| 6.0 | 0.6979 | 12.0 | 0.00447 | 7.02 | 15.0 |
| 7.0 | 0.7015 | 12.0 | 0.00450 | 7.02 | 15.0 |
| 8.0 | 0.6968 | 11.9 | 0.00446 | 7.02 | 15.0 |
| 9.0 | 0.6925 | 11.9 | 0.00444 | 7.02 | 15.0 |
| 10.0 | 0.6883 | 11.8 | 0.00441 | 7.02 | 15.0 |

Change in the last 5.0 min: -1.5 %

Ended after 10.0 min: settled (last 5 values of M, every 60 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.80 | 1 | 0.8865 | 0.8795 | -0.0070 | -0.006 | 0.0155 | 0.587 | 2.24 | 41.6 | 6.99 | 15.0 | yes |
| Reference before | 28.80 | 2 | 0.8903 | 0.8923 | 0.0020 | 0.002 | 0.0209 | 0.608 | 2.26 | 41.6 | 6.99 | 15.0 | yes |
| Reference before | 28.80 | 3 | 0.8889 | 0.8953 | 0.0064 | 0.005 | 0.0274 | 0.668 | 2.27 | 41.6 | 6.99 | 15.0 | yes |
| Plateau | 15.00 | 1 | 0.7443 | 0.7367 | -0.0075 | -0.006 | 0.0134 | 0.543 | 1.87 | 41.7 | 6.99 | 15.0 | yes |
| Plateau | 15.00 | 2 | 0.7389 | 0.7402 | 0.0014 | 0.001 | 0.0204 | 0.494 | 1.88 | 41.7 | 6.99 | 15.0 | yes |
| Plateau | 15.00 | 3 | 0.7436 | 0.7429 | -0.0007 | -0.001 | 0.0255 | 0.590 | 1.88 | 41.7 | 6.99 | 15.0 | yes |
| Plateau | 28.84 | 1 | 0.8918 | 0.8678 | -0.0240 | -0.021 | 0.0158 | 0.578 | 2.21 | 41.6 | 6.99 | 15.0 | yes |
| Plateau | 28.80 | 2 | 0.8912 | 0.8874 | -0.0038 | -0.003 | 0.0288 | 0.590 | 2.25 | 41.6 | 6.99 | 15.0 | yes |
| Plateau | 28.80 | 3 | 0.8983 | 0.8895 | -0.0088 | -0.008 | 0.0289 | 0.616 | 2.26 | 41.6 | 6.99 | 15.0 | yes |
| Plateau | 40.05 | 1 | 1.0406 | 1.0190 | -0.0216 | -0.019 | 0.0084 | 0.524 | 2.53 | 41.7 | 6.99 | 15.0 | yes |
| Plateau | 40.01 | 2 | 1.0409 | 1.0280 | -0.0129 | -0.011 | 0.0125 | 0.539 | 2.55 | 41.7 | 6.99 | 15.0 | yes |
| Plateau | 40.00 | 3 | 1.0357 | 1.0339 | -0.0018 | -0.002 | 0.0079 | 0.447 | 2.57 | 41.7 | 6.99 | 15.0 | yes |
| Plateau | 65.11 | 1 | 1.4533 | 1.4509 | -0.0024 | -0.002 | 0.0127 | 1.221 | 3.51 | 41.7 | 7.02 | 15.0 | yes |
| Plateau | 65.09 | 2 | 1.4501 | 1.4330 | -0.0171 | -0.016 | 0.0303 | 1.022 | 3.46 | 41.7 | 7.02 | 15.0 | yes |
| Plateau | 65.06 | 3 | 1.4505 | 1.4358 | -0.0147 | -0.014 | 0.0203 | 1.261 | 3.46 | 41.7 | 7.02 | 15.0 | yes |
| Reference between | 28.82 | 1 | 0.8924 | 0.8927 | 0.0004 | 0.000 | 0.0260 | 0.558 | 2.27 | 41.8 | 7.02 | 15.0 | yes |
| Reference between | 28.81 | 2 | 0.8919 | 0.8858 | -0.0061 | -0.005 | 0.0235 | 0.561 | 2.26 | 41.8 | 7.02 | 15.0 | yes |
| Reference between | 28.79 | 3 | 0.8906 | 0.8872 | -0.0033 | -0.003 | 0.0129 | 0.565 | 2.25 | 41.8 | 7.02 | 15.0 | yes |
| Reference after | 28.82 | 1 | 0.8749 | 0.8767 | 0.0017 | 0.002 | 0.0197 | 0.639 | 2.23 | 41.8 | 7.02 | 15.0 | yes |
| Reference after | 28.81 | 2 | 0.8793 | 0.8799 | 0.0007 | 0.001 | 0.0266 | 0.636 | 2.23 | 41.8 | 7.02 | 15.0 | yes |
| Reference after | 28.80 | 3 | 0.8738 | 0.8648 | -0.0090 | -0.009 | 0.0217 | 0.613 | 2.20 | 41.8 | 7.02 | 15.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one stand revision), forces above the largest calibration load (calibration book). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.7422 | 0.0029 | 1.336 | 0.00476 | 0.00400 | ± 0.00012 | 8 | 0.28 % | 0.9961 | 0.00398 | 39 |
| 28.8 | 3/3 | 0.8938 | 0.0039 | 1.476 | 0.00573 | 0.00442 | ± 0.00012 | 8 | 0.25 % | 0.9926 | 0.00438 | 32 |
| 40.0 | 3/3 | 1.0391 | 0.0029 | 1.552 | 0.00666 | 0.00464 | ± 0.00012 | 8 | 0.24 % | 0.9942 | 0.00462 | 28 |
| 65.0 | 3/3 | 1.4513 | 0.0018 | 1.632 | 0.00930 | 0.00488 | ± 0.00013 | 8 | 0.23 % | 1.0103 | 0.00494 | 27 |

## Anchor 28.8 km/h
ΔM -0.0126 Nm · ΔCrr -0.00008 · 0.027 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 927 | 1.465 | 1.0000 |
| 1006 | 1.476 | 0.9926 |
| 1065 | 1.471 | 0.9957 |
| 1153 | 1.438 | 1.0189 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0784 | 0.0015 | 0.0732 | 0.0040 | 0.011 |
| 28.8 | 0.1356 | 0.0008 | 0.1218 | 0.0020 | 0.029 |
| 40.0 | 0.1952 | 0.0018 | 0.1831 | 0.0006 | 0.026 |
| 65.0 | 0.3930 | 0.0009 | 0.3810 | 0.0009 | 0.026 |

## Warnings
- W28 Automatic pressure change given up: AirSpy lost while letting air out (nan bar, target 6.06)
- W14 Zero point shifted by -0.580 N on F_roll over the rest of the series

## Raw data
/vmrr/continental-gp5000-s-tr-30-584-2026-12-24-0908/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
