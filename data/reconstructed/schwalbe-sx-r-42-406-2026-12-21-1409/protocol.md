# Measurement run schwalbe-sx-r-42-406-2026-12-21-1409

Tire: Schwalbe SX-R · ETRTO: 42-406 · Tube: Schwalbe 6A · Rim: Alexrims MD25 · Hub: Black hub, cooling towers (32 spokes, 15 mm thru-axle, brake cooling towers, no drive, black) · tube material butyl · rim inner width 25 mm, BSD 406 mm · Wheel mass 1445 g · J_wheel 0.0345 kg·m² (bifilar) · Pressure cold: 5.02 bar · after warm-up: 4.99 bar · Wheel load: 34.4 kg (337.8 N) = 33.00 kg without wheel, measured 2026-12-11-1542 + wheel 1.445 kg, weighed  
AirSpy temperature start: 15.2 °C · end: 15.0 °C · after warm-up: 15.0 °C · start 2026-12-21 14:09 · end 2026-12-21 14:30 · duration 21 min · firmware 2026-12-16 23:27:42 · controller FW 7.1 · speed source marks
Note: springs  
Online: https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-12-21-1409  

## Stand build
Stand revision: Drum 2.0: plywood drum, 15 mm film-faced, circumference 2.934 m (2026-12-07)

| Item | Value |
|---|---|
| Firmware | commit 6996bd39, built 2026-12-16 23:27:42 |
| Drum | circumference 2.9340 m, J 1.714 kg·m² (learned in 308 run-ups, drum and motor rotor) |
| Drum marks | 8 per revolution |
| Cell arm | 85.0 mm |

## Checks
| Check | Result | Value |
|---|---|---|
| Controller | ok | 41.9 V · no fault |
| Motor at controller | ok | Connected |
| Load cell | ok | responding · 20.5 % of full scale |
| Calibration | ok | 23.695 µN/count · 2026-12-02 17:27, direct |
| AirSpy | ok | AIRSPY-25680 · 5.02 bar · 15.2 °C · battery 35 % |
| Zeroing, wheel lifted | ok | tare 265495 counts · noise σ = 0.0034 N on F_roll (778 counts) |
| Zero point after the run | DRIFT (W14) | -0.685 N on F_roll |

## Calibration state
| Quantity | Value | Origin |
|---|---|---|
| N_per_count | 0.00002369 N/count | 23.695 µN/count · 2026-12-02 17:27, direct |
| A0 / B0 | 0.03984 Nm / 0.0002225 | pre-run of this run, before 0.04048 / — |
| A1 / B1 / J_wheel | 0.01014 / 0.00002245 / 0.0345 kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |
| Wheel circumference | 1.5230 m | speed ratio |

## Idle loss pre-run
| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |
|---|---|---|---|---|
| 15.0 | 0.0462 | 0.0513 | 0.0051 | 0.0165 |
| 15.0 | 0.0532 | 0.0532 | -0.0000 | 0.0130 |
| 28.8 | 0.1031 | 0.1055 | 0.0024 | 0.0224 |
| 28.8 | 0.1112 | 0.1113 | 0.0001 | 0.0217 |
| 40.0 | 0.1764 | 0.1568 | -0.0196 | 0.0096 |
| 40.0 | 0.1742 | 0.1634 | -0.0108 | 0.0150 |
| 65.0 | 0.3654 | 0.3706 | 0.0052 | 0.0178 |
| 65.0 | 0.3724 | 0.3675 | -0.0049 | 0.0104 |

## Warm-up 28.8 km/h
| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |
|---|---|---|---|---|---|
| 1.0 | 0.5769 | 9.9 | 0.00366 | 4.99 | 15.8 |
| 2.0 | 0.5616 | 9.6 | 0.00356 | 4.99 | 15.8 |
| 3.0 | 0.5583 | 9.6 | 0.00354 | 4.99 | 15.4 |
| 4.0 | 0.5582 | 9.6 | 0.00354 | 4.99 | 15.1 |
| 5.0 | 0.5557 | 9.5 | 0.00352 | 4.99 | 15.0 |
| 6.0 | 0.5540 | 9.5 | 0.00351 | 4.99 | 15.0 |
| 7.0 | 0.5541 | 9.5 | 0.00351 | 4.99 | 15.0 |
| 8.0 | 0.5520 | 9.5 | 0.00350 | 4.99 | 15.0 |
| 9.0 | 0.5501 | 9.4 | 0.00349 | 4.99 | 15.0 |
| 10.0 | 0.5506 | 9.4 | 0.00349 | 4.99 | 15.0 |

Ended after 10.0 min.

## Result per plateau
The stand's own result (/api/run, calc::plateauStat); u_A/M and ν_eff are not in the run state.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.5755 | 0.0004 | 1.040 | 0.00365 | 0.00308 | ± 0.00011 | 8 | — | 1.0000 | 0.00308 | — |
| 28.8 | 3/3 | 0.7239 | 0.0044 | 1.182 | 0.00459 | 0.00350 | ± 0.00011 | 8 | — | 1.0029 | 0.00351 | — |
| 40.0 | 3/3 | 0.8581 | 0.0024 | 1.246 | 0.00544 | 0.00369 | ± 0.00011 | 8 | — | 1.0054 | 0.00371 | — |
| 65.0 | 3/3 | 1.2223 | 0.0009 | 1.263 | 0.00775 | 0.00374 | ± 0.00012 | 8 | — | 1.0160 | 0.00380 | — |

## Idle loss pre/post
Post-run: only the mean per speed is in the run state.

| v km/h | post Nm | Δ on F_roll N |
|---|---|---|
| 15.0 | 0.0484 | 0.003 |
| 28.8 | 0.0987 | 0.018 |
| 40.0 | 0.1608 | 0.031 |
| 65.0 | 0.3607 | 0.018 |

## Warnings
- W14 Zero point shifted by -0.685 N on F_roll after the run: drift of cell, cable or preload

