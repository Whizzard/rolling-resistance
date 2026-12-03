# Run timing

Machine times of the guided run as the stand has learned them (firmware calc/runtime.h):
per key the means of the last three completed runs, the estimate is their mean; before
the first run the start value from config.h (RT_*). A plateau change takes settle +
rate * |dv|, a point POINT / v. Read only: the stand keeps these in its flash and rewrites
this file at the end of every run.

Updated: 2026-12-02 11:58

| Key | Unit | Estimate | Last runs, newest first | Start value |
|---|---|---|---|---|
| settle | s | 21.00 | 15.00 · 15.00 · 33.01 | 15.00 |
| up | s/(km/h) | 0.93 | 1.71 · 0.83 · 0.25 | 0.60 |
| upload | s/(km/h) | 2.00 | 1.34 · 2.89 · 1.77 | 1.13 |
| down | s/(km/h) | 0.67 | 0.81 · 0.00 · 1.21 | 0.71 |
| stop | s/(km/h) | 0.46 | 0.38 · 0.47 · 0.52 | 0.41 |
| point | km/h s | 101.11 | 100.41 · 101.68 · 101.23 | 99.80 |
| warmup | s | 515.00 | 600.00 · 480.00 · 465.00 | 600.00 |
| wizup | s | 28.09 | 27.62 · 27.61 · 29.04 | 27.10 |
