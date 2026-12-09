# -*- coding: utf-8 -*-
"""
Valve lever (builder 2026-12-09): second variant of the valve end of the bleeder, DRAFT. Same base at the hub
(ring, swivel, slide, servo: valve_bleeder.py, valve_bleeder_mount.py); the cap and clamp on the valve are
replaced, because adjusting them was fiddly (spoke bending, play in the joints, sticking when it tilts).

    Clamp   light stirrup with a FIXED length: a fork under the AirSpy around the Presta stem (snaps on
            from the side), a rail beside the AirSpy, a sleeve over the Schwalbe Clik Valve whose roof sits
            on the valve's end. Above the roof a clevis with a short axle (a piece of welding wire).
    Lever   two-armed, parallel to the wheel axle: the short arm reaches over the valve, an M3 grub screw in
            it is the tip on the pin (adjusted with the hex key, locked by its own thread); the long arm points
            outwards (+x, away from the valve) and has a slot for the spoke. The spoke runs parallel to the
            wheel plane (radial, along the valve axis), through the slot, its head (or a nipple) under the lever.
            The ring PULLS the spoke towards the hub: the outer end goes up, the tip goes down onto the pin.
            The spoke only pulls, so nothing bends; its thread in the swivel sets the length.
            Centrifugal force acts on the longer, heavier outer arm: it turns the tip away from the pin, the
            valve stays shut (builder 2026-12-09: fails safe).
    Ratio   pin travel = spoke travel x a / L (a: axle to tip, L: axle to spoke). The spoke goes wherever its
            plane meets the slot; a not too small, so the spoke needs little travel (builder 2026-12-09).

Frame: z along the valve axis towards the hub, z = 0 at the AirSpy's underside (rim side); x parallel to the
wheel axle, +x outwards to the lever's long arm; y tangential.
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/valve_lever.py
Produces hardware/valve-lever.FCStd and valve-lever-{clamp,lever}.step
"""
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import FreeCAD as App
import Part
from FreeCAD import Vector as V

P = dict(
    # the valve (builder 2026-12-09)
    span=40.0,                     # [est] AirSpy underside to the valve's end (builder: "about 40")
    stem_d=6.0,                    # Presta stem in the tube, M6 thread [spec]
    scv_d=5.5,                     # Schwalbe Clik Valve head (builder 2026-12-03)
    as_d=22.0,                     # TBD: AirSpy body diameter, caliper; the rail clears it
    scv_l=12.0,                    # TBD: how far the sleeve slides over the Clik Valve (free length above the AirSpy)
    pin_depth=1.0,                 # TBD: pin below the valve's end; the grub screw reaches it, set on the stand
    pin_travel=1.0,                # TBD: pin travel to open, for the ratio printout
    spoke_travel=1.5,              # [est] the ring's pull on the spoke per push (slide stroke, valve_bleeder_mount.py)
    # clamp
    fork_t=3.0,                    # [est] fork plate under the AirSpy
    fork_r=7.0,                    # [est] fork outline around the stem
    slot_w=6.3, mouth_w=5.6,       # [est] fork slot for the stem; mouth narrower: snaps on (PETG)
    rail_gap=1.0, rail_t=3.0,      # [est] rail beside the AirSpy, its thickness (x)
    w=8.0,                         # [est] width (y) of fork, rail and roof
    cap_fit=0.5, cap_wall=1.6,     # [est] sleeve loose over the Clik Valve on the diameter, its wall
    roof_t=3.0,                    # [est] roof on the valve's end, carries the clevis
    tip_hole=3.4,                  # [est] the grub screw reaches through the roof onto the pin
    # axle: welding wire (builder 2026-12-09)
    wire_d=2.0,                    # TBD: diameter of the wire on hand
    wire_fit=0.15,                 # [est] clearance on the diameter
    ear_t=2.5, ear_gap=0.2,        # [est] clevis cheeks, play per side to the lever
    eye_r=3.0,                     # [est] material around the axle
    # lever
    a=12.0,                        # [est] axle to the tip (short arm); not too small (builder 2026-12-09)
    l_min=12.0, l_max=30.0,        # [est] axle to the spoke: slot range (sets the ratio, meets the spoke's plane)
    lw=5.0, lh=5.0,                # [est] lever width (y) and height (z)
    lw_slot=8.0,                   # [est] wider round the spoke slot: seat for the spoke head
    spoke_slot=2.3,                # [est] slot for a 2.0 mm spoke
    lift=1.5,                      # [est] lever bottom above the roof: room for the tip's stroke
    m3_tap=2.5,                    # M3 tap drill for the grub screw
)
p = type('P', (), P)
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)


def box(x0, x1, y0, y1, z0, z1):
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def cyl(d, h, x=0, y=0, z=0, ax=Z):
    return Part.makeCylinder(d / 2, h, V(x, y, z), ax)


hw = p.w / 2
# --- clamp
zt = p.span                                    # valve end = roof underside
z_roof = zt + p.roof_t
rx0 = p.as_d / 2 + p.rail_gap                  # rail inner face
rx1 = rx0 + p.rail_t
cap_d = p.scv_d + p.cap_fit
cap_od = cap_d + 2 * p.cap_wall

fork = cyl(2 * p.fork_r, p.fork_t, z=-p.fork_t).fuse(box(0, rx1, -hw, hw, -p.fork_t, 0))
fork = fork.cut(cyl(p.slot_w, p.fork_t + 2, z=-p.fork_t - 1)).cut(box(-p.fork_r - 1, 0, -p.mouth_w / 2, p.mouth_w / 2, -p.fork_t - 1, 1))
rail = box(rx0, rx1, -hw, hw, -p.fork_t, z_roof)
sleeve = cyl(cap_od, p.scv_l + p.roof_t, z=zt - p.scv_l).cut(cyl(cap_d, p.scv_l, z=zt - p.scv_l))
roof = box(0, rx1, -hw, hw, zt, z_roof).fuse(cyl(cap_od, p.roof_t, z=zt))
xa = p.a                                       # axle
assert rx1 >= xa + p.eye_r, "the rail carries the clevis"
lz0 = z_roof + p.lift                          # lever bottom
za = lz0 + p.lh / 2                            # axle height
ye = p.lw / 2 + p.ear_gap
ears = box(xa - p.eye_r, xa + p.eye_r, ye, ye + p.ear_t, zt, za).fuse(cyl(2 * p.eye_r, p.ear_t, xa, ye, za, Y))
ears = ears.fuse(ears.mirror(V(0, 0, 0), Y))
clamp = fork.fuse(rail).fuse(sleeve).fuse(roof).fuse(ears)
clamp = clamp.cut(cyl(p.tip_hole, p.roof_t + 2, z=zt - 1))
clamp = clamp.cut(cyl(p.wire_d + p.wire_fit, 2 * (ye + p.ear_t) + 2, xa, -ye - p.ear_t - 1, za, Y))
clamp = clamp.removeSplitter()

# --- lever
x_end = xa + p.l_max + p.lw_slot / 2
lever = box(-p.lw, x_end, -p.lw / 2, p.lw / 2, lz0, lz0 + p.lh)
lever = lever.fuse(box(xa + p.l_min - p.lw_slot / 2, x_end, -p.lw_slot / 2, p.lw_slot / 2, lz0, lz0 + p.lh))
lever = lever.cut(box(xa + p.l_min - p.spoke_slot / 2, xa + p.l_max + p.spoke_slot / 2, -p.spoke_slot / 2, p.spoke_slot / 2, lz0 - 1, lz0 + p.lh + 1))
lever = lever.cut(cyl(p.m3_tap, p.lh + 2, 0, 0, lz0 - 1))                       # grub screw over the pin
lever = lever.cut(cyl(p.wire_d + p.wire_fit, p.lw + 2, xa, -p.lw / 2 - 1, za, Y))
lever = lever.removeSplitter()
assert not clamp.common(lever).Volume > 1e-6, "lever clear of the clamp"

# --- printout
r_min, r_max = p.a / p.l_max, p.a / p.l_min
print("clamp: fork z %.1f to 0, roof on the valve end z %.1f, axle z %.1f at x %.1f (wire %.1f mm, %.1f mm long)"
      % (-p.fork_t, zt, za, xa, p.wire_d, 2 * (ye + p.ear_t)))
print("lever: tip x 0 (M3 grub, reaches %.1f mm below the lever to the pin %.1f mm deep), spoke slot x %.1f to %.1f"
      % (p.lift + p.roof_t + p.pin_depth, p.pin_depth, xa + p.l_min, xa + p.l_max))
print("ratio a/L %.2f to %.2f: %.1f mm spoke travel gives %.2f to %.2f mm at the pin (needs %.1f TBD)"
      % (r_min, r_max, p.spoke_travel, p.spoke_travel * r_min, p.spoke_travel * r_max, p.pin_travel))
for n, s in (("clamp", clamp), ("lever", lever)):
    bb = s.BoundBox
    print("%-6s %.1f x %.1f x %.1f mm, %.2f cm3" % (n, bb.XLength, bb.YLength, bb.ZLength, s.Volume / 1000))

out = os.path.dirname(os.path.abspath(__file__))
doc = App.newDocument('ValveLever')
for n, s in (("clamp", clamp), ("lever", lever)):
    o = doc.addObject('Part::Feature', n.capitalize()); o.Shape = s
    s.exportStep(os.path.join(out, 'valve-lever-%s.step' % n))
ghost = doc.addObject('Part::Feature', 'AirSpyValve_reference')   # not printed: AirSpy body and Clik Valve, for the eye
ghost.Shape = cyl(p.as_d, zt - p.scv_l).fuse(cyl(p.scv_d, p.scv_l, z=zt - p.scv_l)).fuse(cyl(p.stem_d, 15, z=-15))
doc.recompute()
doc.saveAs(os.path.join(out, 'valve-lever.FCStd'))
