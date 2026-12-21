# Run timing

Machine times of the guided run as the stand has learned them (firmware calc/runtime.h):
per key the means of the last three completed runs, the estimate is their mean; before
the first run the start value from config.h (RT_*). A plateau change takes settle +
rate * |dv|, a point POINT / v. Read only: the stand keeps these in its flash and rewrites
this file at the end of every run.

Updated: 2026-12-21 14:30

| Key | Unit | Estimate | Last runs, newest first | Start value |
|---|---|---|---|---|
| settle | s | 15.00 | 15.00 · 15.00 · 15.00 | 15.00 |
| up | s/(km/h) | 1.00 | 0.97 · 1.03 · 0.99 | 0.60 |
| upload | s/(km/h) | 1.08 | 0.94 · 1.17 · 1.14 | 1.13 |
| down | s/(km/h) | 0.41 | 0.40 · 0.46 · 0.39 | 0.71 |
| stop | s/(km/h) | 0.41 | 0.39 · 0.36 · 0.48 | 0.41 |
| point | km/h s | 103.89 | 103.88 · 104.01 · 103.77 | 99.80 |
| warmup | s | 600.00 | 600.00 · 600.01 · 600.00 | 600.00 |
| wizup | s | 43.57 | 41.29 · 47.96 · 41.46 | 27.10 |
