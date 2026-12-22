# -*- coding: utf-8 -*-
"""
Valve brace (builder 2026-12-22), DRAFT: a flat bar between the two spokes beside the valve, lying on the
AirSpy, that steadies the valve stem and keeps the bleeder's C frame (valve_lever.py clamp) from turning.

    - long slots open at both ends take the two spokes: one brace for spoke distances of 30 to 60 mm at
      its height, 622 down to 406 two-cross (builder: no screw, just long open slots)
    - in the middle a small collar, slit so it springs, grips the stem right on top of the AirSpy
    - a tab to the side (+x, the lever's side) ends in a pocket round the C frame's rail: open to -y, where the
      clamp comes from (its fork snaps onto the stem from -y), with a nub at the mouth that the rail clicks
      past. It reaches exactly to the rail and holds it both ways about the valve axis (replaces the spring
      steel wire on the spokes) and against tilting towards or away from the valve.

Order: brace over the Clik Valve down onto the AirSpy, spokes in the slots; then the clamp from -y, its
rail clicks into the pocket.

The two spokes beside the valve come from opposite flanges (rim holes alternate), so at the brace they sit
off the valve's plane by +-spoke_dx, one each side; the slots follow. spoke_dx is TBD (measure on the wheel
at the brace height); with 0 the bar would have to turn about the stem, which the pocket does not allow.

Frame as valve_lever.py: z along the valve axis towards the hub, x parallel to the wheel axle (+x to the
rail), y tangential. z = 0 is the brace's underside (= AirSpy top) and the print bed: prints flat, collar up.

Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/valve_brace.py
Produces hardware/valve-brace.FCStd, .step
"""

import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')

import FreeCAD as App
import Part
from FreeCAD import Vector as V

PARAMS = [
    # valve and C frame (valve_lever.py)
    ('stem_d',     5.8, 'Valve stem, measured under the AirSpy (valve_lever.py); above it ASSUMED the same'),
    ('as_d',      21.0, 'AirSpy width, measured (valve_lever.py)'),
    ('rail_gap',   1.0, 'valve_lever.py: rail inner face this far outside the AirSpy'),
    ('rail_t',     3.0, 'valve_lever.py: rail thickness (x)'),
    ('rail_w',    10.5, 'valve_lever.py: clamp width (y) = 2 (lw/2 + ear_gap + ear_t)'),
    # spokes
    ('span_min',  30.0, 'Spoke distance at the brace, smallest (builder 2026-12-22: 406 two-cross, say 30)'),
    ('span_max',  60.0, 'Spoke distance at the brace, largest (builder 2026-12-22: 622 two-cross, say 60)'),
    ('spoke_d',    2.0, 'Spoke (as valve_lever.py)'),
    ('spoke_fit',  0.2, 'Slot this much wider than the spoke: snug [est]'),
    ('spoke_dx',   0.0, 'TBD: each spoke off the valve plane at the brace (+y spoke to +x), measure on the wheel'),
    # brace
    ('plate_t',    3.0, 'Bar thickness (z) = print height of the bar [est]'),
    ('slot_wall',  2.4, 'Bar beside each slot [est]'),
    ('end_room',   2.5, 'Slot runs this far past span_max / 2 [est]'),
    ('hub_d',     12.0, 'Round hub round the stem [est]'),
    ('collar_h',   4.0, 'Collar above the bar [est]'),
    ('collar_wall', 1.6, 'Collar wall [est]'),
    ('grip',       0.3, 'Collar bore this much smaller than the stem: sits tight; it still slides over the 5.4 Clik Valve [est]'),
    ('slit',       1.0, 'Slit through the collar (to -x) so it springs [est]'),
    ('stem_play',  0.3, 'Bore through the bar: stem + this [est]'),
    ('pk_wall',    2.0, 'Pocket walls round the rail [est]'),
    ('pk_fit',     0.2, 'Pocket play round the rail, total [est]'),
    ('nub',        0.4, 'Nub at the pocket mouth (-y): the rail clicks past it [est]'),
    ('tab_w',      7.0, 'Tab from hub to pocket, width (y) [est]'),
]
P = {n: v for n, v, _ in PARAMS}


def box(x0, x1, y0, y1, z0, z1):
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def cyl(d, h, x=0.0, y=0.0, z=0.0):
    return Part.makeCylinder(d / 2, h, V(x, y, z))


def derive():
    P['sw'] = P['spoke_d'] + P['spoke_fit']
    P['y_s0'] = P['span_min'] / 2 - P['sw']            # slot starts inside the smallest half span
    P['y_end'] = P['span_max'] / 2 + P['end_room']
    P['bw'] = P['sw'] + 2 * P['slot_wall'] + 2 * abs(P['spoke_dx'])
    P['rx0'] = P['as_d'] / 2 + P['rail_gap']          # rail inner face
    P['rx1'] = P['rx0'] + P['rail_t']
    P['bore'] = P['stem_d'] - P['grip']


def build():
    t, bw, ye = P['plate_t'], P['bw'], P['y_end']
    s = box(-bw / 2, bw / 2, -ye, ye, 0, t).fuse(cyl(P['hub_d'], t))
    # tab and pocket round the rail section (x rx0..rx1, y +-rail_w/2), open to -y
    f = P['pk_fit'] / 2
    px0, px1 = P['rx0'] - f, P['rx1'] + f
    py0, py1 = -P['rail_w'] / 2 - f, P['rail_w'] / 2 + f
    w = P['pk_wall']
    s = s.fuse(box(0, px0, -P['tab_w'] / 2, P['tab_w'] / 2, 0, t))
    s = s.fuse(box(px0 - w, px1 + w, py0, py1 + w, 0, t))
    s = s.cut(box(px0, px1, py0 - 1, py1, -1, t + 1))
    n = P['nub']
    for x, d in ((px0, 1), (px1, -1)):                 # nubs on both walls at the mouth, 45 deg lead-in
        tri = Part.Face(Part.makePolygon([V(x, py0, 0), V(x + d * n, py0 + n, 0), V(x + d * n, py0 + 2 * n, 0),
                                          V(x, py0 + 3 * n, 0), V(x, py0, 0)])).extrude(V(0, 0, t))
        s = s.fuse(tri)
    # collar
    s = s.fuse(cyl(P['bore'] + 2 * P['collar_wall'], t + P['collar_h']))
    s = s.cut(cyl(P['stem_d'] + P['stem_play'], t + 2, z=-1))
    s = s.cut(cyl(P['bore'], t + P['collar_h'] + 2, z=-1).common(box(-10, 10, -10, 10, t - 0.01, t + P['collar_h'] + 1)))
    s = s.cut(box(-10, 0, -P['slit'] / 2, P['slit'] / 2, t, t + P['collar_h'] + 1))   # slit to -x, collar only
    # spoke slots, open at the ends
    for sg in (1, -1):
        x = sg * P['spoke_dx']
        y0, y1 = sorted((sg * P['y_s0'], sg * (ye + 1)))
        s = s.cut(box(x - P['sw'] / 2, x + P['sw'] / 2, y0, y1, -1, t + 1))
        s = s.cut(cyl(P['sw'], t + 2, x, sg * P['y_s0'], -1))   # round slot bottom
    return s.removeSplitter()


def check(s):
    ok = True
    def bad(m):
        nonlocal ok; ok = False; print('ERROR ' + m)
    inside = lambda x, y, z: s.isInside(V(x, y, z), 1e-6, True)
    t = P['plate_t']
    for sg in (1, -1):
        for h in (P['span_min'] / 2, P['span_max'] / 2):
            if inside(sg * P['spoke_dx'], sg * h, t / 2): bad('spoke at %.1f not free' % (sg * h))
        if not inside(sg * P['spoke_dx'] + P['sw'] / 2 + 0.5, sg * P['span_min'] / 2, t / 2): bad('slot wall missing')
    if inside(0, 0, t / 2): bad('stem bore missing')
    if not inside(P['bore'] / 2 + 0.3, 2, t + 1): bad('collar missing')
    rc = ((P['rx0'] + P['rx1']) / 2, 0.0)
    if inside(rc[0], rc[1], t / 2) or inside(rc[0], -P['rail_w'] / 2 + 0.1, t / 2): bad('rail pocket blocked')
    if not inside(P['rx0'] - 0.5, 0, t / 2) or not inside(P['rx1'] + 0.5, 0, t / 2): bad('pocket walls missing')
    if P['y_s0'] < P['hub_d'] / 2 + 2: bad('slot runs into the hub')
    return ok


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    derive()
    doc = App.newDocument('valve-brace')
    sh = doc.addObject('Spreadsheet::Sheet', 'Parameter')
    for r, (n, v, note) in enumerate(PARAMS, start=1):
        sh.set('A%d' % r, n); sh.set('B%d' % r, str(v)); sh.set('C%d' % r, note)
    s = build()
    ok = check(s)
    o = doc.addObject('Part::Feature', 'ValveBrace'); o.Shape = s
    doc.recompute()
    doc.saveAs(os.path.join(here, 'valve-brace.FCStd'))
    Part.export([o], os.path.join(here, 'valve-brace.step'))
    bb = s.BoundBox
    print('Outer size  %.1f x %.1f x %.1f mm, %.2f cm3' % (bb.XLength, bb.YLength, bb.ZLength, s.Volume / 1000))
    print('Slots       %.1f wide from y %.1f to the ends at %.1f (spokes %.0f to %.0f apart), at x +-%.1f (spoke_dx TBD)'
          % (P['sw'], P['y_s0'], P['y_end'], P['span_min'], P['span_max'], P['spoke_dx']))
    print('Collar      bore %.1f on the %.1f stem, %.1f high, slit %.1f to -x' % (P['bore'], P['stem_d'], P['collar_h'], P['slit']))
    print('Pocket      rail x %.1f to %.1f, y +-%.2f, open to -y, nubs %.1f' % (P['rx0'], P['rx1'], P['rail_w'] / 2, P['nub']))
    print('Valid       %s, solids %d' % (s.isValid(), len(s.Solids)))
    print('Plausible   %s' % ok)


if __name__ == '__main__':
    main()
