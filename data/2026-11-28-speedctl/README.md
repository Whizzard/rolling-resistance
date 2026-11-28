# Speed control and spin zero, 2026-11-28

Console telemetry (`j`, every 200 ms) over USB, no wheel on the drum, arm free on the cable.
Columns: time since the log start, drum speed, inner setpoint, duty, motor and input current
(input current computed by the VESC 4.x), bus voltage, raw load-cell counts (zero at rest
about 330 000; 2.668e-5 N/count).

| File | Firmware setting | What |
|---|---|---|
| `ramp1.csv` | before: ramp 2 km/h/s, lead 1.5, slow duty-down | 0 → 28.8 km/h, coast |
| `ramp3.csv` | fast duty-down to the no-load duty, ramp 4, lead 1.5 | 0 → 28.8 → 60 km/h, stop |
| `ramp4.csv` | as ramp3, lead 4.0 | same |
| `ramp5.csv` | lead 2.3 | same |
| `ramp6.csv` | lead 2.3, approach 8 km/h (kept) | same |
| `spinzero.csv` | test build, console `Z` (spin zero 10 km/h forwards/backwards) | one attempt |

| Run | Peak at 28.8 | Peak at 60 | 1 → 27.3 km/h | 30 → 57 km/h | Peak cell force |
|---|---|---|---|---|---|
| ramp1 | 29.7 | — | 19.0 s | — | — |
| ramp3 | 29.3 | 60.6 | 19.4 s | 19.2 s | 29.3 N (60 % FS) |
| ramp4 | 31.0 | 62.2 | 9.0 s | 11.0 s | 44.2 N (90 % FS) |
| ramp5 | 30.1 | 61.4 | 11.8 s | 14.4 s | 36.3 N (74 % FS) |
| ramp6 | 29.8 | 61.1 | 14.6 s | 14.4 s | 35.7 N (73 % FS) |
