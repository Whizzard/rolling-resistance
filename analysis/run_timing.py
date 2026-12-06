#!/usr/bin/env python3
"""Machine times of the guided run from console logs (2026-11-29).

Start values of the remaining-time estimate (firmware/src/calc/runtime.h, config.h RT_*_START)
come from here, not from guesses. Reads the telemetry lines of tools/console.py logs
("<t>  # J <ms> actual=<kmh> ramp=<kmh> ... phase=<PHASE> ...") and the point lines, splits
them into phase segments and prints per log:

  settle  s, plateau change without a speed change (first point after the warm-up)
  up      s per km/h on top of settle, plateau change upwards, wheel lifted (idle loss)
  upload  s per km/h on top of settle, plateau change upwards, wheel on the drum
  down    s per km/h on top of settle, plateau change downwards
  stop    s per km/h, braking to standstill (COAST from > 5 km/h to IDLE)
  point   km/h * s per point (a point is a fixed number of revolutions: duration ~ 1/v)
  warmup  s, the long HOLD at the reference speed (spin-up included)
  wizup   s, wizard spin-up with the wheel resting until "Lift wheel now"

A plateau change takes settle + rate * |dv| (rate up, upload or down); measured from the end
of the last point to the first point at the new speed.

    python3 analysis/run_timing.py ~/Documents/rr-logs/console-2026-11-28-pressure-*.txt
"""
import re
import sys
from statistics import mean

from fwconfig import cfg

J = re.compile(r"^\s*([\d.]+)\s+# J \d+ actual=([-\d.]+) ramp=([-\d.]+) .*?phase=([A-Z_]+)")
PT = re.compile(r"^\s*([\d.]+)\s+\d+,POINT,\d+,([\d.]+),.*,(\w+)\s*$")


def segments(path):
    """[(phase, t0, t1, v0, v1, vmean, npoints)]"""
    rows, pts = [], []
    for line in open(path, encoding="utf-8", errors="replace"):
        m = J.match(line)
        if m:
            rows.append((float(m.group(1)), float(m.group(2)), m.group(4)))
            continue
        m = PT.match(line)
        if m:
            pts.append((float(m.group(1)), m.group(3)))
    segs, i = [], 0
    while i < len(rows):
        j = i
        while j + 1 < len(rows) and rows[j + 1][2] == rows[i][2]:
            j += 1
        t0, t1 = rows[i][0], rows[j + 1][0] if j + 1 < len(rows) else rows[j][0]
        vs = [r[1] for r in rows[i:j + 1]]
        mine = [k for t, k in pts if t0 <= t <= t1 + 0.3]
        segs.append((rows[i][2], t0, t1, rows[i][1], rows[j + 1][1] if j + 1 < len(rows) else rows[j][1], mean(vs), len(mine),
                     mine[0] if mine else ""))
        i = j + 1
    return segs


def timing(segs, settle0=cfg("RT_SETTLE_S")):
    out = {k: [] for k in ("settle", "up", "upload", "down", "stop", "point", "warmup", "wizup")}
    trans = []   # (seconds, dv, kind of the new point)
    prev = None  # (end time, mean v) of the last POINT or of the warm-up HOLD
    for k, s in enumerate(segs):
        ph, t0, t1, v0, v1, vm, n, kind = s
        d = t1 - t0
        if ph == "POINT" and n:
            if prev:
                trans.append((t0 - prev[0], vm - prev[1], kind))
            out["point"].append(d * vm / n)
            prev = (t1, vm)
        elif ph in ("SETTLE", "SPINUP"):
            pass   # inside a plateau change
        elif ph == "HOLD" and d > 120:
            out["warmup"].append(d)
            prev = (t1, vm)
        else:
            prev = None
            if ph == "COAST" and v0 > 5 and k + 1 < len(segs) and segs[k + 1][0] == "IDLE":
                out["stop"].append(d / v0)
            elif ph == "WIZ_SPINUP" and k + 1 < len(segs) and segs[k + 1][0] == "WIZ_LIFT":
                out["wizup"].append(d)
    out["settle"] = [t for t, dv, _ in trans if abs(dv) < 1]
    st = mean(out["settle"]) if out["settle"] else settle0
    for t, dv, kind in trans:
        if abs(dv) < 1:
            continue
        key = "down" if dv < 0 else ("upload" if kind == "measure" else "up")
        out[key].append(max(0.0, t - st) / abs(dv))
    return out


def main():
    allv = {}
    for p in sys.argv[1:]:
        t = timing(segments(p))
        cells = []
        for k, v in t.items():
            if v:
                allv.setdefault(k, []).append(mean(v))
            cells.append(f"{k} {mean(v):.2f} (n {len(v)})" if v else f"{k} -")
        print(p.split("/")[-1] + ": " + " | ".join(cells))
    print("last three logs with a value, mean:")
    for k, v in allv.items():
        print(f"  {k:7s} {mean(v[-3:]):.2f}   from {', '.join(f'{x:.2f}' for x in v[-3:])}")


if __name__ == "__main__":
    main()
