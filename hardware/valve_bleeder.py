# -*- coding: utf-8 -*-
"""
Valve bleeder (builder 2026-12-02): lets air out of the tire in small steps between two
pressures of a series, while the drum turns slowly. DRAFT: dimensions marked TBD are
placeholders, measure them before printing.

Parts that turn with the wheel; the slide that carries the bearing, its guides and the servo are in
valve_bleeder_mount.py (builder 2026-12-09: the earlier plate slider, two-part clip, V variant and
servo bracket are gone).

    bearing MR19285 (19 x 28 x 5) | ring | swivel | spoke | clamp | cap -> valve

Frame: origin = centre of the standing 15 mm shaft, z towards the wheel, y towards the top hinge. z = 0 is the
reference plane of the old plate slider: the bearing face sits at t + sh_h, the mount reads both.

    Ring     pressed on the outer ring, lip on the plate side, bearing in from the wheel side (builder 2026-12-03).
             The wheel magnet lies under the top hinge (builder 2026-12-18), the hinge raised over it.
             At the top (+y) a clevis, hinge axis tangential (x), eyes down to the print bed, 45 deg gussets
             from the ears down to ring wall, ring top and bed (builder 2026-12-07).
    Swivel   tongue between the ears on an M4, the nut 2/3 sunk in a hex pocket of one ear (builder
             2026-12-07: one tool), boss with the pilot for the spoke thread; the spoke line runs through
             the hinge axis. Swings radial-axial: one ring for every wheel size, the M4 locks the angle.
             Prints lying on a tongue face, the boss cut flat there (builder 2026-12-07).
    Cap      LOOSELY over the head of the Schwalbe Clik Valve (SCV), turns with it (builder): the skirt
             centres the tip (a threaded spoke stub in the roof) on the spring-loaded pin, the tip stays
             clear of it at zero and presses only when the slide moves. Above it a clevis like the top
             joint, two cheeks with 45 deg corners; prints LYING, so the cheeks bend along the layers
             (builder 2026-12-07).
    Clamp    tongue of that clevis, hinge axis x as at the top. The spoke lies in a groove in its face, on
             the valve axis, beside the shank, and stands proud: the M4 pulls the head cheek in, which
             presses clamp and spoke against the nut cheek, so one screw holds spoke and angle. Loose, the
             cap seats on the valve, the angle follows the spoke and the spoke slides to set the distance
             to the pin. For small wheels the spoke sticks out beyond the hinge, past the cap.
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/valve_bleeder.py
Produces hardware/valve-bleeder.FCStd and valve-bleeder-{ring,swivel,cap,clamp}.step
"""
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import material  # noqa: E402  print material (builder 2026-12-24: PLA)
import FreeCAD as App
import Part
from FreeCAD import Vector as V

P = dict(
    # bearing stack (the slide in valve_bleeder_mount.py reads these)
    shaft_d=15.0, shaft_fit=0.3,   # shaft stated by the builder; clearance on the diameter [est]
    t=7.9,                         # frame: bearing face at t + sh_h (the old plate slider's stack)
    boss_d=19.0, boss_fit=-0.15,   # bearing bore; minus = oversize: 18.95 was too loose on the print, 19.10 still a touch (builder 2026-12-03)
    snap_gap=-0.1, snap_d=0.6,     # snap lip: 45 deg flank starts this far past the bearing face (minus = before it, meets the rounded bore edge), this much larger than the seat on the diameter (builder 2026-12-03; before 0.1 and 0.4 with a flat underside, 0.2 and 0.2 first)
    snap_h=0.4, snap_in=0.8,       # height of the lip and of its lead-in cone [est]
    brg_od=28.0, brg_w=5.0,        # bearing MR19285, on hand
    sh_d=21.0, sh_h=5.2,           # shoulder: touches the inner ring only, lifts the whole ring over the M6 head, 0.8 mm air [est]
    # ring
    ring_wall=5.0, ring_fit=0.1, lip_t=1.0, lip_d=26.0,         # lip on the outer ring only; wall 5 for the M3 (was 4) [est]
    m3_drill=2.5, m3_off=1.8, m3_head=5.6,   # 3 M3 screws, their heads hold the outer ring: tap drill, printed through and drilled (builder 2026-12-07; M2 blind before), distance from the bearing edge [est], pan head ISO 7045
    ring_ch=1.5,                   # 45 deg chamfer of the ring's bottom outer edge, the ears excepted (builder 2026-12-07) [est]
    # wheel magnet in the ring (builder 2026-12-08): 6 x 10 mm, diametrically magnetised, LYING (radial) in a lug UNDER the
    # top hinge (builder 2026-12-18; opposite it before); it triggers the alternative wheel Hall that looks at the plate-side
    # face; no spoke magnet then
    mag_d=4.0, mag_l=10.0, mag_fit=0.15,   # magnet 4 mm (builder 2026-12-09), length TBD (measure) [est]; fit TBD on a test print
    mag_r=23.0,                            # radius of its centre: the Hall housing below must clear the axle [est]
    mag_floor=0.4, mag_wall=1.2,           # skin between magnet and plate-side face (two layers), wall elsewhere [est]
    mag_push=2.0,                          # [est] hole through the skin under the magnet to push it out again (builder 2026-12-09)
    mag_mouth=3.6, mag_lead=0.6, mag_end=0.4,   # clip from the wheel-side face: mouth narrower than the magnet, 45 deg lead-in, end play (0.2 was tight, builder 2026-12-18) [est]
    m3_a=(30, 150, 210, 330),              # M3 angles (builder 2026-12-08)
    hinge_h=9.2,                           # top hinge axis above the ring's bed: the swivel eye clears the magnet lug under it (builder 2026-12-18; 4.8 before) [calc]

    spoke_pilot=2.0,               # TBD: pilot for the rolled spoke thread, try on a test piece
    spoke_d=2.0,                   # the spoke itself, for the clearance checks
    spoke_boss_d=8.0, spoke_boss_l=11.0,   # boss of the swivel, thread length along the spoke

    aim_d=120.0, aim_z=80.0,       # the spoke pointed at a circle of this diameter, this far from the ring (builder 2026-12-03)
    # hinges, both tangential (x), the spoke swings radial-axial (builder 2026-12-07)
    swing_min=15.0, swing_max=70.0,   # spoke angle from the radial direction, checked range: about 45 deg (builder) and the 2026-12-03 aim
    eye_r=4.5,                     # outer radius around the M4 hole, ears, tongue, lug and clamp [est]
    m4_hole=4.3, m4_d=4.0,         # clearance hole [est], shank
    m4_head_d=7.0, m4_head_h=2.8, m4_l=16.0, m4_l_cap=12.0,   # head [est], length under the head: ring, cap
    m4_nut_af=7.0, m4_nut_h=3.2,   # nut ISO 4032 / DIN 934
    nut_af=7.2, nut_d=2.2, nut_floor=1.2,   # hex pocket for every nut: across flats [est], depth: about 2/3 of the nut, 1.0 stands proud (builder 2026-12-07), least wall around it
    wall=1.2,                      # least printed wall [est]
    ear_t=3.0, ear_gap=0.2, ear_in=2.0,   # clevis on the ring: ear on the head side, play per side to the tongue, reach into the ring wall [est]
    ear_nut_r=5.4,                 # eye radius of the ear with the nut pocket: hex corner + wall [est]
    hinge_gap=0.5,                 # tongue eye to the ring wall [est]
    gusset=9.0, gusset_r=14.5,     # 45 deg gussets from the ears down to ring wall, ring top and bed: reach on the bed; kept outside this radius (bearing goes in from the top) [est]
    tongue_t=5.0, boss_s0=6.0,     # swivel: tongue thickness, 45 deg flare to the boss starts this far from the hinge [est]
    boss_ch=2.0,                   # swivel boss: 45 deg chamfers of its top edges, it prints lying (builder 2026-12-07) [est]
    # cap
    head_od=5.5,                   # valve (builder 2026-12-03)
    cap_fit=0.5, cap_wall=2.0,     # loose on the diameter [est]
    slide_l=14.0, skirt_room=2.0,  # slid over the valve (builder); room above it for stroke and gap [est]
    nub=True,                      # printed nub instead of the spoke stub as the tip (builder 2026-12-08)
    nub_d=2.0, nub_l=1.5,          # from the roof down into the window zone, 1 to 2 mm long (builder 2026-12-08); diameter [est]
    cap_top=7.0,                   # without the nub: 2.0 pilot above the skirt for a threaded spoke stub as the tip, depth; TBD: stub length on the stand
    win_w=4.0, win_h=5.0,          # windows
    roof_wall=1.2,                 # over the tip pilot = floor of the clevis slot [est]
    gable=True,                    # slot floor as a 45 deg gable along the hinge: spoke and clamp go lower at acute angles (builder 2026-12-07)
    cap_bed=5.4,                   # prints LYING on a flat this far from the valve axis, 45 deg up to the round (builder 2026-12-07) [est]
    bore_top=0.3,                  # bore lying: 45 deg teardrop, cut flat this far above the round [est]
    hinge_up=9.0,                  # hinge above the slot floor: clamp swings clear, free length of the cheeks [est]
    chk_end=9.0, chk_ch=2.5,       # cheeks end this far beyond the hinge, 45 deg corners, no round (builder 2026-12-07) [est]
    chk_ht=2.0, chk_play=0.1,      # head cheek: thickness, play to the clamp, closed by the M4 [est]
    face_gap=0.3,                  # spoke stands this far proud of the clamp face, the M4 squeezes it against the nut cheek [est]
    grip_min=10.0,                 # least length over which the spoke is pressed, at every angle (builder 2026-12-07: more than 6 mm) [est]
    tg_t=3.0, tg_r=3.5, tg_l=8.0,  # clamp = tongue: thickness, below the hinge, along the spoke either side of it [est]
    ch_d=2.1, ch_web=1.2,          # spoke groove; printed web to the outside [est]
    ch_web_in=0.8,                 # web between groove and M4 hole: as close to the screw as printable, two 0.4 mm perimeters (builder 2026-12-07) [est]
    excess=60.0,                   # spoke beyond the clamp towards the rim, small wheels [est]
)
p = type('P', (), P)


def cyl(d, h, x=0, y=0, z=0, ax=V(0, 0, 1)):
    return Part.makeCylinder(d / 2, h, V(x, y, z), ax)


# --- ring (in place on the bearing)
zb = p.t + p.sh_h
ro = p.brg_od / 2 + p.ring_wall
zr = zb + p.brg_w / 2
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)
z0 = zb - p.lip_t                               # print bed of the ring
hy = ro + p.hinge_gap + p.eye_r                 # hinge axis (x): radial, the tongue eye clears the ring wall
hz = z0 + p.hinge_h                            # axial: above the magnet lug
xe = p.tongue_t / 2 + p.ear_gap                 # inner face of the ears
ear_nt = p.nut_d + p.nut_floor                  # ear with the nut pocket (+x)
xn = xe + ear_nt                                # its outer face
nut_rc = p.nut_af / math.sqrt(3)                # pocket corner radius


def hexp(af, h, x0, y, z, a0):  # hex prism along +x from x0, vertex at a0 deg from +y towards +z
    r = af / math.sqrt(3)
    q = [V(x0, y + r * math.cos(math.radians(a0 + 60 * k)), z + r * math.sin(math.radians(a0 + 60 * k))) for k in range(6)]
    return Part.Face(Part.makePolygon(q + [q[0]])).extrude(V(h, 0, 0))


ring = cyl(2 * ro, p.brg_w + p.lip_t, 0, 0, z0)
ya = ro - p.ear_in
for x0, t, r in ((xe, ear_nt, p.ear_nut_r), (-xe - p.ear_t, p.ear_t, p.eye_r)):   # clevis: square outer corner on the bed, round on top
    ring = ring.fuse(Part.makeBox(t, hy + r - ya, hz - z0, V(x0, ya, z0)))
    ring = ring.fuse(Part.makeBox(t, hy - ya, hz - z0 + r, V(x0, ya, z0))).fuse(cyl(2 * r, t, x0, hy, hz, X))
ring = ring.removeSplitter()
zrt = z0 + p.brg_w + p.lip_t                    # top face of the ring
xo = xe + p.ear_t                               # outer face of the head-side ear


def rect(x0, x1, y0, y1, z):
    return Part.makePolygon([V(x0, y0, z), V(x1, y0, z), V(x1, y1, z), V(x0, y1, z), V(x0, y0, z)])


# 45 deg gussets (builder 2026-12-07): from the ears' outer faces and backs down to the ring wall, the ring top and the bed,
# between the ears up to the ring's outer radius (tongue eye clear), all within the ring's outline. Head and nut stay free.
gs = Part.makeLoft([rect(-xo - p.gusset, xn + p.gusset, ya - p.gusset, ro, z0), rect(-xo, xn, ya, ro, z0 + p.gusset)], True)
ring = ring.fuse(gs.common(cyl(2 * ro, 40, 0, 0, z0 - 1)).cut(cyl(2 * p.gusset_r, 40, 0, 0, z0 - 1))).removeSplitter()   # seen from above it ends on the ring's outer circle
assert z0 + p.gusset <= hz + min(p.eye_r, p.ear_nut_r) and ro <= hy - max(p.m4_head_d / 2, nut_rc) - p.hinge_gap
ring = ring.cut(cyl(p.brg_od - p.ring_fit, 40, 0, 0, zb)).cut(cyl(p.lip_d, 20, 0, 0, zb - p.lip_t))   # seat open towards the wheel
ring = ring.common(Part.makeBox(200, 200, 60, V(-100, -100, zb - p.lip_t)))   # nothing below the lip
ring = ring.cut(cyl(p.m4_hole, 40, -20, hy, hz, X)).cut(hexp(p.nut_af, p.nut_d + 1, xn - p.nut_d, hy, hz, 0)).removeSplitter()   # flats top and bottom: 4.2 mm bridge
assert p.ear_nut_r - nut_rc >= p.nut_floor - 1e-9 and hz - z0 - p.nut_af / 2 >= p.nut_floor - 1e-9 and ear_nt - p.nut_d >= p.nut_floor - 1e-9

# --- swivel, local: hinge = x axis, spoke along +y. Placed: turned by the swing angle from radial towards the wheel
s1 = p.boss_s0 + (p.spoke_boss_d - p.tongue_t) / 2           # end of the 45 deg flare
# Prints LYING on a tongue face (builder 2026-12-07: lying, flat faces): x = -tongue_t/2 is the bed. The boss is a prism along
# the spoke, flat on the bed, flat sides, 45 deg chamfers to a flat top, the pilot on its axis; it flares out of the tongue
# at 45 deg. Layers run along the spoke. Its top sits as far above the pilot axis as its sides (half of spoke_boss_d).
xb0, zb_ = -p.tongue_t / 2, p.spoke_boss_d / 2
def sprof(y, xt):                                             # boss cross-section at y, top at xt, 45 deg chamfers
    c = min(p.boss_ch, xt - xb0 - 1e-3)
    return Part.makePolygon([V(xb0, y, -zb_), V(xt - c, y, -zb_), V(xt, y, -zb_ + c), V(xt, y, zb_ - c), V(xt - c, y, zb_), V(xb0, y, zb_), V(xb0, y, -zb_)])
assert p.tongue_t / 2 - p.spoke_pilot / 2 >= p.wall and (2 * zb_ - p.boss_ch) / math.sqrt(2) - p.spoke_pilot / 2 >= p.wall   # pilot to the chamfers
sb = p.spoke_boss_l + 1.0                                     # boss with 1 mm floor under the pilot
swivel = cyl(2 * p.eye_r, p.tongue_t, -p.tongue_t / 2, 0, 0, X)
swivel = swivel.fuse(Part.makeBox(p.tongue_t, p.boss_s0 + 1e-3, p.spoke_boss_d, V(xb0, 0, -zb_)))
swivel = swivel.fuse(Part.makeLoft([sprof(p.boss_s0, p.tongue_t / 2), sprof(s1, zb_)], True))
swivel = swivel.fuse(Part.makeLoft([sprof(s1, zb_), sprof(s1 + sb, zb_)], True))
swivel = swivel.cut(cyl(p.m4_hole, 20, -10, 0, 0, X)).cut(Part.makeCylinder(p.spoke_pilot / 2, p.spoke_boss_l + 1, V(0, s1 + sb - p.spoke_boss_l, 0), Y))
swivel = swivel.removeSplitter()
sw_spoke = Part.makeCylinder(p.spoke_d / 2, 60, V(0, s1 + 1.0, 0), Y)     # from the bottom of the pilot


def swing(q, deg, at):         # local +y -> deg from the radial (+y) towards the wheel (+z), about the x axis through `at`
    q = q.copy(); q.rotate(V(0, 0, 0), X, deg); q.translate(at); return q


def m4(xh, sg, xnut, y, z, a0, ln):   # head against the face x = xh, shank (length ln) towards sg (+-1), nut (hex) from x = xnut upwards
    sh = cyl(p.m4_d, ln, xh if sg > 0 else xh - ln, y, z, X)
    sh = sh.fuse(cyl(p.m4_head_d, p.m4_head_h, xh - p.m4_head_h if sg > 0 else xh, y, z, X))
    assert (xnut - xh) * sg > 0 and (xnut + (p.m4_nut_h if sg > 0 else 0) - xh) * sg <= ln   # the screw goes through the nut
    return sh.fuse(hexp(p.m4_nut_af, p.m4_nut_h, xnut, y, z, a0))


m4_top = m4(-xo, 1, xn - (p.nut_d - p.m4_nut_h) - p.m4_nut_h, hy, hz, 0, p.m4_l)   # nut in the pocket, 0.2 below flush
swings = (p.swing_min, (p.swing_min + p.swing_max) / 2, p.swing_max)
for deg in swings:
    sw = swing(swivel, deg, V(0, hy, hz)); sk = swing(sw_spoke, deg, V(0, hy, hz))
    assert sw.common(ring).Volume < 1e-6 and sk.common(ring).Volume < 1e-6 and sw.common(m4_top).Volume < 1e-6, deg

# three M3 holes, through for the drill, first one opposite the spoke boss: heads overlap the bearing's outer ring
m3r = p.brg_od / 2 + p.m3_off
m2 = [cyl(p.m3_drill, 40, m3r * math.cos(math.radians(a)), m3r * math.sin(math.radians(a)), z0 - 10) for a in p.m3_a]
ring = ring.cut(m2[0].fuse(m2[1:])).removeSplitter()
# 45 deg chamfer of the bottom outer edge (builder 2026-12-07), not under the ears and their gussets
chc = Part.Face(Part.makePolygon([V(ro - p.ring_ch, 0, z0), V(ro + 1, 0, z0), V(ro + 1, 0, z0 + p.ring_ch + 1), V(ro - p.ring_ch, 0, z0)])).revolve(V(0, 0, 0), Z, 360)
ring = ring.cut(chc.cut(Part.makeBox(xo + xn + 2 * p.gusset, 40, 40, V(-xo - p.gusset, ya - p.gusset, z0 - 1)))).removeSplitter()
assert m3r + p.m3_drill / 2 <= ro - p.ring_ch
# magnet lug at 90 deg, under the top hinge between the ears (builder 2026-12-18): the magnet lies radially in a channel closed at both ends and is clipped
# in from the wheel-side face (builder 2026-12-09: pushed in radially, centrifugal force would draw it out of the
# mouth). The swivel has to come off to put it in. The outer end wall takes the centrifugal force, the lips above the axis hold it down. Prints lying on the
# lip side: the channel opens upwards, its round above the axis overhangs less than 45 deg up to the lips.
mgd = p.mag_d + p.mag_fit
mzc = z0 + p.mag_floor + mgd / 2                # magnet axis height
mr0, mr1 = p.mag_r - p.mag_l / 2, p.mag_r + p.mag_l / 2
q = mgd / 2; hm = p.mag_mouth / 2
zl = mzc + math.sqrt(q * q - hm * hm)           # lips: where the round is mouth wide
mtop = zl + p.mag_lead                          # lug top: lead-in above the lips
mw = q + p.mag_wall
c0, c1 = mr0 - p.mag_end / 2, mr1 + p.mag_end / 2   # channel ends
ring = ring.fuse(Part.makeBox(2 * mw, c1 + p.mag_wall - (ro - 2), mtop - z0, V(-mw, ro - 2, z0))).removeSplitter()
chan = Part.makeCylinder(q, c1 - c0, V(0, c0, mzc), Y)
chan = chan.fuse(Part.makeBox(2 * hm, c1 - c0, mtop - mzc + 1, V(-hm, c0, mzc)))
chan = chan.fuse(Part.makeBox(2 * xe, c1 - c0, 20, V(-xe, c0, mtop)))   # above the lug: the gusset between the ears cleared
lead = Part.Face(Part.makePolygon([V(-hm, c0, zl), V(hm, c0, zl), V(hm + p.mag_lead, c0, mtop), V(-hm - p.mag_lead, c0, mtop), V(-hm, c0, zl)])).extrude(V(0, c1 - c0, 0))
chan = chan.fuse(Part.makeCylinder(p.mag_push / 2, mzc - z0 + 1, V(0, p.mag_r, z0 - 1)))   # push-out hole from the plate side
ring = ring.cut(chan.fuse(lead)).cut(cyl(p.brg_od - p.ring_fit, 40, 0, 0, zb)).removeSplitter()
assert math.degrees(math.asin(hm / q)) >= 45 and hm < q   # overhang of the round up to the lips at most 45 deg from vertical
magnet = Part.makeCylinder(p.mag_d / 2, p.mag_l, V(0, mr0, mzc), Y)
assert hm + p.mag_lead <= xe and mw >= xe + 0.5   # lead-in between the ears, lug under them
mag_sw = hz - p.eye_r - mtop                    # swivel eye over the lug top
assert mag_sw >= p.hinge_gap, mag_sw
assert mr0 - (p.brg_od - p.ring_fit) / 2 >= 0.8 and mw * 2 <= 2 * (m3r * math.sin(math.radians(60)) - p.m3_drill / 2 - p.wall)

# --- cap: valve axis = z, mouth (valve side) at z = 0, hub side up; x = hinge axis
ci = p.head_od + p.cap_fit
p.skirt_l = p.slide_l + p.skirt_room
co = ci + 2 * p.cap_wall
r2 = math.sqrt(2)
# Prints LYING (builder 2026-12-07) on the flat y = -cap_bed, y up: layers along the cheeks, so their bending runs along the
# layers. Outline round on top, 45 deg down to the flat; the bore a teardrop cut flat; windows along y = vertical shafts.
zf = p.skirt_l + p.cap_top + p.roof_wall                                  # top of the round body = floor of the clevis slot
cz = zf + p.hinge_up                                                       # hinge axis (x)
ro_c, ri_c = co / 2, ci / 2
xa1 = -(p.spoke_d / 2 + 0.01)                                              # nut cheek, inner face: the spoke on the valve axis touches it
xa0 = xa1 - (p.nut_d + p.nut_floor)                                        # its outer face, nut pocket
xt0 = xa1 + p.face_gap                                                     # clamp (tongue)
xb1 = xt0 + p.tg_t + p.chk_play                                            # head cheek
xb2 = xb1 + p.chk_ht


def prism(pts, h, ax):        # polygon (V list) extruded by h along ax
    return Part.Face(Part.makePolygon(pts + [pts[0]])).extrude(ax * h)


a_b = ro_c / r2 - (p.cap_bed - ro_c / r2)                                  # half width of the flat
body = cyl(co, zf).fuse(prism([V(-a_b, -p.cap_bed, 0), V(a_b, -p.cap_bed, 0), V(ro_c / r2, -ro_c / r2, 0), V(-ro_c / r2, -ro_c / r2, 0)], zf, Z))
a_t = ri_c / r2 - (ri_c + p.bore_top - ri_c / r2)                          # half width of the flat top of the bore
bore = cyl(ci, p.skirt_l).fuse(prism([V(-ri_c / r2, ri_c / r2, 0), V(ri_c / r2, ri_c / r2, 0), V(a_t, ri_c + p.bore_top, 0), V(-a_t, ri_c + p.bore_top, 0)], p.skirt_l, Z))
ze, c = cz + p.chk_end, p.chk_ch
chk_pts = [V(0, -p.cap_bed, p.skirt_l), V(0, -p.cap_bed, ze - c), V(0, -p.cap_bed + c, ze), V(0, p.cap_bed - c, ze), V(0, p.cap_bed, ze - c), V(0, p.cap_bed, p.skirt_l)]
cap = body.fuse(prism([q + V(xa0, 0, 0) for q in chk_pts], xa1 - xa0, X)).fuse(prism([q + V(xb1, 0, 0) for q in chk_pts], xb2 - xb1, X))
tip_pilot = cyl(p.spoke_pilot, p.cap_top, 0, 0, p.skirt_l)                 # for the tip stub
cap = cap.cut(bore).cut(tip_pilot) if not p.nub else cap.cut(bore).fuse(cyl(p.nub_d, p.nub_l + 0.5, 0, 0, p.skirt_l - p.nub_l))
cap = cap.cut(Part.makeCone(ri_c + 1.0, ri_c, 1.5))   # lead-in
cap = cap.cut(Part.makeBox(p.win_w, 40, p.win_h, V(-p.win_w / 2, -20, p.skirt_l - 0.5 - p.win_h)))   # windows
if p.gable:   # ridge over the tip pilot (pilot + roof wall), 45 deg down to the round, only in the slot between the cheeks
    yr = p.spoke_pilot / 2 + p.roof_wall; yo = ro_c + 2
    for sg in (-1, 1):
        g = prism([V(0, sg * yr, zf + 1), V(0, sg * yr, zf), V(0, sg * yo, zf - (yo - yr)), V(0, sg * yo, zf + 1)], xb1 - xa1, X)
        g.translate(V(xa1, 0, 0)); cap = cap.cut(g)
cap = cap.cut(cyl(p.m4_hole, 40, -20, 0, cz, X)).cut(hexp(p.nut_af, p.nut_d + 1, xa0 - 1, 0, cz, 0)).removeSplitter()   # pocket: vertex up when lying
chk_face = Part.Face(Part.makePolygon(chk_pts + [chk_pts[0]]))
hex_face = hexp(p.nut_af, 1, 0, 0, cz, 0).Faces[0]
pk_wall = chk_face.OuterWire.distToShape(hex_face)[0]
assert a_b > 0 and a_t > 0 and pk_wall >= p.wall - 1e-6 and ro_c - (ri_c + p.bore_top) >= p.wall and len(cap.Solids) == 1
# head cheek = cantilever from the slot floor, closed by chk_play at the screw (the nut cheek rests on the spoke)
cl_i = 2 * p.cap_bed * p.chk_ht ** 3 / 12
cl_f = 3 * material.E * cl_i * p.chk_play / p.hinge_up ** 3
cl_s = 1.5 * material.E * p.chk_ht * p.chk_play / p.hinge_up ** 2

# --- clamp = tongue of the clevis, local: hinge = x axis, x = 0 its face to the nut cheek, +y along the spoke towards the ring,
# spoke at +z in a groove of that face, proud by face_gap: the M4 pulls the head cheek in, it presses the clamp, the clamp the
# spoke against the nut cheek; one screw holds spoke and angle.
ce = p.m4_hole / 2 + p.ch_web_in + p.ch_d / 2       # spoke axis from the hinge axis: passes the M4 closely
gx = p.spoke_d / 2 + 0.01 - p.face_gap           # spoke axis in x (local): touches the nut cheek
zt = ce + p.ch_d / 2 + p.ch_web
clamp = Part.makeBox(p.tg_t, 2 * p.tg_l, p.tg_r + zt, V(0, -p.tg_l, -p.tg_r))
clamp = clamp.cut(cyl(p.m4_hole, 20, -10, 0, 0, X)).cut(cyl(p.ch_d, 100, gx, -50, ce, Y)).removeSplitter()   # groove open at both ends
cl_spoke = cyl(p.spoke_d, p.excess + p.tg_l + 40, gx, -p.excess, ce, Y)   # free end beyond the hinge, up to the ring
m4_bot = m4(xb2, -1, xa0 + p.nut_d - p.m4_nut_h, 0, cz, 0, p.m4_l_cap)    # head on the head cheek, nut in the pocket, 1.0 proud
assert p.tg_t - (gx + p.ch_d / 2) >= p.ch_web and p.tg_r - p.m4_hole / 2 >= p.wall and p.nut_floor >= p.wall

parts = dict(ring=ring, swivel=swivel, cap=cap, clamp=clamp)
for n, s in parts.items():
    assert s.isValid() and len(s.Solids) == 1, (n, s.isValid(), len(s.Solids))

# --- checks
shaft = cyl(p.shaft_d, 40, 0, 0, -10)
for deg in range(0, 360, 10):   # ring with swivel, spoke and M4 at min, mid and max swing, turning round the shaft
    for sg in swings:
        t = Part.makeCompound([ring, swing(swivel, sg, V(0, hy, hz)), swing(sw_spoke, sg, V(0, hy, hz)), m4_top])
        t.rotate(V(0, 0, 0), Z, deg)
        assert t.common(shaft).Volume < 1e-6, (deg, sg)
# bottom: clamp and its spoke (free end included) against cap, lug and M4 at min, mid and max swing
bot, gaps = {}, []
below = cap.common(Part.makeBox(40, 40, zf, V(-20, -20, 0)))              # round body under the slot
shank = cyl(p.m4_d, 40, -20, 0, cz, X)
for deg in swings:
    c = swing(clamp, 90 - deg, V(xt0, 0, cz)); k = swing(cl_spoke, 90 - deg, V(xt0, 0, cz))
    assert c.common(cap).Volume < 1e-6 and c.common(m4_bot).Volume < 1e-6 and cap.common(m4_bot).Volume < 1e-6, deg
    assert k.common(cap).Volume < 1e-6 and k.common(m4_bot).Volume < 1e-6 and k.common(c).Volume < 1e-6, deg
    a = swing(Part.makeLine(V(gx, -p.tg_l, ce), V(gx, p.tg_l, ce)), 90 - deg, V(xt0, 0, cz))   # where the clamp backs the spoke
    a.translate(V(-p.spoke_d / 2 - 0.02, 0, 0))                              # the spoke's contact line, just inside the nut cheek
    grip = a.common(cap).Length
    assert grip >= p.grip_min, (deg, grip)
    gaps.append((k.distToShape(below)[0], k.distToShape(shank)[0], grip))
    bot[deg] = Part.makeCompound([cap, c, k, m4_bot])
for deg in swings:
    assert swing(swivel, deg, V(0, hy, hz)).common(ring).Volume < 1e-6 and swing(swivel, deg, V(0, hy, hz)).common(magnet).Volume < 1e-6, deg
tgap = min(swing(swivel, d, V(0, hy, hz)).distToShape(ring)[0] for d in swings)
print("stack height %.1f mm, ring from %.1f mm" % (ring.BoundBox.ZMax, zb - p.lip_t))
print("magnet %.0f x %.0f lying radially at 90 deg (under the hinge, swivel eye %.2f above the lug), r %.1f to %.1f, axis %.2f mm above the plate-side face, skin %.1f; clipped in from the wheel side: mouth %.1f (magnet %.1f), push-out hole %.1f, lips %.2f above the axis, lug %.1f wide, %.1f high, outer end wall to r %.1f; %.2f mm to the bearing seat" % (p.mag_d, p.mag_l, mag_sw, mr0, mr1, mzc - z0, p.mag_floor, p.mag_mouth, p.mag_d, p.mag_push, zl - mzc, 2 * mw, mtop - z0, c1 + p.mag_wall, mr0 - (p.brg_od - p.ring_fit) / 2))
if p.nub: print("cap tip: printed nub %.1f mm, %.1f mm down from the roof, its end %.1f mm above the valve head" % (p.nub_d, p.nub_l, p.skirt_room - p.nub_l))
print("M3: wall to the bearing seat %.2f mm, to the outside %.2f mm, head over the outer ring %.2f mm" % (m3r - p.m3_drill / 2 - (p.brg_od - p.ring_fit) / 2, ro - m3r - p.m3_drill / 2, p.brg_od / 2 - m3r + p.m3_head / 2))
aim = math.degrees(math.atan2(p.aim_z - (hz - zr), p.aim_d / 2 - hy))
print("spoke %.0f to %.0f deg from radial (%.0f to %.0f from the axle); the 2026-12-03 aim (diameter %.0f mm in %.0f mm) is %.1f deg from the top hinge" % (p.swing_min, p.swing_max, 90 - p.swing_max, 90 - p.swing_min, p.aim_d, p.aim_z, aim))
print("top hinge %.1f mm from the shaft axis, %.1f mm above the plate (ring %.1f to %.1f), ears up to %.1f mm; swivel to ring (ear play) %.2f mm" % (hy, hz, z0, zb + p.brg_w, hz + p.ear_nut_r, tgap))
print("stack height with the swivel at %.0f deg %.1f mm (without the spoke)" % (p.swing_max, max(ring.BoundBox.ZMax, swing(swivel, p.swing_max, V(0, hy, hz)).BoundBox.ZMax)))
print("ear with the nut pocket %.1f mm (head side %.1f), eye radius %.1f, pocket wall %.2f mm round, %.2f to the bed, floor %.2f" % (ear_nt, p.ear_t, p.ear_nut_r, p.ear_nut_r - nut_rc, hz - z0 - p.nut_af / 2, ear_nt - p.nut_d))
print("clamp: spoke %.2f mm from the hinge axis, %.2f mm past the M4 shank, web to the hole %.2f mm; %.2f mm off the valve axis, proud of the clamp face %.2f mm" % (ce, ce - p.m4_d / 2 - p.spoke_d / 2, p.ch_web_in, abs(xt0 + gx), p.face_gap - 0.01))
print("bottom over the swing (min): spoke to the round body %.2f mm, spoke to the M4 shank %.2f mm, spoke pressed on the nut cheek over %.1f mm" % (min(g[0] for g in gaps), min(g[1] for g in gaps), min(g[2] for g in gaps)))
print("cap clevis x %.1f to %.1f: nut cheek %.1f, clamp %.1f, head cheek %.1f, %.1f wide; nut pocket wall %.2f mm; bore teardrop wall %.2f mm, flat %.1f mm wide" % (xa0, xb2, xa1 - xa0, p.tg_t, p.chk_ht, 2 * p.cap_bed, pk_wall, ro_c - ri_c - p.bore_top, 2 * a_b))
print("head cheek %.1f mm, free %.1f mm: closing %.1f mm takes %.0f N, root stress %.0f MPa along the layers at E %.0f MPa" % (p.chk_ht, p.hinge_up, p.chk_play, cl_f, cl_s, material.E))
print("M4 x %.0f at the ring needs %.1f mm, M4 x %.0f at the cap %.1f mm; cap %.1f mm long" % (p.m4_l, xn - p.nut_d + p.m4_nut_h + xo, p.m4_l_cap, xb2 - (xa0 + p.nut_d - p.m4_nut_h), cap.optimalBoundingBox(True, False).ZLength))

out = os.path.dirname(os.path.abspath(__file__))
doc = App.newDocument('ValveBleeder')
sh = doc.addObject('Spreadsheet::Sheet', 'Parameter')
for i, (k, v) in enumerate(sorted(P.items()), start=1):
    sh.set('A%d' % i, k); sh.set('B%d' % i, str(v))
for n, s in parts.items():
    o = doc.addObject('Part::Feature', n.capitalize()); o.Shape = s
    s.exportStep(os.path.join(out, 'valve-bleeder-%s.step' % n))
    bb = s.optimalBoundingBox(True, False)   # BoundBox overstates cones
    print("%-8s %.1f x %.1f x %.1f mm, %.1f cm3" % (n, bb.XLength, bb.YLength, bb.ZLength, s.Volume / 1000))
doc.recompute()
doc.saveAs(os.path.join(out, 'valve-bleeder.FCStd'))
