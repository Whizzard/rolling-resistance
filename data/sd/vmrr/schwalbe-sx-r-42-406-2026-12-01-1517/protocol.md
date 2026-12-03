# Measurement run schwalbe-sx-r-42-406-2026-12-01-1517

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Schwalbe 6A · Rim: Alexrims MD25 · Hub: Black hub, cooling towers (32 spokes, 15 mm thru-axle, brake cooling towers, no drive, black) · tube material butyl · rim inner width 25 mm, BSD 406 mm · Wheel mass 1445 g · J_wheel 0.0345 kg·m² (bifilar) · Pressure cold: 4.02 bar · after warm-up: 4.03 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 12.7 °C · end: 12.9 °C · after warm-up: 12.0 °C · start 2026-12-01 15:17 · end 2026-12-01 15:25 · duration 8 min · firmware Nov 30 2026 20:57:51 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Butyl
Pressure series schwalbe-sx-r-42-406-2026-12-01-1504: pressure 2 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Raw data: /vmrr/schwalbe-sx-r-42-406-2026-12-01-1504/raw_schwalbe-sx-r-42-406-2026-12-01-1504.csv (sd)
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-12-01-1517  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 5a5ceba0-dirty, built Nov 30 2026 20:57:51 |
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
| AirSpy | ok | AIRSPY-25680 · 5.99 bar · 12.1 °C · battery 29 % |
| Zeroing, wheel lifted | ok | tare 335795 counts · peak-to-peak 2911 counts (0.0130 N) · noise σ = 0.0031 N on F_roll (705 counts) |
| Zero point after the run | ok | -0.213 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 335795 counts | step 4 of this run |
| A0 / B0 | 0.11502 Nm / 0.0000000 | adopted (W02), before 0.11502 / 0.0000000 |
| A1 / B1 / J_wheel | 0.00338 / 0.00001751 / 0.0345 kg·m² | stored, same wheel (Schwalbe SX-R · Schwalbe 6A · Alexrims MD25 · Black hub, cooling towers, 5.05 bar, run schwalbe-sx-r-42-406-2026-12-01-1442), J measured (bifilar) |
| Wheel circumference | 1.5077 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 1.2158 | 21.5 | 0.00550 | 4.02 | 12.8 |
| 2 | 1.1694 | 20.7 | 0.00529 | 4.02 | 12.7 |
| 3 | 1.1612 | 20.6 | 0.00526 | 4.03 | 12.3 |
| 4 | 1.1581 | 20.5 | 0.00524 | 4.03 | 12.0 |
| 5 | 1.1559 | 20.5 | 0.00523 | 4.03 | 12.1 |
| 6 | 1.1544 | 20.5 | 0.00523 | 4.03 | 12.0 |

Change in the last 5 min: -5.0 %

Ended after 6 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.88 | 1 | 1.3104 | 1.2937 | -0.0166 | -0.014 | 0.0091 | 0.586 | 3.21 | 41.9 | 4.03 | 12.1 | yes |
| Plateau | 28.85 | 2 | 1.3124 | 1.3048 | -0.0076 | -0.006 | 0.0131 | 0.505 | 3.23 | 41.9 | 4.03 | 12.2 | yes |
| Plateau | 28.84 | 3 | 1.3107 | 1.3117 | 0.0010 | 0.001 | 0.0085 | 0.525 | 3.25 | 41.9 | 4.03 | 12.1 | yes |
| Plateau | 28.86 | 4 | 1.3141 | 1.3194 | 0.0053 | 0.004 | 0.0133 | 0.458 | 3.26 | 41.9 | 4.03 | 12.1 | yes |
| Plateau | 28.87 | 5 | 1.3121 | 1.3125 | 0.0004 | 0.000 | 0.0095 | 0.568 | 3.25 | 41.9 | 4.03 | 12.1 | yes |
| Plateau | 28.87 | 6 | 1.3127 | 1.3066 | -0.0062 | -0.005 | 0.0103 | 0.597 | 3.23 | 41.9 | 4.03 | 12.1 | yes |
| Plateau | 28.86 | 7 | 1.3082 | 1.3071 | -0.0011 | -0.001 | 0.0130 | 0.540 | 3.24 | 41.9 | 4.03 | 12.0 | yes |
| Plateau | 28.86 | 8 | 1.3092 | 1.3114 | 0.0022 | 0.002 | 0.0083 | 0.518 | 3.25 | 41.9 | 4.03 | 12.0 | yes |
| Plateau | 28.86 | 9 | 1.3122 | 1.3072 | -0.0050 | -0.004 | 0.0108 | 0.555 | 3.24 | 41.9 | 4.03 | 12.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.3113 | 0.0019 | 2.549 | 0.00594 | 0.00522 | ± 0.00010 | 8 | 0.05 % | 0.9984 | 0.00521 | 7 |

## Anchor 28.8 km/h
ΔM -0.0013 Nm · ΔCrr -0.00001 · 0.003 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 382 | 2.549 | 1.0000 |
| 393 | 2.553 | 0.9984 |
| 403 | 2.546 | 1.0011 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.
Pre-run skipped: "pre" is the stored idle-loss model at the plateau speed.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1150 | — | 0.1087 | 0.0040 | 0.014 |

## Warnings
- W26 Firmware 5a5ceba0-dirty not committed: source of this run not reproducible

## Raw data
/vmrr/schwalbe-sx-r-42-406-2026-12-01-1517/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
