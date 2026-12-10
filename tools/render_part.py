# -*- coding: utf-8 -*-
"""Shaded still of a STEP part, for the build log (2026-11-29).

    PARTS="beam-rider weight-clip" OUT=/some/dir \
      /Applications/FreeCAD.app/Contents/Resources/bin/freecadcmd tools/render_part.py

Runs inside FreeCAD (Part reads and tessellates the STEP; numpy and PIL of FreeCAD's Python draw it).
Optional per part: VIEW_<name>="elev,azim" (degrees), default 24,-58. Writes <OUT>/<name>.png.

An assembly in colour (2026-12-10): ASSEMBLY="valve-lever" renders every object of hardware/<name>.FCStd,
one colour each in the order of the document (printed parts first, *_reference objects grey/steel).
"""
import os
import numpy as np
import Part
from PIL import Image

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) if "__file__" in globals() else os.getcwd()
HW = os.path.join(HERE, "hardware")
OUT = os.environ.get("OUT", os.path.join(HERE, "build-renders"))
BG = np.array([251, 250, 246.0])      # --card of vmrr.de
BASE = np.array([47, 111, 153.0])     # --acc of vmrr.de, the printed part
SIZE, SS = 900, 3                     # output pixels, supersampling


PALETTE = [np.array(c, float) for c in ((47, 111, 153), (46, 150, 90), (230, 150, 40), (190, 70, 150), (200, 60, 60))]
REF = {"AirSpyValve": (120, 124, 130), "Spoke": (70, 72, 76), "Axle": (175, 178, 182), "TipScrew": (175, 178, 182)}


def render(name):
    """One STEP part in the site's colour."""
    draw(name, [(Part.read(os.path.join(HW, name + ".step")), BASE)])


def render_assembly(name):
    """Every object of an FCStd, coloured: printed parts from PALETTE, references from REF."""
    import FreeCAD as App
    doc = App.openDocument(os.path.join(HW, name + ".FCStd"))
    parts, k = [], 0
    for o in doc.Objects:
        if not hasattr(o, "Shape") or o.Shape.isNull():
            continue
        ref = o.Name.split("_")[0] if o.Name.endswith("_reference") else None
        if ref: parts.append((o.Shape, np.array(REF.get(ref, (150, 150, 150)), float)))
        else: parts.append((o.Shape, PALETTE[k % len(PALETTE)])); k += 1
    draw(name, parts)


def draw(name, parts):
    """Orthographic z-buffer render, flat shading, dark silhouette and crease lines."""
    vs, fs, cs, off = [], [], [], 0
    for shape, col in parts:
        pts, tris = shape.tessellate(0.02)
        vs += [[p.x, p.y, p.z] for p in pts]; fs += [[a + off, b + off, c + off] for a, b, c in tris]
        cs += [col] * len(tris); off += len(pts)
    v = np.array(vs)
    f = np.array(fs)
    col = np.array(cs)
    elev, azim = (np.radians(float(x)) for x in os.environ.get("VIEW_" + name.replace("-", "_"), "24,-58").split(","))
    view = np.array([np.cos(elev) * np.cos(azim), np.cos(elev) * np.sin(azim), np.sin(elev)])   # towards the viewer
    up = np.array([0, 0, 1.0]) - view * view[2]; up /= np.linalg.norm(up)
    right = np.cross(up, view)
    P = np.stack([v @ right, v @ up, v @ view], 1)           # screen x, y, depth (bigger = nearer)
    N = SIZE * SS
    lo, hi = P[:, :2].min(0), P[:, :2].max(0)
    sc = 0.86 * N / (hi - lo).max()
    c = (lo + hi) / 2
    X = (P[:, 0] - c[0]) * sc + N / 2
    Y = N / 2 - (P[:, 1] - c[1]) * sc
    Z = P[:, 2]
    tri = v[f]
    n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-12
    light = 0.8 * view + 0.5 * up - 0.35 * right; light /= np.linalg.norm(light)
    shade = 0.32 + 0.68 * np.abs(n @ light)
    zbuf = np.full((N, N), -np.inf)
    ibuf = np.full((N, N), -1, dtype=np.int32)
    for k, (a, b, cc) in enumerate(f):
        xs, ys = X[[a, b, cc]], Y[[a, b, cc]]
        x0, x1 = max(int(xs.min()), 0), min(int(xs.max()) + 1, N - 1)
        y0, y1 = max(int(ys.min()), 0), min(int(ys.max()) + 1, N - 1)
        if x1 < x0 or y1 < y0:
            continue
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        d = (ys[1] - ys[2]) * (xs[0] - xs[2]) + (xs[2] - xs[1]) * (ys[0] - ys[2])
        if abs(d) < 1e-9:
            continue
        w0 = ((ys[1] - ys[2]) * (gx - xs[2]) + (xs[2] - xs[1]) * (gy - ys[2])) / d
        w1 = ((ys[2] - ys[0]) * (gx - xs[2]) + (xs[0] - xs[2]) * (gy - ys[2])) / d
        w2 = 1 - w0 - w1
        m = (w0 >= -1e-6) & (w1 >= -1e-6) & (w2 >= -1e-6)
        z = w0 * Z[a] + w1 * Z[b] + w2 * Z[cc]
        sub = zbuf[y0:y1 + 1, x0:x1 + 1]
        upd = m & (z > sub)
        sub[upd] = z[upd]
        ibuf[y0:y1 + 1, x0:x1 + 1][upd] = k
    img = np.empty((N, N, 3)); img[:] = BG
    hit = ibuf >= 0
    img[hit] = col[ibuf[hit]] * shade[ibuf[hit]][:, None]
    # lines: silhouette and creases where the face normal jumps
    nb = np.zeros((N, N, 3)); nb[hit] = n[ibuf[hit]]
    edge = np.zeros((N, N), bool)
    for dy, dx in ((0, 1), (1, 0)):
        h2 = np.roll(hit, (dy, dx), (0, 1)); n2 = np.roll(nb, (dy, dx), (0, 1)); z2 = np.roll(zbuf, (dy, dx), (0, 1))
        dz = np.abs(np.where(hit & h2, zbuf - z2, 0))
        edge |= (hit != h2) | ((hit & h2) & ((np.sum(nb * n2, 2) < 0.85) | (dz > 6 / sc)))
    for _ in range(SS - 1):   # about one output pixel wide after the downscale
        edge = edge | np.roll(edge, 1, 0) | np.roll(edge, 1, 1)
    img[edge & hit] = col[ibuf[edge & hit]] * 0.18
    img[edge & ~hit] = np.array([40, 40, 40.0])
    im = Image.fromarray(img.astype(np.uint8)).resize((SIZE, SIZE), Image.LANCZOS)
    os.makedirs(OUT, exist_ok=True)
    p = os.path.join(OUT, name + ".png")
    im.save(p, optimize=True)
    print(p, len(f), "triangles")


for name in os.environ.get("PARTS", "").split():
    render(name)
for name in os.environ.get("ASSEMBLY", "").split():
    render_assembly(name)
