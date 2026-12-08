# Measurement run continental-gp5000-s-tr-30-584-2026-12-02-1717

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0705 kg·m² (bifilar) · Pressure cold: 3.15 bar · after warm-up: — bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 13.0 °C · after warm-up: — °C · start 2026-12-02 17:17 · end 2026-12-02 17:21 · duration 4 min · firmware 2026-12-02 17:12:02 · controller FW 7.1 · speed source marks
Tire state: not stated · thickness not measured  
Note: Real wheel
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-02-1717/raw_continental-gp5000-s-tr-30-584-2026-12-02-1717.csv (sd)
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-02-1717  

**ABORTED: aborted by operator**

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit f28b0877-dirty, built 2026-12-02 17:12:02 |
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
| Load cell | ok | responding · 0.0 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| AirSpy | ok | AIRSPY-25680 · 3.15 bar · 13.0 °C · battery 30 % |
| Zeroing, wheel lifted | ok | tare 329122 counts · peak-to-peak 11053 counts (0.0492 N) · noise σ = 0.0089 N on F_roll (2008 counts) |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 329122 counts | step 4 of this run |
| A0 / B0 | — Nm / — | pre-run of this run, before 0.13456 / 0.0000000 |
| A1 / B1 / J_wheel | — | not applied |
| Wheel circumference | 1.9875 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0000 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Anchor 28.8 km/h
no valid comparison (reference before or after missing)

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W26 Firmware f28b0877-dirty not committed: source of this run not reproducible
- W23 Step 6 stopped: STOP pressed
- W23 Step 6 stopped: STOP pressed
- W06 Run aborted in step 6: aborted by operator

## Raw data
/vmrr/continental-gp5000-s-tr-30-584-2026-12-02-1717/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
