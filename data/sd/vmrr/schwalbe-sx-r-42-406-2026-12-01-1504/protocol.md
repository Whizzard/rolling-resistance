# Measurement run schwalbe-sx-r-42-406-2026-12-01-1504

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Schwalbe 6A · Rim: Alexrims MD25 · Hub: Black hub, cooling towers (32 spokes, 15 mm thru-axle, brake cooling towers, no drive, black) · tube material butyl · rim inner width 25 mm, BSD 406 mm · Wheel mass 1445 g · J_wheel 0.0345 kg·m² (bifilar) · Pressure cold: 5.99 bar · after warm-up: 6.01 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 12.1 °C · end: 12.9 °C · after warm-up: 12.1 °C · start 2026-12-01 15:04 · end 2026-12-01 15:25 · duration 21 min · firmware Nov 30 2026 20:57:51 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Butyl
Pressure series schwalbe-sx-r-42-406-2026-12-01-1504: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Raw data: /vmrr/schwalbe-sx-r-42-406-2026-12-01-1504/raw_schwalbe-sx-r-42-406-2026-12-01-1504.csv (sd)
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-12-01-1504  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 5a5ceba0-dirty, built Nov 30 2026 20:57:51 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.820 kg·m² (measured from the ramps; calculated 1.940) |
| Drum marks | 8 per revolution, 8 seen, revolution from counting only (no index), echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.9 values/s over the run |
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
| Zero point after the run | ok | 0.008 N on F_roll |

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
| 1 | 1.0142 | 18.0 | 0.00459 | 6.01 | 12.2 |
| 2 | 0.9921 | 17.6 | 0.00449 | 6.02 | 12.3 |
| 3 | 0.9872 | 17.5 | 0.00447 | 5.99 | 12.5 |
| 4 | 0.9828 | 17.4 | 0.00445 | 6.01 | 12.7 |
| 5 | 0.9832 | 17.4 | 0.00445 | 6.02 | 12.8 |
| 6 | 0.9815 | 17.4 | 0.00444 | 6.02 | 12.9 |
| 7 | 0.9796 | 17.4 | 0.00443 | 6.02 | 12.7 |
| 8 | 0.9779 | 17.3 | 0.00443 | 6.02 | 12.4 |
| 9 | 0.9768 | 17.3 | 0.00442 | 6.01 | 12.2 |
| 10 | 0.9780 | 17.3 | 0.00443 | 6.01 | 12.1 |

Change in the last 5 min: -0.5 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.84 | 1 | 1.1325 | 1.1344 | 0.0019 | 0.002 | 0.0103 | 0.605 | 2.86 | 41.9 | 6.01 | 12.0 | yes |
| Plateau | 28.86 | 2 | 1.1354 | 1.1424 | 0.0070 | 0.006 | 0.0149 | 0.550 | 2.88 | 41.9 | 6.01 | 12.1 | yes |
| Plateau | 28.87 | 3 | 1.1330 | 1.1348 | 0.0018 | 0.002 | 0.0859 | 0.886 | 2.86 | 41.9 | 6.01 | 12.2 | yes |
| Plateau | 28.87 | 4 | 1.1343 | 1.1252 | -0.0092 | -0.008 | 0.0113 | 0.596 | 2.84 | 41.9 | 6.01 | 12.2 | yes |
| Plateau | 28.85 | 5 | 1.1295 | 1.1269 | -0.0026 | -0.002 | 0.0113 | 0.639 | 2.85 | 41.9 | 6.02 | 12.2 | yes |
| Plateau | 28.86 | 6 | 1.1314 | 1.1349 | 0.0035 | 0.003 | 0.0108 | 0.586 | 2.86 | 41.9 | 6.01 | 12.2 | yes |
| Plateau | 28.86 | 7 | 1.1331 | 1.1319 | -0.0012 | -0.001 | 0.0110 | 0.571 | 2.85 | 41.9 | 6.01 | 12.1 | yes |
| Plateau | 28.86 | 8 | 1.1307 | 1.1323 | 0.0016 | 0.001 | 0.0144 | 0.671 | 2.85 | 41.9 | 6.01 | 12.1 | yes |
| Plateau | 28.87 | 9 | 1.1286 | 1.1314 | 0.0028 | 0.002 | 0.0091 | 0.580 | 2.86 | 41.9 | 6.01 | 12.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.1321 | 0.0022 | 2.153 | 0.00512 | 0.00441 | ± 0.00009 | 8 | 0.08 % | 1.0020 | 0.00442 | 8 |

## Anchor 28.8 km/h
ΔM -0.0028 Nm · ΔCrr -0.00001 · 0.006 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 670 | 2.157 | 1.0000 |
| 681 | 2.152 | 1.0020 |
| 691 | 2.150 | 1.0029 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.
Pre-run skipped: "pre" is the stored idle-loss model at the plateau speed.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1150 | — | 0.1087 | 0.0040 | 0.014 |

## Warnings
- W26 Firmware 5a5ceba0-dirty not committed: source of this run not reproducible

## Raw data
/vmrr/schwalbe-sx-r-42-406-2026-12-01-1504/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
