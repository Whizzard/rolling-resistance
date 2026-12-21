# -*- coding: utf-8 -*-
"""
Valve bleeder, self-contained mount (builder 2026-12-08). CONCEPT: hangs from the 40 x 40 item profile above the
15 mm thru-axle, in the 40 mm bay between the clamp plate (outside) and the profile's inner face; nothing on the
clamp plate. Ring (with the lying wheel magnet), swivel and cap come from valve_bleeder.py: run that first.

Frame: origin = axle axis at the inner face of the clamp plate, z along the axle towards the wheel, y up,
x along the profile.

    Base     one prism along x, cross-section an H lying on its side: flange under the profile (two M6 into the
             T-slot), web hanging down across the axle, foot at the bottom pointing outwards for the Hall housing.
             The 12 g servo hangs behind the web, its tabs against the web's back face (M2 from the front,
             nuts behind the tabs); case top and gear dome reach through a cut-out; two guides stand inwards
             from the web. PRINTS on its end face (x); holes are round (builder 2026-12-09:
             no teardrop noses, small holes bridge).
    Slide    moves ALONG the profile (x, builder 2026-12-08: an up-down slide on two guides at one height cants).
             The two guides lie at g_xn and g_xp in the direction of travel, in thin side bands, their flats top and bottom; two M4 + body
             washer into the guides hold it; the horn lies in a pocket open to the front, its single arm pointing down
             in a V slot: the arm itself is the driver, no pin (builder 2026-12-09); bearing seat as before, axle slot along x as the hard stop. PRINTS on its
             sliding face.
    Hall     the existing hall-housing.step, hanging under the foot on its M6, sensor end looking inwards at the
             ring's plate-side face, 1 mm behind the magnet (builder 2026-12-08).

Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/valve_bleeder_mount.py
Produces hardware/valve-bleeder-mount.FCStd, valve-bleeder-base.step, valve-bleeder-slide.step;
             hardware/valve_bleeder_render.py makes valve-bleeder-mount-*.png from the FCStd (FreeCAD GUI)
"""
import ast
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import FreeCAD as App
import Part
from FreeCAD import Vector as V

here = os.path.dirname(os.path.abspath(__file__))


def bleeder_params():
    """P of valve_bleeder.py, read from its source: one place for the bearing stack and the magnet"""
    tree = ast.parse(open(os.path.join(here, 'valve_bleeder.py')).read())
    for n in tree.body:
        if isinstance(n, ast.Assign) and getattr(n.targets[0], 'id', '') == 'P':
            return {k.arg: ast.literal_eval(k.value) for k in n.value.keywords}


B = type('B', (), bleeder_params())
# Variant for a 12 mm thru-axle (builder 2026-12-11), side by side with the 15 mm one: AXLE=12 in the environment.
# Bearing and boss stay; the thinner axle leaves the boss's C 1.5 mm more to each side, so the axle slot and the
# stroke grow by the half difference. Outputs valve-bleeder-{base,slide}-axle12.step, valve-bleeder-mount-axle12.FCStd.
AXLE = float(os.environ.get('AXLE', B.shaft_d))
grow = (B.shaft_d - AXLE) / 2
suffix = '' if AXLE == B.shaft_d else '-axle%g' % AXLE
B.shaft_d = AXLE
P = dict(
    # stand (context)
    srv_frame_y=25.0,              # servo placed as for this profile distance (slide printed for it, builder 2026-12-09)
    frame_y=30.0,                  # axle axis to the profile's underside, measured (builder 2026-12-09; before an estimate of 25)
    prof=40.0, bay=40.0,           # profile 40 x 40; bay from the clamp plate to the profile's inner face (builder)
    slot_w=8.2, slot_z=20.0,       # item line 8: slot opening [est], centred on the 40 mm face
    clamp_t=8.0,                   # TBD: clamp plate, only drawn
    ring_gap=1.0,                  # ring's plate-side face beyond the profile's inner face: the ears pass under it [est]
    sh_h=2.0,                      # shoulder under the bearing's inner ring: ring lip 1 mm off the slide [est]
    # slide
    t=6.0, sl_bot=-14.0, sl_top=22.0,   # plate in the middle (horn pocket, bearing), outline [est]
    t_side=2.35, side_wall=6.0,     # thin side bands: flatter for 1 mm under the ring, wider for stiffness (builder 2026-12-09) that carry the guides (builder 2026-12-09: slimmer, shorter) [est]:
                                   # washers and heads stay under the ring's plate-side face, so the guides may come in close
    c_x0=-12.0,                    # thick middle from here to the horn pocket + wall (bearing shoulder r 10.5 inside) [est]
    # guides: prisms along z, flats top and bottom carry the slide, ends pointed at 45 deg (the base prints with x up)
    g_xn=-21.5, g_xp=37.5, g_y=-4.0,   # guides, not symmetric: short side opposite the servo (builder 2026-12-09); the 15 mm washers clear the thick middle [est]
    g_a=5.0, g_flat=4.0, g_fit=0.15,   # half height (flat to flat 10, M5 through), half flat length, play [est]
    g_slot_air=1.5,                # [est] guide slot longer than guide + travel on both sides (builder 2026-12-09: more room to slide)
    g_air=0.1,                     # guide longer than the slide is thick: the washer clamps the guide, the slide moves
    m5_head_d=9.5, m5_head_h=3.0,  # M5 button head (builder 2026-12-09: about 3 mm high; dk ISO 7380 [est]) through a threaded hole in guide and web (builder 2026-12-09)
    washer_d=15.0, washer_t=1.1,   # body washer M5: 1.1 thick (builder 2026-12-09), 15 outside [est]
    head_air=0.4,                  # [est] screw head to the ring's plate-side face
    # servo: 12 g hobbyfans digital servo, measured by the builder 2026-12-09
    srv_l=24.0, srv_w=12.0, srv_h=20.7, srv_top=29.4,   # case; bottom to the horn's top face
    srv_shaft=5.8,                 # shaft from the near end (tabs not counted), that end up: the servo stands upright
    tab_l=32.2, tab_pitch=27.0, tab_z=15.3, tab_t=1.6, tab_hole=2.0,   # tabs end to end, holes, underside above the bottom
    dome_d=11.0,                   # [est] gear dome around the shaft, only drawn
    srv_fit=0.4, srv_sx=16.5, srv_air=0.45,  # pocket play; shaft x; tabs to foot and flange [est]
    horn_t=1.8, horn_l=15.0, horn_w0=6.0, horn_w1=4.0,   # single arm: thickness, pivot to tip, width at pivot / tip
    horn_re=9.0,                   # [est] radius at which the arm drives the slide (V slot starts there)
    horn_fit=0.2, horn_air=0.3, horn_cover=2.2,   # play in the slot (both sides), air at the pocket floor, slide left in front [est]
    v_deg=15.0,                    # [est] V slot flank: opens faster than the arm tilts, the arm touches only at horn_re
    m2_pilot=1.6, m2_l=8.0, m2_left=2.0,   # tab screws M2 from below straight into the web, no nut (builder 2026-12-09) [est]
    m2_head_d=3.0, m2_head_h=1.5,  # [est] the hole is 1.5 mm off the case: a larger head rubs the case
    corner_r=0.5,                  # [est] rounded slot edges where the arm bears
    m5_l=12.0,                     # [est] guide screws M5 x 12: washer, guide and web, tip 1 mm short of the back
    stroke=1.5, slot_l=1.7,        # as in valve_bleeder.py
    # base
    fl_t=4.0, fl_z=(13.0, 34.0),   # flange under the profile 4.0 like the ESP bracket's plate (esp_bracket.py plate_t), so the M6 reach (builder 2026-12-09); along z [est]
    foot_t=4.0,                    # foot 4.0 like the flange (builder 2026-12-09: inner U as thin as the outer)
    hb_d=12.0, hb_t=6.5,           # [est] boss round the Hall M6 on the foot's top: 6.5 mm of thread
    fl_air=1.0,                    # flange beside the servo, which reaches up to the profile
    axle_air=1.0, foot_air=1.5,    # around the axle in the web and above the foot [est]
    m6=6.6, m6_x=(-20.0, 33.0),    # flange: M6 from below into T-slot nuts, beside the servo [est]
    key_d=7.0,                     # [est] hole through the foot under each flange M6 for the hex key (builder 2026-12-09)
                                   # foot: Hall M6 from below through a threaded hole in foot and boss (builder 2026-12-09)
    # Hall housing (hall_housing.py: 37.2 x 20 x 12, sensor end x = 0, M6 at x 30.2, y -4.5, open underside z = 0)
    hh_l=37.2, hh_w=20.0, hh_h=12.0, hh_m6_x=30.2, hh_m6_y=-4.5,
    hh_sens=4.4,                   # sensor centre below the open underside: board 2.0 + 1.6, package half [est]
    hall_gap=1.0,                  # sensor end behind the magnet (builder 2026-12-08)
)
p = type('P', (), P)
p.stroke += grow; p.slot_l += grow
if grow: p.v_deg = 22.0             # [est] the V slot opens wider: the horn tilts about 21 deg over the longer slot
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)
r2 = math.sqrt(2)


def box(x0, x1, y0, y1, z0, z1):
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def cyl(d, h, x=0, y=0, z=0, ax=Z):
    return Part.makeCylinder(d / 2, h, V(x, y, z), ax)


def prism(pts, vec):
    return Part.Face(Part.makePolygon(pts + [pts[0]])).extrude(vec)


def threaded(shape, holes):
    """modelled ISO threads (PartDesign hole, as esp_bracket.py): holes = [(entry centre, drill direction, 'M5', depth)]"""
    td = App.newDocument('threads')
    bf = td.addObject('Part::Feature', 'Raw'); bf.Shape = shape
    body = td.addObject('PartDesign::Body', 'Body'); body.BaseFeature = bf
    for i, (c, d, size, depth) in enumerate(holes):
        sk = body.newObject('Sketcher::SketchObject', 'Sk%d' % i)
        sk.MapMode = 'Deactivated'
        sk.Placement = App.Placement(c, App.Rotation(V(0, 0, 1), -d))   # the hole goes against the sketch normal
        sk.addGeometry(Part.Circle(V(0, 0, 0), V(0, 0, 1), 2.0), False)
        td.recompute()
        h = body.newObject('PartDesign::Hole', 'H%d' % i)
        h.Profile = sk; h.DepthType = 'Dimension'; h.Depth = depth
        h.Threaded = True; h.ThreadType = 'ISOMetricProfile'
        h.ThreadSize = [s for s in h.getEnumerationsOfProperty('ThreadSize') if s.startswith(size + 'x')][0]
        h.ModelThread = True
        td.recompute()
        q = c + d * (depth / 2)
        assert not body.Shape.isInside(q, 1e-6, True), (size, 'hole went the wrong way')
    out = body.Shape.copy()
    App.closeDocument(td.Name)
    return out


def hole(d, h, c, ax):
    """round hole of diameter d along ax from c (builder 2026-12-09: round, no teardrop noses; small holes bridge)"""
    return cyl(d, h, c.x, c.y, c.z, ax)


# --- levels along z
z_in = p.bay
z0 = z_in + p.ring_gap                    # ring's plate-side face (lip)
zb = z0 + B.lip_t                         # bearing face
zs1 = zb - p.sh_h                         # slide front
zs0 = zs1 - p.t                           # slide back = web front
z_ht = zs1 - p.horn_cover - p.horn_air    # horn's top face, in a pocket in the slide's back
z_sb = z_ht - p.srv_top                   # servo bottom
zw0 = z_sb + p.tab_z + p.tab_t            # web back = tab top: the tabs bear on it
web_t = zs0 - zw0
yp = p.frame_y
sd = B.shaft_d + B.shaft_fit

# magnet, as placed by valve_bleeder.py: radial at 90 deg under the top hinge (builder 2026-12-18), its plate-side skin mag_floor;
# drawn turned to the Hall at 270 deg for the gap, in the ring as the ring is drawn (hinge up) for the picture
mgd = B.mag_d + B.mag_fit
mzc = z0 + B.mag_floor + mgd / 2
mag_face = mzc - B.mag_d / 2              # magnet surface towards the Hall
mag_low = Part.makeCylinder(B.mag_d / 2, B.mag_l, V(0, -(B.mag_r - B.mag_l / 2), mzc), V(0, -1, 0))   # at the Hall
magnet = mag_low.copy(); magnet.rotate(V(0, 0, 0), Z, 180)                                               # in the drawn ring

# Hall housing: sensor end at hz1 looking +z, open underside up against the foot
hz1 = mag_face - p.hall_gap
hy1 = -B.mag_r + p.hh_sens                # housing top = foot underside
hall = Part.read(os.path.join(here, 'hall-housing.step'))
hall = hall.transformGeometry(App.Matrix(0, 1, 0, 0, 0, 0, -1, hy1, -1, 0, 0, hz1, 0, 0, 0, 1))   # x' = y, y' = top - z, z' = face - x
hm6_x, hm6_z = p.hh_m6_y, hz1 - p.hh_m6_x

# servo: upright (builder 2026-12-09), long side along y, shaft along +z near the top end, the lower tab just above the foot
L, W = p.srv_l, p.srv_w
# the servo stands between foot and flange (builder 2026-12-09: flange through above it, no overhang when printing)
fy0 = yp - p.fl_t                         # flange underside
foot_y1 = -B.mag_r + p.hh_sens + p.foot_t # foot top (hy1 + foot_t)
# Servo centred as designed for a profile at 25 mm; at the measured 30 mm (2026-12-09) it stays there so the
# printed slide (horn pocket over the shaft) still fits (builder): 2.5 mm more air towards the flange.
scy = (foot_y1 + p.srv_frame_y - p.fl_t) / 2   # body centre y, tab holes at +-tab_pitch/2
assert (fy0 - foot_y1 - p.tab_l) / 2 >= p.srv_air - 1e-9, fy0 - foot_y1 - p.tab_l
sx, sy = p.srv_sx, scy + L / 2 - p.srv_shaft
x0s, x1s, y0s, y1s = sx - W / 2, sx + W / 2, scy - L / 2, scy + L / 2   # case outline
z_hb = z_ht - p.horn_t                    # horn's underside = top of the dome
tab_y = [scy - p.tab_pitch / 2, scy + p.tab_pitch / 2]
srv = box(x0s, x1s, y0s, y1s, z_sb, z_sb + p.srv_h)
tabs = box(x0s, x1s, scy - p.tab_l / 2, scy + p.tab_l / 2, z_sb + p.tab_z, zw0)
for y in tab_y:
    tabs = tabs.cut(cyl(p.tab_hole, 5, sx, y, z_sb + p.tab_z - 1))
srv = srv.fuse(tabs).fuse(cyl(p.dome_d, z_hb - z_sb - p.srv_h, sx, sy, z_sb + p.srv_h)).removeSplitter()


def arm_w(r):                             # arm width at radius r: 6 at the pivot, 4 at the tip (builder)
    return p.horn_w0 + (p.horn_w1 - p.horn_w0) * r / (p.horn_l - p.horn_w1 / 2)


def horn_at(deg):                         # single arm pointing down (-y) at 0, turned by deg: tip to +x
    a = p.horn_w0 / 2; b = p.horn_w1 / 2; rt = p.horn_l - b   # tip rounded (builder 2026-12-09)
    h = prism([V(-a, 0, 0), V(a, 0, 0), V(b, rt, 0), V(-b, rt, 0)], Z * p.horn_t).fuse(cyl(p.horn_w0, p.horn_t)).fuse(cyl(p.horn_w1, p.horn_t, 0, rt))
    h.rotate(V(0, 0, 0), Z, 180 + deg); h.translate(V(sx, sy, z_hb))
    return h


horn = horn_at(0.0)
assert foot_y1 <= -B.shaft_d / 2 - p.foot_air
gxs = (p.g_xn, p.g_xp)
xb0, xb1 = p.g_xn - p.g_flat - p.g_a, p.g_xp + p.g_flat + p.g_a     # base and slide end where the guides end
z_gt = zs0 + p.t_side + p.g_air           # guide top = washer seat


g_l = p.g_flat + p.g_a                    # half length along x: 45 deg ends


def guide(x, y):                          # flats at +-y, pointed at +-x, along z
    a, f = p.g_a, p.g_flat
    return [V(x - f, y - a, 0), V(x + f, y - a, 0), V(x + g_l, y, 0), V(x + f, y + a, 0), V(x - f, y + a, 0), V(x - g_l, y, 0)]


# --- base: U prism along x (flange, web, foot); the upright servo stands between foot and flange
xf0, xf1 = x0s - p.srv_fit / 2 - p.fl_air, x1s + p.srv_fit / 2 + p.fl_air
base = box(xb0, xb1, fy0, yp, p.fl_z[0], p.fl_z[1])                   # flange, through over the servo
base = base.fuse(box(xb0, xb1, hy1, yp, zw0, zs0))                   # web
base = base.fuse(box(xb0, xb1, hy1, foot_y1, hz1 - p.hh_l, zw0))     # foot
base = base.fuse(cyl(p.hb_d, p.hb_t, hm6_x, hy1, hm6_z, Y))         # boss for the Hall M6
assert hy1 + p.hb_t <= -B.shaft_d / 2 - p.foot_air and hm6_z - p.hb_d / 2 >= hz1 - p.hh_l - 1e-9
for x in gxs:
    g = prism(guide(x, p.g_y), Z * (z_gt - zs0)); g.translate(V(0, 0, zs0))
    base = base.fuse(g)
base = base.removeSplitter()
base = base.cut(hole(sd + 2 * p.axle_air, 80, V(0, 0, -1), Z))                          # axle
base = base.cut(box(x0s - p.srv_fit / 2, x1s + p.srv_fit / 2, y0s - p.srv_fit / 2, y1s + p.srv_fit / 2, zw0 - 1, zs0 + 1))   # case top and dome
m2_in = p.m2_l - p.tab_t                                                                  # M2 from below through the tabs into the web
for y in tab_y:
    base = base.cut(hole(p.m2_pilot, m2_in + 0.5 + 1, V(sx, y, zw0 - 1), Z))
for x in p.m6_x:                                                                          # flange M6, hex key through the foot
    base = base.cut(hole(p.m6, 40, V(x, fy0 - 5, p.slot_z), Y)).cut(hole(p.key_d, foot_y1 - hy1 + 2, V(x, hy1 - 1, p.slot_z), Y))
m5_tip = z_gt + p.washer_t - p.m5_l                                                       # guides: M5 from the front
base = base.removeSplitter()
# Threads modelled and printed in (PartDesign hole, ISO metric, as in esp_bracket.py), through (builder 2026-12-09):
# M5 through guide and web, M6 from below through foot and boss.
base = threaded(base, [(V(x, p.g_y, z_gt), -Z, 'M5', z_gt - zw0 + 1) for x in gxs]
                + [(V(hm6_x, hy1, hm6_z), Y, 'M6', p.hb_t + 1)])

# --- slide (zero position = bearing concentric)
bd = B.boss_d - B.boss_fit
c_x1 = sx + p.horn_re + 1.5                                       # thick middle ends past the horn pocket [est]
gb = p.g_a + p.g_fit + p.side_wall                                 # side band half height round the guide slots
sl = box(p.c_x0, c_x1, p.sl_bot, p.sl_top, zs0, zs1)
sl = sl.fuse(box(xb0, xb1, p.g_y - gb, p.g_y + gb, zs0, zs0 + p.t_side)).removeSplitter()
sl = sl.fuse(cyl(B.sh_d, p.sh_h, 0, 0, zs1)).fuse(cyl(bd, B.brg_w + B.snap_gap, 0, 0, zb))
zt = zb + B.brg_w + B.snap_gap
zl = zt + B.snap_d / 2
sl = sl.fuse(Part.makeCone(bd / 2, (bd + B.snap_d) / 2, B.snap_d / 2, V(0, 0, zt)))
sl = sl.fuse(cyl(bd + B.snap_d, B.snap_h, 0, 0, zl)).fuse(Part.makeCone((bd + B.snap_d) / 2, bd / 2 - 0.3, B.snap_in, V(0, 0, zl + B.snap_h)))
# the slide goes +x to press, so the axle moves -x in it: slot to -slot_l (hard stop), the boss open towards -x (C)
sl = sl.cut(cyl(sd, 60, 0, 0, zs0 - 5)).cut(cyl(sd, 60, -p.slot_l, 0, zs0 - 5)).cut(box(-p.slot_l, 0, -sd / 2, sd / 2, zs0 - 5, zs0 + 55))
sl = sl.cut(box(-40, 0, -sd / 2, sd / 2, zs1, zs0 + 55))
for x in gxs:                                                                                     # guide slots along x
    a = p.g_a + p.g_fit
    sl = sl.cut(box(x - g_l - p.g_fit - p.stroke - p.g_slot_air, x + g_l + p.g_fit + p.g_slot_air, p.g_y - a, p.g_y + a, zs0 - 1, zs1 + 1))
# horn pocket from the back: a circle of horn_re round the shaft (hub, dome) and a V slot down past the arm's tip; the
# slot is arm width + play wide at horn_re and opens at v_deg, so the arm drives it only there
hw = (arm_w(p.horn_re) + p.horn_fit) / 2
yc = math.sqrt(p.horn_re ** 2 - hw ** 2)            # the V starts where the slot meets the circle: contact at horn_re
yv, ybot = sy - yc, sy - p.horn_l - 1.0
tv = math.tan(math.radians(p.v_deg)) * (yv - ybot)
zp = zs1 + 1                              # pocket goes through to the front (builder 2026-12-09: open, no cover over the arm)
vslot = prism([V(sx - hw, sy, zs0 - 1), V(sx + hw, sy, zs0 - 1), V(sx + hw, yv, zs0 - 1), V(sx + hw + tv, ybot, zs0 - 1),
               V(sx - hw - tv, ybot, zs0 - 1), V(sx - hw, yv, zs0 - 1)], Z * (zp - zs0 + 1))
pocket = cyl(2 * p.horn_re, zp - zs0 + 1, sx, sy, zs0 - 1).fuse(vslot)
if grow:   # 12 mm variant: over the longer travel the gear dome moves further into the pocket (-x): room swept for it
    dr, ux = p.dome_d / 2 + 1.0, p.slot_l + 0.5
    pocket = pocket.fuse(cyl(2 * dr, zp - zs0 + 1, sx - ux, sy, zs0 - 1)).fuse(box(sx - ux, sx, sy - dr, sy + dr, zs0 - 1, zp))
sl = sl.cut(pocket).removeSplitter()
ce = [e for e in sl.Edges if isinstance(e.Curve, Part.Line) and abs(e.Vertexes[0].Point.x - e.Vertexes[-1].Point.x) < 1e-6
      and abs(e.Vertexes[0].Point.y - e.Vertexes[-1].Point.y) < 1e-6 and abs(abs(e.Vertexes[0].Point.x - sx) - hw) < 1e-4
      and abs(e.Vertexes[0].Point.y - yv) < 1e-4]
assert len(ce) == 2, len(ce)                                       # the two edges where the arm bears: rounded
sl = sl.makeFillet(p.corner_r, ce)

# --- hardware and context
scr = []
for x in gxs:
    w = cyl(p.washer_d, p.washer_t, x, p.g_y, z_gt).cut(cyl(5.3, 5, x, p.g_y, z_gt - 1))
    scr += [w, cyl(p.m5_head_d, p.m5_head_h, x, p.g_y, z_gt + p.washer_t)]   # the shank sits in the thread: not drawn
for y in tab_y:                                                          # M2 from below, head under the tab
    scr += [cyl(p.m2_head_d, p.m2_head_h, sx, y, z_sb + p.tab_z - p.m2_head_h), cyl(2.0, p.m2_l, sx, y, z_sb + p.tab_z)]
screws = scr[0].fuse(scr[1:])
prof = box(-60, 60, yp, yp + p.prof, 0, p.prof).cut(box(-61, 61, yp - 1, yp + 3, p.slot_z - p.slot_w / 2, p.slot_z + p.slot_w / 2))
axle = cyl(B.shaft_d, 130, 0, 0, -p.clamp_t - 15)
clamp = box(-30, 30, -40, yp - 2, -p.clamp_t, 0).cut(cyl(B.shaft_d, 20, 0, 0, -20))


def load(n):
    return Part.read(os.path.join(here, 'valve-bleeder-%s.step' % n))


dz = zb - (B.t + B.sh_h)                  # valve_bleeder.py: bearing face at t + sh_h
ring = load('ring'); ring.translate(V(0, 0, dz))
bearing = cyl(B.brg_od, B.brg_w, 0, 0, zb).cut(cyl(B.boss_d, B.brg_w, 0, 0, zb))
hy = B.brg_od / 2 + B.ring_wall + B.hinge_gap + B.eye_r                   # top hinge, as in valve_bleeder.py
hz = (B.t + B.sh_h - B.lip_t) + B.hinge_h + dz
sw_deg, spk_l = 45.0, 70.0                # drawn: swivel angle, spoke cut short
swivel = load('swivel'); swivel.rotate(V(0, 0, 0), X, sw_deg); swivel.translate(V(0, hy, hz))
u = V(0, math.cos(math.radians(sw_deg)), math.sin(math.radians(sw_deg)))
spoke = Part.makeCylinder(B.spoke_d / 2, spk_l, V(0, hy, hz) + u * 7.0, u)
cap = load('cap')                         # valve axis z (hub side up), hinge x at cz
cap.rotate(V(0, 0, 0), X, 90)             # hub side -> -y: valve at the top of the rim
cap_cz = B.slide_l + B.skirt_room + B.cap_top + B.roof_wall + B.hinge_up
cap.translate(V(0, hy, hz) + u * (spk_l + 7) + V(0, cap_cz, 0))
spclamp = load('clamp')                   # spoke clamp = tongue of the cap's clevis (valve_bleeder.py): on the cap's hinge,
spclamp.rotate(V(0, 0, 0), X, 135)        # turned so that it lies along the drawn spoke; its face xt0 against the nut cheek
spclamp.translate(V(-(B.spoke_d / 2 + 0.01) + B.face_gap, 0, cap_cz))
spclamp.rotate(V(0, 0, 0), X, 90)         # then placed like the cap
spclamp.translate(V(0, hy, hz) + u * (spk_l + 7) + V(0, cap_cz, 0))

# --- checks
rot = ring.fuse(magnet)
for up in (0.0, p.stroke / 2, p.stroke):
    m = sl.copy(); m.translate(V(up, 0, 0))
    for n, o in (('base', base), ('axle', axle), ('profile', prof), ('hall', hall), ('screws', screws)):
        assert m.common(o).Volume < 1e-3, (up, n, m.common(o).Volume)
    for deg in range(0, 360, 10):
        r = rot.copy(); r.rotate(V(0, 0, 0), Z, deg); r.translate(V(up, 0, 0))
        for n, o in (('base', base), ('profile', prof), ('hall', hall), ('slide', m), ('screws', screws)):
            assert r.common(o).Volume < 1e-3, (up, deg, n)
for n, o in (('servo', srv), ('hall', hall), ('axle', axle), ('profile', prof), ('clamp', clamp), ('horn', horn)):
    assert base.common(o).Volume < 1e-3, n
assert srv.common(clamp).Volume < 1e-3 and hall.common(axle).Volume < 1e-3 and hall.common(clamp).Volume < 1e-3
assert web_t >= 6.0 and web_t - m2_in - 0.5 >= p.m2_left, web_t
assert screws.common(srv.cut(tabs)).Volume < 1e-3                 # M2 heads clear of the case
assert z0 - (z_gt + p.washer_t + p.m5_head_h) >= p.head_air - 1e-9      # heads under the turning ring
for x in p.m6_x:                                                   # hex key path through the foot clear of the Hall housing and the axle
    assert cyl(p.key_d, 60, x, hy1 - 40, p.slot_z, Y).common(hall).Volume < 1e-3 and abs(x) - p.key_d / 2 > sd / 2 + p.axle_air
    assert not (xf0 < x < xf1) and xb0 + 6 <= x <= xb1 - 6
assert zw0 <= m5_tip < zs0 - 3.0                                   # tip inside, at least 3 mm of the screw in the web
for x in gxs:                                                      # the washers clear the slide over its whole travel
    for u in (-0.5, p.slot_l + 0.5):
        m = sl.copy(); m.translate(V(u, 0, 0))
        assert m.common(cyl(p.washer_d, p.washer_t, x, p.g_y, z_gt)).Volume < 1e-3, (x, u)
for deg in [d * 0.5 for d in range(-4, int(2 * math.degrees(math.atan((p.slot_l + 0.5) / yc))) + 1)]:                       # horn drives the slide over the stroke and past the hard stop
    u = yc * math.tan(math.radians(deg))                          # slot centred on the arm at the contact height
    m = sl.copy(); m.translate(V(u, 0, 0))
    hd = horn_at(deg)
    assert hd.common(m).Volume < 1e-3, (deg, hd.common(m).Volume)
    assert hd.common(base).Volume < 1e-3 and hd.common(prof).Volume < 1e-3, deg
    assert srv.common(m).Volume < 1e-3, deg
assert sl.common(srv).Volume < 1e-3
st = sl.copy(); st.translate(V(p.slot_l + 0.2, 0, 0))             # past the hard stop the axle must touch
assert st.common(axle).Volume > 1e-3
for s, n in ((base, 'base'), (sl, 'slide')):
    assert s.isValid() and len(s.Solids) == 1, n


def turned(s, d):
    s = s.copy(); s.rotate(V(0, 0, 0), Z, d); return s


ring_hall = min(turned(ring, d).distToShape(hall)[0] for d in range(0, 360, 10))
mag_hall = min(turned(mag_low, d).distToShape(hall)[0] for d in range(-20, 21, 2))
print("profile underside y %.1f; profile inner face z %.1f, ring %.1f, bearing %.1f to %.1f, slide %.1f to %.1f, web %.1f to %.1f" % (yp, z_in, z0, zb, zb + B.brg_w, zs0, zs1, zw0, zs0))
print("servo bottom z %.1f (clamp plate at 0), tabs on the web's back at z %.1f, web %.1f mm; shaft x %.1f y %.1f; case x %.1f to %.1f, y %.1f to %.1f (tabs %.1f to %.1f, profile at %.1f); tab M2 x %.0f at y %.1f, %.1f, %.1f mm into the web, %.1f left in front" % (z_sb, zw0, web_t, sx, sy, x0s, x1s, y0s, y1s, scy - p.tab_l / 2, scy + p.tab_l / 2, yp, p.m2_l, tab_y[0], tab_y[1], m2_in, web_t - m2_in - 0.5))
print("horn z %.1f to %.1f in the slide (open to the front, face %.1f mm ahead); arm drives at r %.1f, V slot %.2f wide there: %.1f deg of horn per mm, stroke %.1f mm = %.1f deg" % (z_hb, z_ht, zs1 - z_ht, p.horn_re, 2 * hw, math.degrees(1 / p.horn_re), p.stroke, math.degrees(math.atan(p.stroke / p.horn_re))))
print("slide along x: x %.1f to %.1f (%.1f long), thick middle x %.1f to %.1f, side bands %.1f thick, %.1f high; guides at x %.1f and %.1f (%.0f apart), flats %.0f mm long, %.0f mm flat to flat; axle stop at %.1f mm" % (xb0, xb1, xb1 - xb0, p.c_x0, c_x1, p.t_side, 2 * gb, p.g_xn, p.g_xp, p.g_xp - p.g_xn, 2 * p.g_flat, 2 * p.g_a, p.slot_l + B.shaft_fit / 2))
print("Hall: sensor end z %.2f, magnet passes %.2f mm in front, ring %.2f mm; housing top y %.1f, foot %.1f to %.1f (axle %.1f); M6 at x %.1f z %.1f" % (hz1, mag_hall, ring_hall, hy1, hy1, foot_y1, -B.shaft_d / 2, hm6_x, hm6_z))
print("guide M5 x %.0f threaded through guide and web (%.1f mm), tip %.1f mm short of the back; heads end %.1f mm under the ring's plate-side face; Hall M6 threaded through foot and boss (%.1f mm)" % (p.m5_l, z_gt - zw0, m5_tip - zw0, z0 - (z_gt + p.washer_t + p.m5_head_h), p.hb_t))
print("flange y %.1f to %.1f, M6 at x %s z %.0f" % (fy0, yp, ', '.join('%.0f' % x for x in p.m6_x), p.slot_z))

# --- outputs
doc = App.newDocument('ValveBleederMount')
for n, s in dict(base=base, slide=sl).items():
    o = doc.addObject('Part::Feature', n.capitalize()); o.Shape = s
    s.exportStep(os.path.join(here, 'valve-bleeder-%s%s.step' % (n, suffix)))
    bb = s.BoundBox
    print("%-6s %.1f x %.1f x %.1f mm, %.1f cm3" % (n, bb.XLength, bb.YLength, bb.ZLength, s.Volume / 1000))
for n, s in dict(ring=ring, magnet=magnet, swivel=swivel, spoke=spoke, cap=cap, spokeclamp=spclamp, servo=srv, horn=horn, hall=hall, screws=screws,
                 profile=prof, axle=axle, clamp=clamp, bearing=bearing).items():
    o = doc.addObject('Part::Feature', n.capitalize()); o.Shape = s
doc.recompute(); doc.saveAs(os.path.join(here, 'valve-bleeder-mount%s.FCStd' % suffix))
