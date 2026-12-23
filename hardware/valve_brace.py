# -*- coding: utf-8 -*-
"""
Valve brace (builder 2026-12-22), DRAFT: a flat bar between the two spokes beside the valve, lying on the
AirSpy, that steadies the valve stem and keeps the bleeder's C frame (valve_lever.py clamp) from turning.

    - long slots open at both ends take the two spokes: one brace for spoke distances of 30 to 60 mm at
      its height, 622 down to 406 two-cross (builder: no screw, just long open slots)
    - in the middle a small collar, thinner towards the top, four slits, its bore narrowing a little towards
      the top: the four fingers spring in a little onto the stem, right on top of the AirSpy (builder 2026-12-22)
    - a tab to the side (+x, the lever's side) ends in a wide flat face exactly at the C frame rail's inner
      face: the rail's two outer edges bear on it, so the frame cannot turn about the valve axis (builder
      2026-12-22: only against turning, no closed clip; a click pocket round the rail before)

Order: brace over the Clik Valve down onto the AirSpy, spokes in the slots; then the clamp from -y.

The two spokes beside the valve come from opposite flanges (rim holes alternate), so at the brace they sit
off the valve's plane by +-spoke_dx, one each side; the slots follow. spoke_dx is TBD (measure on the wheel
at the brace height); with 0 the bar would have to turn about the stem, which the pocket does not allow.

Frame as valve_lever.py: z along the valve axis towards the hub, x parallel to the wheel axle (+x to the
rail), y tangential. z = 0 is the brace's underside (= AirSpy top) and the print bed: prints flat, collar up.

Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/valve_brace.py
Produces hardware/valve-brace.FCStd, .step
"""

import math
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
    ('collar_wall', 1.6, 'Collar wall at its foot [est]'),
    ('collar_top', 0.8, 'Collar wall at its top: thinner upwards (builder 2026-12-22) [est]'),
    ('grip',       0.5, 'Bore at the collar top this much under the stem: the fingers spring in a little (builder 2026-12-22: not much; 2026-12-24: 0.2 tighter, was 0.3); the fingers spring over the 5.4 Clik Valve [est]'),
    ('slits',      4,   'Slits in the collar (builder 2026-12-22)'),
    ('slit',       0.8, 'Slit width [est]'),
    ('stem_play',  0.1, 'Bore through the bar and at the collar foot: stem + this (builder 2026-12-24: 0.2 tighter, was 0.3) [est]'),
    ('face_d',     3.0, 'Back of the flat C on the rail, depth (x) [est]'),
    ('hook_l',     1.5, 'Two small hooks either side of the rail, reaching this far along it (x); the rail is 3.0 [est]'),
    ('hook_w',     1.6, 'Hook width (y) [est]'),
    ('hook_play',  0.2, 'Play per side between hook and rail [est]'),
    ('slope_deg', 45.0, 'Slanted flanks from the C back to the spoke arms, against the bar (builder 2026-12-22) [est]'),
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
    # arms wider towards the middle, as wide as the hub there, bw at the ends; plate_t throughout (builder
    # 2026-12-22: not higher, wider)
    hm = P['hub_d'] / 2
    pts = [(-bw / 2, -ye), (bw / 2, -ye), (hm, 0), (bw / 2, ye), (-bw / 2, ye), (-hm, 0)]
    s = Part.Face(Part.makePolygon([V(x, y, 0) for x, y in pts + [pts[0]]])).extrude(V(0, 0, t)).fuse(cyl(P['hub_d'], t))
    # support: a flat C on the rail (builder 2026-12-22): the back's face at the rail's inner face (x = rx0), two
    # small hooks either side of the rail, slanted flanks back to the spoke arms
    x0, xb = P['rx0'], P['rx0'] - P['face_d']
    yh = P['rail_w'] / 2 + P['hook_play']              # hooks' inner faces
    fw = yh + P['hook_w']                              # half width of the C
    tn, k = math.tan(math.radians(P['slope_deg'])), (hm - bw / 2) / ye
    P['c_w'] = 2 * fw
    P['flank_y'] = (xb - hm + fw * tn) / (tn - k)        # where the flank meets the tapered bar edge
    ys = fw + xb / math.tan(math.radians(P['slope_deg']))   # flank run on to x = 0, inside the bar; the slots are cut after
    pts = [(0, -ys), (xb, -fw), (x0 + P['hook_l'], -fw), (x0 + P['hook_l'], -yh), (x0, -yh),
           (x0, yh), (x0 + P['hook_l'], yh), (x0 + P['hook_l'], fw), (xb, fw), (0, ys)]
    s = s.fuse(Part.Face(Part.makePolygon([V(x, y, 0) for x, y in pts + [pts[0]]])).extrude(V(0, 0, t)))
    # collar: thinner upwards, bore narrowing upwards, four slits: the fingers spring in a little
    b0, b1, h = P['stem_d'] + P['stem_play'], P['bore'], P['collar_h']
    s = s.fuse(Part.makeCone(b0 / 2 + P['collar_wall'], b1 / 2 + P['collar_top'], h, V(0, 0, t)))
    s = s.cut(cyl(b0, t + 2, z=-1))
    s = s.cut(Part.makeCone(b0 / 2, b1 / 2, h + 0.02, V(0, 0, t - 0.01)))
    for k in range(int(P['slits'])):
        sl = box(0, 10, -P['slit'] / 2, P['slit'] / 2, t, t + h + 1)
        s = s.cut(sl.rotated(V(0, 0, 0), V(0, 0, 1), 45 + 360 / P['slits'] * k))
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
    if not inside(P['stem_d'] / 2 + 0.6, 0, t + 0.5): bad('collar missing')
    if inside(0, 8, t + 0.5): bad('arm higher than the plate')
    if not inside(-P['hub_d'] / 2 + 0.6, 2, t / 2): bad('arm not wider at the middle')
    if inside(P['stem_d'] / 2 - 0.05, 0, t + P['collar_h'] - 0.2): pass
    else: bad('collar top does not grip')
    for yy in (-P['rail_w'] / 2, P['rail_w'] / 2):
        if not inside(P['rx0'] - 0.5, yy, t / 2): bad('face misses a rail edge')
        if inside(P['rx0'] + 0.05, yy * 0.99, t / 2): bad('face past the rail')
        if not inside(P['rx0'] + P['hook_l'] / 2, math.copysign(abs(yy) + P['hook_play'] + P['hook_w'] / 2, yy), t / 2): bad('hook missing')
    if P['flank_y'] + 1 > P['y_s0'] - P['sw'] / 2 and P['spoke_dx'] + P['sw'] / 2 > P['bw'] / 2 - 1: bad('flank runs into a slot')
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
    print('Collar      bore %.1f at the foot to %.1f at the top on the %.1f stem, wall %.1f to %.1f, %.1f high, %d slits %.1f'
          % (P['stem_d'] + P['stem_play'], P['bore'], P['stem_d'], P['collar_wall'], P['collar_top'], P['collar_h'], P['slits'], P['slit']))
    print('Support     flat C, back face at x %.1f (rail inner face), %.1f wide, hooks %.1f long beside the %.1f rail, flanks %.0f deg to the arms at y +-%.1f'
          % (P['rx0'], P['c_w'], P['hook_l'], P['rail_w'], P['slope_deg'], P['flank_y']))
    print('Valid       %s, solids %d' % (s.isValid(), len(s.Solids)))
    print('Plausible   %s' % ok)


if __name__ == '__main__':
    main()
