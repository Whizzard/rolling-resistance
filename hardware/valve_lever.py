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
    Revision 2026-12-11 (builder: the valve leaked at 65 km/h; centrifugal force bent the clamp, the bearing
    went outwards and the tip pushed the pin with nothing triggered): the axle sits close to the valve,
    between the cap and the rail, and at the pin's height, in a pocket through the roof whose sides are the
    cheeks: its load goes straight into the roof on the valve end, no cantilever beyond the rail, and the tip
    moves straight along the valve axis (the screw stands upright). The lever is shorter in proportion
    (a / L unchanged) and prints lying on its side, so a lug down to the axle is no overhang. No spoke clamp
    on the lever: the spoke's head (bent straight) sits under the lever's eye; two shorter spokes overlap in
    the middle and a coupler clamps them, one before and one behind its screw (builder 2026-12-11). Much
    less mass out at the lever, and the M4 block is gone.
    Then (builder 2026-12-11): the lever as long as before (64 mm; a short one puts the spoke at a steep slant,
    above all on small wheels); the axle over the clamp's back (the rail), not inside it, still at the pin's
    height, so the outer arm is longer in proportion (a / L smaller: more spoke travel per pin travel); the
    cap's bore opens conically downwards, so it is easy to put on and centres itself; the coupler one piece,
    two halves joined by a thin hinge, a tight hex for the nut on one side (as the spoke clamp before).
    Then: the eye wider again, 7 mm (the revision's 5 mm left 1.4 mm jaws, the clip broke, builder 2026-12-11):
    only sideways, symmetric, 45 deg chamfers to the bar; the height stays (the lever's top is the print face).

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
            outwards (+x, away from the valve) with an hourglass hole for the spoke. The outer spoke is put
            through it from the rim side, its head (bent straight) under the lever. Coupler: two identical jaws
            with two grooves, the outer spoke in one, the inner spoke (threaded into the swivel) in the other,
            one M4 between them; it slides to set the length.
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
Produces hardware/valve-lever.FCStd and valve-lever-{clamp,lever,coupler}.step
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
    slot_fit=0.5, mouth_snap=0.2,  # [est] fork slot this much wider than the stem; its mouth this much narrower: snaps on (sized for PETG; PLA since 2026-12-24 is stiffer: TBD on the print)
    wire_s_hole=1.5,               # [spec] hole for the spring steel wire across the fork (builder 2026-12-11; 1.2 before), rests on the spokes
                                   # just above the nipples, keeps the clamp from turning (builder 2026-12-09)
    wire_s_wall=1.4,               # [est] wall round that hole: a bead under the fork plate along the wire (builder 2026-12-11: the hole
    wire_s_dz=0.6,                 # weakened the fork), the hole this much below the plate's middle [est]
    rail_gap=1.0, rail_t=3.0,      # [est] rail beside the AirSpy, its thickness (x)

    cap_fit=0.5, cap_wall=1.6,     # [est] sleeve loose over the Clik Valve on the diameter, its wall
    cap_lead=0.6, cap_lead_h=1.5,  # [est] the cap's bore widens by this per side over this height at its mouth: easy to put on, centres (builder 2026-12-11)
    roof_t=5.0,                    # [est] roof on the valve's end, carries the clevis; 5 thick: it reaches out to the axle beyond the
                                   # rail (2026-12-10), about 0.1 mm under an assumed 4 N at the axle (3 thick: about 0.35)
    tip_hole=2.8,                  # [spec] the M2 tip reaches through the roof onto the pin (2.6 until 2026-12-10, builder: 0.2 larger)
    pass_t=1.0,                    # [spec] builder 2026-12-10: the valve end lies this far under the roof's top (the lever side): the
                                   # Clik Valve reaches up into the roof, the tip screw stays short
    # axle: an M2 screw (builder 2026-12-10; a welding wire until then): thread in the clamp's cheeks, 2 mm in the lever
    wire_d=2.0,                    # [spec] M2
    axle_tap=1.6,                  # [spec] M2 tap drill in the cheeks
    axle_lever=2.0,                # [spec] builder 2026-12-10: 2 mm in the lever
    ear_t=2.5, ear_gap=0.25,       # [est] cheeks (the roof's sides beside the pocket), play per side to the lever (0.2 too tight, builder 2026-12-10: 0.1 more in all)
    eye_r=2.5,                     # [est] material around the axle in the lever's lug
    axle_on_rail=0.5,              # [spec] builder 2026-12-11: the axle over the clamp's back, here as a part of the rail's thickness from
                                   # its inner face (0.5 = its middle): the load goes straight down the rail (35.2 beyond it until 2026-12-10)
    axle_dz=0.0,                   # [est] axle above the pin: 0 = the tip moves along the valve axis, the screw stands upright
    pocket_gap=0.6,                # [est] the lug's pocket at the rail's top, clearance in x
    # lever
    spoke_x=88.0,                  # [measured] the slide's bearing to the wheel's centre plane (builder 2026-12-10), for the
                                   # printout of the spoke's offset only (the eye sits far inside it since 2026-12-11)
    lever_lx=64.0,                 # [spec] tip to spoke eye: as before (builder 2026-12-11: 18.8 was too short, the spoke ran at a steep slant)
    lw=5.0, lh=6.0,                # [est] lever width (y) and height (z); the moment at the axle is the pin force x a, about half the old one
    spoke_d=2.0, spoke_fit=0.2,    # spoke; the hole is an hourglass slot (builder 2026-12-09), straight across (y)
    sl_waist=1.0,                  # [est] hourglass slot (builder 2026-12-09): waist this much longer than round, along the lever (x)
    sl_deg=30.0,                   # [est] opening along the lever by this half angle: the spoke tilts as the lever swings
    sl_wall=1.6,                   # [est] boss wall round the slot at the faces
    lw_eye=7.0,                    # [est] the eye wider, as before 2026-12-11 (the 5 wide clip broke, builder 2026-12-11): only sideways,
                                   # symmetric, 45 deg chamfers to the bar; the height stays lh (the lever's top is the print face)
    clip_w=1.2,                    # [est] slit at the eye's outer end (builder 2026-12-10, back 2026-12-11): narrower than the spoke, it snaps in (1.6 too wide)
    head_d=4.5,                    # TBD: spoke head diameter (bent straight), measure; only for the clearance check and the reference
    lift=2.0,                      # [est] lever bottom above the roof: the tip end goes down about 1.3 mm over the stroke
    # coupler (builder 2026-12-11): one piece, two halves joined by a thin hinge at one end, a groove for each spoke, one
    # before and one behind the M4; prints standing (spokes vertical), so the hinge bends along its layers
    cp_l=12.0,                     # [est] length along the spokes
    cp_t=3.6,                      # [est] half thickness: the nut pocket plus 1.2 wall (as the M4 clamp before)
    cp_gap=0.6,                    # [est] slit between the halves on the spokes: the M4 closes it
    cp_spoke=2.0,                  # the spokes in the coupler, unchanged (the 1.5 wire is the lever's, 2026-12-11)
    cp_groove=2.1,                 # [est] groove diameter for the 2.0 spoke
    cp_wall=1.0,                   # [est] between groove and M4 hole
    cp_rim=1.6,                    # [est] wall outside the grooves
    hinge_t=0.8,                   # [est] hinge as thin as printable (two lines of a 0.4 nozzle): it opens easily (builder 2026-12-11)
    m4_hole=4.3,                   # [spec] M4 clearance (builder 2026-12-11: M4; it hangs on the hub side, its centrifugal force pulls the valve shut)
    m4_af=7.2, m4_pocket=2.4,      # [est] tight hex pocket for the M4 nut (DIN 934 af 7, 3.2 thick) in one half, as the M4 clamp before
    m2_tap=1.6,                    # M2 tap drill: the tip screw cuts its thread in the lever (builder 2026-12-09: M2)
)
p = type('P', (), P)
p.lx = p.lever_lx                                              # tip to spoke eye
p.a = p.as_d / 2 + p.rail_gap + p.rail_t * p.axle_on_rail       # axle to the tip (short arm): over the rail
p.L = p.lx - p.a                                               # axle to the spoke
p.slot_w, p.mouth_w = p.stem_d + p.slot_fit, p.stem_d - p.mouth_snap
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)


def box(x0, x1, y0, y1, z0, z1):
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def cyl(d, h, x=0, y=0, z=0, ax=Z):
    return Part.makeCylinder(d / 2, h, V(x, y, z), ax)


ye = p.lw / 2 + p.ear_gap                      # clevis: inner face of the ears
hw = ye + p.ear_t                              # the clamp is one width: prints lying on its side (builder 2026-12-09: fibres)


def tear(d, x0, z0, zc, h, x=0):   # hole along z: ROUND (builder 2026-12-11: round holes, no corners; a teardrop roof until then)
    return cyl(d, h, x, 0, z0)


# --- clamp
zt = p.span - p.preload                        # the valve end's seat: short of the span, the clamp sits tight
z_roof = zt + p.pass_t                         # roof top, pass_t over the valve end
zr0 = z_roof - p.roof_t                        # roof underside: the Clik Valve reaches up into the roof
rx0 = p.as_d / 2 + p.rail_gap                  # rail inner face
rx1 = rx0 + p.rail_t
cap_d = p.scv_d + p.cap_fit
cap_od = cap_d + 2 * p.cap_wall
z_pin = zt - p.pin_depth                       # the pin, with the valve end on its seat
xa, za = p.a, z_pin + p.axle_dz                # axle: over the rail, at the pin's height (2026-12-11)
lz0 = z_roof + p.lift                          # lever bottom (the bar over the roof)

fork = box(0, rx1, -hw, hw, -p.fork_t, 0)       # joins the rail; the round part is added after the width cut
arc = cyl(2 * p.fork_r, p.fork_t, z=-p.fork_t).common(box(-50, 50, -hw, 50, -p.fork_t, 0))   # flat at -y (bed), arc at +y
rail = box(rx0, rx1, -hw, hw, -p.fork_t, z_roof)
sleeve = box(-cap_od / 2, cap_od / 2, -hw, hw, zt - p.scv_l, z_roof)   # full width, flush with the roof on both faces (builder 2026-12-09)
roof = box(0, rx1, -hw, hw, zr0, z_roof)       # from the valve to the rail, no further (2026-12-11)
clamp = fork.fuse(rail).fuse(sleeve).fuse(roof)
clamp = clamp.common(box(-50, 50, -hw, hw, -50, 100))   # flat on both sides
clamp = clamp.fuse(arc)
clamp = clamp.cut(tear(p.slot_w, 0, -p.fork_t - 1, 0, p.fork_t + 2)).cut(box(-p.mouth_w / 2, p.mouth_w / 2, -50, 0, -p.fork_t - 1, 0))   # stem slot, mouth to -y
wx, wz = (p.slot_w / 2 + rx0) / 2, -p.fork_t / 2 - p.wire_s_dz   # spring wire, tangential, a little under the plate's middle
bead_d = p.wire_s_hole + 2 * p.wire_s_wall
clamp = clamp.fuse(cyl(bead_d, 2 * hw, wx, -hw, wz, Y)).removeSplitter()   # bead under the fork round the wire hole (builder 2026-12-11)
assert wx - bead_d / 2 > p.slot_w / 2 and wx + bead_d / 2 < rx1, "the bead between stem slot and rail's outer face"
clamp = clamp.cut(cyl(p.wire_s_hole, 2 * hw + 2, wx, -hw - 1, wz, Y))
clamp = clamp.cut(tear(cap_d, 0, zt - p.scv_l - 1, 0, p.scv_l + 1))   # closed cap over the Clik Valve (builder 2026-12-10)
z_mouth = zt - p.scv_l                                                 # conical lead-in at the mouth (builder 2026-12-11)
clamp = clamp.cut(Part.makeCone(cap_d / 2 + p.cap_lead, cap_d / 2, p.cap_lead_h, V(0, 0, z_mouth - 0.01)))
# the lug's pocket through the roof between the cheeks
px0, px1 = xa - p.eye_r - p.pocket_gap, xa + p.eye_r + p.pocket_gap
assert px0 > cap_d / 2 + 1.0, "wall between the cap and the pocket"
pz0 = za - p.eye_r - p.pocket_gap             # blind pocket: the rail goes on below it, its sides are the cheeks
clamp = clamp.cut(box(px0, px1, -ye, ye, pz0, z_roof + 1))
tilt = math.degrees(math.atan2(za - z_pin, xa))   # the tip screw leans this far: tangential to its arc at the pin (builder 2026-12-10); 0 with the axle at the pin


def slant(s):   # turn a shape built along +z on the valve axis into the tip screw's axis, about the pin
    return s.rotated(V(0, 0, z_pin), Y, -tilt)


clamp = clamp.cut(slant(tear(p.tip_hole, 0, z_pin - 0.5, 0, zt + p.pass_t + 2 - z_pin)))
clamp = clamp.cut(cyl(p.axle_tap, 2 * hw + 2, xa, -hw - 1, za, Y))   # M2 thread in the cheeks
clamp = clamp.removeSplitter()

# --- lever: lying on its side (y on the bed), so its x-z outline is free: the bar over the roof, a lug down
# into the pocket to the axle at the pin's height
xs = xa + p.L                                  # spoke hole
d0 = p.spoke_d + p.spoke_fit
l0 = d0 + p.sl_waist                                                 # hourglass length (x) at the waist
l1 = l0 + p.lh * math.tan(math.radians(p.sl_deg))                # at the faces
xb = xs + l1 / 2 + p.sl_wall                                         # the lever's outer end
ys = 0.0                                                             # spoke plane: the lever's middle
xe0 = xs - l1 / 2 - p.sl_wall                                        # where the eye begins
x_tip0 = -p.lw / 2
bar = box(x_tip0, xb, -p.lw / 2, p.lw / 2, lz0, lz0 + p.lh)
lug = box(xa - p.eye_r, xa + p.eye_r, -p.lw / 2, p.lw / 2, za, lz0 + 0.01).fuse(cyl(2 * p.eye_r, p.lw, xa, -p.lw / 2, za, Y))
ch = (p.lw_eye - p.lw) / 2                                           # 45 deg chamfer from the bar out to the eye
eye = Part.Face(Part.makePolygon([V(x, y, lz0) for x, y in ((xe0 - ch, -p.lw / 2), (xe0, -p.lw_eye / 2), (xb, -p.lw_eye / 2),
                                  (xb, p.lw_eye / 2), (xe0, p.lw_eye / 2), (xe0 - ch, p.lw / 2), (xe0 - ch, -p.lw / 2))])).extrude(V(0, 0, p.lh))
lever = bar.fuse(lug).fuse(eye)
zm = lz0 + p.lh / 2
def stadium(l, z):   # outline round (xs, ys) at height z: d0 wide (y), l long (x), round ends
    r, h = d0 / 2, (l - d0) / 2
    return Part.Wire([Part.LineSegment(V(xs - h, ys - r, z), V(xs + h, ys - r, z)).toShape(),
                      Part.Arc(V(xs + h, ys - r, z), V(xs + h + r, ys, z), V(xs + h, ys + r, z)).toShape(),
                      Part.LineSegment(V(xs + h, ys + r, z), V(xs - h, ys + r, z)).toShape(),
                      Part.Arc(V(xs - h, ys + r, z), V(xs - h - r, ys, z), V(xs - h, ys - r, z)).toShape()])


# hourglass for the spoke wire with ROUND ends (builder 2026-12-11: no corners): d0 wide, l0 long at the waist, l1 at the faces
w0, wm, w1 = stadium(l1, lz0 - 0.01), stadium(l0, zm), stadium(l1, lz0 + p.lh + 0.01)
hg = Part.makeLoft([w0, wm], True, True).fuse(Part.makeLoft([wm, w1], True, True))
lever = lever.cut(hg)
lever = lever.cut(box(xs, xb + 1, ys - p.clip_w / 2, ys + p.clip_w / 2, lz0 - 1, lz0 + p.lh + 1))   # clip-in slit to the outer end
lever = lever.cut(slant(tear(p.m2_tap, 0, z_pin, 0, lz0 + p.lh + 3 - z_pin)))   # M2 tip over the pin; across the bed: teardrop
lever = lever.cut(cyl(p.axle_lever, p.lw + 2, xa, -p.lw / 2 - 1, za, Y))
lever = lever.removeSplitter()
assert not clamp.common(lever).Volume > 1e-6, "lever clear of the clamp"
# over the stroke the lever turns about the axle: tip down by the pin travel; at rest it may go the other way as far
turn = math.degrees(math.atan(p.pin_travel / p.a))
for deg in (-turn, turn):
    assert not clamp.common(lever.rotated(V(xa, 0, za), Y, deg)).Volume > 1e-6, "lever clear of the clamp over the stroke"
assert xs - p.head_d / 2 > rx1, "the spoke head clears the rail"

# --- coupler: one piece (builder 2026-12-11), slit in y = 0 through both grooves and the M4, a thin hinge at -x
gx = p.m4_hole / 2 + p.cp_wall + p.cp_groove / 2   # groove centres at +-gx
cw = gx + p.cp_groove / 2 + p.cp_rim
hy = p.cp_gap / 2 + p.cp_t
jaw = box(-cw, cw, -hy, hy, 0, p.cp_l)
jaw = jaw.cut(box(-cw + p.hinge_t, cw + 1, -p.cp_gap / 2, p.cp_gap / 2, -1, p.cp_l + 1))   # slit, open at +x; the hinge stays at -x
for gxs in (-gx, gx):
    jaw = jaw.cut(cyl(p.cp_groove, p.cp_l + 2, gxs, 0, -1))
jaw = jaw.cut(cyl(p.m4_hole, 2 * hy + 2, 0, -hy - 1, p.cp_l / 2, Y))
rn = p.m4_af / math.sqrt(3)
hexf = Part.Face(Part.makePolygon([V(rn * math.cos(math.radians(60 * k)), 0, p.cp_l / 2 + rn * math.sin(math.radians(60 * k))) for k in range(7)]))
jaw = jaw.cut(hexf.extrude(V(0, p.m4_pocket + 0.01, 0)).translated(V(0, hy - p.m4_pocket, 0)))   # nut on the +y half only
jaw = jaw.removeSplitter()
groove_d = p.cp_groove / 2 - p.cp_gap / 2      # groove depth in each half
assert groove_d * 2 < p.cp_spoke, "the halves close on the spokes before they meet"
assert gx - p.cp_groove / 2 > -cw + p.hinge_t, "the hinge is beyond the groove"

# --- printout
print("spring wire hole %.1f at x %.1f z %.1f, wall %.1f (above %.2f in the plate), bead to z %.1f" % (p.wire_s_hole, wx, wz, p.wire_s_wall, -wz - p.wire_s_hole / 2, wz - bead_d / 2))
print("clamp: fork z %.1f to 0, valve seat z %.1f (valve end %.1f), roof top %.1f over it, roof only to the rail (x %.1f to %.1f); axle z %.1f at x %.1f over the rail, %.1f above the pin, pocket x %.1f to %.1f down to z %.1f (M2, cheeks %.1f mm outside); cap mouth %.1f wide, cone %.1f high"
      % (-p.fork_t, zt, p.span, p.pass_t, rx0, rx1, za, xa, za - z_pin, px0, px1, pz0, 2 * hw, cap_d + 2 * p.cap_lead, p.cap_lead_h))
print("lever: tip x 0, axle x %.1f, spoke x %.1f (a/L %.2f: %.1f mm spoke travel gives %.2f at the pin; %.1f TBD at the pin needs %.1f of spoke travel); tip screw tilted %.1f deg, reaches %.1f below the lever"
      % (xa, xs, p.a / p.L, p.spoke_travel, p.spoke_travel * p.a / p.L, p.pin_travel, p.pin_travel * p.L / p.a, tilt, lz0 - z_pin))
print("lever turns %.1f deg over the stroke; eye %.1f wide (lever %.1f), clip jaws %.2f thick beside the hole, spoke plane y %+.1f; hourglass %.1f to %.1f long (x), %.1f wide; spoke head %.1f TBD clears the rail by %.1f; the eye sits %.0f mm inside the slide (spoke_x %.0f)"
      % (turn, p.lw_eye, p.lw, (p.lw_eye - d0) / 2, ys, l0, l1, d0, p.head_d, xs - p.head_d / 2 - rx1, p.spoke_x - xs, p.spoke_x))
print("coupler: %.1f x %.1f x %.1f one piece, grooves %.1f at +-%.2f (%.2f deep each, %.1f slit), M4 between, hinge %.1f thick at -x, hex af %.1f x %.1f deep in one half"
      % (2 * cw, 2 * hy, p.cp_l, p.cp_groove, gx, groove_d, p.cp_gap, p.hinge_t, p.m4_af, p.m4_pocket))
for n, sh in (("clamp", clamp), ("lever", lever), ("coupler", jaw)):
    bb = sh.BoundBox
    print("%-8s %.1f x %.1f x %.1f mm, %.2f cm3" % (n, bb.XLength, bb.YLength, bb.ZLength, sh.Volume / 1000))

out = os.path.dirname(os.path.abspath(__file__))
for old in ('valve-lever-spoke-clamp.step',):
    if os.path.exists(os.path.join(out, old)):
        os.remove(os.path.join(out, old))
doc = App.newDocument('ValveLever')
for n, sh in (("clamp", clamp), ("lever", lever), ("coupler", jaw)):
    sh.exportStep(os.path.join(out, 'valve-lever-%s.step' % n))
    if n == "coupler":                         # in the assembly: on the spoke above the lever, the outer spoke in its -x groove
        sh = sh.translated(V(xs + gx, ys, lz0 + p.lh + 8))
    o = doc.addObject('Part::Feature', n.capitalize()); o.Shape = sh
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
# not printed either: the outer spoke with its head under the eye, the M2 axle and the M2 tip screw
for n, sh in (("Spoke_reference", cyl(p.spoke_d, 30, xs, ys, lz0 - 2).fuse(cyl(p.head_d, 2.0, xs, ys, lz0 - 2))),
              ("Axle_reference", cyl(p.wire_d, 2 * hw + 1, xa, -hw - 0.5, za, Y)),
              ("TipScrew_reference", slant(cyl(2.0, lz0 + p.lh - z_pin, 0, 0, z_pin).fuse(cyl(3.8, 1.3, 0, 0, lz0 + p.lh))))):
    o = doc.addObject('Part::Feature', n); o.Shape = sh
doc.recompute()
doc.saveAs(os.path.join(out, 'valve-lever.FCStd'))
