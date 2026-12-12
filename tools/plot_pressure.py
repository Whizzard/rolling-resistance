#!/usr/bin/env python3
"""Tire pressure and drum speed over a run, from its raw stream: a small chart to judge a pressure
fault (drop, bleed overshoot, leak at speed) at a glance (builder 2026-12-12).

    python3 tools/plot_pressure.py data/sd/vmrr/<id>                     # -> <scratch>/<id>-pressure.svg/.png
    python3 tools/plot_pressure.py data/sd/vmrr/<id> --from 1000 --to 1120 --out /tmp/x.svg

Top: AirSpy pressure [bar] (P records). Bottom: drum speed [km/h] from the drum mark edges (D,
echoes left out) over SPEED_WIN_S, and the controller's target (C). Vertical lines: step changes
("run x.y"), plateaus, faults and stops from the note records (N). Times in s from the start of the
recording. No third-party packages: SVG by hand, a PNG next to it when ImageMagick is installed.
"""
import argparse
import json
import pathlib
import shutil
import subprocess
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from rawlog import decode   # noqa: E402  the one parser of the raw stream

SPEED_WIN_S = 1.0           # window for the drum speed from mark edges
W, H, ML, MR, MT, GAP = 900, 520, 56, 16, 28, 34
PH = (H - MT - GAP - 40) // 2   # height of each panel


def load(run):
    raw = next(run.glob("raw_*.csv"))
    meta = json.loads(next(run.glob("raw_*.json")).read_text())["setup"]
    recs, _, _ = decode(raw)
    per_mark = meta["drum_circumference_m"] / meta["marks_per_rev"]
    p, tgt, edges, notes = [], [], [], []
    for typ, r in recs:
        t = int(r[1]) / 1e6
        if typ == "P" and r[2]:
            p.append((t, float(r[2])))
        elif typ == "C" and r[2]:
            tgt.append((t, float(r[2])))
        elif typ == "D" and r[2] == "0":
            edges.append(t)
        elif typ == "N":
            notes.append((t, r[2]))
    v, i = [], 0
    for k, t in enumerate(edges):   # edges within the window before t
        while edges[i] < t - SPEED_WIN_S:
            i += 1
        if k - i >= 2:
            v.append((t, (k - i) * per_mark / (t - edges[i]) * 3.6))
    return p, tgt, v, notes


def mark(text):
    """Vertical line label for a note, None = not drawn."""
    if text.startswith("run "):
        return text[4:]
    for key, lab in (("FAULT", "FAULT"), ("step_stopped", None), ("W23", None), ("event plateau", "pl"),
                     ("Wheel lowered", "down"), ("Wheel lifted", "up"), ("event bleed", None)):
        if key in text:
            if lab == "pl":
                return text.split("target=")[1].split()[0] + " km/h" if "target=" in text else "plateau"
            return lab
    return None


def svg(p, tgt, v, notes, t0, t1, title):
    x = lambda t: ML + (t - t0) / max(t1 - t0, 1e-9) * (W - ML - MR)
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" font-family="Helvetica,Arial" font-size="11">',
           f'<rect width="{W}" height="{H}" fill="white"/>',
           f'<text x="{ML}" y="18" font-size="13" font-weight="bold">{title}</text>']

    def panel(top, series, unit, colours):
        ys = [y for s in series for _, y in s if t0 <= _ <= t1] or [0, 1]
        lo, hi = min(ys), max(ys)
        pad = (hi - lo) * 0.08 or 0.5
        lo, hi = lo - pad, hi + pad
        y = lambda val: top + PH - (val - lo) / (hi - lo) * PH
        out.append(f'<rect x="{ML}" y="{top}" width="{W - ML - MR}" height="{PH}" fill="none" stroke="#bbb"/>')
        for k in range(5):
            val = lo + (hi - lo) * k / 4
            out.append(f'<line x1="{ML}" x2="{W - MR}" y1="{y(val):.1f}" y2="{y(val):.1f}" stroke="#eee"/>'
                       f'<text x="{ML - 4}" y="{y(val) + 4:.1f}" text-anchor="end" fill="#555">{val:.1f}</text>')
        out.append(f'<text x="{ML - 4}" y="{top - 6}" text-anchor="end" fill="#555">{unit}</text>')
        for s, c in zip(series, colours):
            pts = " ".join(f"{x(t):.1f},{y(val):.1f}" for t, val in s if t0 <= t <= t1)
            if pts:
                out.append(f'<polyline points="{pts}" fill="none" stroke="{c}" stroke-width="1.6"/>')

    top1, top2 = MT + 12, MT + 12 + PH + GAP
    for t, text in notes:
        lab = mark(text)
        if lab is None or not t0 <= t <= t1:
            continue
        c = "#c0392b" if lab == "FAULT" else "#999"
        out.append(f'<line x1="{x(t):.1f}" x2="{x(t):.1f}" y1="{top1}" y2="{top2 + PH}" stroke="{c}" stroke-dasharray="3,3"/>'
                   f'<text x="{x(t) + 2:.1f}" y="{top2 + PH + 12}" fill="{c}" font-size="9" transform="rotate(35 {x(t) + 2:.1f} {top2 + PH + 12})">{lab}</text>')
    step = next((s for s in (1, 2, 5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000) if (t1 - t0) / s <= 12), 10000)
    for k in range(int(t0 // step) + 1, int(t1 // step) + 1):
        out.append(f'<text x="{x(k * step):.1f}" y="{top1 + PH + 13}" text-anchor="middle" fill="#555">{k * step}</text>')
    panel(top1, [p], "bar", ["#1f6fb2"])
    panel(top2, [tgt, v], "km/h", ["#bbb", "#2e8b57"])
    out.append(f'<text x="{W - MR}" y="{top1 - 6}" text-anchor="end" fill="#1f6fb2">tire pressure (AirSpy)</text>'
               f'<text x="{W - MR}" y="{top2 - 6}" text-anchor="end"><tspan fill="#2e8b57">drum speed</tspan>'
               f'<tspan fill="#999"> · target</tspan></text>'
               f'<text x="{W - MR}" y="{H - 4}" text-anchor="end" fill="#555">s from the start of the recording</text>')
    out.append("</svg>")
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("run", type=pathlib.Path, help="run directory with raw_*.csv and raw_*.json")
    ap.add_argument("--from", dest="t0", type=float, help="start [s]")
    ap.add_argument("--to", dest="t1", type=float, help="end [s]")
    ap.add_argument("--out", type=pathlib.Path, help="SVG path (default: <run>/../<id>-pressure.svg in the cwd)")
    a = ap.parse_args()
    p, tgt, v, notes = load(a.run)
    ts = [t for t, _ in p] + [t for t, _ in v]
    if not ts:
        sys.exit("no pressure and no drum speed in this raw stream")
    t0 = a.t0 if a.t0 is not None else min(ts)
    t1 = a.t1 if a.t1 is not None else max(ts)
    out = a.out or pathlib.Path(f"{a.run.name}-pressure.svg")
    out.write_text(svg(p, tgt, v, notes, t0, t1, a.run.name))
    print(out)
    if shutil.which("magick"):
        png = out.with_suffix(".png")
        subprocess.run(["magick", "-density", "144", str(out), str(png)], check=True)
        print(png)


if __name__ == "__main__":
    main()
