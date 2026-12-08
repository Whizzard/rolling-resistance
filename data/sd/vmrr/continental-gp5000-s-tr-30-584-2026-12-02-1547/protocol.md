# Measurement run continental-gp5000-s-tr-30-584-2026-12-02-1547

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0705 kg·m² (bifilar) · Pressure cold: 5.05 bar · after warm-up: 5.10 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 12.8 °C · end: 12.8 °C · after warm-up: 12.8 °C · start 2026-12-02 15:47 · end 2026-12-02 16:31 · duration 44 min · firmware 2026-12-02 15:44:03 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Real wheel
Pressure series continental-gp5000-s-tr-30-584-2026-12-02-1547: pressure 1 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-02-1547/raw_continental-gp5000-s-tr-30-584-2026-12-02-1547.csv (sd)
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-02-1547  

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit f28b0877-dirty, built 2026-12-02 15:44:03 |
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
| Load cell | ok | responding · 0.2 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| AirSpy | ok | AIRSPY-25680 · 5.05 bar · 12.8 °C · battery 33 % |
| Zeroing, wheel lifted | ok | tare 331175 counts · peak-to-peak 3798 counts (0.0169 N) · noise σ = 0.0044 N on F_roll (983 counts) |
| Zero point after the run | ok | -0.105 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 331175 counts | step 4 of this run |
| A0 / B0 | 0.13456 Nm / 0.0000000 | pre-run of this run, before 0.04995 / 0.0002494 |
| A1 / B1 / J_wheel | 0.00873 / 0.00003802 / 0.0705 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.00865 / 0.00003910 | Continental GP5000 S TR · Tubeless · Kinlin TL-21 584 · Drive hub 32, 6.06 bar, run continental-gp5000-s-tr-30-584-2026-12-02-1134, same wheel |
| Wheel circumference | 1.9875 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 28.9 | 0.1334 | 0.1304 | -0.0030 | 0.0070 |
| 28.9 | 0.1357 | 0.1326 | -0.0031 | 0.0115 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 1.0819 | 19.2 | 0.00490 | 5.09 | 13.0 |
| 2 | 1.0213 | 18.1 | 0.00462 | 5.10 | 12.9 |
| 3 | 1.0114 | 17.9 | 0.00458 | 5.12 | 13.0 |
| 4 | 1.0094 | 17.9 | 0.00457 | 5.12 | 13.0 |
| 5 | 1.0044 | 17.8 | 0.00455 | 5.12 | 13.0 |
| 6 | 1.0029 | 17.8 | 0.00454 | 5.12 | 13.0 |
| 7 | 1.0029 | 17.8 | 0.00454 | 5.10 | 13.0 |
| 8 | 1.0040 | 17.8 | 0.00454 | 5.12 | 12.8 |
| 9 | 1.0010 | 17.7 | 0.00453 | 5.10 | 12.8 |
| 10 | 0.9989 | 17.7 | 0.00452 | 5.10 | 12.8 |

Change in the last 5 min: -0.6 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Plateau | 28.85 | 1 | 1.1820 | 1.1825 | 0.0005 | 0.000 | 0.0133 | 0.457 | 2.95 | 41.9 | 5.12 | 12.4 | yes |
| Plateau | 28.86 | 2 | 1.1829 | 1.1860 | 0.0031 | 0.003 | 0.0110 | 0.383 | 2.95 | 41.9 | 5.12 | 12.3 | yes |
| Plateau | 28.86 | 3 | 1.1792 | 1.1829 | 0.0037 | 0.003 | 0.0089 | 0.407 | 2.95 | 41.9 | 5.12 | 12.3 | yes |
| Plateau | 28.88 | 4 | 1.1811 | 1.1835 | 0.0024 | 0.002 | 0.0069 | 0.365 | 2.95 | 41.9 | 5.12 | 12.3 | yes |
| Plateau | 28.88 | 5 | 1.1818 | 1.1798 | -0.0020 | -0.002 | 0.0094 | 0.347 | 2.94 | 41.9 | 5.12 | 12.2 | yes |
| Plateau | 28.87 | 6 | 1.1856 | 1.1810 | -0.0045 | -0.004 | 0.0112 | 0.382 | 2.94 | 41.9 | 5.10 | 12.2 | yes |
| Plateau | 28.87 | 7 | 1.1814 | 1.1773 | -0.0041 | -0.003 | 0.0108 | 0.399 | 2.94 | 41.9 | 5.12 | 12.1 | yes |
| Plateau | 28.86 | 8 | 1.1787 | 1.1777 | -0.0011 | -0.001 | 0.0083 | 0.370 | 2.94 | 41.9 | 5.12 | 12.1 | yes |
| Plateau | 28.86 | 9 | 1.1782 | 1.1821 | 0.0039 | 0.003 | 0.0086 | 0.409 | 2.95 | 41.9 | 5.12 | 12.1 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.1812 | 0.0023 | 2.209 | 0.00535 | 0.00452 | ± 0.00010 | 8 | 0.08 % | 0.9986 | 0.00452 | 15 |

## Anchor 28.8 km/h
ΔM -0.0019 Nm · ΔCrr -0.00001 · 0.004 N on F_roll (limit 0.03 N), last minus first third of the block

| t s | F_roll N | k |
|---|---|---|
| 846 | 2.210 | 1.0000 |
| 857 | 2.213 | 0.9986 |
| 867 | 2.205 | 1.0020 |

## Idle loss pre/post
Mean of 2 points per speed; spread = max − min within pre and post.

| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |
|---|---|---|---|---|---|
| 28.8 | 0.1346 | 0.0023 | 0.1212 | 0.0010 | 0.030 |

## Warnings
- W26 Firmware f28b0877-dirty not committed: source of this run not reproducible
- W12 Idle loss from one speed (28.9 km/h): 0.1346 Nm, valid only there

## Raw data
/vmrr/continental-gp5000-s-tr-30-584-2026-12-02-1547/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
