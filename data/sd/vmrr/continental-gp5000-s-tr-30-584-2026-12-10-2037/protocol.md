# Measurement run continental-gp5000-s-tr-30-584-2026-12-10-2037

Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Rim: Kinlin TL-21 584 · Hub: Drive hub 32 (32 spokes, 19 mm thru-axle, brake none, drive wheel, silver) · tube material tubeless · rim inner width 21 mm, BSD 584 mm · Wheel mass 1080 g · J_wheel 0.0705 kg·m² (bifilar) · Pressure cold: 5.74 bar · after warm-up: 5.75 bar · Wheel load: 48.8 kg (478.6 N) = 47.72 kg without wheel, measured 2026-12-02-1732 + wheel 1.080 kg, weighed  
AirSpy temperature start: 15.0 °C · end: 15.0 °C · after warm-up: 14.9 °C · start 2026-12-10 20:37 · end 2026-12-10 20:43 · duration 6 min · firmware 2026-12-10 14:15:01 · controller FW 7.1 · speed source marks
Tire state: new · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series continental-gp5000-s-tr-30-584-2026-12-10-2017: pressure 2 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: set by hand. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/continental-gp5000-s-tr-30-584-2026-12-10-2017/raw_continental-gp5000-s-tr-30-584-2026-12-10-2017.csv (sd)
Online: https://vmrr.de/logs/continental-gp5000-s-tr-30-584-2026-12-10-2037  

**ABORTED: aborted by operator**

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit 4bbb98f8, built 2026-12-10 14:15:01 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.757 kg·m² (learned in 35 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution (learned from the motor), 8 seen, revolution from every n-th edge, echo filter 35 % |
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
| Load cell | ok | responding · 19.9 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-25680 · 6.96 bar · 15.4 °C · battery 29 % |
| Zeroing, wheel lifted | ok | tare 244593 counts · peak-to-peak 5017 counts (0.0216 N) · noise σ = 0.0066 N on F_roll (1540 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.08 (limit 0.95), cell up to 88 % FS |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.757 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 244593 counts | step 4 of this run |
| A0 / B0 | 0.06419 Nm / 0.0002215 | pre-run of this run, before 0.04794 / 0.0002203 |
| A1 / B1 / J_wheel | 0.01318 / 0.00005419 / 0.0705 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| A1 / B1 before | 0.01226 / 0.00004173 | Continental GP5000 S TR · Tubeless · Kinlin TL-21 584 · Drive hub 32, 7.79 bar, run continental-gp5000-s-tr-30-584-2026-12-09-1503, same wheel |
| Wheel circumference | 2.0015 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0050 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0699 | 0.0853 | 0.0154 | 0.0196 |
| 15.0 | 0.0819 | 0.0860 | 0.0041 | 0.0252 |
| 28.8 | 0.1271 | 0.1371 | 0.0100 | 0.0222 |
| 28.8 | 0.1318 | 0.1339 | 0.0021 | 0.0236 |
| 40.1 | 0.1980 | 0.1805 | -0.0175 | 0.0174 |
| 40.0 | 0.1989 | 0.1836 | -0.0154 | 0.0214 |
| 65.0 | 0.3893 | 0.3929 | 0.0036 | 0.0085 |
| 65.0 | 0.3952 | 0.3904 | -0.0047 | 0.0148 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1 | 0.9213 | 15.8 | 0.00412 | 5.75 | 14.8 |

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W11 Warm-up cut short after 1 min
- W23 Step 10 stopped: FAULT: tire pressure drop
- W23 Step 10 stopped: FAULT: tire pressure drop
- W27 Pressure series cancelled: 1 finished pressures without post-run, not written
- W06 Run aborted in step 10: aborted by operator

## Raw data
/vmrr/continental-gp5000-s-tr-30-584-2026-12-10-2037/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
