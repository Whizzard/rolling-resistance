# -*- coding: utf-8 -*-
"""
Beam compass for marking the new drum (builder 2026-12-04): a 6 mm aluminium rod (on hand) with two
printed parts, each clamp closed by an M4 knurled screw and a hex nut.

Both parts are the same block, as slim as the clamps allow (builder 2026-12-04: the rod passes the pencil at the same distance as
the Spax, clamped on its own): a block standing on the board, the rod passing BESIDE its axis at
rod_e, as low as the floor allows, right through (longest grip), at the same height in both, so the
rod lies level and both parts sit on the board. Rod clamp: a slit in the plane of the rod axis cuts
the outer cap free from the rod up, the cap hangs on the floor below the rod; the M4 pulls it in.
Knurled head on a flat on the cap, the nut in a pocket between the slit and the middle, slid in
from the side, the screw as close above the rod as the nut allows. The screw in the middle: the thread length is known now (builder
2026-12-04), a longer screw is not planned.

    Pivot    a Spax 4 mm (core 2.5) screwed into the axis, its tip standing out under the base as the
             needle; it does not go into the board, the part turns with it (builder 2026-12-04).
             The same part, printed twice, scratches the circle: one needle as the centre, one as
             the scriber.
    Pencil   the carpenter's pencil upright in the axis, its wide side across the rod: the flat
             lead lies along the circle (tangential, builder). Its own clamp: a slit across the rod
             direction from the pencil to the outside on the side away from the rod, an M4 across
             it; head in a counterbore, nut in a hex pocket from the other side. Pencil tip flush
             with the base.

Frame: origin on the axis at the board, z up, rod along x at y = rod_e.
Printing: standing as drawn, no supports (horizontal holes 6.3 and 4.4 mm).

DRAFT: pencil_w and pencil_t are NOT measured -- calliper the carpenter's pencil before printing.
Nut M4 ISO 4032 / DIN 934 (s 7, m 3.2); the builder's knurled screws M4: just under 10 mm of
thread, an 8 mm shoulder 5 mm long, then the knurled disc; the same everywhere. Height 20 mm: the Spax
is just under 25 mm long, the needle stands out up to about 5 mm.

Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/compass.py
Produces hardware/compass.FCStd, compass-pivot.step, compass-pencil.step
"""
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import FreeCAD as App
import Part
from FreeCAD import Vector as V

P = dict(
    rod_d=6.0, rod_fit=0.2,          # aluminium rod (builder); 0.3 had too much play (builder 2026-12-04), ream if tight
    spax_pilot=3.0,                  # Spax 4 mm outside, 2.5 core: cuts its own thread in the print (builder 2026-12-04)
    m4_free=4.4,                     # M4 clearance, medium (ISO 273)
    nut_s=7.0, nut_m=3.2, nut_fit=0.0,   # M4 hex nut (ISO 4032), pocket size for size, a tight fit (builder 2026-12-04)
    screw_l=9.5, shoulder_d=8.0, shoulder_l=5.0,   # knurled screw (builder 2026-12-04): just under 10 thread, then an 8 mm
                                    # shoulder of 5 mm before the disc; the shoulder end is the bearing face
    slit=1.0,                        # clamp slit [est]
    wall=1.5,                        # nut pocket to slit, pencil to nut pocket [est]
    h=20.0,                          # height of both parts: Spax just under 25 long (builder 2026-12-04)
    rod_z=6.0,                       # rod axis above the board [est]
    rod_e=13.5,                      # rod axis off the middle: past the pencil's wide side and the nut [calc below]
    cap=3.5,                         # cap thickness at the screw [est]
    nut_floor=1.0,                   # rod screw: nut pocket this far above the rod hole, screw as close to the rod as it allows (builder 2026-12-04)
    scr_run=0.5,                     # rod screw hole past the nut pocket [est]
    xw=8.0,                          # half width along the rod: grip 16 mm (builder 2026-12-04: as slim as possible) [est]
    edge_r=2.0,                      # vertical edges rounded [est]
    pencil_w=13.0, pencil_t=7.5,     # TBD: carpenter's pencil, wide and narrow side, NOT measured
    pencil_fit=0.3,                  # on the diameter [est]
    pen_jaw=3.1,                     # pencil jaws: shoulder and nut faces this far from the slit plane (full nut on 9.5 thread)
    pen_scr_z=15.0,                  # pencil screw height [est]
)
p = type('P', (), P)


def cyl(d, h, base, ax):
    return Part.makeCylinder(d / 2, h, base, ax)


def hexagon(s, h, base, ax, rot_deg=0.0):
    """hex prism, across flats s, along ax from base; flats parallel to ax x rot"""
    r = s / math.sqrt(3)
    pts = [V(r * math.cos(math.radians(30 + 60 * i)), r * math.sin(math.radians(30 + 60 * i)), 0) for i in range(6)]
    f = Part.Face(Part.makePolygon(pts + [pts[0]]))
    sol = f.extrude(V(0, 0, h))
    sol.rotate(V(0, 0, 0), V(0, 0, 1), rot_deg)
    sol.rotate(V(0, 0, 0), V(0, 0, 1).cross(ax) if V(0, 0, 1).cross(ax).Length > 1e-9 else V(1, 0, 0),
               math.degrees(V(0, 0, 1).getAngle(ax)))
    sol.translate(base)
    return sol


def stadium(w, t, h, x, y, z):
    """oval of the pencil as a stadium: w along y, t along x, standing on z"""
    r = t / 2
    s = Part.makeBox(t, w - t, h, V(x - r, y - (w - t) / 2, z))
    s = s.fuse(cyl(t, h, V(x, y - (w - t) / 2, z), V(0, 0, 1))).fuse(cyl(t, h, V(x, y + (w - t) / 2, z), V(0, 0, 1)))
    return s.removeSplitter()


def body(y_min):
    """the common block with the rod clamp, from y_min to the flat for the screw"""
    flat = p.rod_e + p.slit / 2 + p.cap
    R = flat - y_min                                     # only a size for the cutting tools
    rd = p.rod_d + p.rod_fit
    b = Part.makeBox(2 * p.xw, flat - y_min, p.h, V(-p.xw, y_min, 0))
    b = b.makeFillet(p.edge_r, [e for e in b.Edges if abs(e.Vertexes[0].Point.z - e.Vertexes[1].Point.z) > 1])   # vertical edges
    b = b.cut(cyl(rd, 2 * p.xw + 2, V(-p.xw - 1, p.rod_e, p.rod_z), V(1, 0, 0)))
    b = b.cut(Part.makeBox(2 * p.xw + 2, p.slit, p.h, V(-p.xw - 1, p.rod_e - p.slit / 2, p.rod_z)))   # slit rod -> top
    nut_y1 = p.rod_e - p.slit / 2 - p.wall
    nut_y0 = nut_y1 - p.nut_m - p.nut_fit
    nw = p.nut_s + p.nut_fit
    scr_z = p.rod_z + rd / 2 + p.nut_floor + nw / 2
    b = b.cut(cyl(p.m4_free, R, V(0, nut_y0 - p.scr_run, scr_z), V(0, 1, 0)))           # screw from the nut outwards
    # nut flats top and bottom, slid in from the side (until 2026-12-04 a slot from the top, which was
    # narrower than the nut across its corners)
    b = b.cut(hexagon(nw, nut_y1 - nut_y0, V(0, nut_y0, scr_z), V(0, 1, 0), 90))
    b = b.cut(Part.makeBox(p.xw + 1, nut_y1 - nut_y0, nw, V(-p.xw - 1, nut_y0, scr_z - nw / 2)))
    return b, R, flat, nut_y0, nw, scr_z


# ---- both blocks the same length (builder 2026-12-04: the pivot stands as wide as the pencil part,
# so it does not tip); the pencil clamp on the far side sets it
pw, pt = p.pencil_w + p.pencil_fit, p.pencil_t + p.pencil_fit
nw = p.nut_s + p.nut_fit
y_ps = -(pw / 2 + p.wall + (p.shoulder_d + 1) / 2)
y_min = y_ps - nw / math.sqrt(3) - p.wall

# ---- pivot
B, R, flat, nut_y0, nw, scr_z = body(y_min)
tip = flat - p.screw_l                                   # rod screw tip (y)
pivot = B.cut(cyl(p.spax_pilot, p.h + 2, V(0, 0, -1), V(0, 0, 1))).removeSplitter()

# ---- pencil: on the far side its own clamp. The shoulder of the knurled screw bears on the jaw, the
# disc stands 5 mm off it, outside the block: only a counterbore for the shoulder.
B2, R2, _, _, _, _ = body(y_min)
pen = B2.cut(stadium(pw, pt, p.h + 2, 0, 0, -1))
pen = pen.cut(Part.makeBox(p.slit, R2 + 1, p.h + 2, V(-p.slit / 2, -R2 - 1, -1)))       # slit, side away from the rod
pen = pen.cut(cyl(p.m4_free, 2 * p.xw + 2, V(-p.xw - 1, y_ps, p.pen_scr_z), V(1, 0, 0)))
pen = pen.cut(cyl(p.shoulder_d + 1, p.xw, V(p.pen_jaw, y_ps, p.pen_scr_z), V(1, 0, 0)))     # counterbore for the shoulder
pen = pen.cut(hexagon(nw, p.xw, V(-p.pen_jaw, y_ps, p.pen_scr_z), V(-1, 0, 0), 90))       # nut pocket, open to the side
pencil = pen.removeSplitter()
pen_tip = p.pen_jaw - p.screw_l

# ---- checks
print("rod_e %.1f: pencil wide side to rod hole %.2f, nut pocket to pencil %.2f, nut pocket to Spax %.2f"
      % (p.rod_e, p.rod_e - (p.rod_d + p.rod_fit) / 2 - pw / 2, nut_y0 - pw / 2, nut_y0 - p.spax_pilot / 2))
print("block %.1f wide, %.1f high, rod grip %.1f, floor below the rod %.2f, rod top to nut pocket %.2f, rod screw tip at y %.2f (nut from %.2f)"
      % (2 * p.xw, p.h, 2 * p.xw, p.rod_z - (p.rod_d + p.rod_fit) / 2,
         scr_z - nw / 2 - p.rod_z - (p.rod_d + p.rod_fit) / 2, tip, nut_y0))
print("pencil screw at y %.1f, %.2f of thread past the nut seat (nut %.1f), counterbore to the pencil hole %.2f, disc %.1f outside the block"
      % (y_ps, -p.pen_jaw - pen_tip, p.nut_m, -pw / 2 - (y_ps + (p.shoulder_d + 1) / 2), p.pen_jaw + p.shoulder_l - p.xw))
assert p.rod_e - (p.rod_d + p.rod_fit) / 2 - pw / 2 >= p.wall and nut_y0 - pw / 2 >= 1.2
assert tip <= nut_y0 + p.nut_fit and -p.pen_jaw - pen_tip >= p.nut_m - 0.3

out = os.path.dirname(os.path.abspath(__file__))
doc = App.newDocument('Compass')
sh = doc.addObject('Spreadsheet::Sheet', 'Parameter')
for i, (k, v) in enumerate(sorted(P.items()), start=1):
    sh.set('A%d' % i, k); sh.set('B%d' % i, str(v))
for n, s in (('pivot', pivot), ('pencil', pencil)):
    o = doc.addObject('Part::Feature', n.capitalize()); o.Shape = s
    s.exportStep(os.path.join(out, 'compass-%s.step' % n))
    bb = s.BoundBox
    print("%-7s %.1f x %.1f x %.1f mm, %.1f cm3, valid %s, solids %d" % (n, bb.XLength, bb.YLength, bb.ZLength, s.Volume / 1000, s.isValid(), len(s.Solids)))
doc.recompute()
doc.saveAs(os.path.join(out, 'compass.FCStd'))
