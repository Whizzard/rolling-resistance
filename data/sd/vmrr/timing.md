# Run timing

Machine times of the guided run as the stand has learned them (firmware calc/runtime.h):
per key the means of the last three completed runs, the estimate is their mean; before
the first run the start value from config.h (RT_*). A plateau change takes settle +
rate * |dv|, a point POINT / v. Read only: the stand keeps these in its flash and rewrites
this file at the end of every run.

Updated: 2026-11-29 19:27

| Key | Unit | Estimate | Last runs, newest first | Start value |
|---|---|---|---|---|
| settle | s | 15.00 | 15.00 · 15.00 · 15.00 | 15.00 |
| up | s/(km/h) | 0.90 | 0.96 · 0.78 · 0.96 | 0.60 |
| upload | s/(km/h) | 1.96 | 1.96 | 1.13 |
| down | s/(km/h) | 2.02 | 1.44 · 2.32 · 2.32 | 0.71 |
| stop | s/(km/h) | 0.49 | 0.52 · 0.48 · 0.45 | 0.41 |
| point | km/h s | 100.62 | 100.83 · 100.48 · 100.55 | 99.80 |
| warmup | s | 600.01 | 600.00 · 600.01 · 600.01 | 600.00 |
| wizup | s | 27.25 | 27.73 · 27.32 · 26.71 | 27.10 |
