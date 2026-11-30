# Measurement run michelin-radial-40-406-2026-11-29-1721

Tire: Michelin Radial · ETRTO: 40-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1835 g · J_wheel 0.0558 kg·m² (bifilar) · Pressure cold: 5.96 bar · after warm-up: — bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.1 °C · end: 13.1 °C · tire temperature after warm-up: — °C · start 2026-11-29 17:21 · end 2026-11-29 17:21 · duration 0 min · firmware Nov 29 2026 11:55:21 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Retest after fixing drum #2
Raw data: /vmrr/michelin-radial-40-406-2026-11-29-1721/raw_michelin-radial-40-406-2026-11-29-1721.csv (sd)
Online: https://vmrr.de/logs/michelin-radial-40-406-2026-11-29-1721  

**ABORTED: aborted by operator**

## Stand build
Stand revision: not entered (Setup)

| Item | Value |
|---|---|
| Firmware | commit a90a6d59, built Nov 29 2026 11:55:21 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.940 kg·m² (calculated) |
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
| Load cell | ok | responding · 0.8 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 6 s ago |
| Wheel Hall | ok | pulse 0 s ago |
| AirSpy | MISSING | several sensors in range: choose one (AirSpy icon) |
| Zeroing, wheel lifted | ok | tare — counts · peak-to-peak 0 counts (0.0000 N) · noise σ = — N on F_roll (— counts) |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 354526 counts | taken before the run (W20) |
| A0 / B0 | — Nm / — | pre-run of this run, before 0.12528 / 0.0002466 |
| A1 / B1 / J_wheel | — | not applied |
| Wheel circumference | 1.4963 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0000 | config.h |

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W06 Run aborted in step 1: aborted by operator

## Raw data
/vmrr/michelin-radial-40-406-2026-11-29-1721/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
