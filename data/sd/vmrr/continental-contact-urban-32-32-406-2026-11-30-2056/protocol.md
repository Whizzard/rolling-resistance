# Measurement run continental-contact-urban-32-32-406-2026-11-30-2056

Tire: Continental Contact Urban 32 · ETRTO: 32-406 · Tube: Ginkgo Latex · Rim: Alexrims MD25 · Hub: Black hub, cooling towers (32 spokes, 15 mm thru-axle, brake cooling towers, no drive, black) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1480 g · J_wheel 0.0382 kg·m² (bifilar) · Pressure cold: 5.12 bar · after warm-up: 5.19 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 13.0 °C · after warm-up: 13.0 °C · start 2026-11-30 20:56 · end 2026-11-30 21:09 · duration 13 min · firmware Nov 30 2026 20:19:52 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Pressure series 
Raw data: /vmrr/continental-contact-urban-32-32-406-2026-11-30-2056/raw_continental-contact-urban-32-32-406-2026-11-30-2056.csv (sd)
Online: https://vmrr.de/logs/continental-contact-urban-32-32-406-2026-11-30-2056  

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
| Load cell | ok | responding · 0.1 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 5 s ago |
| Wheel Hall | ok | pulse 6 s ago |
| AirSpy | ok | AIRSPY-25680 · 5.12 bar · 13.0 °C · battery 38 % |
| Zeroing, wheel lifted | ok | tare 332825 counts · peak-to-peak 3323 counts (0.0148 N) · noise σ = 0.0037 N on F_roll (829 counts) |
| Zero point after the run | ok | 0.026 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 332825 counts | step 4 of this run |
| A0 / B0 | 0.11244 Nm / 0.0000000 | adopted (W02), before 0.11244 / 0.0000000 |
| A1 / B1 / J_wheel | 0.00493 / 0.00002084 / 0.0382 kg·m² | stored, same wheel (Continental Contact Urban 32 · Ginkgo Latex · Alexrims MD25 · Black hub, cooling towers, 7.02 bar, run continental-contact-urban-32-32-4), J measured (bifilar) |
| Wheel circumference | 1.4782 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 1.6428 | 29.2 | 0.00744 | 5.14 | 13.3 |
| 2 | 1.5596 | 27.6 | 0.00706 | 5.17 | 13.0 |
| 3 | 1.5345 | 27.2 | 0.00695 | 5.17 | 13.0 |
| 4 | 1.5253 | 27.0 | 0.00690 | 5.17 | 13.0 |
| 5 | 1.5195 | 26.9 | 0.00688 | 5.19 | 13.0 |
| 6 | 1.5161 | 26.9 | 0.00686 | 5.19 | 13.0 |
| 7 | 1.5143 | 26.8 | 0.00686 | 5.19 | 13.0 |
| 8 | 1.5112 | 26.8 | 0.00684 | 5.17 | 13.0 |
| 9 | 1.5110 | 26.8 | 0.00684 | 5.19 | 13.0 |
| 10 | 1.5077 | 26.7 | 0.00683 | 5.19 | 13.0 |

Change in the last 5 min: -0.8 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.89 | 1 | 1.6738 | 1.6658 | -0.0080 | -0.007 | 0.0078 | 0.392 | 4.02 | 41.9 | 5.19 | 13.0 | yes |
| Plateau | 28.86 | 2 | 1.6730 | 1.6667 | -0.0063 | -0.005 | 0.0057 | 0.360 | 4.02 | 41.9 | 5.19 | 13.0 | yes |
| Plateau | 28.85 | 3 | 1.6713 | 1.6701 | -0.0012 | -0.001 | 0.0825 | 0.758 | 4.03 | 41.9 | 5.19 | 13.0 | yes |
| Plateau | 28.84 | 4 | 1.6724 | 1.6809 | 0.0086 | 0.007 | 0.0108 | 0.370 | 4.06 | 41.9 | 5.19 | 13.0 | yes |
| Plateau | 28.87 | 5 | 1.6729 | 1.6779 | 0.0049 | 0.004 | 0.0119 | 0.362 | 4.04 | 41.9 | 5.19 | 13.0 | yes |
| Plateau | 28.87 | 6 | 1.6768 | 1.6776 | 0.0008 | 0.001 | 0.0123 | 0.357 | 4.04 | 41.9 | 5.19 | 13.0 | yes |
| Plateau | 28.87 | 7 | 1.6766 | 1.6727 | -0.0039 | -0.003 | 0.0132 | 0.360 | 4.03 | 41.9 | 5.19 | 13.0 | yes |
| Plateau | 28.86 | 8 | 1.6757 | 1.6730 | -0.0028 | -0.002 | 0.0067 | 0.360 | 4.04 | 41.9 | 5.19 | 13.0 | yes |
| Plateau | 28.86 | 9 | 1.6747 | 1.6741 | -0.0005 | -0.000 | 0.0090 | 0.411 | 4.03 | 41.9 | 5.19 | 13.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.6741 | 0.0019 | 3.329 | 0.00758 | 0.00682 | ± 0.00012 | 8 | 0.04 % | 0.9991 | 0.00681 | 6 |

## Anchor 28.8 km/h
ΔM 0.0030 Nm · ΔCrr 0.00001 · 0.007 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 692 | 3.326 | 1.0000 |
| 703 | 3.329 | 0.9991 |
| 713 | 3.332 | 0.9980 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.
Pre-run skipped: "pre" is the stored idle-loss model at the plateau speed.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1124 | — | 0.1153 | 0.0027 | 0.006 |

## Warnings
- W26 Firmware 5a5ceba0-dirty not committed: source of this run not reproducible

## Raw data
/vmrr/continental-contact-urban-32-32-406-2026-11-30-2056/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
