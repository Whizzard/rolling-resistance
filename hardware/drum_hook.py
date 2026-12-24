# -*- coding: utf-8 -*-
"""
Hook for the calibration weight's string at the drum edge (builder 2026-12-19). DRAFT: values marked [est] are placeholders.

    Plate    lies on the drum's end face over one of the 5 holes (5 mm, builder 2026-12-19) near the edge. A printed M5
             thread through it; an M5 screw goes in from outside, its shank stands out of the plate's back and is
             simply plugged into the hole in the end face. The plate reaches from below the hole up past the edge.
    Tongue   turns over the edge and lies on the drum surface; a 2 mm hole about 20 mm from the end face (builder
             2026-12-19) takes the thin string, a groove across the tongue's underside lets the string leave in
             either direction without being pinched. The inner corner is a small fillet: the drum edge is
             chamfered (builder 2026-12-19), so it clears; a relief bore there only weakened it.

PRINT  on the plate's outer face (screw-head side): the thread vertical, the tongue standing up, no support. PLA (material.py).

Frame: x along the drum axis, x = 0 the end face, the drum at x > 0; z radial, z = 0 the drum surface, the drum at
z < 0; y tangential.
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/drum_hook.py
Produces hardware/drum-hook.FCStd, drum-hook.step
"""
import math
import os
import re
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import material  # noqa: E402  print material (builder 2026-12-24: PLA)
import FreeCAD as App
import Part
from FreeCAD import Vector as V

here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
from printed_thread import internal_thread

with open(os.path.join(here, '..', 'firmware', 'src', 'config.h')) as f:
    U_DRUM = float(re.search(r'DRUM_CIRCUMFERENCE_M\s*=\s*([0-9.]+)', f.read()).group(1))

P = dict(
    R=U_DRUM * 1000 / (2 * math.pi),   # [calc] drum radius from config.h
    hole_d=5.0,                        # builder 2026-12-19: holes in the end face
    hole_e=14.0,                       # builder 2026-12-20: 14 mm edge to hole centre (photo estimate; was 15); TBD measure
    m5_d=5.0, m5_pitch=0.8,            # [spec] M5 coarse (ISO 261)
    thread_clr=0.2,                    # [est] as balance_clip.py
    t_p=6.0,                           # [est] plate thickness = thread length
    below=7.0,                         # [est] plate below the hole centre
    w=14.0,                            # [est] width (tangential)
    t_t=3.0,                           # [est] tongue thickness
    str_x=20.0,                        # builder 2026-12-19: string hole about 20 mm onto the surface
    str_d=2.0,                         # builder 2026-12-19
    beyond=5.0,                        # [est] tongue beyond the string hole
    groove_w=1.6, groove_h=0.8,        # [est] string groove under the tongue, across it
    r_out=3.0,                         # [est] outer corner radius
    r_in=1.0,                          # [est] inner fillet, under the drum's chamfer (chamfer size TBD measure)
    m5_insert=10.0,                    # [est] screw shank into the hole, < 15 mm plywood disc
)
p = type('P', (), P)
Y = V(0, 1, 0)

z_bot = -p.hole_e - p.below
x_end = p.str_x + p.beyond
# profile in the x-z plane: plate x in [-t_p, 0] from z_bot up to the tongue top, tongue z in [0, t_t] out to x_end
prof = Part.Face(Part.makePolygon([V(-p.t_p, 0, z_bot), V(0, 0, z_bot), V(0, 0, 0), V(x_end, 0, 0),
                                   V(x_end, 0, p.t_t), V(-p.t_p, 0, p.t_t), V(-p.t_p, 0, z_bot)]))
body = prof.extrude(V(0, p.w, 0)).translated(V(0, -p.w / 2, 0))
outer = [e for e in body.Edges if abs(e.Vertexes[0].Point.x + p.t_p) < 1e-6 and abs(e.Vertexes[1].Point.x + p.t_p) < 1e-6
         and abs(e.Vertexes[0].Point.z - p.t_t) < 1e-6 and abs(e.Vertexes[1].Point.z - p.t_t) < 1e-6]
inner = [e for e in body.Edges if all(abs(v.Point.x) < 1e-6 and abs(v.Point.z) < 1e-6 for v in e.Vertexes)]
assert len(inner) == 1
body = body.makeFillet(p.r_out, outer).makeFillet(p.r_in, inner)
# tongue's underside flat: the drum's sag over the width is printed below (0.05 mm)
# printed M5 along -x from the end face through the plate
r5 = (p.m5_d + p.thread_clr) / 2
th = internal_thread(p.m5_d, p.m5_pitch, p.t_p + 0.02, p.thread_clr)
th.rotate(V(0, 0, 0), Y, -90)                       # +z -> -x ... thread from x = 0 to -t_p
body = body.cut(th.translated(V(0.01, 0, -p.hole_e)))
# string hole and groove
body = body.cut(Part.makeCylinder(p.str_d / 2, p.t_t + 4, V(p.str_x, 0, -2), V(0, 0, 1)))
body = body.cut(Part.makeBox(p.groove_w, p.w + 2, p.groove_h + 2, V(p.str_x - p.groove_w / 2, -p.w / 2 - 1, -2)))
body = body.removeSplitter()

# --- checks
assert body.isValid() and len(body.Solids) == 1
assert p.hole_e - r5 - p.r_in > 3.0, "wall between thread and the fillet"
assert p.below - r5 >= 3.0, "wall under the thread"
assert p.str_x - p.str_d / 2 > 3.0 and p.beyond - p.str_d / 2 >= 3.0, "string hole in the tongue"
assert p.groove_h < p.t_t - 1.5
turns = p.t_p / p.m5_pitch
sag = p.R - math.sqrt(p.R ** 2 - (p.w / 2) ** 2)
print("drum r %.1f mm (U %.3f m); hole %.1f mm from the edge; plate %.0f thick (printed M5, %.1f turns), %.1f below the hole"
      % (p.R, U_DRUM, p.hole_e, p.t_p, turns, p.below))
print("tongue %.0f thick, %.0f long on the surface, string hole %.0f at %.0f, groove %.1f x %.1f; underside sag %.3f mm over %.0f"
      % (p.t_t, x_end, p.str_d, p.str_x, p.groove_w, p.groove_h, sag, p.w))
print("screw M5 x %.0f (plate %.0f + %.0f into the hole)" % (p.t_p + p.m5_insert, p.t_p, p.m5_insert))
bb = body.BoundBox
print("hook %.1f x %.1f x %.1f mm, %.2f cm3, about %.1f g %s" % (bb.XLength, bb.YLength, bb.ZLength, body.Volume / 1000, body.Volume / 1000 * material.RHO, material.NAME))

doc = App.newDocument('DrumHook')
doc.addObject('Part::Feature', 'DrumHook').Shape = body
ref = Part.makeCylinder(p.R, 40, V(0, 0, -p.R), V(1, 0, 0)).common(Part.makeBox(40, 60, 40, V(0, -30, -40)))
ref = ref.cut(Part.makeCylinder(p.hole_d / 2, 20, V(-1, 0, -p.hole_e), V(1, 0, 0)))   # not printed: drum edge with hole
doc.addObject('Part::Feature', 'Drum_reference').Shape = ref
doc.recompute(); doc.saveAs(os.path.join(here, 'drum-hook.FCStd'))
body.exportStep(os.path.join(here, 'drum-hook.step'))
