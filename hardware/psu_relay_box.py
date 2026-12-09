# -*- coding: utf-8 -*-
"""
Enclosure for the 12 V step-down converter and the relay module, side by side,
with a flat snap-on lid. Builder's spec 2026-12-08.

The box is screwed with its floor flat onto the rail (two M6 through tabs that
protrude at the short ends, as thick as the tabs of the ESP enclosure clip,
esp_bracket.py: 4.0 mm), outer corners rounded with r = tab_l into the wall.
On the rail the floor stands upright, so both boards
stand on edge.

    converter  room 80 x 65 (air included, builder; 60 wide at first), 30 high
               (40 at first, box 10 mm flatter); M4 holes in the four corners,
               70 x 54
    relay      board 52 x 42, about 20 high; M4 holes 45 x 35; room around it
               relay_air on each side [est]; turned upright (52 across, 42
               along), so the box gets shorter (builder 2026-12-08)

Both boards sit on bosses boss_h = 5 mm above the floor with a modelled M4
thread printed in (PartDesign hole, ISO M4x0.7, as in esp_bracket.py). The inner
height is boss_h + the converter's 40 mm.

Cable entry: one hole cable_d = 10 mm in a long side near the floor, in the
middle of the gap between the two boards, teardrop pointing at the opening (print direction). Its bottom stands at
the boss top, because a converter boss reaches into the wall there.

Lid: flat plate whose skirt slips OVER the walls; on each long side two nubs
(triangular, 45 deg flanks) snap into grooves on the outside of the walls.

Printing: box on its floor, opening up; lid on its plate, skirt up. No supports:
grooves and nubs have 45 deg flanks, the cable hole is a teardrop.

Coordinates: origin at the inner floor corner, x along the long side, y across,
z up out of the floor (away from the rail). Dimensions in mm.
Outputs: psu-relay-box.FCStd, psu-relay-box.step, psu-relay-lid.step.
"""

import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')

import FreeCAD as App
import Part
import Sketcher
from FreeCAD import Vector as V

P = dict(
    conv_x=80.0, conv_y=65.0, conv_h=30.0,   # builder: room with air; 60 / 40 at first
    conv_hx=70.0, conv_hy=54.0,               # builder: M4 hole pattern
    rel_x=52.0, rel_y=42.0, rel_h=20.0,       # builder: board, height "about 20"
    rel_hx=45.0, rel_hy=35.0,                 # builder: M4 hole pattern
    rel_upright=True,                         # builder: 52 side across the box
    rel_air=2.0,                              # [est] air around the relay board
    boss_h=5.0,                               # builder: board 5 mm above the floor
    boss_d=9.0,                               # [est]
    thread_depth=7.0,                         # boss_h + 2 into the floor
    floor_t=4.0,                              # = esp_bracket plate_t
    wall=1.5,                                 # builder 2026-12-08; 0.9 left behind a groove
    tab_l=16.0,                               # tab beyond the wall
    m6_d=6.5, m6_off=8.0,                     # M6 centre from the wall
    cable_d=10.0,
    lid_t=1.5, skirt_t=1.5, skirt_h=8.0, lid_fit=0.2,
    nub_d=0.5, nub_l=12.0, nub_z=4.0,         # nub centre below the rim
    groove_d=0.6,
    nub_x=35.0,                               # nubs at +-nub_x from the middle
)
p = type('P', (), P)

# relay footprint as placed: (along x, across y), hole pattern likewise
if p.rel_upright:
    rel_fx, rel_fy, rel_fhx, rel_fhy = p.rel_y, p.rel_x, p.rel_hy, p.rel_hx
else:
    rel_fx, rel_fy, rel_fhx, rel_fhy = p.rel_x, p.rel_y, p.rel_hx, p.rel_hy

ix = p.conv_x + rel_fx + 2 * p.rel_air        # inner length
iy = max(p.conv_y, rel_fy + 2 * p.rel_air)   # inner width
ih = p.boss_h + max(p.conv_h, p.rel_h)        # inner height
w, ft = p.wall, p.floor_t
ztop = ft + ih                                 # rim, measured from the rail
z0 = -ft                                       # rail face (floor underside)


def box(x0, x1, y0, y1, z0_, z1):
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0_, V(x0, y0, z0_))


def prism_xz(pts, y0, y1):
    """Polygon in (x, z), extruded along y from y0 to y1."""
    poly = Part.makePolygon([V(x, y0, z) for x, z in pts] + [V(pts[0][0], y0, pts[0][1])])
    return Part.Face(poly).extrude(V(0, y1 - y0, 0))


def prism_yz_tri(x0, x1, y_face, depth, zc):
    """Triangular ridge (45 deg flanks) along x; depth >0 points +y from y_face."""
    pts = [V(x0, y_face, zc - abs(depth)), V(x0, y_face + depth, zc), V(x0, y_face, zc + abs(depth))]
    f = Part.Face(Part.makePolygon(pts + [pts[0]]))
    return f.extrude(V(x1 - x0, 0, 0))


# ---- hole centres
cx, cy = p.conv_x / 2, iy / 2
rx, ry = p.conv_x + p.rel_air + rel_fx / 2, iy / 2
holes = [(cx + sx * p.conv_hx / 2, cy + sy * p.conv_hy / 2) for sx in (-1, 1) for sy in (-1, 1)]
holes += [(rx + sx * rel_fhx / 2, ry + sy * rel_fhy / 2) for sx in (-1, 1) for sy in (-1, 1)]

# ---- box body (Part)
shell = box(-w, ix + w, -w, iy + w, z0, ztop).cut(box(0, ix, 0, iy, 0, ztop + 1))
# tabs: outer corners rounded with r = tab_l, so the round runs into the wall
r_t = p.tab_l
tabs = box(-w - p.tab_l, ix + w + p.tab_l, -w + r_t, iy + w - r_t, z0, 0)
for xe in (-w, ix + w):
    for ye in (-w + r_t, iy + w - r_t):
        tabs = tabs.fuse(Part.makeCylinder(r_t, ft, V(xe, ye, z0)))
body = shell.fuse(tabs)
for (hx, hy) in holes:
    body = body.fuse(Part.makeCylinder(p.boss_d / 2, p.boss_h, V(hx, hy, 0)))
# boss parts that poke through the wall are trimmed to the outer face
body = body.common(box(-w - p.tab_l, ix + w + p.tab_l, -w, iy + w, z0, ztop))
m6x = (-w - p.m6_off, ix + w + p.m6_off)
for x in m6x:
    body = body.cut(Part.makeCylinder(p.m6_d / 2, ft + 2, V(x, iy / 2, z0 - 1)))
# cable hole in the long side y = -w: teardrop, tip toward +z (print direction)
cz = p.boss_h + p.cable_d / 2
r = p.cable_d / 2
xc = p.conv_x + p.rel_air / 2   # cable hole: middle of the gap between the boards
tear = Part.makeCylinder(r, w + 2, V(xc, -w - 1, cz), V(0, 1, 0))
tip = prism_xz([(xc - r * 0.7071, cz + r * 0.7071), (xc, cz + r * 1.4142),
                (xc + r * 0.7071, cz + r * 0.7071), (xc, cz)], -w - 1, 1)
body = body.cut(tear.fuse(tip))
# snap grooves on the outside of both long walls
nub_zc = ztop - p.nub_z
for xm in (ix / 2 - p.nub_x, ix / 2 + p.nub_x):
    x0, x1 = xm - p.nub_l / 2 - 1, xm + p.nub_l / 2 + 1
    body = body.cut(prism_yz_tri(x0, x1, -w, p.groove_d, nub_zc))
    body = body.cut(prism_yz_tri(x0, x1, iy + w, -p.groove_d, nub_zc))
body = body.removeSplitter()

# ---- threads: PartDesign hole on top of the Part shape
doc = App.newDocument('psu-relay-box')
base = doc.addObject('Part::Feature', 'BoxBase')
base.Shape = body
pd = doc.addObject('PartDesign::Body', 'Box')
pd.BaseFeature = base
sk = pd.newObject('Sketcher::SketchObject', 'Sk_M4')
xy = [f for f in pd.Origin.OriginFeatures if f.Role == 'XY_Plane'][0]
try:
    sk.AttachmentSupport = [(xy, '')]
except Exception:
    sk.Support = [(xy, '')]
sk.MapMode = 'FlatFace'
sk.AttachmentOffset = App.Placement(V(0, 0, p.boss_h), App.Rotation())
for (hx, hy) in holes:
    sk.addGeometry(Part.Circle(V(hx, hy, 0), V(0, 0, 1), 2.0), False)
doc.recompute()
h = pd.newObject('PartDesign::Hole', 'M4_Thread')
h.Profile = sk
h.DepthType = 'Dimension'
h.Depth = p.thread_depth
h.Threaded = True
h.ThreadType = 'ISOMetricProfile'
h.ThreadSize = [s for s in h.getEnumerationsOfProperty('ThreadSize') if s.startswith('M4')][0]
h.ModelThread = True
doc.recompute()
boxs = pd.Shape

# ---- lid (plate down = outside up in use; modelled in use position)
g = p.lid_fit
lo = (-w - g - p.skirt_t, ix + w + g + p.skirt_t, -w - g - p.skirt_t, iy + w + g + p.skirt_t)
lid = box(lo[0], lo[1], lo[2], lo[3], ztop, ztop + p.lid_t)
skirt = box(lo[0], lo[1], lo[2], lo[3], ztop - p.skirt_h, ztop).cut(
    box(-w - g, ix + w + g, -w - g, iy + w + g, ztop - p.skirt_h - 1, ztop + 1))
lid = lid.fuse(skirt)
for xm in (ix / 2 - p.nub_x, ix / 2 + p.nub_x):
    x0, x1 = xm - p.nub_l / 2, xm + p.nub_l / 2
    lid = lid.fuse(prism_yz_tri(x0, x1, -w - g, p.nub_d + g, nub_zc))
    lid = lid.fuse(prism_yz_tri(x0, x1, iy + w + g, -(p.nub_d + g), nub_zc))
lid = lid.removeSplitter()
lidf = doc.addObject('Part::Feature', 'Lid')
lidf.Shape = lid
doc.recompute()

# ---- checks
ok = True
def err(m):
    global ok
    ok = False
    print('ERROR', m)

for s, n in ((boxs, 'box'), (lid, 'lid')):
    if not s.isValid():
        err(n + ' invalid')
if boxs.common(lid).Volume > 1e-3:
    err('lid collides with the box (beyond the nubs\' snap)')  # nubs sit in grooves
# boards (as blocks) clear of the walls and of each other
conv = box(0, p.conv_x, 0, iy, p.boss_h, p.boss_h + p.conv_h)
rel = box(p.conv_x + p.rel_air, p.conv_x + p.rel_air + rel_fx, ry - rel_fy / 2, ry + rel_fy / 2,
          p.boss_h, p.boss_h + p.rel_h)
for b, n in ((conv, 'converter'), (rel, 'relay')):
    if b.common(boxs).Volume > 1e-3:
        err(n + ' room hits the box')
    if b.BoundBox.ZMax > ztop + 1e-6:
        err(n + ' higher than the rim')
if lid.BoundBox.ZMin < 0:
    err('skirt reaches the floor')
thread_wall = p.boss_d / 2 - 2.0
if thread_wall < 2.0:
    err('boss wall %.1f mm' % thread_wall)

here = os.path.dirname(os.path.abspath(__file__))
base.Visibility = False
sk.Visibility = False
doc.saveAs(os.path.join(here, 'psu-relay-box.FCStd'))
Part.export([pd], os.path.join(here, 'psu-relay-box.step'))
# lid exported plate down, as printed
lp = lid.copy()
lp.rotate(V(0, 0, ztop + p.lid_t), V(1, 0, 0), 180)
lp.exportStep(os.path.join(here, 'psu-relay-lid.step'))

bb, lb = boxs.BoundBox, lid.BoundBox
print('inner %.1f x %.1f x %.1f, outer box %.1f x %.1f x %.1f (with tabs), lid %.1f x %.1f x %.1f'
      % (ix, iy, ih, ix + 2 * w, iy + 2 * w, ih + ft, bb.XLength, bb.YLength, lb.ZLength))
print('M6 spacing %.1f, cable hole at x %.1f, centre %.1f above the floor, boss wall %.1f'
      % (m6x[1] - m6x[0], xc, cz, thread_wall))
print('volume box %.1f cm3, lid %.1f cm3, holes %d' % (boxs.Volume / 1e3, lid.Volume / 1e3, len(holes)))
print('OK' if ok else 'FAILED')
