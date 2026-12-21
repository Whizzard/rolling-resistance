# Measurement run continental-gp5000-s-tr-30-584-2026-12-08-1633

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0705 kg·m² (bifilar) · Pressure cold: 8.08 bar · after warm-up: — bar · Wheel load: 48.8 kg (478.6 N) = 47.72 kg without wheel, measured 2026-12-02-1732 + wheel 1.080 kg, weighed  
AirSpy temperature start: 13.0 °C · end: 13.0 °C · after warm-up: — °C · start 2026-12-08 16:33 · end 2026-12-08 16:33 · duration 3 min · firmware 2026-12-08 15:16:13 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Drum 2
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-08-1633/raw_continental-gp5000-s-tr-30-584-2026-12-08-1633.csv (sd)
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-08-1633  

**ABORTED: aborted by operator**

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit 4247a830, built 2026-12-08 15:16:13 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.735 kg·m² (learned in 4 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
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
| Load cell | ok | responding · 22.4 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-25680 · 8.08 bar · 13.0 °C · battery 27 % |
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
| J drum | 1.735 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 237569 counts | taken before the run (W20) |
| A0 / B0 | — Nm / — | pre-run of this run, before 0.15348 / 0.0000000 |
| A1 / B1 / J_wheel | — | not applied |
| Wheel circumference | 1.4635 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0000 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Anchor 28.8 km/h
no valid comparison (reference before or after missing)

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W06 Run aborted in step 3: aborted by operator

## Raw data
/vmrr/continental-gp5000-s-tr-30-584-2026-12-08-1633/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
