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
    Ring     pressed on the outer ring, lip on the plate side, bearing in from the wheel side (builder 2026-12-03); boss with the pilot hole for the
             spoke thread, tilted towards the wheel (aim_d, aim_z).
    Cap      sits on the spoke, only LOOSELY over the head of the Schwalbe Clik Valve (SCV) and
             turns with it (builder): the skirt centres the spoke tip on the spring-loaded pin, the
             tip stays clear of it at zero and presses only when the slider moves. The spoke
             has a thread at both ends (one rolled on), one in the ring, one in the cap; turning it
             in the ring sets the distance to the pin. Two spokes side by side in a clamp that
             slides, so one set fits every wheel size (builder 2026-12-03).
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
Produces hardware/valve-bleeder.FCStd and valve-bleeder-{slider,slider2,clip,ring,ringv,joint,cap,bracket}.step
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
    ring_wall=4.0, ring_fit=0.1, lip_t=1.0, lip_d=26.0,         # lip on the outer ring only [est]
    m2_pilot=1.6, m2_off=1.4, m2_head=4.0, m2_depth=5.0,   # 3 M2 screws, their heads hold the outer ring (builder 2026-12-03): pilot, distance from the bearing edge [est], pan head ISO 7045, depth
   
    spoke_pilot=2.0,               # TBD: pilot for the rolled spoke thread, try on a test piece
    spoke_boss_d=8.0, spoke_start=3.0, spoke_boss_l=11.0,   # thread starts this far outside the bearing, length along the spoke
   
    aim_d=120.0, aim_z=80.0,       # the spoke points at a circle of this diameter, this far from the ring (builder 2026-12-03)
    # cap
    head_od=5.5,                   # valve (builder 2026-12-03)
    cap_fit=0.5, cap_wall=2.0,     # loose on the diameter [est]
    slide_l=14.0, skirt_room=2.0,  # slid over the valve (builder); room above it for stroke and gap [est]
    cap_top=8.0,                   # thread length
    win_w=4.0, win_h=5.0,          # windows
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
ys = p.brg_od / 2 + p.spoke_start
tilt = math.atan2(p.aim_z, p.aim_d / 2 - ys)    # from the radial direction towards the wheel
ax = V(0, math.cos(tilt), math.sin(tilt))
start = V(0, ys, zr)
boss = Part.makeCylinder(p.spoke_boss_d / 2, p.spoke_boss_l, start, ax).fuse(Part.makeSphere(p.spoke_boss_d / 2, start))
ring = cyl(2 * ro, p.brg_w + p.lip_t, 0, 0, zb - p.lip_t).fuse(boss)
ring = ring.cut(cyl(p.brg_od - p.ring_fit, 40, 0, 0, zb)).cut(cyl(p.lip_d, 20, 0, 0, zb - p.lip_t))   # seat open towards the wheel
ring = ring.common(Part.makeBox(200, 200, 60, V(-100, -100, zb - p.lip_t)))   # nothing below the lip
ring = ring.cut(Part.makeCylinder(p.spoke_pilot / 2, 40, start, ax)).removeSplitter()

# three M2 holes in the open face, first one opposite the spoke boss: heads overlap the bearing's outer ring
m2r = p.brg_od / 2 + p.m2_off
m2 = [cyl(p.m2_pilot, p.m2_depth, m2r * math.cos(math.radians(a)), m2r * math.sin(math.radians(a)), zb + p.brg_w - p.m2_depth) for a in (270, 30, 150)]
ring = ring.cut(m2[0].fuse(m2[1:])).removeSplitter()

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
X, Y = V(1, 0, 0), V(0, 1, 0)
lu = lambda sg: V(0, -math.cos(vt), sg * math.sin(vt))      # from the joint to the ring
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

# --- cap: spoke axis = z, mouth (valve side) at z = 0, hub side up
ci = p.head_od + p.cap_fit
p.skirt_l = p.slide_l + p.skirt_room
co = ci + 2 * p.cap_wall
cap = cyl(co, p.skirt_l + p.cap_top).cut(cyl(ci, p.skirt_l)).cut(cyl(p.spoke_pilot, 40))
cap = cap.cut(Part.makeCone(ci / 2 + 1.0, ci / 2, 1.5))                     # lead-in
# two opposite windows: shows the tip over the pin, lets the air out
cap = cap.cut(Part.makeBox(co + 2, p.win_w, p.win_h, V(-co / 2 - 1, -p.win_w / 2, p.skirt_l - 0.5 - p.win_h)))
cap = cap.removeSplitter()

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

parts = dict(slider=slider, slider2=slider2, clip=clip, ring=ring, ringv=ringv, joint=joint, cap=cap, bracket=br)
for n, s in parts.items():
    assert s.isValid() and len(s.Solids) == 1, (n, s.isValid(), len(s.Solids))

# --- checks
assert clip.common(slider2).Volume < 1e-6
shaft = cyl(p.shaft_d, 40, 0, 0, -10)
bearing = cyl(p.brg_od, p.brg_w, 0, 0, zb).cut(cyl(p.boss_d, p.brg_w, 0, 0, zb))
head = cyl(p.head_d, p.head_h, 0, p.guide_y, p.sleeve_l).fuse(cyl(p.sleeve_d, p.sleeve_l, 0, p.guide_y))
ringspoke = ring.fuse(Part.makeCylinder(1.0, 60, start, ax))       # with the 2 mm spoke
for dy, up in [(dy, u * min(p.stroke + p.guide_tol - dy, p.slot_l + p.shaft_fit / 2 - 1e-3)) for dy in (-p.guide_tol, 0, p.guide_tol) for u in (0, 0.5, 1)]:   # hole off by dy, up to the hard stop
    m = slider.copy(); m.translate(V(0, -up, 0)); hd = head.copy(); hd.translate(V(0, dy, 0))
    b = bearing.copy(); b.translate(V(0, -up, 0))
    m2s = Part.makeCompound([slider2, clip]); m2s.translate(V(0, -up, 0))
    assert m2s.common(shaft).Volume < 1e-6 and m2s.common(hd).Volume < 1e-6 and m2s.common(b).Volume < 80, (dy, up)   # overlap with the bearing: the oversize seat only
    assert m.common(shaft).Volume < 1e-6 and b.common(shaft).Volume < 1e-6 and m.common(hd).Volume < 1e-6, (dy, up)
    for deg in range(0, 360, 10):
        rv = ringv.copy(); rv.rotate(V(0, 0, 0), V(0, 0, 1), deg); rv.translate(V(0, -up, 0))
        assert rv.common(hd).Volume < 1e-6 and rv.common(m).Volume < 1e-6 and rv.common(m2s).Volume < 1e-6, (dy, up, deg)
        r = ringspoke.copy(); r.rotate(V(0, 0, 0), V(0, 0, 1), deg); r.translate(V(0, -up, 0))
        assert r.common(hd).Volume < 1e-6 and r.common(m).Volume < 1e-6 and r.common(m2s).Volume < 1e-6 and r.common(shaft).Volume < 1e-6, (up, deg)
print("slider clear of shaft, screw and turning ring over the whole travel, M6 hole off by +-%.1f mm" % p.guide_tol)
print("screw head top %.1f mm, ring starts at %.1f mm above the plate, stack height %.1f mm" % (p.sleeve_l + p.head_h, zb - p.lip_t, ring.BoundBox.ZMax))
print("M2: wall to the bearing seat %.2f mm, head over the outer ring %.2f mm" % (m2r - p.m2_pilot / 2 - (p.brg_od - p.ring_fit) / 2, p.brg_od / 2 - m2r + p.m2_head / 2))
print("clip: wall at the screws %.2f mm, M2 bites %.2f mm, tip %.2f mm from the shaft, overlap with the bearing (oversize seat) %.1f mm3" % ((p.clip_d - sd) / 2, p.clip_d / 2 - p.clip_m2_tip, p.clip_m2_tip - p.shaft_d / 2, clip.common(bearing).Volume))
print("shaft to bearing bore at full stroke: %.2f mm" % (p.boss_d / 2 - p.stroke - p.shaft_d / 2))
print("head overlaps the guide slot by %.2f mm per side" % ((p.head_d - gd) / 2))
print("V legs %.1f deg from radial, thread for a leg in the joint %.1f mm" % (math.degrees(vt), p.jt_leg - p.jt_pilot_0))
print("spoke %.1f deg from radial, %.1f deg from the axle, at diameter %.0f mm in %.0f mm" % (math.degrees(tilt), 90 - math.degrees(tilt), p.aim_d, p.aim_z))

out = os.path.dirname(os.path.abspath(__file__))
doc = App.newDocument('ValveBleeder')
sh = doc.addObject('Spreadsheet::Sheet', 'Parameter')
for i, (k, v) in enumerate(sorted(P.items()), start=1):
    sh.set('A%d' % i, k); sh.set('B%d' % i, str(v))
for n, s in parts.items():
    o = doc.addObject('Part::Feature', n.capitalize()); o.Shape = s
    s.exportStep(os.path.join(out, 'valve-bleeder-%s.step' % n))
    bb = s.BoundBox
    print("%-8s %.1f x %.1f x %.1f mm, %.1f cm3" % (n, bb.XLength, bb.YLength, bb.ZLength, s.Volume / 1000))
doc.recompute()
doc.saveAs(os.path.join(out, 'valve-bleeder.FCStd'))
