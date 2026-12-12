# Measurement run continental-contact-speed-28-406-2026-12-12-2015

Tire: Continental Contact Speed · ETRTO: 28-406 · Tube: Ginkgo Latex · Rim: Alexrims MD25 · Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver) · tube material latex · rim inner width 25 mm, BSD 406 mm · Wheel mass 1400 g · J_wheel estimated · Pressure cold: 3.60 bar · after warm-up: 3.63 bar · Wheel load: 34.4 kg (337.3 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.400 kg, weighed  
AirSpy temperature start: 14.0 °C · end: 14.0 °C · after warm-up: 14.0 °C · start 2026-12-12 20:15 · end 2026-12-12 21:40 · duration 84 min · firmware 2026-12-12 18:44:02 · controller FW 7.1 · speed source marks
Tire state: already ridden · thickness not measured  
Note: Drum 2, testing lift, pressure
Pressure series continental-contact-speed-28-406-2026-12-12-1937: pressure 4 (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared; warm-up, measurement and zero check are this pressure's own. "Pressure cold" is the pressure set before this warm-up.  
Automatic series to 3.00 bar, step 1.00 bar, window ±0.10 bar. This pressure: let out by the valve servo at 15.0 km/h, nominal 4.01 bar, wheel not lifted, air volume 0.84 l, valve 4.054 cm³ per turn. Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  
Raw data: /vmrr/continental-contact-speed-28-406-2026-12-12-1937/raw_continental-contact-speed-28-406-2026-12-12-1937.csv (sd)
Online: https://vmrr.de/logs/continental-contact-speed-28-406-2026-12-12-2015  

**ABORTED: aborted by operator**

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit 728eb8b9, built 2026-12-12 18:44:02 |
| Drum | circumference 2.9340 m, Ø 933.9 mm, J 1.555 kg·m² (learned in 155 run-ups, drum and motor rotor) |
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
| Load cell | ok | responding · 21.5 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-14203 · 7.01 bar · 15.0 °C · battery 21 % |
| Zeroing, wheel lifted | ok | tare 246098 counts · peak-to-peak 1174 counts (0.0051 N) · noise σ = 0.0016 N on F_roll (362 counts) |
| End-stop test, spin-ups | ok | cell/motor at least 1.09 (limit 0.95), cell up to 89 % FS |
| Zero point after the run | not checked |  |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| U drum | 2.9340 m | settings |
| L cell arm | 0.0850 m | settings, at calibration 0.0850 m |
| N_per_count | 0.00002369 N/count | calibration of 2026-12-02 17:27 |
| Calibration record | 2026-12-02 17:27, direct, 3 load(s), linearity 0.004 % FS / 0.022 % of load, HX711 80 SPS gain pulses 1, cell arm 85.0 mm | settings, calibration book /vmrr/calibration.md (SD and flash) |
| J drum | 1.555 kg·m² ± 5.0 % | learned in the run-ups; inertia correction per point |
| Tare | 246098 counts | step 4 of this run |
| A0 / B0 | 0.05985 Nm / 0.0002232 | pre-run of this run, before 0.01799 / 0.0002211 |
| A1 / B1 / J_wheel | 0.02241 / 0.00003988 / 0.0612 kg·m² | pre-run of this run (wheel spin-down), J ESTIMATED (WHEEL_J_FACTOR) |
| A1 / B1 before | 0.02224 / 0.00004156 | Continental Contact Speed · Ginkgo Latex · Alexrims MD25 · Sturmey Archer 90, 6.61 bar, run continental-contact-speed-28-406-2026-12-12-, same wheel |
| Wheel circumference | 1.4251 m | speed ratio |
| Type B relative | k 0.0020 · L 0.0012 · N 0.0050 · p 0.0100 · bearing 0.0065 · wheel 0.0350 · remount 0.0115 · drift 0.50·|k−1| | config.h |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0753 | 0.0724 | -0.0030 | 0.0169 |
| 15.0 | 0.0786 | 0.0786 | 0.0000 | 0.0145 |
| 28.8 | 0.1255 | 0.1233 | -0.0022 | 0.0294 |
| 28.8 | 0.1234 | 0.1351 | 0.0117 | 0.0260 |
| 40.0 | 0.1880 | 0.1957 | 0.0077 | 0.0098 |
| 40.0 | 0.1889 | 0.1926 | 0.0037 | 0.0126 |
| 65.0 | 0.3928 | 0.3957 | 0.0030 | 0.0180 |
| 65.0 | 0.3930 | 0.3879 | -0.0051 | 0.0136 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 0.5 | 1.1718 | 20.1 | 0.00744 | 3.63 | 14.0 |
| 1.0 | 1.1680 | 20.0 | 0.00741 | 3.63 | 14.0 |
| 1.5 | 1.1606 | 19.9 | 0.00737 | 3.63 | 14.0 |
| 2.0 | 1.1553 | 19.8 | 0.00733 | 3.63 | 14.0 |

Ended after 2.0 min: settled (last 4 values of M, every 30 s, within 0.025 Nm, AirSpy temperature rise at most 0.2 K/min).

## Measurement points
Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.

| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Reference before | 28.80 | 1 | 1.4193 | 1.4205 | 0.0012 | 0.001 | 0.0234 | 0.337 | 3.43 | 41.8 | 3.63 | 14.0 | yes |
| Reference before | 28.80 | 2 | 1.4219 | 1.4217 | -0.0003 | -0.000 | 0.0193 | 0.325 | 3.42 | 41.8 | 3.65 | 14.0 | yes |
| Reference before | 28.80 | 3 | 1.4248 | 1.4273 | 0.0024 | 0.002 | 0.0164 | 0.339 | 3.44 | 41.8 | 3.60 | 14.0 | yes |
| Plateau | 15.00 | 1 | 1.2542 | 1.2501 | -0.0040 | -0.004 | 0.0226 | 0.403 | 3.02 | 41.9 | 3.63 | 14.0 | yes |
| Plateau | 15.00 | 2 | 1.2573 | 1.2594 | 0.0022 | 0.002 | 0.0152 | 0.419 | 3.03 | 41.9 | 3.65 | 14.0 | yes |
| Plateau | 15.00 | 3 | 1.2572 | 1.2534 | -0.0038 | -0.004 | 0.0152 | 0.431 | 3.02 | 41.9 | 3.65 | 14.0 | yes |
| Plateau | 28.90 | 1 | 1.4327 | 1.4087 | -0.0240 | -0.023 | 0.0216 | 0.348 | 3.40 | 41.8 | 3.65 | 14.0 | no |
| Plateau | 28.83 | 2 | 1.4316 | 1.4155 | -0.0160 | -0.015 | 0.0202 | 0.309 | 3.40 | 41.8 | 3.65 | 14.0 | yes |
| Plateau | 28.80 | 3 | 1.4308 | 1.4303 | -0.0005 | -0.000 | 0.0197 | 0.356 | 3.44 | 41.8 | 3.65 | 14.0 | yes |
| Plateau | 40.08 | 1 | 1.5980 | 1.5844 | -0.0136 | -0.013 | 0.0238 | 0.407 | 3.79 | 41.8 | 3.65 | 14.0 | yes |
| Plateau | 40.04 | 2 | 1.6053 | 1.5899 | -0.0154 | -0.014 | 0.0098 | 0.359 | 3.81 | 41.8 | 3.65 | 14.0 | yes |
| Plateau | 40.01 | 3 | 1.5968 | 1.5842 | -0.0127 | -0.012 | 0.0164 | 0.464 | 3.80 | 41.8 | 3.65 | 14.0 | yes |
| Reference between | 28.80 | 1 | 1.4151 | 1.4177 | 0.0026 | 0.002 | 0.0205 | 0.357 | 3.42 | 41.8 | 3.63 | 14.0 | yes |
| Reference between | 28.80 | 2 | 1.4202 | 1.4204 | 0.0002 | 0.000 | 0.0188 | 0.353 | 3.42 | 41.8 | 3.63 | 14.0 | yes |
| Reference between | 28.81 | 3 | 1.4168 | 1.4171 | 0.0002 | 0.000 | 0.0144 | 0.360 | 3.43 | 41.8 | 3.63 | 14.0 | yes |

## Result per plateau
u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.2562 | 0.0018 | 2.366 | 0.00797 | 0.00701 | ± 0.00030 | 5 | 0.16 % | 0.9960 | 0.00698 | 190 |
| 28.8 | 2/3 | 1.4312 | 0.0006 | 2.479 | 0.00909 | 0.00735 | ± 0.00031 | 5 | 0.19 % | 0.9922 | 0.00729 | 187 |
| 40.0 | 3/3 | 1.6000 | 0.0046 | 2.505 | 0.01016 | 0.00743 | ± 0.00031 | 5 | 0.15 % | 0.9978 | 0.00741 | 183 |
| 65.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % | — | — | — |

## Anchor 28.8 km/h
no valid comparison (reference before or after missing)

| t s | F_roll N | k |
|---|---|---|
| 142 | 2.459 | 1.0000 |
| 219 | 2.479 | 0.9922 |
| 276 | 2.449 | 1.0041 |

## Idle loss pre/post
Post-run not driven (W05).

## Warnings
- W03 Point 28.9 km/h #1 invalid: net dv/dt -0.023 km/h/s
- W23 Step 10 stopped: FAULT: tire pressure drop
- W27 Pressure series cancelled: 3 finished pressures without post-run, not written
- W06 Run aborted in step 8: aborted by operator

## Raw data
/vmrr/continental-contact-speed-28-406-2026-12-12-2015/points.csv · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok
