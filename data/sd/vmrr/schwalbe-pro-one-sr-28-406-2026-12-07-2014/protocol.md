# Measurement run schwalbe-pro-one-sr-28-406-2026-12-07-2014

Tire: Schwalbe Pro One SR · ETRTO: 28-406 · Tube: Tubeless · Rim: Schwer · Hub: Sturmey Archer 90/36 (36 spokes, 15 mm thru-axle, brake drum without cooling fins, no drive, silver) · tube material tubeless · rim inner width 28 mm, BSD 406 mm · Wheel mass 1245 g · J_wheel 0.0279 kg·m² (bifilar) · Pressure cold: 7.89 bar · after warm-up: — bar · Wheel load: 49.0 kg (480.2 N) = 47.72 kg without wheel, measured 2026-12-02-1732 + wheel 1.245 kg, weighed  
AirSpy temperature start: — °C · end: — °C · after warm-up: — °C · start 2026-12-07 20:14 · end 2026-12-07 20:14 · duration 0 min · firmware 2026-12-07 20:13:18 · controller FW 7.1 · speed source controller
Tire state: already ridden · thickness not measured  
Note: Drum 2
Raw data: /vmrr/schwalbe-pro-one-sr-28-406-2026-12-07-2014/raw_schwalbe-pro-one-sr-28-406-2026-12-07-2014.csv (sd)
Online: https://vmrr.de/logs/schwalbe-pro-one-sr-28-406-2026-12-07-2014  

**ABORTED: aborted by operator**

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 8e72dec0, built 2026-12-07 20:13:18 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.820 kg·m² (measured from the ramps; calculated 1.940) |
| Drum marks | 8 per revolution, 8 seen, revolution from every 8th edge, echo filter 35 % |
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
| Load cell | ok | responding · 19.0 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | MISSING | no current value: turn the wheel, wait for fresh values |
| Zeroing, wheel lifted | ok | tare — counts · peak-to-peak 0 counts (0.0000 N) · noise σ = — N on F_roll (— counts) |
| End-stop test, spin-ups | not judged |  |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 271193 counts | taken before the run (W20) |
| A0 / B0 | — Nm / — | pre-run of this run, before 0.07758 / 0.0000000 |
| A1 / B1 / J_wheel | — | not applied |
| Wheel circumference | 1.4593 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0000 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Anchor 28.8 km/h
no valid comparison (reference before or after missing)

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W06 Run aborted in step 1: aborted by operator

## Raw data
/vmrr/schwalbe-pro-one-sr-28-406-2026-12-07-2014/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
