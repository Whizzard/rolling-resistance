# Measurement run michelin-blue-flange-44-406-2026-11-30-1201

Tire: Michelin Blue Flange · ETRTO: 44-406 · Tube: Vittoria Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (36 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1360 g · J_wheel 0.0335 kg·m² (bifilar) · Pressure cold: 3.16 bar · after warm-up: 3.13 bar · Wheel load: 49.8 kg (488.4 N), entered  
AirSpy temperature start: 13.0 °C · end: 13.0 °C · after warm-up: 13.0 °C · start 2026-11-30 12:01 · end 2026-11-30 12:32 · duration 30 min · firmware Nov 30 2026 11:33:02 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Retest after fixing drum with different pressure
Raw data: /vmrr/michelin-blue-flange-44-406-2026-11-30-1201/raw_michelin-blue-flange-44-406-2026-11-30-1201.csv (sd)
Online: https://vmrr.de/logs/michelin-blue-flange-44-406-2026-11-30-1201  

**ABORTED: aborted by operator**

## Stand build
Stand revision: Drum 0.2: plate screwed again with more screws, smoother surface (2026-11-29)

| Item | Value |
|---|---|
| Firmware | commit 9dcf1608-dirty, built Nov 30 2026 11:33:02 |
| Drum | circumference 2.8420 m, Ø 904.6 mm, J 1.820 kg·m² (measured from the ramps; calculated 1.940) |
| Drum marks | 8 per revolution, 8 seen, revolution from index Hall, echo filter 35 % |
| Test-wheel pulses | 1 per revolution, echo filter 50 % |
| Load cell | 5 kg (nameplate not read), capacity 49.03 N; HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26, nominal 80 SPS, measured 83.9 values/s over the run |
| Cell arm | 85.0 mm |
| Wheel-load lever | empty (wheel, arm, fork at the axle) 6.97 kg, sliding weight 10.46 kg, pivot to axle 205.0 mm, weight at — |
| Motor | 15 pole pairs, kt 0.389 Nm/A (from the flux linkage), controller FW 7.1, relay brake wired |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 2.9 % of full scale |
| Calibration | ok | 23.696 µN/count · 2026-11-28 13:18, direct |
| Drum Hall | ok | pulse 2 s ago |
| Wheel Hall | ok | pulse 2 s ago |
| AirSpy | ok | AIRSPY-14203 · 3.16 bar · 13.0 °C · battery 24 % |
| Zeroing, wheel lifted | ok | tare 335679 counts · peak-to-peak 11299 counts (0.0503 N) · noise σ = 0.0139 N on F_roll (3116 counts) |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.8420 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002370 N/count | calibration of 2026-11-28 13:18 |
| Calibration record | 2026-11-28 13:18, direct, 3 load(s), linearity 0.001 % FS / 0.014 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum (cell) | 1.820 kg·m² ± 3.0 % | config.h, measured from the ramps; inertia correction per point |
| Tare | 335679 counts | step 4 of this run |
| A0 / B0 | 0.11593 Nm / 0.0000000 | adopted (W02), before 0.11593 / 0.0000000 |
| A1 / B1 / J_wheel | 0.00598 / 0.00001923 / 0.0335 kg·m² | stored, same wheel (Michelin Blue Flange · Vittoria Latex · Alexrims MD25 · Sturmey Archer 90, 4.03 bar, run michelin-blue-flange-44-406-2026-11-29-1830), J measured (bifilar) |
| Wheel circumference | 1.5405 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.9466 | 16.9 | 0.00429 | 3.16 | 13.4 |
| 2 | 0.9578 | 17.1 | 0.00434 | 3.15 | 13.1 |
| 3 | 0.9486 | 17.0 | 0.00429 | 3.15 | 13.0 |
| 4 | 0.9436 | 16.9 | 0.00427 | 3.15 | 13.0 |
| 5 | 0.9403 | 16.8 | 0.00426 | 3.15 | 13.0 |
| 6 | 0.9352 | 16.7 | 0.00423 | 3.15 | 13.0 |
| 7 | 0.9282 | 16.6 | 0.00420 | 3.15 | 13.0 |
| 8 | 0.9276 | 16.6 | 0.00420 | 3.15 | 13.0 |
| 9 | 0.9281 | 16.6 | 0.00420 | 3.15 | 13.0 |
| 10 | 0.9216 | 16.5 | 0.00417 | 3.13 | 13.0 |

Change in the last 5 min: -2.0 %

Ended after 10 min: settled (last 5 minute values of M within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W26 Firmware 9dcf1608-dirty not committed: source of this run not reproducible
- W02 Idle-loss model of unknown age adopted
- W06 Run aborted in step 10: aborted by operator

## Raw data
/vmrr/michelin-blue-flange-44-406-2026-11-30-1201/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
