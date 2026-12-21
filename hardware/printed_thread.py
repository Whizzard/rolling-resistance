# -*- coding: utf-8 -*-
"""
Printed internal ISO metric thread (shared by the hardware generators).

internal_thread(d, pitch, length, clr) returns the cut for a right-hand internal thread along +z from z = 0 to
z = length: the minor bore plus a sharp-V 60 deg groove swept along a helix (crest flat left out: H/8 over the
major radius). Both diameters come out clr over size (printed holes come out small).
"""
import math
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import Part
from FreeCAD import Vector as V


def minor_d(d, pitch):
    """internal minor diameter D1 = D - 1.0825 P (ISO 724)"""
    return d - 1.0825 * pitch


def internal_thread(d, pitch, length, clr):
    H = 0.866025 * pitch
    r1 = (minor_d(d, pitch) + clr) / 2
    ra = (d + clr) / 2 + H / 8                    # sharp apex of the groove
    rb = r1 - 0.1                                 # base inside the bore, so the groove opens into it
    hw = (ra - rb) * math.tan(math.radians(30))
    assert 2 * hw < pitch, "grooves do not overlap"
    n = math.ceil(length / pitch) + 2
    helix = Part.makeHelix(pitch, n * pitch, rb)
    prof = Part.makePolygon([V(rb, 0, -hw), V(ra, 0, 0), V(rb, 0, hw), V(rb, 0, -hw)])
    ps = Part.Wire(helix).makePipeShell([prof], True, True)
    groove = Part.Solid(ps) if ps.ShapeType != 'Solid' else ps
    # the bore reaches a pitch beyond the groove at both ends: with the groove's ends on the bore's caps the fuse
    # dropped the bore and left only the groove (M5 x 0.8, 2026-12-19)
    cut = Part.makeCylinder(r1, (n + 2) * pitch, V(0, 0, -pitch)).fuse(groove)
    cut.translate(V(0, 0, -pitch))
    cut = cut.common(Part.makeCylinder(ra + 1, length))   # trimmed to the length
    assert cut.Volume > math.pi * r1 ** 2 * length, "bore and groove fused"
    return cut
