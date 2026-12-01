# Measurement run continental-contact-urban-32-32-406-2026-11-30-1957

Tire: Continental Contact Urban 32 · ETRTO: 32-406 · Tube: Ginkgo Latex · Rim: Alexrims MD25 · Hub: Black hub, cooling towers (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, black) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1480 g · J_wheel 0.0382 kg·m² (bifilar) · Pressure cold: 4.08 bar · after warm-up: 4.13 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 14.0 °C · end: 13.6 °C · after warm-up: 13.2 °C · start 2026-11-30 19:57 · end 2026-11-30 20:23 · duration 26 min · firmware Nov 30 2026 19:36:59 · controller FW 7.1 · speed source marks
Tire state: not stated · thickness not measured  
Note: New tire 
Raw data: /vmrr/continental-contact-urban-32-32-406-2026-11-30-1957/raw_continental-contact-urban-32-32-406-2026-11-30-1957.csv (sd)
Online: https://vmrr.de/logs/continental-contact-urban-32-32-406-2026-11-30-1957  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit b095d5fc-dirty, built Nov 30 2026 19:36:59 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.820 kg·m² (measured from the ramps; calculated 1.940) |
| Drum marks | 8 per revolution, 8 seen, revolution from counting only (no index), echo filter 35 % |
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
| Load cell | ok | responding · 0.1 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 6 s ago |
| Wheel Hall | ok | pulse 3 s ago |
| AirSpy | due, done | AIRSPY-25680 · 4.08 bar · +1 other in range |
| Zeroing, wheel lifted | ok | tare 327291 counts · peak-to-peak 6145 counts (0.0274 N) · noise σ = 0.0047 N on F_roll (1046 counts) |
| Zero point after the run | ok | 0.002 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 327291 counts | step 4 of this run |
| A0 / B0 | 0.05685 Nm / 0.0002507 | pre-run of this run, before 0.13500 / 0.0000000 |
| A1 / B1 / J_wheel | 0.00327 / 0.00001805 / 0.0382 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| Wheel circumference | 1.4662 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0726 | 0.0779 | 0.0053 | 0.0077 |
| 15.0 | 0.0731 | 0.0681 | -0.0051 | 0.0058 |
| 28.9 | 0.1394 | 0.1416 | 0.0022 | 0.0094 |
| 28.9 | 0.1391 | 0.1358 | -0.0033 | 0.0082 |
| 40.1 | 0.2127 | 0.2116 | -0.0011 | 0.0087 |
| 40.1 | 0.2133 | 0.2081 | -0.0052 | 0.0094 |
| 60.1 | 0.3970 | 0.4028 | 0.0058 | 0.0135 |
| 60.1 | 0.3958 | 0.3947 | -0.0011 | 0.0084 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 1.7895 | 32.0 | 0.00810 | 4.10 | 13.1 |
| 2 | 1.7723 | 31.4 | 0.00802 | 4.13 | 13.1 |
| 3 | 1.7339 | 30.7 | 0.00785 | 4.13 | 13.1 |
| 4 | 1.7186 | 30.5 | 0.00778 | 4.13 | 13.1 |
| 5 | 1.7118 | 30.3 | 0.00775 | 4.13 | 13.5 |
| 6 | 1.7084 | 30.3 | 0.00773 | 4.13 | 13.6 |
| 7 | 1.7042 | 30.2 | 0.00771 | 4.13 | 13.6 |
| 8 | 1.7003 | 30.1 | 0.00770 | 4.13 | 13.6 |
| 9 | 1.6991 | 30.1 | 0.00769 | 4.13 | 13.3 |
| 10 | 1.6964 | 30.1 | 0.00768 | 4.13 | 13.2 |

Change in the last 5 min: -0.9 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.86 | 1 | 1.8797 | 1.8755 | -0.0043 | -0.004 | 0.0094 | 0.387 | 4.45 | 41.9 | 4.13 | 13.1 | yes |
| Reference before | 28.85 | 2 | 1.8783 | 1.8800 | 0.0018 | 0.001 | 0.0082 | 0.402 | 4.45 | 41.9 | 4.13 | 13.1 | yes |
| Reference before | 28.87 | 3 | 1.8796 | 1.8856 | 0.0060 | 0.005 | 0.0074 | 0.425 | 4.47 | 41.9 | 4.13 | 13.1 | yes |
| Plateau | 15.03 | 1 | 1.6509 | 1.6475 | -0.0034 | -0.003 | 0.0096 | 0.311 | 3.92 | 41.9 | 4.13 | 13.1 | yes |
| Plateau | 15.04 | 2 | 1.6540 | 1.6550 | 0.0010 | 0.001 | 0.0063 | 0.369 | 3.94 | 41.9 | 4.12 | 13.1 | yes |
| Plateau | 15.05 | 3 | 1.6527 | 1.6535 | 0.0008 | 0.001 | 0.0062 | 0.294 | 3.94 | 41.9 | 4.12 | 13.1 | yes |
| Plateau | 28.87 | 1 | 1.9030 | 1.8916 | -0.0115 | -0.010 | 0.0190 | 0.400 | 4.48 | 41.9 | 4.13 | 13.0 | yes |
| Plateau | 28.86 | 2 | 1.8958 | 1.8963 | 0.0006 | 0.000 | 0.0088 | 0.338 | 4.50 | 41.9 | 4.13 | 13.0 | yes |
| Plateau | 28.86 | 3 | 1.8940 | 1.8975 | 0.0035 | 0.003 | 0.0097 | 0.350 | 4.50 | 41.9 | 4.12 | 13.0 | yes |
| Plateau | 40.09 | 1 | 2.0780 | 2.0660 | -0.0120 | -0.010 | 0.0065 | 0.449 | 4.89 | 41.8 | 4.13 | 13.0 | yes |
| Plateau | 40.08 | 2 | 2.0752 | 2.0701 | -0.0051 | -0.004 | 0.0079 | 0.456 | 4.90 | 41.8 | 4.13 | 13.0 | yes |
| Plateau | 40.06 | 3 | 2.0835 | 2.0758 | -0.0077 | -0.006 | 0.0135 | 0.476 | 4.91 | 41.8 | 4.13 | 13.0 | yes |
| Plateau | 60.09 | 1 | 2.4030 | 2.4267 | 0.0237 | 0.020 | 0.0168 | 0.531 | 5.73 | 41.7 | 4.13 | 13.0 | yes |
| Plateau | 60.12 | 2 | 2.4049 | 2.4248 | 0.0199 | 0.016 | 0.0130 | 0.476 | 5.72 | 41.8 | 4.13 | 13.0 | yes |
| Plateau | 60.14 | 3 | 2.4019 | 2.4172 | 0.0153 | 0.013 | 0.0106 | 0.537 | 5.70 | 41.8 | 4.13 | 13.0 | yes |
| Reference between | 28.87 | 1 | 1.8669 | 1.8595 | -0.0074 | -0.006 | 0.0080 | 0.319 | 4.41 | 41.9 | 4.13 | 13.0 | yes |
| Reference between | 28.85 | 2 | 1.8675 | 1.8640 | -0.0034 | -0.003 | 0.0080 | 0.361 | 4.42 | 41.9 | 4.13 | 13.0 | yes |
| Reference between | 28.86 | 3 | 1.8691 | 1.8727 | 0.0036 | 0.003 | 0.0099 | 0.294 | 4.44 | 41.9 | 4.13 | 13.0 | yes |
| Reference after | 28.88 | 1 | 1.8192 | 1.8163 | -0.0029 | -0.002 | 0.0085 | 0.276 | 4.32 | 41.8 | 4.13 | 13.0 | yes |
| Reference after | 28.87 | 2 | 1.8230 | 1.8151 | -0.0080 | -0.007 | 0.0104 | 0.361 | 4.32 | 41.9 | 4.13 | 13.0 | yes |
| Reference after | 28.86 | 3 | 1.8210 | 1.8204 | -0.0007 | -0.001 | 0.0106 | 0.283 | 4.34 | 41.9 | 4.13 | 13.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.6526 | 0.0016 | 3.442 | 0.00748 | 0.00705 | ± 0.00015 | 8 | 0.12 % | 0.9949 | 0.00701 | 11 |
| 28.8 | 3/3 | 1.8976 | 0.0048 | 3.790 | 0.00859 | 0.00776 | ± 0.00016 | 8 | 0.11 % | 0.9893 | 0.00768 | 11 |
| 40.0 | 3/3 | 2.0789 | 0.0042 | 3.945 | 0.00941 | 0.00808 | ± 0.00016 | 8 | 0.11 % | 1.0006 | 0.00808 | 9 |
| 60.0 | 3/3 | 2.4033 | 0.0015 | 4.022 | 0.01088 | 0.00824 | ± 0.00020 | 8 | 0.11 % | 1.0294 | 0.00848 | 22 |

## Anchor 28.8 km/h
ΔM -0.0581 Nm · ΔCrr -0.00026 · 0.128 N on F_roll (limit 0.03 N), after minus before

| t s | F_roll N | k |
|---|---|---|
| 1010 | 3.749 | 1.0000 |
| 1132 | 3.790 | 0.9893 |
| 1223 | 3.724 | 1.0067 |
| 1365 | 3.621 | 1.0355 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 15.0 | 0.0729 | 0.0005 | 0.0646 | 0.0000 | 0.018 |
| 28.8 | 0.1393 | 0.0004 | 0.1250 | 0.0005 | 0.032 |
| 40.0 | 0.2130 | 0.0006 | 0.2021 | 0.0013 | 0.024 |
| 60.0 | 0.3964 | 0.0012 | 0.3814 | 0.0028 | 0.033 |

## Warnings
- W26 Firmware b095d5fc-dirty not committed: source of this run not reproducible
- W04 Anchor drift 0.128 N on F_roll between reference point before and after the plateaus

## Raw data
/vmrr/continental-contact-urban-32-32-406-2026-11-30-1957/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
