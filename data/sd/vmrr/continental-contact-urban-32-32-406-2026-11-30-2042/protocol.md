# Measurement run continental-contact-urban-32-32-406-2026-11-30-2042

Tire: Continental Contact Urban 32 · ETRTO: 32-406 · Tube: Ginkgo Latex · Rim: Alexrims MD25 · Hub: Black hub, cooling towers (32 spokes, 15 mm thru-axle, brake cooling towers, no drive, black) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1480 g · J_wheel 0.0382 kg·m² (bifilar) · Pressure cold: 6.14 bar · after warm-up: 6.14 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.1 °C · end: — °C · after warm-up: — °C · start 2026-11-30 20:42 · end 2026-11-30 20:54 · duration 11 min · firmware Nov 30 2026 20:19:52 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Pressure series 
Pressure series continental-contact-urban-32-32-406-2026-11-30-2026: pressure 2 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Raw data: /vmrr/continental-contact-urban-32-32-406-2026-11-30-2026/raw_continental-contact-urban-32-32-406-2026-11-30-2026.csv (sd)
Online: https://vmrr.de/logs/continental-contact-urban-32-32-406-2026-11-30-2042  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 5a5ceba0-dirty, built Nov 30 2026 20:19:52 |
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
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 0.2 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 4 s ago |
| Wheel Hall | ok | pulse 9 s ago |
| AirSpy | ok | AIRSPY-25680 · 7.02 bar · 14.0 °C · battery 39 % |
| Zeroing, wheel lifted | ok | tare 332863 counts · peak-to-peak 3916 counts (0.0174 N) · noise σ = 0.0038 N on F_roll (852 counts) |
| Zero point after the run | ok | -0.025 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 332863 counts | step 4 of this run |
| A0 / B0 | 0.11244 Nm / 0.0000000 | pre-run of this run, before 0.04703 / 0.0002469 |
| A1 / B1 / J_wheel | 0.00493 / 0.00002084 / 0.0382 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.00327 / 0.00001805 | Continental Contact Urban 32 · Ginkgo Latex · Alexrims MD25 · Black hub, cooling towers, 4.08 bar, run continental-contact-urban-32-32-4, same wheel |
| Wheel circumference | 1.4840 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.9 | 0.1116 | 0.1180 | 0.0064 | 0.0125 |
| 28.9 | 0.1133 | 0.1084 | -0.0049 | 0.0060 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 1.5167 | 26.9 | 0.00687 | 6.14 | — |
| 2 | 1.4404 | 25.5 | 0.00652 | 6.14 | — |
| 3 | 1.4218 | 25.2 | 0.00644 | 6.14 | — |
| 4 | 1.4147 | 25.1 | 0.00640 | 6.14 | — |
| 5 | 1.4100 | 25.0 | 0.00638 | 6.14 | — |
| 6 | 1.4070 | 24.9 | 0.00637 | 6.14 | — |
| 7 | 1.4061 | 24.9 | 0.00637 | 6.14 | — |

Change in the last 5 min: -2.4 %

Ended after 7 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.87 | 1 | 1.5736 | 1.5654 | -0.0082 | -0.007 | 0.0099 | 0.339 | 3.80 | 41.9 | 6.14 | — | yes |
| Plateau | 28.86 | 2 | 1.5742 | 1.5715 | -0.0027 | -0.002 | 0.0138 | 0.353 | 3.81 | 41.9 | 6.14 | — | yes |
| Plateau | 28.86 | 3 | 1.5716 | 1.5759 | 0.0042 | 0.004 | 0.0104 | 0.387 | 3.82 | 41.9 | 6.14 | — | yes |
| Plateau | 28.86 | 4 | 1.5708 | 1.5714 | 0.0006 | 0.001 | 0.0075 | 0.302 | 3.81 | 41.9 | 6.14 | — | yes |
| Plateau | 28.87 | 5 | 1.5700 | 1.5756 | 0.0055 | 0.005 | 0.0087 | 0.342 | 3.82 | 41.9 | 6.14 | — | yes |
| Plateau | 28.87 | 6 | 1.5727 | 1.5716 | -0.0011 | -0.001 | 0.0057 | 0.315 | 3.81 | 41.9 | 6.14 | — | yes |
| Plateau | 28.87 | 7 | 1.5734 | 1.5727 | -0.0007 | -0.001 | 0.0099 | 0.316 | 3.81 | 41.9 | 6.14 | — | yes |
| Plateau | 28.86 | 8 | 1.5741 | 1.5704 | -0.0037 | -0.003 | 0.0111 | 0.357 | 3.81 | 41.9 | 6.14 | — | yes |
| Plateau | 28.86 | 9 | 1.5708 | 1.5723 | 0.0016 | 0.001 | 0.0102 | 0.339 | 3.81 | 41.9 | 6.14 | — | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.5723 | 0.0016 | 3.105 | 0.00712 | 0.00636 | ± 0.00012 | 8 | 0.04 % | 1.0014 | 0.00637 | 6 |

## Anchor 28.8 km/h
ΔM -0.0004 Nm · ΔCrr -0.00000 · 0.001 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 598 | 3.107 | 1.0000 |
| 609 | 3.102 | 1.0014 |
| 619 | 3.106 | 1.0003 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1124 | 0.0017 | 0.1160 | 0.0022 | 0.008 |

## Warnings
- W26 Firmware 5a5ceba0-dirty not committed: source of this run not reproducible
- W12 Idle loss from one speed (28.9 km/h): 0.1124 Nm, valid only there
- W23 Step 9 stopped: FAULT: tire pressure drop
- W23 Step 9 stopped: FAULT: tire pressure drop

## Raw data
/vmrr/continental-contact-urban-32-32-406-2026-11-30-2042/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
