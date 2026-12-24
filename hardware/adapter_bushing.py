# -*- coding: utf-8 -*-
"""
Adapter bushings for a 12 mm bore (builder 2026-12-21). Values marked [est] are chosen, not given.

    flanged          OD 15 through 10 mm material, 2 mm flange; insertion end chamfered.
    stepped          OD 15 x 6, OD 19 x 6, OD 25 x 10; the 15 end chamfered for easy threading in, the outer edge of
                     every other end face too: the faces clamp only a bearing's inner ring and clear its seal.
    stepped-clamp    as stepped, the 25 part 25 long; at its end a pocket for a flat M6 square nut (DIN 562,
                     slid in from the end face) and a radial M6 hole: a wing screw M6 x 10..12 clamps the 12 mm rod.

All diameters nominal as given; no print compensation (set it in the slicer).
PRINT  standing on the big end face (the 25 / flange face), chamfer up, no support. PLA (material.py).

Frame: z along the axis, z = 0 the front (chamfered) end, the bushing at z > 0.
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/adapter_bushing.py
Produces hardware/adapter-bushing.FCStd, adapter-bushing-{flanged,stepped,stepped-clamp}.step
"""
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import material  # noqa: E402  print material (builder 2026-12-24: PLA)
import FreeCAD as App
import Part
from FreeCAD import Vector as V

here = os.path.dirname(os.path.abspath(__file__))

P = dict(
    bore=12.0,                         # builder 2026-12-21
    fl_od=15.0, fl_len=10.0,           # builder 2026-12-21: OD 15 for 10 mm material
    fl_t=2.0,                          # builder 2026-12-21: 2 mm flange
    fl_d=20.0,                         # [est] flange diameter
    steps=((15.0, 6.0), (19.0, 6.0)),  # builder 2026-12-21: (OD, length) from the front
    big_d=25.0,                        # builder 2026-12-21: "about 25"
    big_len=10.0,                      # builder 2026-12-21
    big_len_clamp=25.0,                # builder 2026-12-21
    ch_front=1.0,                      # [est] outer chamfer at the front end
    ch_bore=0.5,                       # [est] bore chamfer both ends
    ch_edge=1.0,                       # [est] stepped: outer edge of every end face (shoulders, back end), so a
                                       #       face clamps only the bearing's inner ring and clears its seal
    nut_s=10.0, nut_m=3.2,             # [spec] DIN 562 M6 square nut, thin
    nut_clr=0.3,                       # [est] pocket clearance per side / thickness
    nut_r_in=7.0,                      # [est] pocket from this radius outwards (1 mm wall to the bore)
    screw_e=7.0,                       # [est] screw axis from the clamp's end face
    m6_hole=6.4,                       # [spec] ISO 273 medium clearance M6
)
p = type('P', (), P)
Z = V(0, 0, 1)


def revolve(segments, ce=0.0):
    """segments: (OD, length) from the front. Profile in the x-z plane with the bore and the chamfers, revolved.
    ce > 0 chamfers the outer edge of every shoulder face and of the back end face."""
    rb, cb, cf = p.bore / 2, p.ch_bore, p.ch_front
    r0 = segments[0][0] / 2
    pts = [V(rb + cb, 0, 0), V(r0 - cf, 0, 0), V(r0, 0, cf)]
    z = 0.0
    for i, (d, l) in enumerate(segments):
        z += l
        last = i + 1 == len(segments)
        if last and ce:
            pts += [V(d / 2, 0, z - ce), V(d / 2 - ce, 0, z)]
        else:
            pts.append(V(d / 2, 0, z))
        if not last:
            rn = segments[i + 1][0] / 2
            pts += [V(rn - ce, 0, z), V(rn, 0, z + ce)] if ce else [V(rn, 0, z)]
    pts += [V(rb + cb, 0, z), V(rb, 0, z - cb), V(rb, 0, cb), pts[0]]
    face = Part.Face(Part.makePolygon(pts))
    return face.revolve(V(0, 0, 0), Z, 360).removeSplitter(), z


def flanged():
    return revolve(((p.fl_od, p.fl_len), (p.fl_d, p.fl_t)))


def stepped(big_len):
    return revolve(p.steps + ((p.big_d, big_len),), p.ch_edge)


def clamp_cuts(length):
    """nut pocket open to the end face, radial screw hole along +x"""
    pw, pt = p.nut_s + 2 * p.nut_clr, p.nut_m + p.nut_clr
    zc = length - p.screw_e
    depth = p.screw_e + pw / 2
    pocket = Part.makeBox(pt, pw, depth + 1, V(p.nut_r_in, -pw / 2, length - depth))
    hole = Part.makeCylinder(p.m6_hole / 2, p.big_d, V(0, 0, zc), V(1, 0, 0))
    return pocket.fuse(hole), pw, pt


parts = {}
parts['flanged'], L_fl = flanged()
parts['stepped'], L_st = stepped(p.big_len)
cl, L_cl = stepped(p.big_len_clamp)
cuts, pw, pt = clamp_cuts(L_cl)
parts['stepped-clamp'] = cl.cut(cuts).removeSplitter()

# --- checks
for k, b in parts.items():
    assert b.isValid() and len(b.Solids) == 1, k
r_out = p.big_d / 2
r_nut_out = p.nut_r_in + pt
corner = (r_nut_out ** 2 + (pw / 2) ** 2) ** 0.5
for (d0, _), (d1, _) in zip(p.steps, p.steps[1:] + ((p.big_d, 0),)):
    assert (d1 - d0) / 2 - p.ch_edge >= 1.0, "flat shoulder left beside the chamfer"
assert p.nut_r_in - p.bore / 2 >= 1.0, "wall between bore and nut pocket"
assert r_out - r_nut_out >= 1.8, "outer wall over the nut (takes the clamp force)"
assert r_out - corner >= 0.4, "pocket corners inside the outer surface"
assert p.screw_e - p.m6_hole / 2 >= 3.0, "end wall beside the screw hole"
assert p.screw_e + pw / 2 < p.big_len_clamp - 3.0, "pocket stays in the 25 part"

print("flanged: OD %.0f x %.0f + flange %.0f x %.0f, bore %.0f, %.1f long" % (p.fl_od, p.fl_len, p.fl_d, p.fl_t, p.bore, L_fl))
print("stepped: %s + %.0f x %.0f, bore %.0f, %.1f long" % (" + ".join("%.0f x %.0f" % s for s in p.steps), p.big_d, p.big_len, p.bore, L_st))
print("clamp: 25 part %.0f long, %.1f total; DIN 562 pocket %.1f x %.1f from r %.1f to %.1f (corner r %.2f), outer wall %.1f, "
      "screw %.0f from the end; M6 from the surface to the bore %.1f mm -> wing screw M6 x 10..12"
      % (p.big_len_clamp, L_cl, pw, pt, p.nut_r_in, r_nut_out, corner, r_out - r_nut_out, p.screw_e, r_out - p.bore / 2))
doc = App.newDocument('AdapterBushing')
x = 0
for k, b in parts.items():
    doc.addObject('Part::Feature', k.replace('-', '_')).Shape = b.translated(V(x, 0, 0))
    b.exportStep(os.path.join(here, 'adapter-bushing-%s.step' % k))
    vol = b.Volume / 1000
    print("  %-14s %.2f cm3, about %.1f g %s" % (k, vol, vol * material.RHO, material.NAME))
    x += 40
doc.recompute(); doc.saveAs(os.path.join(here, 'adapter-bushing.FCStd'))
