# -*- coding: utf-8 -*-
"""
Laser hub for checking the wheel alignment (builder 2026-12-24): a slim hub on two bearings 61902 (15 x 28 x 7, as in
pendulum_arm.py) that sits on the 15 mm thru-axle in place of the wheel and turns like it, with a clamp for a round
12 mm line laser module. The laser plane is the plane the wheel would roll in; on the drum (a line drawn by turning the
drum against a fixed pen) or on a marker beside the drum it shows the slip angle as the difference between a reading
in front of and behind the contact point (chat 2026-12-24).

    Hub      OD 36, 30 long between the outer faces of the bearings (builder: 30 mm over the outsides), both seats 7 deep
             from the faces, a 25 mm shoulder bore between them (bears on the outer rings only).
    Clamp    a block on the hub, beam along +x, in the hub's mid-plane. The module goes in from the front, its back end
             stops at the bottom of the bore, the cable leaves through a slot at the side.
               rear   a short 12.4 mm seat; an M3 screw from the top presses the module down onto it: the pivot.
               front  a 14 mm bore with room around the module (lens barrel). From the top an M3 set screw presses it
                      down, from below a printed spring tongue presses it up: the screw sets the height (the tilt of
                      the beam towards the axle), the tongue keeps a light grip on the lens barrel so it can still be
                      turned to focus.
               line   the round module turns in the bore about its own axis: loosen the rear screw, turn, tighten.
    Spacer   tube between the two inner rings on the axle, 16 long (30 - 2 x 7).

Setting up: the laser plane is the wheel plane exactly when the line stays put while the hub is turned (a plane square
to the axle maps onto itself). Aim at a wall or at the drum, turn the hub by hand and adjust height (front screw) and
line roll (module) until the line no longer moves.

Values marked [est] are chosen, not given. All diameters nominal; no print compensation (set it in the slicer).
PRINT  standing on the bearing face z = 0, no support: the bearing seats vertical, the tongue lies on the bed and
       prints first, the pocket above it bridges across y (8 mm), the nut slots enter from the +y face.
       PLA (material.py). The tongue moves up to tongue_dmax below the face z = 0: keep that free of the fork.

Frame: z along the axle, z = 0 one bearing face, the hub between z = 0 and hub_len; x the beam, y = 0 its plane with z.
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/laser_hub.py
Produces hardware/laser-hub.FCStd, laser-hub.step, laser-hub-spacer.step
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
    brg_od=28.0, brg_id=15.0, brg_w=7.0,   # [spec] 61902, builder 2026-12-24: 28 outside, 15 inside
    hub_len=30.0,                          # builder 2026-12-24: 30 mm over the outer faces
    hub_od=36.0,                           # [est] 4 mm wall over the seats
    shoulder_d=25.0,                       # [est] between the seats, 1.5 mm ledge for the outer rings
    ch=0.6,                                # [est] chamfer at the seat entries and the hub edges
    sp_id=15.2, sp_od=18.0,                # [est] inner spacer: on the 15 axle, clear of the 25 shoulder
    laser_d=12.0,                          # builder 2026-12-24: 12 mm round module
    seat_d=12.4,                           # [est] rear seat, 0.2 per side
    front_d=14.0,                          # [est] front bore: room for the tilt
    x0=17.0,                               # [est] bottom of the bore (module back end), 3 mm outside the seats
    rear_x=(20.0, 25.0),                   # [est] the rear seat, short so the module can tilt about it
    blk_x1=50.0,                           # [est] front face of the block
    blk_w=18.0,                            # [est] block width (y)
    blk_z=(0.0, 28.0),                     # [est] block from the bed to 2 mm under the other hub face
    zc=15.0,                               # [calc] hub mid-plane = beam plane
    rear_screw_x=22.5, front_screw_x=45.0,  # [est] screw axes
    m3_hole=3.4,                           # [spec] ISO 273 medium clearance M3
    nut_s=5.5, nut_m=2.4,                  # [spec] ISO 4032 M3 hex nut
    nut_clr=0.3,                           # [est] slot clearance on width and thickness
    nut_z=(23.3, 24.0),                    # [est] bottom of the nut slot, rear and front
    tongue_x=(26.0, 47.0),                 # [est] tongue root and free end
    tongue_w=8.0, tongue_t=1.5,            # [est]
    slot_w=1.0,                            # [est] slot around the tongue
    pocket_top=6.5,                        # [est] pocket above the tongue; 1.5 mm wall to the front bore
    bump_x=(43.5, 46.5), bump_w=5.0,       # [est] under the front screw
    bump_free=1.8,                         # [est] the bump stands this far into the front bore, unloaded
    win_clr=0.5,                           # [est] window around the bump
    preload_min=0.3,                       # [est] least tongue deflection at the highest setting
    cable_w=3.0,                           # [est] cable slot (width in z), towards -y
)
p = type('P', (), P)
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)


def hub_body():
    L, r = p.hub_len, p.hub_od / 2
    body = Part.makeCylinder(r, L)
    x0, x1 = 13.0, p.blk_x1                    # the block reaches into the hub; the bores below clear it again
    z0, z1 = p.blk_z
    body = body.fuse(Part.makeBox(x1 - x0, p.blk_w, z1 - z0, V(x0, -p.blk_w / 2, z0)))
    # bearing seats and shoulder bore
    rs, w = p.brg_od / 2, p.brg_w
    for z in (0.0, L - w):
        body = body.cut(Part.makeCylinder(rs, w, V(0, 0, z)))
    body = body.cut(Part.makeCylinder(p.shoulder_d / 2, L, V(0, 0, 0)))
    for zf, d in ((0.0, 1), (L, -1)):          # entry chamfers of the seats
        body = body.cut(Part.makeCone(rs + p.ch, rs, p.ch, V(0, 0, zf), V(0, 0, d)))
    # laser bores along +x in the plane z = zc
    zc = p.zc
    body = body.cut(Part.makeCylinder(p.front_d / 2, p.blk_x1 - p.x0 + 1, V(p.x0, 0, zc), X))
    seat = Part.makeCylinder(p.front_d / 2 + 1, p.rear_x[1] - p.rear_x[0], V(p.rear_x[0], 0, zc), X).cut(
        Part.makeCylinder(p.seat_d / 2, p.rear_x[1] - p.rear_x[0], V(p.rear_x[0], 0, zc), X))
    body = body.fuse(seat.common(Part.makeBox(p.rear_x[1] - p.rear_x[0], p.blk_w, p.blk_z[1],
                                              V(p.rear_x[0], -p.blk_w / 2, 0))))
    # cable slot to -y at the back end
    body = body.cut(Part.makeBox(3.0, p.blk_w, p.cable_w, V(p.x0, -p.blk_w, zc - p.cable_w / 2)))
    # screws from the top with nut slots from +y
    sw, st = p.nut_s + p.nut_clr, p.nut_m + p.nut_clr
    r_corner = p.nut_s / 3 ** 0.5 + p.nut_clr
    for xs, zn in ((p.rear_screw_x, p.nut_z[0]), (p.front_screw_x, p.nut_z[1])):
        body = body.cut(Part.makeCylinder(p.m3_hole / 2, p.blk_z[1] - zc + 1, V(xs, 0, zc)))
        body = body.cut(Part.makeBox(sw, p.blk_w / 2 + r_corner + 1, st, V(xs - sw / 2, -r_corner, zn)))
    # spring tongue on the bed under the front bore: pocket above it, slots around it, window for the bump
    tx0, tx1 = p.tongue_x
    tw, t, s = p.tongue_w, p.tongue_t, p.slot_w
    body = body.cut(Part.makeBox(tx1 + s - tx0, tw + 2 * s, p.pocket_top - t, V(tx0, -tw / 2 - s, t)))
    for yy in (-tw / 2 - s, tw / 2):
        body = body.cut(Part.makeBox(tx1 + s - tx0, s, t + 1, V(tx0, yy, -1)))
    body = body.cut(Part.makeBox(s, tw + 2 * s, t + 1, V(tx1, -tw / 2 - s, -1)))
    bx0, bx1 = p.bump_x
    wc = p.win_clr
    body = body.cut(Part.makeBox(bx1 - bx0 + 2 * wc, p.bump_w + 2 * wc, zc, V(bx0 - wc, -p.bump_w / 2 - wc, p.pocket_top - 0.5)))
    bump_top = zc - p.front_d / 2 + p.bump_free
    body = body.fuse(Part.makeBox(bx1 - bx0, p.bump_w, bump_top - t, V(bx0, -p.bump_w / 2, t)))
    return body.removeSplitter(), bump_top


def spacer():
    L = p.hub_len - 2 * p.brg_w
    return Part.makeCylinder(p.sp_od / 2, L).cut(Part.makeCylinder(p.sp_id / 2, L)), L


hub, bump_top = hub_body()
sp, sp_len = spacer()

# --- checks
for k, b in (('hub', hub), ('spacer', sp)):
    assert b.isValid() and len(b.Solids) == 1, k
zc, r_m = p.zc, p.laser_d / 2
assert p.x0 - p.brg_od / 2 >= 2.5, "wall between the bore bottom and the bearing seats"
assert p.blk_z[1] <= p.hub_len, "block inside the hub length"
# front: the module axis between the screw's lowest and highest setting; the spring always presses
zc_hi = bump_top - p.preload_min + r_m          # highest module axis with the least preload
zc_lo = zc - (p.front_d / 2 - r_m)               # module on the bottom of the front bore (bump fully down)
d_max = bump_top - (zc_lo - r_m)                 # tongue deflection then
assert zc_hi <= zc + (p.front_d / 2 - r_m), "highest setting inside the front bore"
L_t = p.front_screw_x - p.tongue_x[0]
eps = 3 * p.tongue_t * d_max / (2 * L_t ** 2)
F = 3 * material.E * (p.tongue_w * p.tongue_t ** 3 / 12) * d_max / L_t ** 3
assert eps <= material.STRAIN_SNAP, "tongue root strain %.4f" % eps
# rear: the module lies on the bottom of the seat; tilt range about it
zc_rear = zc - (p.seat_d / 2 - r_m)
lever = p.front_screw_x - p.rear_screw_x
tilt_dn = (zc_lo - zc_rear) / lever * 57.2958
tilt_up = (zc_hi - zc_rear) / lever * 57.2958
seat_len = p.rear_x[1] - p.rear_x[0]
tilt_seat = (p.seat_d - p.laser_d) / seat_len * 57.2958
assert tilt_seat >= max(abs(tilt_dn), abs(tilt_up)), "the rear seat lets the module tilt that far"
# walls around the nut slots
st = p.nut_m + p.nut_clr
for name, zn, top_bore in (('rear', p.nut_z[0], zc + p.seat_d / 2), ('front', p.nut_z[1], zc + p.front_d / 2)):
    assert zn - top_bore >= 1.5, name + " wall under the nut"
    assert p.blk_z[1] - (zn + st) >= 1.0, name + " wall over the nut"
assert p.pocket_top <= zc - p.front_d / 2 - 1.2, "wall between the pocket and the front bore"
assert p.sp_od / 2 < p.shoulder_d / 2 - 1.0, "spacer clears the shoulder bore"

# screw lengths: from the top face to the module, plus a nut's height of thread
rear_len = p.blk_z[1] - (zc_rear + r_m)
front_min = p.blk_z[1] - (zc_hi + r_m)
front_max = p.blk_z[1] - (zc_lo + r_m)
print("hub: OD %.0f x %.0f, seats %.0f x %.0f both ends, shoulder %.0f; spacer %.1f/%.0f x %.0f"
      % (p.hub_od, p.hub_len, p.brg_od, p.brg_w, p.shoulder_d, p.sp_id, p.sp_od, sp_len))
print("beam plane z = %.1f (mid of the hub), block to x = %.0f, bore bottom x = %.0f" % (zc, p.blk_x1, p.x0))
print("tilt of the beam towards the axle: %+.1f .. %+.1f deg (front screw), rear seat allows +-%.1f deg"
      % (tilt_dn, tilt_up, tilt_seat))
print("tongue: %.0f long to the bump, %.1f thick, deflection %.1f .. %.1f mm, root strain %.4f (limit %.3f), %.1f N at most"
      % (L_t, p.tongue_t, p.preload_min, d_max, eps, material.STRAIN_SNAP, F))
print("screws M3: rear clamp from the top %.1f mm to the module -> M3 x 8 (0.8 mm to spare); front set screw %.1f .. %.1f mm -> M3 x 10 set screw (ISO 4026)"
      % (rear_len, front_min, front_max))
doc = App.newDocument('LaserHub')
doc.addObject('Part::Feature', 'hub').Shape = hub
doc.addObject('Part::Feature', 'spacer').Shape = sp.translated(V(0, -40, 0))
hub.exportStep(os.path.join(here, 'laser-hub.step'))
sp.exportStep(os.path.join(here, 'laser-hub-spacer.step'))
for k, b in (('hub', hub), ('spacer', sp)):
    vol = b.Volume / 1000
    print("  %-7s %.2f cm3, about %.1f g %s" % (k, vol, vol * material.RHO, material.NAME))
doc.recompute(); doc.saveAs(os.path.join(here, 'laser-hub.FCStd'))
