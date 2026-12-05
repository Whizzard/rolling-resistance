#!/usr/bin/env python3
"""Cutting layout for a new drum from one plywood sheet 2500 x 1250 x 15 mm (builder 2026-12-03).

Two discs, finished diameter 950 mm, and 920 mm on the last pages (builder 2026-12-04; 1000 mm until then), and from the offcuts ring segments 30 mm wide for the rim
between the discs. Cut on the band saw. 5 segments per ring (builder 2026-12-03; 6 were drawn too and
dropped), in stacks of parallel segments, so it is easy to mark. The discs in the corners, on the
same side or opposite (builder 2026-12-04): one page each, and both again with the segments only
horizontal or vertical on the sheet, and both with all segments pointing the same way.

The placements in drum-sheet.json come from a numerical search (2026-12-04), not from a proof:
more may fit. This script checks every clearance and the sheet edge, then draws.

    python3 hardware/drum_sheet.py          (needs numpy and matplotlib)

Produces hardware/drum-sheet.pdf.
"""
import json
import math
import os
import string

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.backends.backend_pdf import PdfPages
from matplotlib.patches import Circle, Polygon, Rectangle

W, H, T = 2500.0, 1250.0, 15.0      # sheet (builder)
D_FIN, RING = 950.0, 30.0          # finished drum diameter, finished ring width (builder)
TRIM = 5.0                          # allowance outside on the radius, for turning after gluing [est]
END = 3.0                           # allowance per segment end, for fitting the joints [est]
EDGE = 10.0                         # to the sheet edge [est]
RO, RI = D_FIN / 2 + TRIM, D_FIN / 2 - RING
COL = ["#8ecae6", "#ffd166", "#95d5b2", "#f4a6a0", "#cdb4db", "#f6bd60", "#a3b18a"]
HERE = os.path.dirname(os.path.abspath(__file__))


def outline(n, x, y, th, step=1.0):
    """Segment outline, points about `step` mm apart; x, y = middle of the segment at mid width."""
    a = math.pi / n + END / RO
    k = int(2 * a * RO / step)
    t = np.linspace(-a, a, k)
    r = np.linspace(RO, RI, int((RO - RI) / step))
    p = np.vstack([np.c_[RO * np.cos(t), RO * np.sin(t)], np.c_[r * np.cos(a), r * np.sin(a)],
                   np.c_[RI * np.cos(t[::-1]), RI * np.sin(t[::-1])], np.c_[r[::-1] * np.cos(a), -r[::-1] * np.sin(a)]])
    p[:, 0] -= (RO + RI) / 2
    c, s = math.cos(th), math.sin(th)
    return p @ np.array([[c, s], [-s, c]]) + [x, y]


def check(L, gap):
    n, o = L["n"], [outline(L["n"], *p) for p in L["parts"]]
    (x1, y1), (x2, y2) = L["discs"]
    g = [math.hypot(x2 - x1, y2 - y1) - 2 * RO]
    for i, p in enumerate(o):
        g += [np.hypot(p[:, 0] - x, p[:, 1] - y).min() - RO for x, y in L["discs"]]
        for q in o[:i]:
            if np.hypot(*(p.mean(0) - q.mean(0))) < 2 * RO:
                g.append(min(np.hypot(p[k:k + 200, None, 0] - q[None, :, 0], p[k:k + 200, None, 1] - q[None, :, 1]).min()
                             for k in range(0, len(p), 200)))
    allp = np.vstack(o + [[[x - RO, y - RO], [x + RO, y + RO]] for x, y in L["discs"]])
    e = min(allp.min(), W - allp[:, 0].max(), H - allp[:, 1].max())
    print("%d per ring: %d segments, %d rings, smallest gap %.1f mm, to the edge %.1f mm" % (n, len(o), len(o) // n, min(g), e))
    assert min(g) > gap - 0.5 and e > EDGE - 0.5
    return o, min(g)


def page(pdf, L):
    global D_FIN, RO, RI   # per layout since 2026-12-04 (950 and 920 mm)
    D_FIN = L.get("d_fin", 950.0); RO, RI = D_FIN / 2 + TRIM, D_FIN / 2 - RING
    n = L["n"]
    o, g = check(L, L["gap"])
    rings, rest = divmod(len(o), n)
    fig, ax = plt.subplots(figsize=(16.54, 11.69))
    ax.set_aspect("equal"); ax.axis("off")
    ax.add_patch(Rectangle((0, 0), W, H, fc="#fbf7ef", ec="#1b2328", lw=1.6, zorder=0))
    for x in range(0, int(W) + 1, 100):
        ax.plot([x, x], [0, H], color="#d9d2c3", lw=0.9 if x % 500 == 0 else 0.4, zorder=0.5)
        if x % 500 == 0: ax.text(x, -14, str(x), ha="center", va="top", fontsize=9)
    for y in range(0, int(H) + 1, 100):
        ax.plot([0, W], [y, y], color="#d9d2c3", lw=0.9 if y % 500 == 0 else 0.4, zorder=0.5)
        if y % 500 == 0: ax.text(-14, y, str(y), ha="right", va="center", fontsize=9)
    for k, (x, y) in enumerate(L["discs"]):
        ax.add_patch(Circle((x, y), RO, fc="#e9dcc3", ec="#1b2328", lw=1.2))
        ax.add_patch(Circle((x, y), D_FIN / 2, fc="none", ec="#6b7a85", lw=0.6, ls="--"))
        ax.plot([x - 20, x + 20], [y, y], "k", lw=0.8); ax.plot([x, x], [y - 20, y + 20], "k", lw=0.8)
        ax.text(x, y + 45, "Disc %s" % "AB"[k], ha="center", fontsize=17, weight="bold")
        ax.text(x, y - 45, "cut Ø %.0f, finished Ø %.0f\ncentre x %.0f, y %.0f" % (2 * RO, D_FIN, x, y), ha="center", va="top", fontsize=11)
    for j, i in enumerate(range(len(o))):   # numbered in the order of the file, stack by stack
        r = j // n
        name = "%d%s" % (r + 1, string.ascii_lowercase[j % n]) if r < rings else "spare"
        x, y, th = L["parts"][i]
        ax.add_patch(Polygon(o[i], fc=COL[r % len(COL)] if r < rings else "#ffffff", ec="#1b2328", lw=0.9))
        rot = (math.degrees(th) + 90 + 90) % 180 - 90
        ax.text(x, y, name, ha="center", va="center", rotation=rot, fontsize=11, weight="bold")
    a = math.pi / n + END / RO
    ax.text(0, H + 95, "New drum Ø %.0f, sheet %.0f x %.0f x %.0f mm: %d segments per ring, %d rings%s, %s" % (D_FIN, W, H, T, n, rings, ", %d spare" % rest if rest else "", L["label"]), fontsize=17, weight="bold")
    ax.text(0, H + 30, "Glued width with all rings: 2 x 15 + %d x 15 = %.0f mm. Number = layer, letter = segment in the layer. Grid 100 mm. As of 2026-12-04." % (rings, (2 + rings) * T), fontsize=11)
    ax.text(0, -75, "Segment template: outer radius %.0f, inner radius %.0f (width %.0f), outer chord %.0f, inner chord %.0f, ends radial, %.1f° in all.\n"
            "Allowances: %.0f mm outside for turning after gluing, %.0f mm per end for fitting (finished %.0f°). Finished ring width %.0f.\n"
            "In a stack every segment is the one before, shifted by %.1f mm along the stack.\n"
            "At least %.0f mm between parts and %.0f mm to the sheet edge. Offset the joints from layer to layer by %.0f°. All dimensions mm."
            % (RO, RI, RO - RI, 2 * RO * math.sin(a), 2 * RI * math.sin(a), math.degrees(2 * a), TRIM, END, 360 / n, RING, L["pitch"], math.floor(g + 0.05), EDGE, 180 / n),
            fontsize=11, va="top", linespacing=1.5)
    ax.set_xlim(-70, W + 20); ax.set_ylim(-230, H + 150)
    fig.tight_layout(); pdf.savefig(fig)
    if os.environ.get("PREVIEW"): fig.savefig(os.path.join(os.environ["PREVIEW"], "sheet%d.png" % n), dpi=90)


with open(os.path.join(HERE, "drum-sheet.json")) as f:
    layouts = json.load(f)
with PdfPages(os.path.join(HERE, "drum-sheet.pdf")) as pdf:
    for L in layouts:
        page(pdf, L)
