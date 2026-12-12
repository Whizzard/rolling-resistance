# Raw log raw_continental-contact-speed-28-406-2026-12-12-1904

Recorded by the guided run `continental-contact-speed-28-406-2026-12-12-1904`.

`raw_continental-contact-speed-28-406-2026-12-12-1904.csv`: everything the sensors of the stand delivered, one record per line, raw values (no derived quantities), no header line. Version, stand, dimensions and calibration: `raw_continental-contact-speed-28-406-2026-12-12-1904.json`. Format: `docs/10-firmware.md` §11.4 of the stand repository.

Every line is `type,t_us,fields`, the type a single letter. `t_us` = µs since the start of the recording (64 bit, does not wrap). Edges may come a little out of order: sort by `t_us` where order matters. An empty field is unknown. Text is CSV-quoted.

| Type | Fields after t_us | Content |
|---|---|---|
| `S` | unix_s (s, local wall clock), micros (us, micros() of the ESP32) | sync: time anchor, first line, then every sync_ms |
| `D` | echo (1 = rejected as echo, 2 = withdrawn as crosstalk from a wheel edge) | drum mark edge (marks_per_rev per drum revolution) |
| `W` | echo (1 = rejected as echo, 2 = withdrawn as crosstalk from a wheel edge) | test wheel edge (wheel_marks_per_rev per revolution) |
| `H` | echo (1 = rejected as echo, 2 = withdrawn as crosstalk from a wheel edge) | motor Hall edge (motor_pole_pairs per motor revolution) |
| `T` | raw_counts (HX711 counts) | torque load cell, HX711 raw |
| `M` | erpm (1/min electrical), tacho (steps), duty (0..1), i_motor_A (A), i_in_A (A), v_in_V (V), t_fet_C (degC), t_motor_C (degC), fault (code), status (code) | motor controller (VESC) packet as received |
| `C` | target_kmh (km/h), duty_cmd (0..1), brake (1 = relays dropped out), phase (index into ctrl_phases) | control: speed controller, on change and with every sync |
| `P` | p_tire_bar (bar), t_tire_C (degC), battery_pct (%) | tire pressure sensor, empty = unknown |
| `G` | dropped_bytes (B) | gap: ring buffer was full, bytes of records dropped before this line |
| `N` | text (CSV-quoted) | note: message of the firmware; 'run <step>.<sub>' at every step change; 'event <name> key=value ...' (2026-11-29): plateau, settled, settle_giveup, point_begin, point_end, wheel_model, step_stopped, step_repeat, step_back, jfit |
| `B` | imu_us (us, micros() of the IMU board), gx (counts), gy (counts), gz (counts), ax (counts), ay (counts), az (counts) | bifilar pendulum IMU (LSM6DS3TR-C): t_us = packet received, imu_us = sample time; gyro and accel counts, scale PEND_GYRO_MDPS_LSB, PEND_ACC_MG_LSB in config.h |
| `L` | | axle load cells (planned): reserved, not yet written |

One type: `grep '^T,' raw_continental-contact-speed-28-406-2026-12-12-1904.csv`

```python
import pandas as pd
d = pd.read_csv("raw_continental-contact-speed-28-406-2026-12-12-1904.csv", header=None, names=range(12))
t = d[d[0] == "T"][[1, 2]].astype(int)   # t_us, raw_counts
```

One CSV per type with column names: `python3 tools/rawlog.py raw_continental-contact-speed-28-406-2026-12-12-1904.csv`, or *CSV .zip* in the file browser of the stand.
