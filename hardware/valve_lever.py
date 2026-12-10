# -*- coding: utf-8 -*-
"""
Valve lever (builder 2026-12-09): second variant of the valve end of the bleeder, DRAFT. Same base at the hub
(ring, swivel, slide, servo: valve_bleeder.py, valve_bleeder_mount.py); the cap and clamp on the valve are
replaced, because adjusting them was fiddly (spoke bending, play in the joints, sticking when it tilts).

    Revision 2026-12-10 (builder, after the first print): lever half as long, both arms (too wobbly); front arm
    falls from the pivot to 2/3 height at the tip; between tip screw, pivot and spoke eye 2/3 of the width; the
    axle is an M2 screw (thread in the clamp's cheeks, 2 mm in the lever); the clamp 1 mm shorter than the valve
    so it sits tight between AirSpy and valve; tip hole 0.2 larger; over the valve the roof is sunk from above
    to 1 mm, so the tip screw reaches the pin with less length; then (builder) the valve end itself only 1 mm
    under the roof's top: the Clik Valve reaches up into the 5 mm roof, the lever sits lower, the screw is short.
    Then: lever 2 cm longer again (64 mm), narrower clip-in slit, a closed cap over the valve; the axle as low as
    possible in the flat-bottomed lever (a lug down to the tip's plane could not be printed): the tip moves about
    0.17 mm sideways over the full stroke (printout). Then (builder, the tip missed the valve's centre): the tip
    screw slants so that it is tangential to its arc about the axle and its end lies on the valve axis at the pin;
    however far it is screwed in, it meets the pin in the same spot (a vertical screw met it off-centre unless the
    axle sat at the tip's height).

    Clamp   light stirrup with a FIXED length: a fork under the AirSpy around the Presta stem (snaps on
            from the side), a rail beside the AirSpy, a short sleeve (4 to 5 mm) over the Clik Valve whose roof sits
            on the valve's end. Above the roof a clevis with a short axle (a piece of welding wire).
            The fork opens sideways, to -y (builder 2026-12-09; the sleeve did too until 2026-12-10, now a closed cap): its mouth lies on the
            print bed, flat; the fork's closed side (+y) stands proud in an arc round the stem, so it is not too
            thin, and comes on top in the print. A tangential hole
            through the fork plate takes a thin spring steel wire resting on the spokes just above the nipples: the
            clamp cannot turn about the valve.
    Lever   two-armed, parallel to the wheel axle: the short arm reaches over the valve, an M2 screw in
            it is the tip on the pin (adjusted with the hex key, locked by its own thread); the long arm points
            outwards (+x, away from the valve) and a double-conical hole for the spoke (builder 2026-12-09: no slot).
            The spoke runs parallel to the wheel plane (radial, along the valve axis) through it; under the lever
            a small clamp on the spoke, M4 and nut close beside it, slides to set the length.
            The ring PULLS the spoke towards the hub: the outer end goes up, the tip goes down onto the pin.
            The spoke only pulls, so nothing bends; its thread in the swivel sets the length.
            Centrifugal force acts on the longer, heavier outer arm: it turns the tip away from the pin, the
            valve stays shut (builder 2026-12-09: fails safe).
    Ratio   pin travel = spoke travel x a / L (a: axle to tip, L: axle to spoke); a not too small, so the spoke
            needs little travel (builder 2026-12-09). The clamp prints lying on its side (fibres along it), with
            teardrop holes across the bed.

Frame: z along the valve axis towards the hub, z = 0 at the AirSpy's underside (rim side); x parallel to the
wheel axle, +x outwards to the lever's long arm; y tangential.
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/valve_lever.py
Produces hardware/valve-lever.FCStd and valve-lever-{clamp,lever,spoke-clamp}.step
"""
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import FreeCAD as App
import Part
from FreeCAD import Vector as V

P = dict(
    # the valve (measured by the builder 2026-12-10, caliper)
    span=53.0,                     # [measured] AirSpy underside to the valve's end
    stem_d=5.8,                    # [measured] valve stem, lower part (under the AirSpy)
    scv_d=5.4,                     # [measured] Schwalbe Clik Valve head
    scv_h=13.5,                    # [measured] Clik Valve height, only for the reference body
    as_d=21.0,                     # [measured] AirSpy width; the rail clears it
    # AirSpy outline, only for the reference body (builder 2026-12-10): round about the valve on one side, on the
    # other tapering and a little thinner towards the next spoke (tangential, +y here)
    as_len=25.0,                   # [est] builder: 2 to 3 cm from the valve towards the next spoke
    as_tip_d=13.0, as_h=30.0, as_tip_h=20.0,   # [est] width at the tip, height at the valve and at the tip (builder 2026-12-10: about twice 15); display only
    preload=1.0,                   # [spec] builder 2026-12-10: the clamp 1 mm shorter than the span, sits tight
    scv_l=4.5,                     # sleeve over the Clik Valve: 4 to 5 mm are enough (builder 2026-12-09)
    pin_depth=1.0,                 # TBD: pin below the valve's end; the grub screw reaches it, set on the stand
    pin_travel=1.0,                # TBD: pin travel to open, for the ratio printout
    spoke_travel=1.5,              # [est] the ring's pull on the spoke per push (slide stroke, valve_bleeder_mount.py)
    # clamp
    fork_t=3.0,                    # [est] fork plate under the AirSpy
    fork_r=7.0,                    # [est] fork outline around the stem; on the closed side (+y) an arc proud of the clamp's width (builder 2026-12-09)
    slot_fit=0.5, mouth_snap=0.2,  # [est] fork slot this much wider than the stem; its mouth this much narrower: snaps on (PETG)
    wire_s_d=1.0,                  # TBD: spring steel wire across the fork, rests on the spokes just above the nipples, keeps the clamp from turning (builder 2026-12-09)
    wire_s_fit=0.2,                # [est] clearance on the diameter
    rail_gap=1.0, rail_t=3.0,      # [est] rail beside the AirSpy, its thickness (x)

    cap_fit=0.5, cap_wall=1.6,     # [est] sleeve loose over the Clik Valve on the diameter, its wall
    tear=0.3,                      # [est] holes across the print bed: 45 deg teardrop, cut flat this far above the round
    roof_t=5.0,                    # [est] roof on the valve's end, carries the clevis; 5 thick: it reaches out to the axle beyond the
                                   # rail (2026-12-10), about 0.1 mm under an assumed 4 N at the axle (3 thick: about 0.35)
    tip_hole=2.8,                  # [spec] the M2 tip reaches through the roof onto the pin (2.6 until 2026-12-10, builder: 0.2 larger)
    pass_t=1.0,                    # [spec] builder 2026-12-10: the valve end lies this far under the roof's top (the lever side): the
                                   # Clik Valve reaches up into the roof, the tip screw stays short
    # axle: an M2 screw (builder 2026-12-10; a welding wire until then): thread in the clamp's cheeks, 2 mm in the lever
    wire_d=2.0,                    # [spec] M2
    axle_tap=1.6,                  # [spec] M2 tap drill in the cheeks
    axle_lever=2.0,                # [spec] builder 2026-12-10: 2 mm in the lever
    ear_t=2.5, ear_gap=0.25,       # [est] clevis cheeks, play per side to the lever (0.2 too tight, builder 2026-12-10: 0.1 more in all)
    eye_r=3.0,                     # [est] material around the axle
    web_gap=0.8, web_t=1.6,        # [est] web over the lever joining the cheeks: lying, the upper cheek bridges from the roof to it (builder 2026-12-09)
    # lever
    spoke_x=88.0,                  # [measured] the spoke beside the valve = bearing of the slide to the wheel's centre plane (builder
                                   # 2026-12-10); up to 10 or 20 mm less will do, never more. The axle splits it so that the
                                   # spoke travel gives the pin travel (a / L = pin_travel / spoke_travel)
    lever_lx=64.0,                 # [spec] tip to spoke eye: builder 2026-12-10 half of spoke_x (44, too wobbly at 88), then
                                   # 2 cm longer again; the spoke runs inwards at a slant from the slide to the eye
    axle_wall=0.8,                 # [est] under the axle hole: the lever prints flat (builder 2026-12-10, a lug down to the tip's
                                   # plane could not be printed), so the axle sits as low as possible; the axle pulls on the
                                   # top of the hole (spoke and pin both push up), the thin wall below carries nothing
    front_h=0.5,                   # [spec] builder 2026-12-10: the front arm falls from the pivot to this part of lh at the tip (2/3 at first)
    thin_w=2.0 / 3.0,              # [spec] builder 2026-12-10: between tip, pivot and spoke eye this part of lw (2/3 or 1/2), 45 deg chamfers to the thick parts
    clip_w=1.2,                    # [est] slit at the outer end of the spoke slot (builder 2026-12-10): narrower than the spoke, it snaps in (1.6 too wide)
    lw=5.0, lh=8.0,                # [est] lever width (y) and height (z); 8 high: the long lever (2026-12-10) bends about 0.2 mm under
                                   # an assumed 2 N at the pin (PETG, E 2 GPa), at 5 high about 0.8 mm, near the whole pin travel
    lw_hole=7.0,                   # [est] wider round the spoke hole
    spoke_d=2.0, spoke_fit=0.2,    # spoke; the hole is an hourglass slot (builder 2026-12-09), straight across (y), no cone there
    sl_waist=1.0,                  # [est] hourglass slot (builder 2026-12-09): waist this much longer than round, along the lever (x)
    sl_deg=30.0,                   # [est] opening along the lever by this half angle: the spoke tilts as the lever swings
    sl_wall=1.6,                   # [est] boss wall round the slot at the faces
    # spoke clamp under the lever (builder 2026-12-09): slides on the spoke, an M4 and nut close beside it
    ck_z=9.0,                      # [est] block height along the spoke
    ck_slit=1.0,                   # [est] slit through the spoke bore, the M4 closes it
    m4_hole=4.3, m4_off=0.6,       # [est] M4 clearance; wall between spoke bore and M4 hole: as close as printable (builder 2026-12-09)
    nut_af=7.2, nut_d=2.4,         # [est] hex pocket for the M4 nut (DIN 934, 3.2 thick): only 2.4 deep, the nut stands 0.8 proud (builder: rather than closer)
    ck_wall=1.2,                   # [est] between the slit and the nut pocket
    lift=1.5,                      # [est] lever bottom above the roof: room for the tip's stroke
    m2_tap=1.6,                    # M2 tap drill: the tip screw cuts its thread in the lever (builder 2026-12-09: M2)
)
p = type('P', (), P)
p.lx = p.lever_lx                                                    # tip to spoke eye
p.a = p.lx * p.pin_travel / (p.pin_travel + p.spoke_travel)       # axle to the tip (short arm)
p.L = p.lx - p.a                                               # axle to the spoke
p.slot_w, p.mouth_w = p.stem_d + p.slot_fit, p.stem_d - p.mouth_snap
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)


def box(x0, x1, y0, y1, z0, z1):
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def cyl(d, h, x=0, y=0, z=0, ax=Z):
    return Part.makeCylinder(d / 2, h, V(x, y, z), ax)


ye = p.lw / 2 + p.ear_gap                      # clevis: inner face of the ears
hw = ye + p.ear_t                              # the clamp is one width: prints lying on its side (builder 2026-12-09: fibres)


def tear(d, x0, z0, zc, h, x=0):   # hole along z through the lying print: round plus a 45 deg roof towards +y, cut flat
    r = d / 2
    s = cyl(d, h, x, 0, z0)
    pts = [V(x - r * math.sqrt(0.5), r * math.sqrt(0.5), z0), V(x, r * math.sqrt(2), z0), V(x + r * math.sqrt(0.5), r * math.sqrt(0.5), z0)]
    s = s.fuse(Part.Face(Part.makePolygon([pts[0], pts[1], pts[2], V(x, 0, z0), pts[0]])).extrude(V(0, 0, h)))
    return s.cut(box(x - d, x + d, r + p.tear, 2 * d, z0 - 1, z0 + h + 1))


# --- clamp
zt = p.span - p.preload                        # the valve end's seat: short of the span, the clamp sits tight
z_roof = zt + p.pass_t                         # roof top, pass_t over the valve end
zr0 = z_roof - p.roof_t                        # roof underside: the Clik Valve reaches up into the roof
rx0 = p.as_d / 2 + p.rail_gap                  # rail inner face
rx1 = rx0 + p.rail_t
cap_d = p.scv_d + p.cap_fit
cap_od = cap_d + 2 * p.cap_wall

fork = box(0, rx1, -hw, hw, -p.fork_t, 0)       # joins the rail; the round part is added after the width cut
arc = cyl(2 * p.fork_r, p.fork_t, z=-p.fork_t).common(box(-50, 50, -hw, 50, -p.fork_t, 0))   # flat at -y (bed), arc at +y
rail = box(rx0, rx1, -hw, hw, -p.fork_t, z_roof)
sleeve = box(-cap_od / 2, cap_od / 2, -hw, hw, zt - p.scv_l, z_roof)   # full width, flush with the roof on both faces: no overhang, no step in the lying print (builder 2026-12-09)
xa = p.a                                       # axle
roof = box(0, max(rx1, xa + p.eye_r), -hw, hw, zr0, z_roof)   # on to the clevis beyond the rail (builder 2026-12-10: long lever)
lz0 = z_roof + p.lift                          # lever bottom
za = lz0 + p.axle_wall + p.axle_lever / 2      # axle low in the lever: little sideways travel of the tip (printout)
zw0 = lz0 + p.lh + p.web_gap                   # web over the lever
zw1 = zw0 + p.web_t
ears = box(xa - p.eye_r, xa + p.eye_r, ye, ye + p.ear_t, zr0, zw1)
ears = ears.fuse(ears.mirror(V(0, 0, 0), Y)).fuse(box(xa - p.eye_r, xa + p.eye_r, -hw, hw, zw0, zw1))
assert zw0 - (lz0 + p.lh) >= p.eye_r * math.tan(math.atan(p.pin_travel / p.a) * 1.5), "lever clears the web" 
clamp = fork.fuse(rail).fuse(sleeve).fuse(roof).fuse(ears)
clamp = clamp.common(box(-50, 50, -hw, hw, -50, 100))   # flat on both sides
clamp = clamp.fuse(arc)
clamp = clamp.cut(tear(p.slot_w, 0, -p.fork_t - 1, 0, p.fork_t + 2)).cut(box(-p.mouth_w / 2, p.mouth_w / 2, -50, 0, -p.fork_t - 1, 0))   # stem slot, mouth to -y
clamp = clamp.cut(cyl(p.wire_s_d + p.wire_s_fit, 2 * hw + 2, (p.slot_w / 2 + rx0) / 2, -hw - 1, -p.fork_t / 2, Y))   # spring wire, tangential, mid-plate between stem and rail (neutral axis); vertical in the lying print
# Clik Valve bore AFTER the roof: the valve reaches up into it (2026-12-10: the roof had filled it)
clamp = clamp.cut(tear(cap_d, 0, zt - p.scv_l - 1, 0, p.scv_l + 1))
# a closed cap over the Clik Valve, no side mouth: it centres the clamp (builder 2026-12-10)
# the tip screw slants: tangential to its arc about the axle at the pin, its end on the valve axis (builder 2026-12-10)
z_pin = zt - p.pin_depth                       # the pin, with the valve end on its seat
tilt = math.degrees(math.atan2(za - z_pin, xa))   # the axis leans this far from the valve axis, its head away from the axle


def slant(s):   # turn a shape built along +z on the valve axis into the tip screw's axis, about the pin
    return s.rotated(V(0, 0, z_pin), Y, -tilt)


clamp = clamp.cut(slant(tear(p.tip_hole, 0, z_pin - 0.5, 0, zt + p.pass_t + 2 - z_pin)))
clamp = clamp.cut(cyl(p.axle_tap, 2 * (ye + p.ear_t) + 2, xa, -ye - p.ear_t - 1, za, Y))   # M2 thread in the cheeks
clamp = clamp.removeSplitter()

# --- lever
xs = xa + p.L                                  # spoke hole
d0 = p.spoke_d + p.spoke_fit                   # hourglass slot: narrowest in the middle
l0 = d0 + p.sl_waist                                                 # length (x) at the waist
l1 = l0 + p.lh * math.tan(math.radians(p.sl_deg))                    # length (x) at the faces
zm = lz0 + p.lh / 2


def stadium(l, w, z):   # slot outline along x round xs, as a wire at height z
    r_ = w / 2; e = (l - w) / 2
    a1 = Part.Arc(V(xs + e, -r_, z), V(xs + e + r_, 0, z), V(xs + e, r_, z)).toShape()
    a2 = Part.Arc(V(xs - e, r_, z), V(xs - e - r_, 0, z), V(xs - e, -r_, z)).toShape()
    return Part.Wire([a1, Part.makeLine(V(xs + e, r_, z), V(xs - e, r_, z)), a2, Part.makeLine(V(xs - e, -r_, z), V(xs + e, -r_, z))])


hb = l1 + 2 * p.sl_wall                        # boss round the slot: a stadium too
boss = Part.Face(stadium(max(hb, p.lw_hole), p.lw_hole, lz0)).extrude(V(0, 0, p.lh))
# side profile (x-z): full height from the pivot back to the eye, falling to front_h at the tip
xb = boss.BoundBox.XMax + 1
prof = Part.Face(Part.makePolygon([V(-p.lw, 0, lz0), V(xb, 0, lz0), V(xb, 0, lz0 + p.lh), V(xa, 0, lz0 + p.lh),
                                   V(-p.lw / 2, 0, lz0 + p.front_h * p.lh), V(-p.lw, 0, lz0 + p.front_h * p.lh), V(-p.lw, 0, lz0)]))
prof = prof.extrude(V(0, p.lw + 2, 0)).translated(V(0, -p.lw / 2 - 1, 0))
tw = p.lw * p.thin_w / 2
# plan (x-y): full width at the tip screw and the pivot, slim between, 45 deg chamfers; on to the eye's straight
hw2, he = p.lw / 2, max(hb, p.lw_hole) / 2 - p.lw_hole / 2       # he: half the straight of the eye's stadium
xe = xs - he                                                     # where the eye's straight begins
ch, che = hw2 - tw, p.lw_hole / 2 - tw                           # chamfer lengths (45 deg)
half = [(-hw2, hw2), (hw2, hw2), (hw2 + ch, tw), (xa - p.eye_r - ch, tw), (xa - p.eye_r, hw2), (xa + p.eye_r, hw2),
        (xa + p.eye_r + ch, tw), (xe - che, tw), (xe, p.lw_hole / 2), (xs, p.lw_hole / 2), (xs, 0)]
pts = [V(x, y, lz0) for x, y in half] + [V(x, -y, lz0) for x, y in reversed(half[:-1])] + [V(-hw2, 0, lz0)]
pts = [V(-hw2, 0, lz0)] + pts[:-1]
plan = Part.Face(Part.makePolygon(pts + [pts[0]])).extrude(V(0, 0, p.lh))
lever = plan.common(prof).fuse(boss)
x_end = boss.BoundBox.XMax
for zf in (lz0 - 0.01, lz0 + p.lh + 0.01):
    lever = lever.cut(Part.makeLoft([stadium(l0, d0, zm), stadium(l1, d0, zf)], True, True))
lever = lever.cut(box(xs, x_end + 1, -p.clip_w / 2, p.clip_w / 2, lz0 - 1, lz0 + p.lh + 1))   # clip-in slit at the eye's outer end
lever = lever.cut(slant(cyl(p.m2_tap, lz0 + p.lh + 3 - z_pin, 0, 0, z_pin)))       # M2 tip over the pin, slanted
lever = lever.cut(cyl(p.axle_lever, p.lw + 2, xa, -p.lw / 2 - 1, za, Y))
lever = lever.removeSplitter()
assert not clamp.common(lever).Volume > 1e-6, "lever clear of the clamp"

# --- spoke clamp: block on the spoke under the lever, pulls it towards the hub; slides to set the length
ck_z1 = lz0 - 1.0                              # [est] 1 mm below the lever at rest
ck_z0 = ck_z1 - p.ck_z
xm4 = xs + d0 / 2 + p.m4_off + p.m4_hole / 2   # M4 right beside the spoke (builder: close to it)
rn = p.nut_af / math.sqrt(3)
ck_w = 2 * (p.ck_slit / 2 + p.ck_wall + p.nut_d)   # block width (y): slit, wall, nut pocket on one side; the head side alike
ck_x0, ck_x1 = min(xs - d0 / 2 - 2.0, xm4 - rn - 1.0), xm4 + rn + 1.0
ck = box(ck_x0, ck_x1, -ck_w / 2, ck_w / 2, ck_z0, ck_z1)
ck = ck.cut(cyl(d0, p.ck_z + 2, xs, 0, ck_z0 - 1))                                   # spoke bore
ck = ck.cut(box(xs, ck_x1 + 1, -p.ck_slit / 2, p.ck_slit / 2, ck_z0 - 1, ck_z1 + 1))   # slit from the bore through the M4 side; the back flexes
zc = (ck_z0 + ck_z1) / 2
ck = ck.cut(cyl(p.m4_hole, 30, xm4, -15, zc, Y))
nut = Part.Face(Part.makePolygon([V(xm4 + rn * math.cos(math.radians(60 * k)), 0, zc + rn * math.sin(math.radians(60 * k))) for k in range(7)]))
yb = ck.BoundBox.YMin
ck = ck.cut(nut.extrude(V(0, p.nut_d, 0)).translated(V(0, yb - 0.01, 0)))
ck = ck.removeSplitter()

# --- printout
print("clamp: fork z %.1f to 0, valve seat z %.1f (valve end %.1f), roof top %.1f over it, axle z %.1f at x %.1f (M2, cheeks %.1f mm outside)"
      % (-p.fork_t, zt, p.span, p.pass_t, za, xa, 2 * (ye + p.ear_t)))
sl = math.radians(tilt)
print("lever: tip end x 0 on the pin %.1f mm deep, the screw reaches %.1f mm below the lever (along its axis), spoke hole x %.1f, hourglass %.1f to %.1f mm long (x), %.1f wide straight"
      % (p.pin_depth, (lz0 - z_pin) / math.cos(sl), xs, l0, l1, d0))
print("tip: axle %.1f mm above its end, screw slanted %.1f deg (head %.2f mm off the axis at the lever's top, towards -x); its end slides %.2f mm on the pin over the %.1f mm stroke"
      % (za - z_pin, tilt, (lz0 + p.front_h * p.lh - z_pin) * math.tan(sl), p.pin_travel * math.tan(sl), p.pin_travel))
print("ratio a/L %.2f: %.1f mm spoke travel gives %.2f mm at the pin (needs %.1f TBD); M4 %.1f mm beside the spoke"
      % (p.a / p.L, p.spoke_travel, p.spoke_travel * p.a / p.L, p.pin_travel, xm4 - xs))
for n, s in (("clamp", clamp), ("lever", lever), ("spoke-clamp", ck)):
    bb = s.BoundBox
    print("%-11s %.1f x %.1f x %.1f mm, %.2f cm3" % (n, bb.XLength, bb.YLength, bb.ZLength, s.Volume / 1000))

out = os.path.dirname(os.path.abspath(__file__))
doc = App.newDocument('ValveLever')
for n, s in (("clamp", clamp), ("lever", lever), ("spoke-clamp", ck)):
    o = doc.addObject('Part::Feature', n.capitalize()); o.Shape = s
    s.exportStep(os.path.join(out, 'valve-lever-%s.step' % n))
ghost = doc.addObject('Part::Feature', 'AirSpyValve_reference')   # not printed: AirSpy body and Clik Valve, for the eye
def airspy():   # round about the valve, tapering towards +y, its top sloping down to the tip
    r1, r2, d = p.as_d / 2, p.as_tip_d / 2, p.as_len
    sa = (r1 - r2) / d; ca = math.sqrt(1 - sa * sa)
    pts = [V(sx * r * ca, c + r * sa, 0) for sx, (r, c) in ((1, (r1, 0)), (1, (r2, d)), (-1, (r2, d)), (-1, (r1, 0)))]
    body = Part.Face(Part.makePolygon(pts + [pts[0]])).extrude(V(0, 0, p.as_h)).fuse(cyl(p.as_d, p.as_h)).fuse(cyl(p.as_tip_d, p.as_h, 0, d))
    top = box(-50, 50, -50, 100, 0, 50).translated(V(0, 0, p.as_h))
    top.rotate(V(0, 0, p.as_h), V(1, 0, 0), -math.degrees(math.atan((p.as_h - p.as_tip_h) / (d + r2))))
    return body.cut(top)
ghost.Shape = airspy().fuse(cyl(p.stem_d, zt - p.scv_h - p.as_h, z=p.as_h)).fuse(cyl(p.scv_d, p.scv_h, z=zt - p.scv_h)).fuse(cyl(p.stem_d, 15, z=-15))
# not printed either, for the eye and the build-log render: the spoke (runs on towards the hub, +z), the
# welding-wire axle and the M2 tip screw (head on the lever, its end on the pin)
for n, sh in (("Spoke_reference", cyl(p.spoke_d, (lz0 + p.lh + 25) - (ck_z0 - 3), xs, 0, ck_z0 - 3)),
              ("Axle_reference", cyl(p.wire_d, 2 * hw + 1, xa, -hw - 0.5, za, Y)),
              ("TipScrew_reference", slant(cyl(2.0, lz0 + p.front_h * p.lh - z_pin, 0, 0, z_pin).fuse(cyl(3.8, 1.3, 0, 0, lz0 + p.front_h * p.lh))))):
    o = doc.addObject('Part::Feature', n); o.Shape = sh
doc.recompute()
doc.saveAs(os.path.join(out, 'valve-lever.FCStd'))
