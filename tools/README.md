# Host-side tools

Not part of the firmware. They run on the Mac or laptop and talk to the motor controller
over USB with the same packet protocol as over UART, so the framing here is the same as
in `firmware/src/vesc/packet.cpp`. The Python side of it lives once, in `vescproto.py`
(CRC-16/XMODEM, frame, receiver); `python3 tools/vescproto.py` runs its self-test.

They need **pyserial**. PlatformIO's environment already has it:

```sh
~/.platformio/penv/bin/python tools/vesc_console.py /dev/cu.usbmodem3041
```

## `console.py` — test-stand console over USB

Talks to the **ESP32**, not to the controller: the same command vocabulary as the web
UI and the serial console, logged with timestamps. For debugging and driving from the
computer without a browser.

```sh
~/.platformio/penv/bin/python tools/console.py i                  # state
~/.platformio/penv/bin/python tools/console.py j8 v15 sleep:6 c   # telemetry, start, release
~/.platformio/penv/bin/python tools/console.py ":faults"          # controller terminal, passed through
~/.platformio/penv/bin/python tools/console.py --watch 30         # read only
~/.platformio/penv/bin/python tools/console.py --get /vmrr/2026-11-26-1542 --out raw/   # files from the SD
```

`--get` fetches a file or a session directory from the SD card over USB (firmware
command `Gz`, only at standstill and outside a run): 32 kB chunks, heatshrink-compressed
on the stand (`firmware/lib/heatshrink`, about 3.5x on raw logs), as base64 lines with
CRC32; a damaged chunk is requested again. 5.6 MB in 156 s (2026-11-26). The limit is the
SD card itself: it reads about 48 kB/s over SPI at 10 MHz, whatever the block size; the
compression only shortens the line. Firmware without `Gz` gets the plain `G` transfer. Then `rawlog.py` splits the raw stream into one CSV per sensor.

Arguments are commands in order, `sleep:<s>` waits in between, `--log` writes the
capture to a file as well. `j<s>` is the firmware's live telemetry (one line every
200 ms), `:<text>` passes a text command to the controller's terminal, `><hex>` a raw
packet. Command table in [04-hardware](../docs/04-hardware.md) §14.1.

Found with it on 2026-11-23: the motor drew current but did not turn, ERPM stayed 0
while the current rose to 6.4 A. `:hall_analyze 10` and `:foc_openloop 10 300` showed
sensors and power stage in order; the fault was in the Hall table.

## `rawlog.py` — raw recordings to CSV

Splits a raw recording of the stand (`raw_<session>.csv`, one stream `type,t_us,fields`,
[10-firmware](../docs/10-firmware.md) §11.4) into one CSV per sensor with column names, exactly
like the CSV `.zip` download of the file browser does on the stand. For files fetched raw or
copied straight off the SD card. The metadata `raw_<session>.json` next to it (version, stand,
dimensions, calibration) goes into `<file>_info.txt` if present; a line cut off at the end is
skipped.

```
python3 tools/rawlog.py raw_2026-11-27-101500.csv [--out folder/]
```

## `reconstruct_run.py` — a run the stand never wrote, from its raw stream

The stand notes every measurement point in the raw stream (`event point_end ... m_nm=`, invalid
ones as W03). For the pressures of a cancelled series (W27) or the plateaus a Repeat threw away,
this writes a run directory under `data/reconstructed/<id>/` (points.csv with the series' header and
idle-loss pre-run, protocol.md with a `Reconstructed: ` line and the plateau speeds only);
`report_pdf` computes the result per plateau from the points with the firmware's
`calc::plateauStat`, `sync_runs.py` publishes it (a reconstructed directory wins over the stand's
one of the same id). vmrr.de marks it "reconstructed". Since 2026-12-13.

```
python3 tools/reconstruct_run.py --raw data/sd/vmrr/<series>/raw_<series>.csv \
    --template data/sd/vmrr/<a run of the series> --stage <id> [--stage <id> ...] [--before-repeat]
```

## `vmrr_api/` — upload API, admin area and parts list of vmrr.de

`vmrr_api.py` (systemd on the server, `deploy.sh`) takes the runs the stand uploads and publishes
them. Since 2026-12-13 it also owns the parts list (`parts.py`, `/admin/parts`), which the stand
pulls, and holds runs of an unknown wheel back until a wheel is assigned in `/admin`. `calc_cli.cpp`
gives it the firmware's run id, bifilar J and wheel-model check. Endpoints in the head of
`vmrr_api.py`. First deploy of the list: `PARTS=<the stand's /profiles.tsv> tools/vmrr_api/deploy.sh`.

## `record_ui.py` — record the web UI for a video of a run

For a video of a whole run (builder 2026-12-08): a camera films the stand, this records every
answer the web UI fetches (state, run, status, profiles), with the computer's time, read only and
without the control token. Press *Setup → Video → Sync mark* (console `k`) while the camera sees a
screen: every open page flashes white and then shows the mark's number and stand time; the raw log
gets `event video_sync n=<n>`. Then `render_ui.py` and `mix_video.py` below.

```
python3 tools/record_ui.py [--host 10.0.1.33] [--out data/video/ui_<date-time>.jsonl.gz]
```

`data/video/` stays local (git-ignored, builder 2026-12-08).

## `render_ui.py` — the web UI from a recording, as video

Runs the real `firmware/web/index.html` in headless Chrome under a fake clock and answers every
request with the recorded answer of that moment: the page paints what the operator's page painted,
sync flash included. About real time (92 s of run in 98 s, 10 fps, iPad size at 2x). Needs
Playwright in the repo's `.venv` (`.venv/bin/pip install playwright`) and Chrome.

```
.venv/bin/python tools/render_ui.py data/video/ui_<date-time>.jsonl.gz [--fps 10] [--size 1180x820] [--tab setup]
```

Writes `<recording>.mp4` and `<recording>.mp4.json` (time of frame 0).

## `mix_video.py` — camera and web UI by stage directions

Takes the camera files in order (GoPro chapters), finds the sync flashes in them (the white → black
jump of every mark, matched against the recorded marks; or `--cam-sync <s>` by hand), and cuts
by a script; sound is the camera's throughout. Times are relative to the first sync mark:

```
# time  layout    [where]       [size]
-0:05   cam
0:10    cam+web   right         40%
1:00    split
2:30    web+cam   bottom-left   30%
5:00    web
end 6:00
```

Layouts `cam`, `web`, `split` (camera left), `cam+web` / `web+cam` (big + inset); where `top`,
`bottom`, `left`, `right` and the four corners; size = width share of the inset. Tested on a
fake run (fake stand + generated camera chapters, 2026-12-08): camera and page within one poll
period (about 0.1 s).

```
python3 tools/mix_video.py script.txt --cam GX010123.MP4 GX020123.MP4 --ui data/video/ui_<date-time>.mp4 --out run.mp4
```

## `vesc_console.py` — drive the controller by hand

For the first trial run, before the firmware sits in between.

| Key | |
|---|---|
| ↑ / ↓ | setpoint ± 100 ERPM |
| → / ← | ± 1000 ERPM |
| space | **STOP**: drive de-energised, drum coasts |
| `0` | setpoint to zero |
| `q` | quit, stops first |

Displayed: speed, setpoint, bus voltage, motor and input current, duty, FET temperature
and the fault code in plain text.

**What makes it safe:**

- The setpoint is **only sent while the script is alive**. If it crashes or the window
  is closed, nothing more arrives and the controller shuts down after its own
  `timeout_msec`, the second, independent layer.
- **Dead-man**: 30 s without a key press and the setpoint goes to zero by itself. The
  remaining time runs as a countdown.
- On exit, also on Ctrl-C or an error, the drive is released.
- Capped at **± 2400 ERPM**, the same value as `VESC_ERPM_MAX` in `config.h`.
- Refuses to start while the controller reports a fault.

**What it is not:** an emergency stop. That one disconnects in hardware.

> With the controller's `timeout_brake_current` at 0, the factory default, "shut down"
> means **coast**, not brake. The drum then needs 3 to 6 minutes.

`--poles <n>` additionally converts to mechanical rpm. Without it there is **no**
conversion: a guessed pole count would give an invented speed.

## `vesc_backup.py` — save the configuration

Reads `mcconf` and `appconf` raw and stores them with a plain-text dump in
`hardware/vesc-backup/`. Read only. The backup from 2026-11-17 lies there.

## `flash_wlan.py` — firmware update over WLAN

Builds the firmware and sends it to the stand (standard library only). Needs a firmware with
`ota.h` on the stand and `OTA_KEY` in `firmware/src/secrets.h`; see
[10-firmware](../docs/10-firmware.md) §14.

```sh
python3 tools/flash_wlan.py            # build, send, confirm
python3 tools/flash_wlan.py --check    # what is running
```
