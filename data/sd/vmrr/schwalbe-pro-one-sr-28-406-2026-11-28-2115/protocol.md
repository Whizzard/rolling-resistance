# Measurement run schwalbe-pro-one-sr-28-406-2026-11-28-2115

Tire: Schwalbe Pro One SR · ETRTO: 28-406 · Tube: Tubeless · Rim: Schwer · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material tubeless · rim inner width 28 mm, BSD 406 mm · Wheel mass 1245 g · J_wheel 0.0279 kg·m² (bifilar) · Pressure cold: 6.04 bar · after warm-up: — bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 11.0 °C · end: 11.8 °C · tire temperature after warm-up: — °C · start 2026-11-28 21:15 · end 2026-11-28 21:19 · duration 10 min · firmware Nov 28 2026 19:21:40 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Raw data: /vmrr/schwalbe-pro-one-sr-28-406-2026-11-28-2115/raw_schwalbe-pro-one-sr-28-406-2026-11-28-2115.csv (sd)
Online: https://vmrr.de/logs/schwalbe-pro-one-sr-28-406-2026-11-28-2115  

**ABORTED: aborted by operator**

## Stand build
Stand revision: not entered (Setup)

| Item | Value |
|---|---|
| Firmware | commit 2d95ceb1-dirty, built Nov 28 2026 19:21:40 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.940 kg·m² (calculated) |
| Drum marks | 8 per revolution, 9 seen, revolution from intermediate magnet, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.9 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | FW 7.01 · 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 0.5 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Cell arm | ok | 85.0 mm |
| Revolutions | ok | drum marks, 8 per revolution (source while turning in the header) |
| Tire pressure | ok | AIRSPY-25680 · 6.04 bar · 11.0 °C · battery 29 % |
| Plateaus | ok | 15.0 · 28.8 · 40.0 · 60.0 km/h, reference 28.8 before and after |
| Wheel load | ok | 488.4 N |
| Storage | ok | SD 0 % used · report and raw data |
| Zeroing, wheel lifted | ok | tare 350899 counts · peak-to-peak 4979 counts (0.0222 N) · noise σ = 0.0049 N on F_roll (1105 counts) |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.940 kg·m² ± 5 % | config.h, calculated; inertia correction per point |
| Tare | 350899 counts | step 4 of this run |
| A0 / B0 | 0.06189 Nm / 0.0001904 | pre-run of this run, before 0.01791 / 0.0002515 |
| A1 / B1 / J_wheel | — | not applied |
| Wheel circumference | 1.4690 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0000 | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.1 | 0.0206 | 0.0082 | -0.0123 | 0.0118 |
| 15.4 | 0.2331 | 0.0751 | -0.1580 | 0.4398 |
| 28.7 | 0.0788 | 0.1274 | 0.0485 | 0.0091 |
| 28.9 | 0.0774 | 0.1108 | 0.0334 | 0.0180 |
| 39.9 | 0.1549 | 0.1920 | 0.0371 | 0.0103 |
| 40.0 | 0.1568 | 0.2036 | 0.0469 | 0.0107 |
| 59.9 | 0.3376 | 0.3798 | 0.0422 | 0.0111 |
| 60.0 | 0.3349 | 0.3969 | 0.0620 | 0.0076 |

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W06 Run aborted in step 6: aborted by operator

## Raw data
/vmrr/schwalbe-pro-one-sr-28-406-2026-11-28-2115/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
