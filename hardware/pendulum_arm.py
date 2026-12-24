# -*- coding: utf-8 -*-
"""
Pendulum arm (builder 2026-12-18): the physical pendulum about the wheel axis for J_wheel
([09-measurement-theory](../docs/09-measurement-theory.md) §9.2a). DRAFT: values marked [est] are placeholders.

    Arm      one flat part, prints lying. Its own bearing 61902 (15 x 28 x 7) straight on the 15 mm thru-axle, seat,
             lip and two M3 at the edge as on the bleeder ring (valve_bleeder.py). Hangs down; along it, from the
             axle outwards:
               - slot for the bleeder ring's spoke: the ring (on its own bearing, magnet under its hinge) swings with
                 the arm, its magnet passes the wheel Hall at rest (builder 2026-12-18)
               - one hole for the finger plate's M6, midway between drum hub and 349 rim (a slot would shift M and J_arm)
               - 6 mm hole for the two weights (about 750 g in two stainless cylinders), one either side on a
                 common bolt, so the centre of mass stays in the arm's plane (2026-12-18: 120 to 150 mm all good)
               - vial pocket just inside the scale point: a block vial 15.1 x 15.1 x 40 (§7.8) along the arm shows the
                 arm level for the scale reading (builder 2026-12-21). Window through the arm, the vial centred on the
                 arm's mid-plane and standing out on both faces (builder: the arm stays 8 mm). At each end face a
                 spring tongue with a flat spherical nose, as wide as the vial's end recess (drilled bore,
                 estimated), that seats on the recess rim with light preload; 1.3 mm to spring when the vial goes in
                 (builder 2026-12-21: not too much). The arm widens only on the side away from the knife edge,
                 so a scale under the arm still meets the knife first. The vial reads from both faces; a vial with a
                 marked top: top towards the edge without the knife.
               - scale point: 2 mm hole for a wire stirrup to a pull scale, and on one long edge a knife edge at
                 the same radius for a letter scale under the horizontal arm
    Fingers  plate with two hexagonal 6 mm fingers towards the wheel; the spoke (or a spoke crossing) lies between
             them, turning the plate clamps it free of play, an M6 (wing screw) through the arm's hole into a nut in
             the plate holds it (builder 2026-12-18). Prints lying (builder 2026-12-23: a standing finger broke off
             along a layer): one flat of each finger flush with the plate's bed face, the nut pocket corner up. The first 30 mm of each finger taper from the plate's width down (builder 2026-12-23).

Frame: origin = axle axis on the arm's bed face, z along the axle (the fingers' side +z, towards the wheel), the arm
along -y (hanging).
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/pendulum_arm.py
Produces hardware/pendulum-arm.FCStd, pendulum-arm.step, pendulum-arm-fingers.step
build(t, spoke_slot) makes the arm t thick and the finger plate; pendulum_arm_split.py cuts that arm in two.
"""
import ast
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import FreeCAD as App
import Part
from FreeCAD import Vector as V

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import material

here = os.path.dirname(os.path.abspath(__file__))


def bleeder_params():
    """P of valve_bleeder.py: bearing seat, lip and M3 retention are taken from the ring there"""
    tree = ast.parse(open(os.path.join(here, 'valve_bleeder.py')).read())
    for n in tree.body:
        if isinstance(n, ast.Assign) and getattr(n.targets[0], 'id', '') == 'P':
            return {k.arg: ast.literal_eval(k.value) for k in n.value.keywords}


B = type('B', (), bleeder_params())

P = dict(
    brg_od=28.0, brg_id=15.0, brg_w=7.0,   # [datasheet] 61902 (builder 2026-12-18: little load, only for swinging)
    hub_wall=B.ring_wall,                  # around the seat, M3 inside it, as on the bleeder ring
    m3_a=(0, 180),                         # two M3 across the arm (builder 2026-12-18)
    arm_w=20.0,                            # [est] width; as thick as the hub (61902 + lip): one flat part
    spk_r0=28.0,                           # [est] slot for the bleeder spoke: where it crosses the arm's plane, hinge r 24 mm,
                                           # spoke 15 to 70 deg from radial, 10 to 20 mm axially
    spk_web=4.0,                           # [est] slot runs out this short of the finger plate's hole (builder 2026-12-21: as long as possible)
    spk_w=B.spoke_d + 0.1,                 # [est] slot width, nearly no play
    # finger plate: ONE hole (builder 2026-12-18: a slot would shift M and J_arm with the plate), midway between the
    # 90 mm drum hub's edge and the 349 rim's inner edge, with margin
    hub_r=60.0,                            # [est] TBD measure: edge of the 90 mm drum hub (XL-FD flange pitch circle 109 mm [datasheet, aluminium shell])
    rim_in_r=158.0,                        # 349 rim inner edge: 316 mm inside measured on a MiniMODs rim (SJS Cycles); Brompton 328 inside to inside
    fin_margin=-1.0,                       # [est] pulled this far inwards from the middle
    w_r=130.0, w_hole=6.0,                 # weights: radius (2026-12-18, 0.75 kg -> about 0.96 Nm), hole (builder 2026-12-18), also the finger plate's M6
    s_r=250.0,                             # scale point (builder 2026-12-18: 250, prints diagonally on a 10 inch bed)
    wire_hole=2.0,                         # wire stirrup to the pull scale (builder 2026-12-18; drilled out if needed)
    knife_h=2.0,                           # knife edge on one long edge, 90 deg [est]
    end_r=0.0,                             # arm's round end centred this far beyond the scale point (builder 2026-12-24: shorter, was 8)
    # vial (builder 2026-12-21): block vial as §7.8, measured 2026-11-23
    vial_l=40.0, vial_w=15.1,              # [meas] 15.1 x 15.1 x 40
    vial_clr=0.3,                          # [est] across, total (as level_clip.py)
    vial_wall=2.0,                         # [est] wall on the knife side, the arm's edge stays straight there
    vial_end_wall=3.0,                     # [est] boss beyond the outer tongue relief
    vial_scale_gap=4.0,                    # [est] boss end to the wire hole's edge
    dimple_d=9.0,                          # [est] TBD measure: recess in the vial's end face = its bore
    nose_seat=1.0,                         # [est] nose sits on the recess rim this far beyond the end face: sets its sphere
                                           #       (flat, wider than the recess, cut off by the arm's faces)
    nose_pre=0.3,                          # [est] nose this far into the vial beyond seating: preload
    tongue_t=1.0, tongue_a=12.0,           # [est] spring tongue: thickness, root to nose (PLA strain under material.STRAIN_SNAP; 1.2 for PETG until 2026-12-24)
    tongue_gap=1.0,                        # [est] slots around the tongue
    tongue_back=2.0,                       # [est] room behind the tongue to spring into (builder 2026-12-24: more, was tongue_gap)
    tongue_face=0.3,                       # [est] tongue face to the vial's end face, seated
    # finger plate
    fin_gap=27.5,                          # finger centres (builder 2026-12-18: 17.5; 2026-12-23: 10 mm further apart)
    fin_d=6.0,                             # finger across flats, hexagonal (builder 2026-12-18: 6 mm round; 2026-12-23: hexagon will do)
    fin_l=60.0,                            # finger length (builder 2026-12-23: 30 mm longer)
    fin_root=30.0,                         # root taper: from the plate's width down to fin_d over this length (builder 2026-12-23)
    fin_ch=1.0,                            # [est] chamfer at the finger tip
    pl_t=8.0,                              # [est] plate thickness
    pl_m=4.0,                              # [est] plate around the fingers, wall beside the nut pocket
    m6_hole=6.4, m6_af=10.2, m6_nut_h=5.2, # [est] clearance, hex pocket (nut ISO 4032: 10 af, 5.2 high)
)
p = type('P', (), P)
p.arm_t = p.brg_w + B.lip_t                # arm as thick as the hub: one flat part
X, Y, Z = V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)
fin_r = (p.hub_r + p.rim_in_r) / 2 + p.fin_margin   # finger plate's M6
p.spk_r1 = fin_r - p.w_hole / 2 - p.spk_web - p.spk_w / 2   # slot end centre


def cyl(d, h, x=0, y=0, z=0, ax=Z):
    return Part.makeCylinder(d / 2, h, V(x, y, z), ax)


def slot(w, r0, r1, h):         # radial slot along -y, round ends
    return cyl(w, h, 0, -r0, -1).fuse(cyl(w, h, 0, -r1, -1)).fuse(Part.makeBox(w, r1 - r0, h, V(-w / 2, -r1, -1)))


ro = p.brg_od / 2 + p.hub_wall
m3r = p.brg_od / 2 + B.m3_off


def hub_cut(t):
    """bearing seat open towards +z, lip at the bed (t - brg_w thick), two M3 at the edge"""
    c = cyl(p.brg_od - B.ring_fit, 20, 0, 0, t - p.brg_w).fuse(cyl(B.lip_d, 20, 0, 0, -1))
    for a in p.m3_a:
        c = c.fuse(cyl(B.m3_drill, 20, m3r * math.cos(math.radians(a)), m3r * math.sin(math.radians(a)), -1))
    return c


def ruled(lo, hi):
    """solid between two planar polygons of equal vertex count whose side quads are planar (frustum, wedge)"""
    n = len(lo)
    fs = [Part.Face(Part.makePolygon(lo + lo[:1])), Part.Face(Part.makePolygon(hi + hi[:1]))]
    fs += [Part.Face(Part.makePolygon([lo[k], lo[(k + 1) % n], hi[(k + 1) % n], hi[k], lo[k]])) for k in range(n)]
    return Part.Solid(Part.Shell(fs))


def build(t=p.arm_t, spoke_slot=True, fin_r_=fin_r):
    """arm t thick (with or without the bleeder spoke slot, finger plate hole at fin_r_) and the finger plate; returns the locals (pendulum_arm_split.py builds on it)"""
    fin_r = fin_r_
    # --- arm
    r_end = p.s_r + p.end_r
    arm = cyl(2 * ro, t)
    arm = arm.fuse(Part.makeBox(p.arm_w, r_end, t, V(-p.arm_w / 2, -r_end, 0)))
    arm = arm.fuse(cyl(p.arm_w, t, 0, -r_end))
    knife = Part.Face(Part.makePolygon([V(p.arm_w / 2 - 0.5, -p.s_r - p.knife_h - 0.5, 0), V(p.arm_w / 2 + p.knife_h, -p.s_r, 0),
                                        V(p.arm_w / 2 - 0.5, -p.s_r + p.knife_h + 0.5, 0), V(p.arm_w / 2 - 0.5, -p.s_r - p.knife_h - 0.5, 0)])).extrude(V(0, 0, t))
    arm = arm.fuse(knife).removeSplitter()
    arm = arm.cut(hub_cut(t))
    h = t + 2
    if spoke_slot:
        arm = arm.cut(slot(p.spk_w, p.spk_r0, p.spk_r1, h))
    arm = arm.cut(cyl(p.w_hole, h, 0, -fin_r, -1))
    arm = arm.cut(cyl(p.w_hole, h, 0, -p.w_r, -1)).cut(cyl(p.wire_hole, h, 0, -p.s_r, -1)).removeSplitter()

    # --- vial pocket: vial along the arm, centred on the arm's mid-plane (stands out on both faces), axis at x_v
    vw = p.vial_w + p.vial_clr
    x_hi = p.arm_w / 2 - p.vial_wall                     # pocket edge on the knife side
    x_v = x_hi - vw / 2                                  # vial axis
    x_root = x_v - p.tongue_a                            # tongue roots on the side away from the knife
    x_lo_boss = x_root - p.vial_wall                     # boss edge there
    z_v = t / 2
    half = p.vial_l / 2 + p.tongue_face + p.tongue_t + p.tongue_back + p.vial_end_wall
    r_v = p.s_r - p.wire_hole / 2 - p.vial_scale_gap - half   # vial centre radius
    rd = p.dimple_d / 2
    nose_R = (rd ** 2 + p.nose_seat ** 2) / (2 * p.nose_seat)  # sphere through the recess rim, nose_seat deep
    c_off = nose_R - p.nose_seat - p.nose_pre                  # sphere centre behind the end face, preloaded
    taper = abs(x_lo_boss + p.arm_w / 2)
    def prism(pts, h):
        return Part.Face(Part.makePolygon([V(x, -r, 0) for x, r in pts + pts[:1]])).extrude(V(0, 0, h))


    r0, r1 = r_v - half, r_v + half
    boss = prism([(p.arm_w / 2, r0), (p.arm_w / 2, r1), (x_lo_boss, r1), (x_lo_boss, r0)], t)
    for ra, rb in ((r0, r0 - taper), (r1, r1 + taper)):       # 45 deg width tapers
        boss = boss.fuse(prism([(-p.arm_w / 2 + 0.01, ra), (x_lo_boss, ra), (-p.arm_w / 2 + 0.01, rb)], t))
    arm = arm.fuse(boss)
    hz = t + 2
    r_face = p.vial_l / 2 + p.tongue_face                # tongue face from the vial centre
    arm = arm.cut(Part.makeBox(x_hi - (x_v - vw / 2), 2 * r_face, hz, V(x_v - vw / 2, -(r_v + r_face), -1)))
    noses = []
    for sg in (1, -1):                                   # outer (+r) and inner end
        a, b = r_v + sg * (r_face - p.tongue_gap), r_v + sg * (r_face + p.tongue_t + p.tongue_back)
        arm = arm.cut(Part.makeBox(x_hi - x_root, abs(b - a), hz, V(x_root, -max(a, b), -1)))
        a, b = r_v + sg * r_face, r_v + sg * (r_face + p.tongue_t)
        tongue = Part.makeBox(x_hi - p.tongue_gap - x_root, abs(b - a), t, V(x_root, -max(a, b), 0))
        rc = r_v + sg * (p.vial_l / 2 + c_off)           # sphere centre
        sph = Part.makeSphere(nose_R, V(x_v, -rc, z_v))
        big = 4 * nose_R
        keep = Part.makeBox(x_hi - p.tongue_gap - x_root, big, t, V(x_root, -(r_v + sg * r_face) - (0 if sg > 0 else big), 0))
        noses.append(sph.common(keep))
        arm = arm.fuse(tongue).fuse(noses[-1])
    arm = arm.removeSplitter()
    nose_h = nose_R - (c_off - (r_face - p.vial_l / 2))        # cap height out of the tongue face
    nose_base = math.sqrt(nose_R ** 2 - (nose_R - nose_h) ** 2)
    travel = nose_h - p.tongue_face                             # tongue deflection to let the vial in
    strain = 3 * p.tongue_t * travel / (2 * p.tongue_a ** 2)
    I_t = t * p.tongue_t ** 3 / 12
    F_pre = 3 * material.E * I_t * p.nose_pre / p.tongue_a ** 3

    # --- finger plate: local frame, M6 on z, fingers along +z at x = +-fin_gap/2, plate on z 0..pl_t.
    # Prints lying on its -y face: the fingers' lower flat is flush with it (axis at y = -pw/2 + fin_d/2).
    pw = p.fin_d + 2 * p.pl_m
    fy = -pw / 2 + p.fin_d / 2
    r_hex = p.fin_d / math.sqrt(3)                          # hexagon: corners along x, flats facing +-y
    fin_sweep = math.hypot(p.fin_gap / 2 + pw / 2, pw / 2)   # plate turned: its farthest corner
    fin = cyl(pw, p.pl_t, -p.fin_gap / 2).fuse(cyl(pw, p.pl_t, p.fin_gap / 2)).fuse(Part.makeBox(p.fin_gap, pw, p.pl_t, V(-p.fin_gap / 2, -pw / 2, 0)))
    for sx in (-1, 1):
        cx = sx * p.fin_gap / 2
        hexf = Part.Face(Part.makePolygon([V(cx + r_hex * math.cos(math.radians(60 * k)), fy + r_hex * math.sin(math.radians(60 * k)), p.pl_t - 1) for k in range(7)]))
        f = hexf.extrude(V(0, 0, p.fin_l + 1))
        def hexw(af, z):                                    # hexagon af across flats, lower flat on the bed face
            return [V(cx + af / math.sqrt(3) * math.cos(math.radians(60 * k)), -pw / 2 + af / 2 + af / math.sqrt(3) * math.sin(math.radians(60 * k)), z) for k in range(6)]
        root = Part.Face(Part.makePolygon(hexw(pw, p.pl_t - 1) + hexw(pw, p.pl_t - 1)[:1])).extrude(V(0, 0, 1)).fuse(
            ruled(hexw(pw, p.pl_t), hexw(p.fin_d, p.pl_t + p.fin_root)))   # similar about a point on the bed face: planar frustum
        tip = cyl(2 * r_hex + 2, p.fin_l - p.fin_ch + 1, cx, fy, p.pl_t - 1).fuse(
            Part.makeCone(r_hex, r_hex - p.fin_ch, p.fin_ch, V(cx, fy, p.pl_t + p.fin_l - p.fin_ch)))   # chamfered tip
        fin = fin.fuse(f.common(tip)).fuse(root)
    r_nut = p.m6_af / math.sqrt(3)
    hexn = Part.Face(Part.makePolygon([V(r_nut * math.cos(math.radians(60 * k + 30)), r_nut * math.sin(math.radians(60 * k + 30)), p.pl_t - p.m6_nut_h) for k in range(7)])).extrude(V(0, 0, p.m6_nut_h + 1))
    fin = fin.cut(cyl(p.m6_hole, 20, 0, 0, -1)).cut(hexn).removeSplitter()

    # --- checks
    for n, s in (('arm', arm), ('fingers', fin)):
        assert s.isValid() and len(s.Solids) == 1, n
    assert p.arm_w / 2 - p.w_hole / 2 >= B.wall                                              # webs beside the holes
    assert not spoke_slot or (p.spk_r0 - p.spk_w / 2 > ro and fin_r - p.w_hole / 2 - (p.spk_r1 + p.spk_w / 2) >= p.spk_web - 1e-9)
    assert p.w_r - fin_r >= 10  # nothing runs into the next
    assert m3r + B.m3_drill / 2 <= ro - B.wall / 2                                           # M3 in the hub wall
    assert p.fin_gap / 2 - pw / math.sqrt(3) - p.m6_af / 2 > 0.5 and p.fin_root < p.fin_l - p.fin_ch   # root taper clear of the nut pocket
    assert p.fin_gap / 2 - p.fin_d / 2 - p.m6_af / 2 > 0.5 and pw / 2 - r_nut >= 1.0   # nut pocket (flats to the fingers) clear of them, wall to the sides
    assert c_off > r_face - p.vial_l / 2, "nose centre behind the tongue face (less than a hemisphere)"
    assert rd > t / 2 - 1.5, "rim contact left and right of the arm's faces"
    assert nose_base <= x_hi - p.tongue_gap - x_v, "nose clear of the tongue's free end"
    assert strain <= material.STRAIN_SNAP, "tongue strain when the vial goes in"
    assert travel <= p.tongue_back - 0.5, "room behind the tongue while the vial goes in"
    assert r_v - half - taper - p.w_r - p.w_hole / 2 >= 20, "boss clear of the weights"
    assert r_v + half <= p.s_r - p.wire_hole / 2 - p.vial_scale_gap + 1e-6, "pocket ends before the wire hole"
    m_w, g = 0.75, 9.81                                   # 2026-12-18: about 750 g, two cylinders
    M = m_w * g * p.w_r / 1000
    print("arm %.0f mm to the scale point (%.0f long), %.0f wide, %.0f thick; hub %.0f for the 61902, M3 at %s deg r %.1f (heads over the outer ring %.1f mm)"
          % (p.s_r, r_end + p.arm_w / 2 + ro, p.arm_w, t, 2 * ro, '/'.join('%d' % a for a in p.m3_a), m3r, p.brg_od / 2 - m3r + B.m3_head / 2))
    print("bleeder spoke slot %.1f wide r %.0f to %.0f; finger plate M6 hole at r %.1f (plate sweeps to r %.1f); weights hole %.1f at r %.0f; wire hole %.1f and knife edge at r %.0f"
          % (p.spk_w, p.spk_r0, p.spk_r1, fin_r, fin_r + fin_sweep, p.w_hole, p.w_r, p.wire_hole, p.s_r))
    print("0.75 kg at r %.0f: M about %.2f Nm, scale at r %.0f reads about %.0f g plus the arm's own share" % (p.w_r, M, p.s_r, M / (p.s_r / 1000) / g * 1000))
    print("vial at r %.1f (pocket r %.1f to %.1f), axis x %.2f; arm %.1f wide there (widened away from the knife, 45 deg tapers), r %.1f to %.1f; vial stands out %.2f on each face"
          % (r_v, r_v - r_face, r_v + r_face, x_v, p.arm_w / 2 - x_lo_boss, r_v - half, r_v + half, (p.vial_w - t) / 2))
    print("tongues %.1f x %.1f, %.0f to the nose; nose R %.1f, cap %.2f high, %.1f across (cut to the arm's %.0f); in: %.2f mm deflection, strain %.1f %%, %.1f N; seated %.2f N"
          % (p.tongue_t, t, p.tongue_a, nose_R, nose_h, 2 * nose_base, t, travel, strain * 100, 3 * material.E * I_t * travel / p.tongue_a ** 3, F_pre))
    print("finger plate: hexagonal fingers %.0f across flats at %.1f mm (clear %.1f between corners, %.1f at the root), %.0f long, %.0f from %.0f across at the root, plate %.0f thick, M6 nut pocket %.1f deep on the finger side; prints lying, plate %.0f x %.0f on the bed"
          % (p.fin_d, p.fin_gap, p.fin_gap - 2 * r_hex, p.fin_gap - 2 * pw / math.sqrt(3), p.fin_l, p.fin_root, pw, p.pl_t, p.m6_nut_h, p.fin_gap + pw, p.pl_t))

    _y0 = -pw / 2   # bed face: plate and both fingers' lower flats
    _bed = [f for f in fin.Faces if abs(f.BoundBox.YMax - _y0) < 1e-6 and abs(f.BoundBox.YMin - _y0) < 1e-6]
    assert len(_bed) == 1 and fin.optimalBoundingBox().YMin > _y0 - 1e-6, "fingers flush with the plate's bed face"
    return dict(locals())


if __name__ == '__main__':
    S = build()
    arm, fin = S['arm'], S['fin']
    doc = App.newDocument('PendulumArm')
    for n, s, f in (('Arm', arm, 'pendulum-arm'), ('Fingers', fin, 'pendulum-arm-fingers')):
        o = doc.addObject('Part::Feature', n); o.Shape = s
        s.exportStep(os.path.join(here, f + '.step'))
        bb = s.BoundBox
        print("%-8s %.1f x %.1f x %.1f mm, %.1f cm3" % (n, bb.XLength, bb.YLength, bb.ZLength, s.Volume / 1000))
    doc.recompute(); doc.saveAs(os.path.join(here, 'pendulum-arm.FCStd'))
