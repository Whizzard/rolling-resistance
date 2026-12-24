# -*- coding: utf-8 -*-
"""
Set of C clips for the valve stem between the AirSpy and the spoke (builder 2026-12-22): they
snap onto the stem from the side and fill the gap along it. The gap is 10 to 30 mm (builder's
estimate); a set of seven lengths reaches every whole millimetre in that range with one clip or
two clips stacked end to end (smallest such set, found by search in this script, check()).

    length 10 ... 30 mm  =  one clip  or  two different clips

Cross-section (every clip the same, only the length differs): a ring round the stem with a slot
to one side, the slot narrower than the stem so the clip snaps on.

Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/valve_spacer.py
Produces hardware/valve-spacer.FCStd, .step (all clips in a row, standing on an end face, z = 0
the bed, no support).
"""

import itertools
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')

import FreeCAD as App
import Part
from FreeCAD import Vector as V

PARAMS = [
    ('stem_d',    5.8, 'Valve stem under the AirSpy, measured (valve_lever.py)'),
    ('fit',       0.3, 'Bore over the stem, total [est]'),
    ('wall',      1.6, 'Ring wall [est]'),
    ('snap',      0.8, 'Slot this much narrower than the stem: snaps on (sized for PETG; PLA since 2026-12-24 is stiffer: TBD on the print) [est]'),
    ('chamfer',   0.4, 'Edge chamfer at both ends, also against elephant foot [est]'),
    ('gap_min',  10.0, 'Smallest gap AirSpy to spoke (builder 2026-12-22: say 10)'),
    ('gap_max',  30.0, 'Largest gap (builder 2026-12-22: say 30)'),
    ('step',      1.0, 'Every length in this step (builder 2026-12-22: 1 mm)'),
    ('pitch',    14.0, 'Clip spacing on the plate [est]'),
]
P = {n: v for n, v, _ in PARAMS}
LENGTHS = [5, 6, 10, 12, 13, 14, 16]     # mm; seven is the least that covers 10..30 (see search())


def reach(ls):
    return set(ls) | {a + b for a, b in itertools.combinations(ls, 2)}


def targets():
    n = int(round((P['gap_max'] - P['gap_min']) / P['step']))
    return {P['gap_min'] + k * P['step'] for k in range(n + 1)}


def search():
    """Least number of lengths (whole mm, at least 3) that covers targets(); ties by least material."""
    T = targets()
    for n in range(2, 10):
        hits = sorted((sum(c), c) for c in itertools.combinations(range(3, int(P['gap_max']) + 1), n) if T <= reach(c))
        if hits: return n, hits


def clip(L):
    ri, ro = (P['stem_d'] + P['fit']) / 2, (P['stem_d'] + P['fit']) / 2 + P['wall']
    s = Part.makeCylinder(ro, L).cut(Part.makeCylinder(ri, L))
    w = P['stem_d'] - P['snap']
    s = s.cut(Part.makeBox(ro + 1, w, L + 2, V(0, -w / 2, -1)))          # slot towards +x
    c = P['chamfer']
    edges = [e for e in s.Edges if abs(e.BoundBox.ZLength) < 1e-6]   # all edges on both end faces
    s = s.makeChamfer(c, edges)
    return s.removeSplitter()


def check(shapes):
    ok = True
    T = targets()
    miss = sorted(T - reach(LENGTHS))
    if miss: ok = False; print('ERROR not reachable: %s' % miss)
    n, hits = search()
    if n < len(LENGTHS): ok = False; print('ERROR %d lengths would do: %s' % (n, hits[0][1]))
    for L, s in zip(LENGTHS, shapes):
        if not s.isValid() or len(s.Solids) != 1: ok = False; print('ERROR clip %d invalid' % L)
    return ok


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    doc = App.newDocument('valve-spacer')
    sh = doc.addObject('Spreadsheet::Sheet', 'Parameter')
    for r, (n, v, note) in enumerate(PARAMS, start=1):
        sh.set('A%d' % r, n); sh.set('B%d' % r, str(v)); sh.set('C%d' % r, note)
    sh.set('A%d' % (len(PARAMS) + 1), 'lengths'); sh.set('B%d' % (len(PARAMS) + 1), ' '.join(map(str, LENGTHS)))
    shapes, objs = [], []
    for i, L in enumerate(LENGTHS):
        s = clip(L); shapes.append(s)
        p = s.copy(); p.translate(V(i * P['pitch'], 0, 0))
        o = doc.addObject('Part::Feature', 'ValveSpacer%02d' % L); o.Shape = p; objs.append(o)
    ok = check(shapes)
    doc.recompute()
    doc.saveAs(os.path.join(here, 'valve-spacer.FCStd'))
    Part.export(objs, os.path.join(here, 'valve-spacer.step'))
    ro = (P['stem_d'] + P['fit']) / 2 + P['wall']
    print('Clips       %s mm, %d pieces, outer %.1f mm, bore %.1f, slot %.1f' % (LENGTHS, len(LENGTHS), 2 * ro, P['stem_d'] + P['fit'], P['stem_d'] - P['snap']))
    print('Material    %.1f cm3 in all' % (sum(s.Volume for s in shapes) / 1000))
    for t in sorted(targets()):
        how = [str(int(t))] if t in LENGTHS else ['%d+%d' % c for c in itertools.combinations(LENGTHS, 2) if sum(c) == t][:1]
        print('  %2d mm = %s' % (t, how[0]))
    print('Plausible   %s' % ok)


if __name__ == '__main__':
    main()
