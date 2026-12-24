# -*- coding: utf-8 -*-
"""
Spring drum (builder 2026-12-11): the roller a constant-force spring sits on, for the wheel load by two
springs instead of the sliding weight (one before, one behind the drum). Spring: Sodemann CF039-0795,
stainless 301, strip 25.40 x 0.30 mm, Di 23.25 mm, De 30.50 mm, 35.40 N (sodemann-federn.de, 2026-12-11).

    Drum      Di + about 12 %: the coil grips it by its own tension (guide: 10 to 20 % over Di); the
              coil is not fastened, it turns with the drum.
    Flanks    conical, thicker at the drum, thinner at the rim, a little wider apart at the rim: they
              centre the strip and keep it from walking off. Both turn with the drum (no rubbing).
    Bearings  two ball bearings 6800 (10 x 19 x 5 mm, the velomobile's idler pulley bearing, knowledge base
              "Ersatzteile", 2026-12-11), one in each end, on a 10 mm axle. Each seat ends in a flat shoulder
              for the OUTER ring (seat A's, printed over air, a 45 deg cone, builder 2026-12-15); the bore between the seats clears the inner rings (builder 2026-12-11), so
              the drum touches only the outer rings. The inner rings are held on the axle from outside
              (washers or the frame cheeks against the inner rings only).
    Two parts the spring has to go on over one end: body = flank A + drum + spigot, flank B a ring pressed
              onto the spigot. The spigot end has a chamfer to the drum: the coil is screwed on over it
              (lift the inner end, turn the drum the way that opens it, push).

PRINT  both flat, no support: the body standing on flank A (the cone of A rises towards the drum, the
lower seat's shoulder a 45 deg cone), flank B lying on its outer face. PLA (material.py; builder 2026-12-24). PLA creeps
under the constant press fit and the strip's grip: check the bearing seats and the coil's grip after a while (PETG was meant; ABS warps).

Frame: z = drum axis, z = 0 the outer face of flank A.
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/spring_drum.py
Produces hardware/spring-drum.FCStd and spring-drum-{body,flank}.step
"""
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import FreeCAD as App
import Part
from FreeCAD import Vector as V

P = dict(
    # spring (Sodemann CF039-0795, product page 2026-12-11)
    sp_di=23.25,                   # [datasheet] coil inner diameter
    sp_de=30.50,                   # [datasheet] coil outer diameter
    sp_w=25.40,                    # [datasheet] strip width
    # drum
    drum_d=26.0,                   # [spec] Di + 12 % (guide 10 to 20 %, Lee Spring / Vulcan)
    play=0.8,                      # [est] axial play of the strip per side between the flanks, at the drum
    # flanks
    flank_d=36.0,                  # [est] coil De + 2.75 per side
    flank_root=3.0,                # [est] thickness at the drum ("a little thicker", builder 2026-12-11)
    flank_rim=1.5,                 # [est] thickness at the rim: the inner face is a cone
    spigot_d=24.0,                 # [est] flank B sits on it; smaller than the drum, the coil goes on over it
    spigot_fit=0.1,                # [est] flank B's bore this much under the spigot: pressed on (as valve_bleeder.py ring_fit)
    chamfer=0.8,                   # [est] 45 deg from the spigot up to the drum, within the strip's play: the coil is screwed on over it
    # bearings and axle
    brg_od=19.0, brg_w=5.0,        # [spec] 6800, the velomobile's idler bearing (knowledge base, builder 2026-12-11)
    brg_fit=0.1,                   # [est] seat this much under the bearing's OD: pressed in (as valve_bleeder.py ring_fit)
    axle_d=10.0,                   # [spec] builder 2026-12-11
    shoulder_d=15.0,               # [est] the shoulder's inner edge = the bore between the seats: under the outer ring's face,
                                   # clear of the inner ring (its face reaches about 12.5 [est]); check on the bearing
)
p = type('P', (), P)
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)


def cyl(d, h, z=0.0):
    return Part.makeCylinder(d / 2, h, V(0, 0, z))


def cone(d0, d1, h, z=0.0):
    return Part.makeCone(d0 / 2, d1 / 2, h, V(0, 0, z))


w_in = p.sp_w + 2 * p.play                   # between the flanks at the drum
z_a = p.flank_root                           # inner face of flank A at the drum
z_b = z_a + w_in                             # inner face of flank B at the drum
h = z_b + p.flank_root                       # body length = spigot end flush with flank B's outer face
rise = p.flank_root - p.flank_rim            # the cone over the flank's radial depth

# --- body: flank A, drum, spigot
flank_a = cyl(p.flank_d, p.flank_rim).fuse(cone(p.flank_d, p.drum_d, rise, p.flank_rim))   # rim thin, root thick
drum = cyl(p.drum_d, z_b - p.chamfer - z_a, z_a).fuse(cone(p.drum_d, p.spigot_d, p.chamfer, z_b - p.chamfer))
spigot = cyl(p.spigot_d, h - z_b + p.chamfer, z_b - p.chamfer)
body = flank_a.fuse(drum).fuse(spigot)
seat = p.brg_od - p.brg_fit
bore = p.shoulder_d                         # through the drum between the seats: clear of the inner rings
body = body.cut(cyl(seat, p.brg_w, -0.01))                                       # seat A, on the bed side
# seat A's shoulder is printed over air: 45 deg from the seat down to the bore (builder 2026-12-15: the flat
# ledge sagged); the outer ring bears on the cone's edge
body = body.cut(cone(seat, bore, (seat - bore) / 2, p.brg_w - 0.01))
body = body.cut(cyl(bore, h + 2, -1))
body = body.cut(cyl(seat, p.brg_w + 1, h - p.brg_w))                             # seat B, open at the top
body = body.removeSplitter()

# --- flank B: ring on the spigot, lying on its outer face (z = h) when printed
flank_b = cyl(p.flank_d, p.flank_rim, h - p.flank_rim).fuse(cone(p.drum_d, p.flank_d, rise, h - p.flank_root))
flank_b = flank_b.cut(cyl(p.spigot_d - p.spigot_fit, h + 2, -1)).removeSplitter()

press = math.pi / 4 * (p.spigot_d ** 2 - (p.spigot_d - p.spigot_fit) ** 2) * p.flank_root   # the press fit overlaps by design
assert body.common(flank_b).Volume < press + 0.5, "flank B touches the body only on the spigot"
assert seat < p.spigot_d - 2 * 1.6, "wall round seat B"
wall_b = (p.spigot_d - seat) / 2
cone_deg = math.degrees(math.atan(rise / ((p.flank_d - p.drum_d) / 2)))

print("drum %.1f (coil Di %.2f: +%.0f %%), %.1f between the flanks at the drum for the %.2f strip, %.1f at the rim; flanks %.1f, %.1f to %.1f thick (cone %.1f deg)"
      % (p.drum_d, p.sp_di, (p.drum_d / p.sp_di - 1) * 100, w_in, p.sp_w, w_in + 2 * rise, p.flank_d, p.flank_root, p.flank_rim, cone_deg))
print("body %.1f long; seats %.2f x %.1f at both ends (6800, %.0f x %.0f), shoulder %.2f wide for the outer ring, bore %.1f between (axle %.0f); spigot %.1f, wall round seat B %.2f; flank B bore %.2f"
      % (h, seat, p.brg_w, p.brg_od, p.brg_w, (seat - bore) / 2, bore, p.axle_d, p.spigot_d, wall_b, p.spigot_d - p.spigot_fit))
for n, s in (("body", body), ("flank", flank_b)):
    bb = s.BoundBox
    print("%-5s %.1f x %.1f x %.1f mm, %.2f cm3" % (n, bb.XLength, bb.YLength, bb.ZLength, s.Volume / 1000))

out = os.path.dirname(os.path.abspath(__file__))
doc = App.newDocument('SpringDrum')
for n, s in (("Body", body), ("Flank", flank_b)):
    o = doc.addObject('Part::Feature', n); o.Shape = s
# not printed: the spring's coil at rest, for the eye
ghost = doc.addObject('Part::Feature', 'Spring_reference')
ghost.Shape = cyl(p.sp_de, p.sp_w, z_a + p.play).cut(cyl(p.drum_d, p.sp_w + 2, z_a + p.play - 1))
doc.recompute()
doc.saveAs(os.path.join(out, 'spring-drum.FCStd'))
Part.export([doc.getObject('Body')], os.path.join(out, 'spring-drum-body.step'))
Part.export([doc.getObject('Flank')], os.path.join(out, 'spring-drum-flank.step'))
