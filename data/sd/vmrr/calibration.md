# Calibration book

Written by the stand (firmware calib.cpp), one row per calibration. % FS = of the
cell's full scale. Linearity: largest residual of a load from the fitted line.

| Time | Method | Loads | Factor N/count | Before | Linearity % FS | Hysteresis % FS | Zero return % FS | L_cal mm | Cell arm mm | HX711 SPS (measured) | Gain pulses | Firmware |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 2026-11-27 14:55 | procedure | 4 | 0.00002364 | 0.00002321 | 0.026 | 0.006 | — | 340.0 | 85.0 | 80 (83.8) | 1 | f6ccf639-dirty |

## Direct calibration at the cell (since 2026-11-28)

Arm lifted, stirrup on the Bowden cable (in the zero), weights in the stirrup: F = m g.

| Time | Method | Loads | Max load kg | Factor N/count | Before | Linearity % FS | Linearity % of load | Hysteresis % FS | Zero return % FS | Cell arm mm | HX711 SPS (measured) | Gain pulses | Firmware |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 2026-11-28 12:42 | direct | 3 | 1.000 | 0.00002370 | 0.00002364 | 0.001 | 0.028 | — | — | 85.0 | 80 (84.0) | 1 | f071aa37-dirty |
| 2026-11-28 13:18 | direct | 3 | 1.000 | 0.00002370 | 0.00002370 | 0.001 | 0.014 | — | — | 85.0 | 80 (84.0) | 1 | f071aa37-dirty |
| 2026-12-02 17:27 | direct | 3 | 2.000 | 0.00002369 | 0.00002370 | 0.004 | 0.022 | — | — | 85.0 | 80 (83.8) | 1 | f28b0877-dirty |
