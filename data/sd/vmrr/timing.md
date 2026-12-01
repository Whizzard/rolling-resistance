# Run timing

Machine times of the guided run as the stand has learned them (firmware calc/runtime.h):
per key the means of the last three completed runs, the estimate is their mean; before
the first run the start value from config.h (RT_*). A plateau change takes settle +
rate * |dv|, a point POINT / v. Read only: the stand keeps these in its flash and rewrites
this file at the end of every run.

Updated: 2026-12-01 15:25

| Key | Unit | Estimate | Last runs, newest first | Start value |
|---|---|---|---|---|
| settle | s | 21.84 | 15.00 · 33.01 · 17.50 | 15.00 |
| up | s/(km/h) | 0.59 | 0.83 · 0.25 · 0.70 | 0.60 |
| upload | s/(km/h) | 2.21 | 2.89 · 1.77 · 1.96 | 1.13 |
| down | s/(km/h) | 1.04 | 0.00 · 1.21 · 1.90 | 0.71 |
| stop | s/(km/h) | 0.47 | 0.47 · 0.52 · 0.41 | 0.41 |
| point | km/h s | 101.45 | 101.68 · 101.23 · 101.45 | 99.80 |
| warmup | s | 515.00 | 480.00 · 465.00 · 600.00 | 600.00 |
| wizup | s | 30.86 | 27.61 · 29.04 · 35.93 | 27.10 |
