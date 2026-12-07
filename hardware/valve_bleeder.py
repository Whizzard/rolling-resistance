# -*- coding: utf-8 -*-
"""
Valve bleeder (builder 2026-12-02): lets air out of the tire in small steps between two
pressures of a series, while the drum turns slowly. DRAFT: dimensions marked TBD are
placeholders, measure them before printing.

A plain eccentric on the axle cannot be switched off: the push rod turns with the wheel and
meets the full throw once per turn, whatever the direction. Hence a SLIDER that moves the
bearing from concentric (no stroke) to off-centre (one push per wheel turn).

    plate (thru-axle clamped) | slider 8 mm | bearing MR19285 (19 x 28 x 5) | ring | spoke -> valve

Frame of slider and ring: origin = centre of the standing 15 mm shaft, z = 0 the plate face,
z towards the wheel, y towards the guide slot, slider drawn in its ZERO position (bearing concentric).

    Slider   mounted with the guide slot and the servo BELOW the axle. It moves away from the servo
             (-y in this frame, up on the stand) by `stroke` (set by the servo, the shaft slot is the
             hard stop) to press; weight and valve push it back to zero, where the end of the shaft
             slot rests on the shaft. The shaft slot runs out to the bore edge of the bearing, so the
             boss is open on that side (C shape). Bearing seat slightly oversize with a snap lip
             behind the bearing. Guide slot 8 mm, centred: a sleeve 8 x M6 with a flat-head M6 keeps
             the slider from turning and from coming off; the sleeve is 0.1 mm longer than the slider
             is thick. M3 hole for the servo rod past the guide slot, same side.
    Ring     pressed on the outer ring, lip on the plate side, bearing in from the wheel side (builder 2026-12-03).
             At the top (+y) a clevis, hinge axis tangential (x), eyes down to the print bed, 45 deg gussets
             from the ears down to ring wall, ring top and bed (builder 2026-12-07).
    Swivel   tongue between the ears on an M4, the nut 2/3 sunk in a hex pocket of one ear (builder
             2026-12-07: one tool), boss with the pilot for the spoke thread; the spoke line runs through
             the hinge axis. Swings radial-axial: one ring for every wheel size, the M4 locks the angle.
             Prints lying on a tongue face, the boss cut flat there (builder 2026-12-07).
    Cap      LOOSELY over the head of the Schwalbe Clik Valve (SCV), turns with it (builder): the skirt
             centres the tip (a threaded spoke stub in the roof) on the spring-loaded pin, the tip stays
             clear of it at zero and presses only when the slider moves. Above it a clevis like the top
             joint, two cheeks with 45 deg corners; prints LYING, so the cheeks bend along the layers
             (builder 2026-12-07).
    Clamp    tongue of that clevis, hinge axis x as at the top. The spoke lies in a groove in its face, on
             the valve axis, beside the shank, and stands proud: the M4 pulls the head cheek in, which
             presses clamp and spoke against the nut cheek, so one screw holds spoke and angle. Loose, the
             cap seats on the valve, the angle follows the spoke and the spoke slides to set the distance
             to the pin. For small wheels the spoke sticks out beyond the hinge, past the cap.
    Clip     two-part variant of the slider (builder 2026-12-03): C clip with shoulder, seat and square
             rim, squeezed through the bearing from the wheel side, then pushed into slider2 and
             held by two M2 from the sides.
    V        variant (builder 2026-12-03): a slider and a clip ring on BOTH sides of the wheel, two
             spokes as a V between the wheel spokes. Clip ring: pocket for the nipple head near the
             bearing, the shank snaps in from the axle side, so centrifugal force seats it (builder 2026-12-03). Joint: both legs screwed in, in the middle a
             snap channel that bites into the long rolled thread of the spoke to the valve: push
             it in anywhere, turn it to adjust. The V is the same for every wheel.
    Bracket  servo lying flat: its shaft parallel to the plate, the horn swings in the plane of the
             rod. Two M6 along the rod direction. Servo screws in slots, so any midi servo fits.

Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/valve_bleeder.py
Produces hardware/valve-bleeder.FCStd and valve-bleeder-{slider,slider2,clip,ring,swivel,ringv,joint,cap,clamp,bracket}.step
"""
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import FreeCAD as App
import Part
from FreeCAD import Vector as V

P = dict(
    # slider
    shaft_d=15.0, shaft_fit=0.3,   # shaft stated by the builder; clearance on the diameter [est]
    slot_l=1.7,                    # shaft slot beyond the shaft: out to the bearing bore (builder); hard stop of the stroke
    stroke=1.5,                    # travel, set by the servo; builder: a few tenths do, 1 mm is ample
    t=7.9,                         # slider thickness = sleeve length minus 0.1 air (builder)
    body_r=17.0,                   # plate part around the shaft
    boss_d=19.0, boss_fit=-0.15,   # bearing bore; minus = oversize: 18.95 was too loose on the print, 19.10 still a touch (builder 2026-12-03)
    snap_gap=-0.1, snap_d=0.6,     # snap lip: 45 deg flank starts this far past the bearing face (minus = before it, meets the rounded bore edge), this much larger than the seat on the diameter (builder 2026-12-03; before 0.1 and 0.4 with a flat underside, 0.2 and 0.2 first)
    snap_h=0.4, snap_in=0.8,       # height of the lip and of its lead-in cone [est]
    # two-part variant (builder 2026-12-03): C clip with the bearing seat, slider2 only takes it up
    clip_d=21.0,                   # below the bearing = shoulder; builder 23, but that has to pass the 19 mm bore: 8.7 % strain, 21: 2.9 % (calc)
    clip_rim_d=21.0, clip_rim_h=2.0, clip_gap=0.05,   # square rim on the inner ring only, as sh_d; axial play [est]
    clip_fit=0.15, clip_lead=1.0, clip_air=0.2,       # bore in the slider on the diameter, lead-in chamfer, clip off the plate [est]
    clip_m2_l=6.0, clip_m2_tip=7.9, clip_m2_free=2.2, clip_m2_head=4.4,   # M2 x 6 from both sides, tip this far from the axis (shaft 7.5), through hole, head pocket
    brg_od=28.0, brg_w=5.0,        # bearing MR19285, on hand
    sh_d=21.0, sh_h=5.2,           # shoulder: touches the inner ring only, lifts the whole ring over the M6 head, 0.8 mm air [est]
    sleeve_d=8.0, sleeve_fit=0.3, sleeve_l=8.0,   # sleeve on hand (builder), not printed
    head_d=10.5, head_h=3.3,       # M6 button head ISO 7380
    guide_y=29.0, guide_play=0.3, guide_tol=1.0,   # tol: slot longer at both ends for the hole in the plate (builder)
    guide_r=8.85,
    rod_hole=3.2, rod_web=3.0, rod_r=5.0,   # M3 hole for the servo rod past the guide slot, web between them
    # ring
    ring_wall=5.0, ring_fit=0.1, lip_t=1.0, lip_d=26.0,         # lip on the outer ring only; wall 5 for the M3 (was 4) [est]
    m2_pilot=1.6,                  # M2 pilot (clip)
    m3_drill=2.5, m3_off=1.8, m3_head=5.6,   # 3 M3 screws, their heads hold the outer ring: tap drill, printed through and drilled (builder 2026-12-07; M2 blind before), distance from the bearing edge [est], pan head ISO 7045
    ring_ch=1.5,                   # 45 deg chamfer of the ring's bottom outer edge, the ears excepted (builder 2026-12-07) [est]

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
    cap_top=7.0,                   # 2.0 pilot above the skirt for a threaded spoke stub as the tip, depth; TBD: stub length on the stand
    win_w=4.0, win_h=5.0,          # windows
    roof_wall=1.2,                 # over the tip pilot = floor of the clevis slot [est]
    gable=True,                    # slot floor as a 45 deg gable along the hinge: spoke and clamp go lower at acute angles (builder 2026-12-07)
    cap_bed=5.4,                   # prints LYING on a flat this far from the valve axis, 45 deg up to the round (builder 2026-12-07) [est]
    bore_top=0.3,                  # bore lying: 45 deg teardrop, cut flat this far above the round [est]
    hinge_up=9.0,                  # hinge above the slot floor: clamp swings clear, free length of the cheeks [est]
    chk_end=9.0, chk_ch=2.5,       # cheeks end this far beyond the hinge, 45 deg corners, no round (builder 2026-12-07) [est]
    chk_ht=2.0, chk_play=0.1,      # head cheek: thickness, play to the clamp, closed by the M4 [est]
    e_print=3500.0,                # MPa, PLA, for the cheek flex [est, typical datasheet value]
    face_gap=0.3,                  # spoke stands this far proud of the clamp face, the M4 squeezes it against the nut cheek [est]
    grip_min=10.0,                 # least length over which the spoke is pressed, at every angle (builder 2026-12-07: more than 6 mm) [est]
    tg_t=3.0, tg_r=3.5, tg_l=8.0,  # clamp = tongue: thickness, below the hinge, along the spoke either side of it [est]
    ch_d=2.1, ch_web=1.2,          # spoke groove; printed web to the outside [est]
    ch_web_in=0.8,                 # web between groove and M4 hole: as close to the screw as printable, two 0.4 mm perimeters (builder 2026-12-07) [est]
    excess=60.0,                   # spoke beyond the clamp towards the rim, small wheels [est]
    # V variant: nipple clip on the ring, joint at the bottom of the V
    nip_d=4.0, nip_head_d=6.3, nip_head_h=3.5,    # normal nipple (builder 2026-12-03), 2.0 x 12 assumed; shank, head, head length [est], TBD: caliper
    nip_fit=0.1, nip_gap=3.5, nip_grip=7.0,       # channel, snap opening, length on the shank [est]
    nip_or=4.4, neck_r=6.2, neck_y=20.6,          # outer radius on the shank, round neck [est]
    nip_lip=1.8, nip_floor=2.0, nip_y=21.5, nip_dz=2.0,   # clip start: radius, towards the wheel from the ring middle
    thr_ch=2.1, thr_gap=1.9, thr_l=25.0,          # spoke thread about 2.3 outside: channel, opening [est], length 2 to 3 cm (builder)
    jt_t=4.8, jt_w=5.6, jt_hub=10.0,              # flat star, as light as possible (builder 2026-12-03): thickness, arms, hub [est]
    jt_leg=14.0, jt_pilot_0=4.0, jt_ch=0.6,  # chamfer on all outer edges (builder)
                   # leg arm, start of its pilot, from the centre
    # servo bracket; body of a HS-225MG as a stand-in (32.4 x 16.8 x 31.0, Hitec), TBD
    srv_l=32.4, srv_w=16.8, srv_fit=0.4,
    srv_hole_min=36.0, srv_hole_max=43.0, srv_hole_dw=9.0, srv_screw=2.4,   # TBD: hole pattern, hence slots
    br_t=5.0, br_wall=4.0, br_x=30.0, br_m6=6.5, br_m6_y=37.0, br_end=9.0,
)
p = type('P', (), P)


def cyl(d, h, x=0, y=0, z=0, ax=V(0, 0, 1)):
    return Part.makeCylinder(d / 2, h, V(x, y, z), ax)


def slot(d, h, y0, y1, z=0):
    """slot along y between two hole centres"""
    return cyl(d, h, 0, y0, z).fuse(cyl(d, h, 0, y1, z)).fuse(Part.makeBox(d, abs(y1 - y0), h, V(-d / 2, min(y0, y1), z)))


def hull(r1, y1, r2, y2, h):
    """two circles on the y axis with their common tangents"""
    d = y2 - y1
    a = math.asin((r1 - r2) / abs(d)); s = 1 if d > 0 else -1
    c, n = math.cos(a), math.sin(a) * s
    q = [V(r1 * c, y1 + r1 * n, 0), V(r2 * c, y2 + r2 * n, 0), V(-r2 * c, y2 + r2 * n, 0), V(-r1 * c, y1 + r1 * n, 0)]
    f = Part.Face(Part.makePolygon(q + [q[0]])).extrude(V(0, 0, h))
    return f.fuse(cyl(2 * r1, h, 0, y1)).fuse(cyl(2 * r2, h, 0, y2))


# --- slider
sd = p.shaft_d + p.shaft_fit
gd = p.sleeve_d + p.sleeve_fit
g0, g1 = p.guide_y - p.guide_play - p.guide_tol, p.guide_y + p.stroke + p.guide_tol   # zero: stops on the shaft; pressed (-y): the servo, at the latest the shaft
rod_y = g1 + gd / 2 + p.rod_web + p.rod_hole / 2
bd = p.boss_d - p.boss_fit
zt = p.t + p.sh_h + p.brg_w + p.snap_gap
slider = hull(p.body_r, 0, p.guide_r, g1, p.t).fuse(hull(p.guide_r, g1, p.rod_r, rod_y, p.t))
slider = slider.fuse(cyl(p.sh_d, p.sh_h, 0, 0, p.t)).fuse(cyl(bd, p.brg_w + p.snap_gap, 0, 0, p.t + p.sh_h))
zl = zt + p.snap_d / 2                                                          # 45 deg flank: prints without support
slider = slider.fuse(Part.makeCone(bd / 2, (bd + p.snap_d) / 2, p.snap_d / 2, V(0, 0, zt)))
slider = slider.fuse(cyl(bd + p.snap_d, p.snap_h, 0, 0, zl)).fuse(Part.makeCone((bd + p.snap_d) / 2, bd / 2 - 0.3, p.snap_in, V(0, 0, zl + p.snap_h)))
holes = slot(sd, p.t, 0, p.slot_l).fuse(slot(gd, p.t, g0, g1)).fuse(cyl(p.rod_hole, p.t, 0, rod_y))
slider = slider.cut(holes)
slider = slider.cut(slot(sd, 30, 0, p.boss_d + 5, p.t)).removeSplitter()     # boss open on the guide side

# --- two-part variant: the clip holds the bearing between shoulder and rim, two M2 hold the clip in the slider
zs = p.t + p.sh_h
clip = Part.makeCone(p.clip_d / 2 - p.clip_lead, p.clip_d / 2, p.clip_lead, V(0, 0, p.clip_air))
clip = clip.fuse(cyl(p.clip_d, zs - p.clip_air - p.clip_lead, 0, 0, p.clip_air + p.clip_lead))
clip = clip.fuse(cyl(bd, p.brg_w + p.clip_gap, 0, 0, zs)).fuse(cyl(p.clip_rim_d, p.clip_rim_h, 0, 0, zs + p.brg_w + p.clip_gap))
clip = clip.cut(slot(sd, 40, 0, p.boss_d + 5))
# the bore leaves the tongue on the guide side standing: hard stop of the stroke, keeps the clip from turning
tw = sd - 2 * p.clip_fit
pocket = cyl(p.clip_d + p.clip_fit, p.t).cut(Part.makeBox(tw, 30, p.t, V(-tw / 2, 0, 0)))
slider2 = hull(p.body_r, 0, p.guide_r, g1, p.t).fuse(hull(p.guide_r, g1, p.rod_r, rod_y, p.t)).cut(holes).cut(pocket)
for sx in (1, -1):
    ax2 = V(sx, 0, 0)
    clip = clip.cut(cyl(p.m2_pilot, 10, sx * 5, 0, p.t / 2, ax2))
    slider2 = slider2.cut(cyl(p.clip_m2_free, 20, sx * 9, 0, p.t / 2, ax2)).cut(cyl(p.clip_m2_head, 20, sx * (p.clip_m2_tip + p.clip_m2_l), 0, p.t / 2, ax2))
clip = clip.removeSplitter(); slider2 = slider2.removeSplitter()

# --- ring (in place on the bearing)
zb = p.t + p.sh_h
ro = p.brg_od / 2 + p.ring_wall
zr = zb + p.brg_w / 2
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)
z0 = zb - p.lip_t                               # print bed of the ring
hy = ro + p.hinge_gap + p.eye_r                 # hinge axis (x): radial, the tongue eye clears the ring wall
hz = z0 + p.nut_af / 2 + p.nut_floor           # axial: nut pocket flat down, its wall to the print bed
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
m2 = [cyl(p.m3_drill, 40, m3r * math.cos(math.radians(a)), m3r * math.sin(math.radians(a)), z0 - 10) for a in (270, 30, 150)]
ring = ring.cut(m2[0].fuse(m2[1:])).removeSplitter()
# 45 deg chamfer of the bottom outer edge (builder 2026-12-07), not under the ears and their gussets
chc = Part.Face(Part.makePolygon([V(ro - p.ring_ch, 0, z0), V(ro + 1, 0, z0), V(ro + 1, 0, z0 + p.ring_ch + 1), V(ro - p.ring_ch, 0, z0)])).revolve(V(0, 0, 0), Z, 360)
ring = ring.cut(chc.cut(Part.makeBox(xo + xn + 2 * p.gusset, 40, 40, V(-xo - p.gusset, ya - p.gusset, z0 - 1)))).removeSplitter()
assert m3r + p.m3_drill / 2 <= ro - p.ring_ch

# --- V variant: ring with a side-open nipple clip
nz = zr + p.nip_dz
vt = math.atan2(p.aim_z - p.nip_dz, p.aim_d / 2 - p.nip_y)
nl = p.nip_floor + p.nip_head_h + 0.4 + p.nip_grip
nh = p.nip_head_d + 0.4


def place(q):      # local: x = opening, z along the spoke; placed, the opening faces the axle and the wheel
    q = q.copy(); q.rotate(V(0, 0, 0), V(0, 0, 1), -90); q.rotate(V(0, 0, 0), V(1, 0, 0), -(90 - math.degrees(vt))); q.translate(V(0, p.nip_y, nz)); return q


wo = nh / 2 + p.nip_lip
z1 = p.nip_floor + p.nip_head_h + 0.4
nclip = cyl(2 * wo, z1 + 1.5).fuse(Part.makeSphere(wo)).fuse(cyl(2 * p.nip_or, nl))
nclip = nclip.common(Part.makeBox(40, 40, 60, V(2.2 - 40, -20, -20)).fuse(Part.makeBox(40, 40, 20, V(-20, -20, -20))))
ncut = cyl(nh, p.nip_head_h + 0.4, 0, 0, p.nip_floor).fuse(Part.makeBox(30, nh, p.nip_head_h + 0.4, V(0, -nh / 2, p.nip_floor)))
ncut = ncut.fuse(cyl(p.nip_d + p.nip_fit, 40, 0, 0, z1)).fuse(Part.makeBox(30, p.nip_gap, 40, V(0, -p.nip_gap / 2, z1)))
w = Part.makePolygon([V(1.6, -p.nip_gap / 2, z1), V(2.3, -p.nip_gap / 2 - 0.7, z1), V(2.3, p.nip_gap / 2 + 0.7, z1), V(1.6, p.nip_gap / 2, z1), V(1.6, -p.nip_gap / 2, z1)])
ncut = ncut.fuse(Part.Face(w).extrude(V(0, 0, 40)))         # lead-in
k0, kr, kh = z1 - 0.2, nh / 2, (nh - p.nip_d - p.nip_fit) / 2       # 45 deg shoulder, prints lying without support
ncut = ncut.fuse(Part.makeCone(kr, kr - kh, kh, V(0, 0, k0)))
w = [V(0, -kr, k0), V(0, kr, k0), V(0, kr - kh, k0 + kh), V(0, kh - kr, k0 + kh)]
ncut = ncut.fuse(Part.Face(Part.makePolygon(w + [w[0]])).extrude(V(30, 0, 0)))
hr = p.brg_w + p.lip_t
neck = hull(ro, 0, p.neck_r, p.neck_y, hr).fuse(cyl(2 * p.neck_r, hr + 2, 0, p.neck_y))   # tangent to the ring, under the whole clip
neck.translate(V(0, 0, zb - p.lip_t))
z0 = zb - p.lip_t
ringv = cyl(2 * ro, hr, 0, 0, z0).fuse(neck).fuse(place(nclip))      # full down to the print bed
ringv = ringv.cut(cyl(p.brg_od - p.ring_fit, 40, 0, 0, zb)).cut(cyl(p.lip_d, 20, 0, 0, zb - p.lip_t))
ringv = ringv.common(Part.makeBox(200, 200, 60, V(-100, -100, zb - p.lip_t))).cut(place(ncut)).cut(m2[0].fuse(m2[1:])).removeSplitter()

# --- V variant: joint, a flat star. x = thickness (channel open at the top), y = radial outwards, z = axle
lu =lambda sg: V(0, -math.cos(vt), sg * math.sin(vt))      # from the joint to the ring
cx = p.jt_t / 2                                             # all spoke axes in the middle plane


def arm(u, l):     # flat bar from the centre along u
    n = X.cross(u) * (p.jt_w / 2)
    q = [n, u * l + n, u * l - n, n * -1]
    return Part.Face(Part.makePolygon(q + [q[0]])).extrude(X * p.jt_t)


joint = Part.makeCylinder(p.jt_hub / 2, p.jt_t, V(0, 0, 0), X)
for u, l in ((Y, p.thr_l / 2), (Y * -1, p.thr_l / 2), (lu(1), p.jt_leg), (lu(-1), p.jt_leg)):
    joint = joint.fuse(arm(u, l))
joint = joint.removeSplitter()
joint = joint.makeChamfer(p.jt_ch, [e for e in joint.Edges if e.BoundBox.XLength < 1e-6])   # outline, top and bottom
joint = joint.cut(Part.makeCylinder(p.thr_ch / 2, 2 * p.thr_l, V(cx, -p.thr_l, 0), Y))
joint = joint.cut(Part.makeBox(10, 2 * p.thr_l, p.thr_gap, V(cx, -p.thr_l, -p.thr_gap / 2)))
g, xt = p.thr_gap / 2, p.jt_t
w = [V(xt - 0.6, -p.thr_l, -g), V(xt + 0.1, -p.thr_l, -g - 0.7), V(xt + 0.1, -p.thr_l, g + 0.7), V(xt - 0.6, -p.thr_l, g)]
joint = joint.cut(Part.Face(Part.makePolygon(w + [w[0]])).extrude(V(0, 2 * p.thr_l, 0)))     # lead-in
for sg in (-1, 1):
    joint = joint.cut(Part.makeCylinder(p.spoke_pilot / 2, 40, V(cx, 0, 0) + lu(sg) * p.jt_pilot_0, lu(sg)))
joint = joint.removeSplitter()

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
cap = cap.cut(bore).cut(tip_pilot).cut(Part.makeCone(ri_c + 1.0, ri_c, 1.5))   # lead-in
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
cl_f = 3 * p.e_print * cl_i * p.chk_play / p.hinge_up ** 3
cl_s = 1.5 * p.e_print * p.chk_ht * p.chk_play / p.hinge_up ** 2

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

# --- servo bracket: z = 0 contact face, y = rod direction, wall normal x
wl = p.srv_hole_max + 8
zc = p.br_t + 1 + (p.srv_w + p.srv_fit) / 2
wh = p.br_t + p.srv_w + p.srv_fit + 1 + 4
ye = p.br_m6_y + p.br_end
br = Part.makeBox(p.br_x, 2 * ye, p.br_t, V(0, -ye, 0)).fuse(Part.makeBox(p.br_wall, wl, wh, V(0, -wl / 2, 0)))
for s in (-1, 1):
    y = s * (wl / 2) - (3 if s > 0 else 0)
    tri = [V(p.br_wall, y, p.br_t), V(p.br_x - 2, y, p.br_t), V(p.br_wall, y, wh)]
    br = br.fuse(Part.Face(Part.makePolygon(tri + [tri[0]])).extrude(V(0, 3, 0)))
L, W = p.srv_l + p.srv_fit, p.srv_w + p.srv_fit
br = br.cut(Part.makeBox(p.br_wall, L, W, V(0, -L / 2, zc - W / 2)))
for s in (-1, 1):
    for dz in (-p.srv_hole_dw / 2, p.srv_hole_dw / 2):
        a, b = s * p.srv_hole_min / 2, s * p.srv_hole_max / 2
        for y in (a, b):
            br = br.cut(cyl(p.srv_screw, p.br_wall, 0, y, zc + dz, V(1, 0, 0)))
        br = br.cut(Part.makeBox(p.br_wall, abs(b - a), p.srv_screw, V(0, min(a, b), zc + dz - p.srv_screw / 2)))
    br = br.cut(cyl(p.br_m6, p.br_t, p.br_x / 2, s * p.br_m6_y))
br = br.removeSplitter()

parts = dict(slider=slider, slider2=slider2, clip=clip, ring=ring, swivel=swivel, ringv=ringv, joint=joint, cap=cap, clamp=clamp, bracket=br)
for n, s in parts.items():
    assert s.isValid() and len(s.Solids) == 1, (n, s.isValid(), len(s.Solids))

# --- checks
assert clip.common(slider2).Volume < 1e-6
shaft = cyl(p.shaft_d, 40, 0, 0, -10)
bearing = cyl(p.brg_od, p.brg_w, 0, 0, zb).cut(cyl(p.boss_d, p.brg_w, 0, 0, zb))
head = cyl(p.head_d, p.head_h, 0, p.guide_y, p.sleeve_l).fuse(cyl(p.sleeve_d, p.sleeve_l, 0, p.guide_y))
plate = Part.makeBox(200, 200, 10, V(-100, -100, -10))
top = {deg: Part.makeCompound([ring, swing(swivel, deg, V(0, hy, hz)), swing(sw_spoke, deg, V(0, hy, hz)), m4_top]) for deg in swings}
for t in top.values():
    assert t.common(plate).Volume < 1e-6
for dy, up in [(dy, u * min(p.stroke + p.guide_tol - dy, p.slot_l + p.shaft_fit / 2 - 1e-3)) for dy in (-p.guide_tol, 0, p.guide_tol) for u in (0, 0.5, 1)]:   # hole off by dy, up to the hard stop
    m = slider.copy(); m.translate(V(0, -up, 0)); hd = head.copy(); hd.translate(V(0, dy, 0))
    b = bearing.copy(); b.translate(V(0, -up, 0))
    m2s = Part.makeCompound([slider2, clip]); m2s.translate(V(0, -up, 0))
    assert m2s.common(shaft).Volume < 1e-6 and m2s.common(hd).Volume < 1e-6 and m2s.common(b).Volume < 80, (dy, up)   # overlap with the bearing: the oversize seat only
    assert m.common(shaft).Volume < 1e-6 and b.common(shaft).Volume < 1e-6 and m.common(hd).Volume < 1e-6, (dy, up)
    for deg in range(0, 360, 10):
        rv = ringv.copy(); rv.rotate(V(0, 0, 0), V(0, 0, 1), deg); rv.translate(V(0, -up, 0))
        assert rv.common(hd).Volume < 1e-6 and rv.common(m).Volume < 1e-6 and rv.common(m2s).Volume < 1e-6, (dy, up, deg)
        for sg, t in top.items():   # ring with swivel, spoke and M4 at min, mid and max swing
            r = t.copy(); r.rotate(V(0, 0, 0), V(0, 0, 1), deg); r.translate(V(0, -up, 0))
            assert r.common(hd).Volume < 1e-6 and r.common(m).Volume < 1e-6 and r.common(m2s).Volume < 1e-6 and r.common(shaft).Volume < 1e-6, (up, deg, sg)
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
tgap = min(swing(swivel, d, V(0, hy, hz)).distToShape(ring)[0] for d in swings)
print("slider clear of shaft, screw and turning ring over the whole travel, M6 hole off by +-%.1f mm" % p.guide_tol)
print("screw head top %.1f mm, ring starts at %.1f mm above the plate, stack height %.1f mm" % (p.sleeve_l + p.head_h, zb - p.lip_t, ring.BoundBox.ZMax))
print("M3: wall to the bearing seat %.2f mm, to the outside %.2f mm, head over the outer ring %.2f mm" % (m3r - p.m3_drill / 2 - (p.brg_od - p.ring_fit) / 2, ro - m3r - p.m3_drill / 2, p.brg_od / 2 - m3r + p.m3_head / 2))
print("clip: wall at the screws %.2f mm, M2 bites %.2f mm, tip %.2f mm from the shaft, overlap with the bearing (oversize seat) %.1f mm3" % ((p.clip_d - sd) / 2, p.clip_d / 2 - p.clip_m2_tip, p.clip_m2_tip - p.shaft_d / 2, clip.common(bearing).Volume))
print("shaft to bearing bore at full stroke: %.2f mm" % (p.boss_d / 2 - p.stroke - p.shaft_d / 2))
print("head overlaps the guide slot by %.2f mm per side" % ((p.head_d - gd) / 2))
print("V legs %.1f deg from radial, thread for a leg in the joint %.1f mm" % (math.degrees(vt), p.jt_leg - p.jt_pilot_0))
aim = math.degrees(math.atan2(p.aim_z - (hz - zr), p.aim_d / 2 - hy))
print("spoke %.0f to %.0f deg from radial (%.0f to %.0f from the axle); the 2026-12-03 aim (diameter %.0f mm in %.0f mm) is %.1f deg from the top hinge" % (p.swing_min, p.swing_max, 90 - p.swing_max, 90 - p.swing_min, p.aim_d, p.aim_z, aim))
print("top hinge %.1f mm from the shaft axis, %.1f mm above the plate (ring %.1f to %.1f), ears up to %.1f mm; swivel to ring (ear play) %.2f mm" % (hy, hz, z0, zb + p.brg_w, hz + p.ear_nut_r, tgap))
print("stack height with the swivel at %.0f deg %.1f mm (without the spoke)" % (p.swing_max, max(ring.BoundBox.ZMax, swing(swivel, p.swing_max, V(0, hy, hz)).BoundBox.ZMax)))
print("ear with the nut pocket %.1f mm (head side %.1f), eye radius %.1f, pocket wall %.2f mm round, %.2f to the bed, floor %.2f" % (ear_nt, p.ear_t, p.ear_nut_r, p.ear_nut_r - nut_rc, hz - z0 - p.nut_af / 2, ear_nt - p.nut_d))
print("clamp: spoke %.2f mm from the hinge axis, %.2f mm past the M4 shank, web to the hole %.2f mm; %.2f mm off the valve axis, proud of the clamp face %.2f mm" % (ce, ce - p.m4_d / 2 - p.spoke_d / 2, p.ch_web_in, abs(xt0 + gx), p.face_gap - 0.01))
print("bottom over the swing (min): spoke to the round body %.2f mm, spoke to the M4 shank %.2f mm, spoke pressed on the nut cheek over %.1f mm" % (min(g[0] for g in gaps), min(g[1] for g in gaps), min(g[2] for g in gaps)))
print("cap clevis x %.1f to %.1f: nut cheek %.1f, clamp %.1f, head cheek %.1f, %.1f wide; nut pocket wall %.2f mm; bore teardrop wall %.2f mm, flat %.1f mm wide" % (xa0, xb2, xa1 - xa0, p.tg_t, p.chk_ht, 2 * p.cap_bed, pk_wall, ro_c - ri_c - p.bore_top, 2 * a_b))
print("head cheek %.1f mm, free %.1f mm: closing %.1f mm takes %.0f N, root stress %.0f MPa along the layers at E %.0f MPa" % (p.chk_ht, p.hinge_up, p.chk_play, cl_f, cl_s, p.e_print))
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
