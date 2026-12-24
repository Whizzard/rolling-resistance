# -*- coding: utf-8 -*-
"""
Laser hub for checking the wheel alignment (builder 2026-12-24): a slim hub on two bearings 61902 (15 x 28 x 7, as in
pendulum_arm.py) that sits on the 15 mm thru-axle in place of the wheel and turns like it (not clamped, no spacer),
with two slit clamps for a round 12 mm line laser module lying tangentially on the hub. The beam runs in a plane square
to the axle: on the drum (a line drawn by turning the drum against a fixed pen) or on a marker beside the drum it shows
the slip angle as the difference between a reading in front of and behind the contact point (chat 2026-12-24).

    Hub      OD 36, 30 long between the outer faces of the bearings (builder: 30 mm over the outsides), both seats 7 deep
             from the faces, a 25 mm shoulder bore between them (bears on the outer rings only). The ledge over the
             lower seat (printed face down) is a 45 deg cone (builder 2026-12-24: no overhang); the lower bearing stops
             on it at its outer edge, the upper one sits on a flat ledge (printed face up).
    Clamps   two rings grown out of the hub, the module axis along y (tangential), low over the build plate (builder:
             need not sit in the middle), as close to the axle as the bearing seat allows: between the clamps the
             module lies in a groove cut into the hub's mantle (builder 2026-12-24: more compact). Each ring slit towards +z, joined at the bottom; an M4 across the slit from
             the outside (+x) threads straight into the material of the inner half. The back end of the module is free
             for the cable; a battery can be stuck onto the base or the hub.
    Line     the round module turns in the clamps about its own axis: loosen, turn, tighten.

No tilt adjustment (builder 2026-12-24: plain slit clamps): reading the beam centre at +phi and -phi by turning the hub,
the beam's distance from its exit to the target is the same both times (tangent length sqrt(d^2 - a^2), d the target's
distance from the axle), so a beam tilted towards the axle shifts both readings alike and drops out of the difference.

Values marked [est] are chosen, not given. All diameters nominal; no print compensation (set it in the slicer).
PRINT  standing on the bearing face z = 0, no support: the clamp rings stand on the bed, the slits are vertical.
       PLA (material.py). M4 thread: the 3.3 mm hole tapped or the screw cut straight in.

Frame: z along the axle, z = 0 one bearing face, the hub between z = 0 and hub_len; x out to the clamps, y the beam.
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/laser_hub.py
Produces hardware/laser-hub.FCStd, laser-hub.step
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
    brg_od=28.0, brg_w=7.0,                # [spec] 61902, builder 2026-12-24: 28 outside, 15 inside
    hub_len=30.0,                          # builder 2026-12-24: 30 mm over the outer faces
    hub_od=36.0,                           # [est] 4 mm wall over the seats
    shoulder_d=25.0,                       # [est] between the seats, 1.5 mm ledge for the outer rings
    ch=0.6,                                # [est] chamfer at the seat entries
    laser_d=12.0,                          # builder 2026-12-24: 12 mm round module
    bore_d=12.2,                           # [est] clamp bore, 0.1 per side
    wall=2.5,                              # [est] ring wall under the bore: the hinge, bent along the layers
    wall_out=5.0,                          # [est] outer wall beside the bore: bent across the layers by the screw
                                           #       (builder 2026-12-24: not so thin there, layer adhesion)
    seat_wall=2.0,                         # [est] least wall between the module bore and a bearing seat
    clamp_y=(-13.0, 13.0), clamp_w=12.0,   # [est] ring centres along the beam, width of a ring
    slit=1.5,                              # [est]
    m4_clear=4.5, m4_core=3.3,             # [spec] ISO 273 medium clearance; tap drill M4
    head_d=7.5, head_k=3.0,                # [est] counterbore for an ISO 7380 / 4762 head (7.0 / 7.6 dk -> 8.0 for the 4762)
    screw_wall=2.0,                        # [est] wall between the bore and the screw hole
    top_wall=2.5,                          # [est] over the screw hole
    hole_stop=2.0,                         # [est] the threaded hole ends this far outside the shoulder bore
    hole_min=8.0,                          # [est] the threaded hole reaches at least this far in (x)
)
p = type('P', (), P)
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)

r_b = p.bore_d / 2
zc = p.wall + r_b                                   # module axis: the ring stands on the bed
xm = p.brg_od / 2 + p.seat_wall + r_b              # module axis: closest to the axle at y = 0, over the seat
x_out = xm + r_b + p.wall_out                       # outer face of the rings
z_s = zc + r_b + p.screw_wall + p.m4_clear / 2      # screw axis
z_top = z_s + p.m4_clear / 2 + p.top_wall
# end of the threaded hole: clear of the shoulder bore, measured at the hole's edge nearest the axle (y)
_yn = min(abs(y) for y in p.clamp_y) - p.m4_core / 2
x_stop = max(p.hole_min, ((p.shoulder_d / 2 + p.hole_stop) ** 2 - _yn ** 2) ** 0.5 if _yn < p.shoulder_d / 2 + p.hole_stop else 0.0)


def hub_body():
    L = p.hub_len
    body = Part.makeCylinder(p.hub_od / 2, L)
    y0, y1 = p.clamp_y[0] - p.clamp_w / 2, p.clamp_y[1] + p.clamp_w / 2
    for yc in p.clamp_y:
        body = body.fuse(Part.makeBox(x_out, p.clamp_w, z_top, V(0, yc - p.clamp_w / 2, 0)))
    # bearing seats and shoulder bore
    rs, w = p.brg_od / 2, p.brg_w
    for z in (0.0, L - w):
        body = body.cut(Part.makeCylinder(rs, w, V(0, 0, z)))
    body = body.cut(Part.makeCylinder(p.shoulder_d / 2, L))
    led = rs - p.shoulder_d / 2                        # 45 deg cone from the lower seat to the shoulder bore
    body = body.cut(Part.makeCone(rs, p.shoulder_d / 2, led, V(0, 0, w)))
    for zf, d in ((0.0, 1), (L, -1)):
        body = body.cut(Part.makeCone(rs + p.ch, rs, p.ch, V(0, 0, zf), V(0, 0, d)))
    # module bore along y, slits towards +z, M4 across from +x
    y0 -= 1
    body = body.cut(Part.makeCylinder(r_b, y1 - y0 + 1, V(xm, y0, zc), Y))
    for yc in p.clamp_y:
        ya = yc - p.clamp_w / 2 - 1
        body = body.cut(Part.makeBox(p.slit, p.clamp_w + 2, z_top - zc + 1, V(xm - p.slit / 2, ya, zc)))
        body = body.cut(Part.makeCylinder(p.m4_clear / 2, x_out - xm + 1, V(xm, yc, z_s), X))
        body = body.cut(Part.makeCylinder(p.head_d / 2, p.head_k + 1, V(x_out - p.head_k, yc, z_s), X))
        body = body.cut(Part.makeCylinder(p.m4_core / 2, xm - x_stop, V(x_stop, yc, z_s), X))
    return body.removeSplitter()


hub = hub_body()

# --- checks
assert hub.isValid() and len(hub.Solids) == 1
assert z_top <= p.hub_len, "clamps inside the hub length"
assert xm - r_b - p.brg_od / 2 >= p.seat_wall - 1e-9, "wall to the bearing seat"
assert z_s - p.m4_clear / 2 > p.brg_w and z_s + p.m4_clear / 2 < p.hub_len - p.brg_w, "threaded hole between the seats"
assert p.clamp_w >= p.head_d + 2.0, "counterbore inside the ring width"
gap = (p.clamp_y[1] - p.clamp_y[0]) - p.clamp_w
assert gap > 0, "clamps apart"
thread = xm - p.slit / 2 - x_stop
head_at = x_out - p.head_k
screw = head_at - (x_stop + 1.0)                    # longest that fits, 1 mm short of the hole's end
print("hub: OD %.0f x %.0f, seats %.0f x %.0f both ends, shoulder %.0f" % (p.hub_od, p.hub_len, p.brg_od, p.brg_w, p.shoulder_d))
print("module axis x = %.1f from the axle, z = %.1f over the bed; clamps at y = %s, %.0f wide, %.0f apart"
      % (xm, zc, p.clamp_y, p.clamp_w, gap))
print("M4 at z = %.1f: head seat %.1f from the axle, thread %.1f to %.1f (%.1f long) -> M4 x %d"
      % (z_s, head_at, x_stop, xm - p.slit / 2, thread, int(screw // 2 * 2)))
doc = App.newDocument('LaserHub')
doc.addObject('Part::Feature', 'hub').Shape = hub
hub.exportStep(os.path.join(here, 'laser-hub.step'))
vol = hub.Volume / 1000
print("  hub %.2f cm3, about %.1f g %s" % (vol, vol * material.RHO, material.NAME))
doc.recompute(); doc.saveAs(os.path.join(here, 'laser-hub.FCStd'))
