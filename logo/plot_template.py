#!/usr/bin/env python3
"""Plot/cut template: vmrr mark + "vmrr.de" + QR code, as closed outlines in mm.

As of 2026-12-18. For a cutting or pen plotter (HPGL via ~/git/plot): every shape is an outline,
strokes of the mark become their contours, the text is Comfortaa Bold (the vmrr.de font) as glyph
outlines, the QR modules are merged. Each colour layer is one boolean union, so nothing overlaps
and the knife never crosses a shape.

Output (next to this script):
  vmrr-plot.svg          both layers, filled, for the eye and as one plot
  vmrr-plot-ink.svg      ink layer only (mark, text, QR)
  vmrr-plot-accent.svg   accent layer only (the sector); same page, so the layers register

Needs: fonttools, brotli (woff2), skia-pathops; qrencode on the PATH.
  .venv/bin/python logo/plot_template.py [--height 40] [--url HTTPS://VMRR.DE]
"""
import argparse
import subprocess
from pathlib import Path

import pathops
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

HERE = Path(__file__).resolve().parent
FONT = Path.home() / "git/hosts/sites/vmrr.de/comfortaa-latin.woff2"  # self-hosted on vmrr.de
INK, ACCENT = "#16202a", "#2f6f99"  # logo/README.md

# Mark geometry, vmrr-mark.svg units (64 grid): wheel, sector, speed lines, road.
WHEEL_C, WHEEL_R, RING_W = (38.0, 28.0), 20.0, 4.0
SECTOR_R, HUB_R = 14.0, 3.0
SPEED = [((4, 20), (11, 20)), ((2, 30), (9, 30)), ((5, 40), (12, 40))]
SPEED_W = 3.0
ROAD = ((14, 52), (60, 52))
ROAD_W = 4.0

# Layout, as multiples of the mark height: the text on top, mark and QR side by side below it
GAP = 0.12          # between mark and QR, and between the text and that row
QR_H = 1.0          # QR edge = mark height
QR_ECC = "M"


def circle(cx, cy, r, ccw=False):
    """Closed circle as four cubics (pathops has no arcs)."""
    k = 0.5522847498 * r
    p = pathops.Path()
    pts = [(cx + r, cy), (cx, cy + r), (cx - r, cy), (cx, cy - r)]
    if ccw:
        pts = pts[::-1]
    p.moveTo(*pts[0])
    for i in range(4):
        a, b = pts[i], pts[(i + 1) % 4]
        ta = (-(a[1] - cy), a[0] - cx) if not ccw else ((a[1] - cy), -(a[0] - cx))
        tb = (-(b[1] - cy), b[0] - cx) if not ccw else ((b[1] - cy), -(b[0] - cx))
        p.cubicTo(a[0] + ta[0] / r * k, a[1] + ta[1] / r * k, b[0] - tb[0] / r * k, b[1] - tb[1] / r * k, *b)
    p.close()
    return p


def stroke_line(a, b, w):
    """Outline of a round-capped stroke a-b."""
    p = pathops.Path()
    p.moveTo(*a)
    p.lineTo(*b)
    p.stroke(w, pathops.LineCap.ROUND_CAP, pathops.LineJoin.ROUND_JOIN, 4)
    p.convertConicsToQuads()
    return p


def union(paths):
    out = pathops.Path()
    for p in paths:
        out = pathops.op(out, p, pathops.PathOp.UNION)
    return out


def mark():
    cx, cy = WHEEL_C
    ring = pathops.op(circle(cx, cy, WHEEL_R + RING_W / 2), circle(cx, cy, WHEEL_R - RING_W / 2),
                      pathops.PathOp.DIFFERENCE)
    ink = [ring, circle(cx, cy, HUB_R), stroke_line(*ROAD, ROAD_W)]
    ink += [stroke_line(a, b, SPEED_W) for a, b in SPEED]
    s = pathops.Path()  # quarter sector from 12 to 3 o'clock
    k = 0.5522847498 * SECTOR_R
    s.moveTo(cx, cy)
    s.lineTo(cx, cy - SECTOR_R)
    s.cubicTo(cx + k, cy - SECTOR_R, cx + SECTOR_R, cy - k, cx + SECTOR_R, cy)
    s.close()
    accent = pathops.op(s, circle(cx, cy, HUB_R), pathops.PathOp.DIFFERENCE)  # hub sits on top
    return union(ink), accent


def text(s, size):
    """Glyph outlines of s, baseline at y = 0, y down; returns (path, width)."""
    font = TTFont(FONT)
    font = instancer.instantiateVariableFont(font, {"wght": 700})
    upm = font["head"].unitsPerEm
    gs, cmap, hmtx = font.getGlyphSet(), font.getBestCmap(), font["hmtx"]
    sc = size / upm
    out, x = pathops.Path(), 0.0
    for ch in s:
        g = cmap[ord(ch)]
        p = pathops.Path()
        gs[g].draw(TransformPen(p.getPen(), (sc, 0, 0, -sc, x, 0)))
        out = pathops.op(out, p, pathops.PathOp.UNION, fix_winding=True)
        x += hmtx[g][0] * sc
    return out, x


def qr(url, edge):
    rows = subprocess.run(["qrencode", "-t", "ASCII", "-m", "0", "-l", QR_ECC, url],
                          check=True, capture_output=True, text=True).stdout.splitlines()
    grid = [[r[i] == "#" for i in range(0, len(r), 2)] for r in rows if r.strip()]
    n = len(grid)
    m = edge / n
    sq = []
    for y, row in enumerate(grid):
        for x, dark in enumerate(row):
            if dark:
                p = pathops.Path()
                p.moveTo(x * m, y * m)
                p.lineTo((x + 1) * m, y * m)
                p.lineTo((x + 1) * m, (y + 1) * m)
                p.lineTo(x * m, (y + 1) * m)
                p.close()
                sq.append(p)
    return union(sq), n, m


def moved(p, dx, dy, s=1.0):
    out = pathops.Path()
    p.draw(TransformPen(out.getPen(), (s, 0, 0, s, dx, dy)))
    return out


def d(p):
    pen = SVGPathPen(None, ntos=lambda v: f"{v:.3f}".rstrip("0").rstrip("."))
    p.draw(pen)
    return pen.getCommands()


def write(name, w, h, layers):
    body = "\n".join(f'  <path id="{lid}" fill="{col}" fill-rule="nonzero" stroke="none" d="{d(p)}"/>'
                     for lid, col, p in layers)
    (HERE / name).write_text(
        f'<?xml version="1.0" encoding="UTF-8"?>\n'
        f'<!-- vmrr.de plot template, logo/plot_template.py; outlines in mm -->\n'
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{w:.2f}mm" height="{h:.2f}mm" '
        f'viewBox="0 0 {w:.3f} {h:.3f}">\n{body}\n</svg>\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--height", type=float, default=40.0, help="mark height in mm")
    ap.add_argument("--url", default="HTTPS://VMRR.DE", help="QR content (upper case: alphanumeric mode, smaller code)")
    ap.add_argument("--text", default="vmrr.de")
    a = ap.parse_args()

    ink, accent = mark()
    x0, y0, x1, y1 = ink.bounds
    s = a.height / (y1 - y0)
    H = a.height
    ink, accent = moved(ink, -x0 * s, -y0 * s, s), moved(accent, -x0 * s, -y0 * s, s)
    x = (x1 - x0) * s + GAP * H

    q, n, m = qr(a.url, QR_H * H)
    q = moved(q, x, 0)
    w = x + QR_H * H

    t, _ = text(a.text, H)  # then scaled so the lettering spans the row below
    tb = t.bounds
    k = w / (tb[2] - tb[0])
    th = (tb[3] - tb[1]) * k
    t = moved(t, -tb[0] * k, -tb[1] * k, k)
    dy = th + GAP * H  # the row moves down under the text
    ink, accent, q = moved(ink, 0, dy), moved(accent, 0, dy), moved(q, 0, dy)
    h = dy + H
    ink_all = union([ink, t, q])

    write("vmrr-plot.svg", w, h, [("ink", INK, ink_all), ("accent", ACCENT, accent)])
    write("vmrr-plot-ink.svg", w, h, [("ink", INK, ink_all)])
    write("vmrr-plot-accent.svg", w, h, [("accent", ACCENT, accent)])
    print(f"{w:.1f} x {h:.1f} mm; QR {n}x{n} modules of {m:.2f} mm ({a.url}, ECC {QR_ECC}); "
          f"quiet zone: keep {4 * m:.1f} mm free around the QR when placing")


if __name__ == "__main__":
    main()
