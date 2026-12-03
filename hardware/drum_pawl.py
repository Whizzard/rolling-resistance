# -*- coding: utf-8 -*-
"""
Pawl that locks the drum against reverse rotation for measurements at the drum
circumference (builder 2026-11-28). It lies on top of the 15 x 25 calibration tube and
swings about an M6 screw at its right end; swung out, its nose sticks into the path of a
latch bolt screwed into the drum motor. The bolt moves PERPENDICULAR to the top of the
tube (z), beside the tube:

    reverse    bolt comes from above (+z) onto the flat top of the nose: blocked.
    forward    bolt comes from below (-z) onto the RAMP under the outer nose edge; the
               45 deg slope turns the push into a sideways one and swings the pawl back
               towards the arm, so it never blocks.

POSITION (pawl frame, closed): pivot at the origin, x along the tube, nose to -x, z = 0
is the top of the tube = underside of the pawl. Opening turns the nose towards +y
(clockwise seen from above), towards the motor, whose face runs parallel to the tube.

    Plan        a FAN about the M6 (builder 2026-11-28): the union of the tube top over
                every swing angle 0 .. `open`, so the tube stays covered in full whatever
                the position. Bounded by the +y edge along the tube (at rest), the -y edge
                along the tube when swung out (plus the stop), an arc R about the pivot.
                Seen from above a plain SECTOR (builder 2026-12-03): round about the screw, two
                straight sides tangent to it, arc in front, no facet. Swung out, corner A (+y
                edge and arc) is the outermost point, `out` off the arm edge.
    Detent      the underside is a pad lip_d thick over the whole fan, out to the stop;
                only along the rest position it is a groove with 45 deg flanks that takes
                the tube. At rest the pawl sits low, swinging out it climbs the flank and
                rides on the pad, full face on the tube, up to the stop. The M6 gets a disc
                spring or rubber under the head so the pawl can lift.
    Open stop   a rib under the -y fan edge, stop_d deep (more than the lift lip_d), whose
                inner face is the tube's -y side face at `open`: it comes up flat against
                that face. A short lug on the +y edge ahead of the pivot reaches the +y
                face at the same angle and, at rest, stops overshoot after 1.5 deg.
    Ramp        45 deg under corner A and the motor side (faces the motor when swung out),
                ramp_b wide square to it. The bolt has to hit inside that band. Only
                there: every ramp costs contact area on the tube.

The opening angle follows from `out`: corner A, swung out, stands that far off the arm
edge (builder: 20 mm, 22 mm since 2026-12-03).

PRINT on its back (top flat on the bed): lips, lugs and the ramp face upwards, no support.

Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/drum_pawl.py
Produces hardware/drum-pawl.FCStd and .step.
"""
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import FreeCAD as App
import Part
from FreeCAD import Vector as V

P = dict(
    tube_w=15.0,          # calibration tube width (stated 2026-11-24)
    fit=0.2,              # clearance lip/lug to the tube side face, per side
    h=12.0,               # pawl height above the tube top
    R=38.5,               # fan radius about the pivot; 1.5 shorter 2026-12-03
    hole_d=6.5,           # M6 clearance
    lip_d=1.0,            # detent groove depth = lift when swinging out
    lip_t=2.2,            # +y edge past the groove; same as stop_t, so both sides run tangent into the round
    stop_d=4.0,           # stop depth below the tube top
    stop_t=2.2,           # -y stop rib thickness
    stop_r0=12.0,         # -y stop rib from this radius out to R
    out=22.0,             # swung out: corner A this far off the arm edge (builder 2026-12-03, 20 before)
    stop_l=6.0,           # +y overshoot / open lug length
    ramp_b=10.5,          # ramp band width; leaves h - ramp_b on top
)
p = type('P', (), P)
yt = p.tube_w / 2                  # tube side face
yi = yt + p.fit                    # lip / stop inner face
yo = yi + p.lip_t                  # +y edge = radius of the round at the screw
assert p.lip_t == p.stop_t
p.w = 2 * yo
p.nose_x = math.sqrt(p.R ** 2 - yo ** 2)   # corner A: +y edge meets the arc
# opening angle from `out`: nose_x sin + yo cos = out + yt
th = math.asin((p.out + yt) / math.hypot(p.nose_x, yo)) - math.atan2(yo, p.nose_x)
p.open = math.degrees(th)
c, s_ = math.cos(th), math.sin(th)
x_open = (yi * c - yt) / s_        # right end of the +y lug, back at the tube face at `open`
A = (-p.nose_x, yo)
nf = (-s_, c)                      # towards the motor when swung out (pawl frame)
d = (-c, -s_)                      # along the arm when swung out
n35 = (-s_, c)                     # y' at `open` = n35 . P
BIG = 300.0
ZL = -p.stop_d - 1


def half(nx, ny, cc, z0=ZL, z1=None):
    """solid of points with nx x + ny y <= cc"""
    z1 = p.h + 1 if z1 is None else z1
    l = math.hypot(nx, ny); nx, ny, cc = nx / l, ny / l, cc / l
    o = (nx * cc, ny * cc); t = (-ny, nx)
    pts = [(o[0] + t[0] * BIG, o[1] + t[1] * BIG), (o[0] - t[0] * BIG, o[1] - t[1] * BIG)]
    pts += [(pts[1][0] - nx * BIG, pts[1][1] - ny * BIG), (pts[0][0] - nx * BIG, pts[0][1] - ny * BIG)]
    w = Part.makePolygon([V(x, y, z0) for x, y in pts] + [V(pts[0][0], pts[0][1], z0)])
    return Part.Face(w).extrude(V(0, 0, z1 - z0))


def prism_x(pts_yz, x0, x1):
    w = Part.makePolygon([V(x0, y, z) for y, z in pts_yz] + [V(x0, pts_yz[0][0], pts_yz[0][1])])
    return Part.Face(w).extrude(V(x1 - x0, 0, 0))


def plan(z0, z1):
    fan = Part.makeCylinder(p.R, z1 - z0, V(0, 0, z0))
    for hs in (half(0, 1, yo, z0, z1),                        # +y edge at rest
               half(-n35[0], -n35[1], yi + p.stop_t, z0, z1)):  # -y edge when swung out
        fan = fan.common(hs)
    # ahead of the pivot at rest or swung out: both straight sides start tangent at the round
    fan = fan.common(half(1, 0, 0, z0, z1)).fuse(fan.common(half(c, s_, 0, z0, z1)))
    return fan.fuse(Part.makeCylinder(p.w / 2, z1 - z0, V(0, 0, z0)))


body = plan(0, p.h)
foot = plan(ZL, 0)
# underside: a pad lip_d thick over the whole fan, out to the stop; only the rest
# position is a groove (45 deg flanks) -- low at rest, high everywhere else
pad = plan(-p.lip_d, 0)
groove = prism_x([(-yi, 0), (yi, 0), (yi + p.lip_d + 1, -p.lip_d - 1), (-yi - p.lip_d - 1, -p.lip_d - 1)], -BIG, BIG)
body = body.fuse(pad.cut(groove))
# -y stop rib: inner face on the tube's -y face at `open`
rib = half(-n35[0], -n35[1], yi + p.stop_t, -p.stop_d, 0).common(half(n35[0], n35[1], -yi, -p.stop_d, 0))
rib = rib.common(Part.makeCylinder(p.R, p.stop_d, V(0, 0, -p.stop_d))).cut(
    Part.makeCylinder(p.stop_r0, p.stop_d, V(0, 0, -p.stop_d))).common(half(1, 0, 0))
body = body.fuse(rib.common(foot))
# +y lug ahead of the pivot
body = body.fuse(Part.makeBox(p.stop_l, yo - yi, p.stop_d, V(x_open - p.stop_l, yi, -p.stop_d)))
# ramp, 45 deg, under corner A
def at(u, v, z): return V(A[0] + d[0] * u - nf[0] * v, A[1] + d[1] * u - nf[1] * v, z)
tri = [(-2, p.ramp_b + 2), (-2, ZL - 1), (p.ramp_b - ZL + 3, ZL - 1)]
u0, u1 = -BIG, 2 * p.R    # runs out through the +y side, no step at the inner end (builder 2026-12-03)
wire = Part.makePolygon([at(u0, v, z) for v, z in tri] + [at(u0, *tri[0])])
body = body.cut(Part.Face(wire).extrude(V(d[0] * (u1 - u0), d[1] * (u1 - u0), 0)))
body = body.cut(Part.makeCylinder(p.hole_d / 2, p.h + 20, V(0, 0, -10)))
body = body.removeSplitter()
assert body.isValid()


def yw(x, y, deg):  # world y of pawl point (x, y) after opening by deg (clockwise)
    a = math.radians(deg)
    return -x * math.sin(a) + y * math.cos(a)


def first_hit(pts, inside, step=0.05, lim=90.0):
    a = step
    while a < lim:
        if any(inside(x, y, a) for x, y in pts): return a
        a += step
    return None


xs = lambda a, b, n=25: [a + (b - a) * i / n for i in range(n + 1)]
open_lug = [(x, yi) for x in xs(x_open - p.stop_l, x_open)]
a_open = first_hit(open_lug, lambda x, y, a: yw(x, y, a) < yt)
a_rest = first_hit(open_lug, lambda x, y, a: yw(x, y, -a) < yt)
assert abs(a_open - p.open) < 0.2 and a_rest < 5, (a_open, a_rest)
# -y rib: clear of the tube at rest, flat on its -y face at `open`
for r in xs(p.stop_r0, p.R - 1, 10):
    q = (-r * c, -r * s_)            # on the rib line direction
    q = (q[0] - n35[0] * yi, q[1] - n35[1] * yi)
    if math.hypot(*q) < p.R and body.isInside(V(q[0] - n35[0] * 0.3, q[1] - n35[1] * 0.3, -2), 1e-6, True):
        assert abs(yw(*q, p.open) + yi) < 1e-6 and q[1] < -yt
# full cover: tube top under the pawl at every swing angle, out to corner A
for deg in range(0, int(p.open) + 1, 5):
    a = math.radians(deg)
    for X in xs(-p.nose_x + 1, -p.w / 2, 12):
        for Y in xs(-yt + 0.3, yt - 0.3, 6):
            x, y = X * math.cos(a) - Y * math.sin(a), X * math.sin(a) + Y * math.cos(a)
            assert body.isInside(V(x, y, p.h - 0.5), 1e-6, True), (deg, X, Y)
ga = yw(*A, p.open) - yt
print("open stop at %.1f deg (-y rib flat on the tube, +y lug end x = %.2f); rest overshoot stop at %.1f deg" % (a_open, x_open, a_rest))
assert abs(ga - p.out) < 1e-6
print("open: corner A %.1f mm off the arm edge" % ga)
print("tube covered in full at 0..%.0f deg out to %.1f mm from the pivot" % (p.open, p.nose_x - 1))
print("ramp: 45 deg, %.1f mm band under the corner, %.1f mm face left on top" % (p.ramp_b, p.h - p.ramp_b))
print("engagement: stops %.1f mm below the tube top, %.1f mm left after the %.1f mm lift" % (p.stop_d, p.stop_d - p.lip_d, p.lip_d))

out = os.path.dirname(os.path.abspath(__file__))
doc = App.newDocument('DrumPawl')
sh = doc.addObject('Spreadsheet::Sheet', 'Parameter')
for i, (k, v) in enumerate(sorted(P.items()), start=1):
    sh.set('A%d' % i, k); sh.set('B%d' % i, str(v))
o = doc.addObject('Part::Feature', 'DrumPawl'); o.Shape = body
doc.recompute()
doc.saveAs(os.path.join(out, 'drum-pawl.FCStd'))
body.exportStep(os.path.join(out, 'drum-pawl.step'))
bb = body.BoundBox
print("size %.1f x %.1f x %.1f mm, %.1f cm3, valid %s" % (bb.XLength, bb.YLength, bb.ZLength, body.Volume / 1000, body.isValid()))
