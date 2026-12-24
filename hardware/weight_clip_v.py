# -*- coding: utf-8 -*-
"""
V clip for the calibration weights at the drum edge (builder 2026-12-21): hangs from the thin
calibration string (docs/04-hardware.md §20) and carries the 200 g OR the 1000 g weight by its
neck. Printed LYING on the side, one face of the frame plate on the bed, no support (builder
2026-12-22: standing it broke too easily along the layers; lying, the arms bend within the layers).
The jaws are trimmed to the frame plate depth so nothing sticks out past the bed face.

V (builder 2026-12-21, second draft): flatter than 45 degrees (v_deg), legs thin (post_w) so they
spring, only the gable at the apex thick (apex_t) and stiff; posts short (post_h_max).

SHAPE (front view, xz plane, frame plate 8 mm deep in y):

                 ___ hole for the string
                /   \
               / /\  \        V: the roof of weight_clip_cable.py, rising at 45 degrees
              / /  \  \          to a short flat with a vertical hole
             | |    | |       posts: just outside the 1000 g head
             | |____| |
    jaw ==== |_|    |_| ==== jaw   (on the bed: a short web from each post inwards to a C jaw)

JAWS: two C arcs lying on the bed, one at each side of the neck, gaps front and back (the
weight goes in from +y or -y, the jaws snap over the neck). Inner radius = 1000 g neck + play;
at rest (as printed) each jaw sits d = (33 - 21) / 2 = 6 mm inwards, so its middle touches the
200 g neck. For the 1000 g the frame springs each jaw out by d and the whole arc bears on the
neck. Inner edge a nose (tip 1 mm high, 45 degree flanks) for the round neck groove of the 200 g.
The weight's head rests on the jaws and webs.

LOAD: string pulls the roof up, the weight pulls the jaws down; the V and the outward posts
draw the jaws together under load (builder 2026-12-21), so the frame can be slender and spring.

All values eyeballed unless marked measured (builder 2026-12-21: "eyeball if in doubt").
Weights as weight_clip_cable.py: 1000 g neck 33, head 45, neck centre to head top 15 (collar
mid 4 + head_h 11); 200 g neck 21 (groove, semicircle of r 4 ASSUMED), head 27, neck centre to
top 8 (builder's calipers 2026-11-24/26).

Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/weight_clip_v.py
Produces hardware/weight-clip-v.FCStd, .step (print orientation: lying, frame face on the bed z = 0).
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

PARAMS = [
    # Weights (weight_clip_cable.py)
    ('neck1_d',  33.0, '1000 g neck, measured 2026-11-24'),
    ('head1_d',  45.0, '1000 g head, measured 2026-11-24'),
    ('head1_top', 15.0, '1000 g neck centre to head top (collar mid 4 + head_h 11, weight_clip_cable.py)'),
    ('head1_round', 11.0, '1000 g head top edge rounding, "completely rounded", radius ASSUMED = head_h (weight_clip_cable.py)'),
    ('head1_h',  11.0, '1000 g head height above its collar (weight_clip_cable.py head_h)'),
    ('neck2_d',  21.0, '200 g neck (groove bottom), measured 2026-11-26'),
    ('neck2_len', 8.0, '200 g groove length, measured "about 8"; semicircle ASSUMED'),
    ('head2_d',  27.0, '200 g head, measured 2026-11-26'),
    ('head2_top', 8.0, '200 g neck centre to head top, measured 2026-11-26'),
    ('fit',       0.6, 'Play at the neck, total (as the clips before)'),
    ('grip',      2.5, 'Preload on the 200 g neck per jaw: at rest the jaws sit this much inside the neck (builder 2026-12-23: the 200 g sat slack, 5 mm tighter in all) [est]'),
    # Jaws [est]
    ('jaw_h',     5.0, 'Jaw height on the bed [est]; nose in the middle'),
    ('jaw_t',     4.0, 'Jaw radial thickness at the nose [est]'),
    ('nose_a',    0.5, 'Nose tip half height (vertical part) [est]'),
    ('jaw_span', 25.0, 'Jaw arc half angle about its side, deg [est]: larger grips better, opens worse'),
    # Frame [est]
    ('frame_t',  14.0, 'Frame plate depth (y) = print height lying [est]; 12 before; jaws trimmed to it (builder 2026-12-22)'),
    ('post_w',    2.2, 'Post and V leg width in the frame plane [est]: thinner springs easier (3.0 before, builder 2026-12-22: more flex)'),
    ('head_clear', 9.0, 'Head to post, per side [est]; 1.5, then 6 before, builder 2026-12-22: larger, more flex'),
    ('post_h_min', 22.0, 'Vertical part of the posts at least this high (builder 2026-12-22: higher again, more flex; was about 12) [est]'),
    ('top_clear', 2.5, 'Heads to the V underside [est]'),
    ('post_in',  10.0, 'Posts lean in: foot this much further in per side than at the bend (builder 2026-12-22: bottom 10 mm narrower, the 200 g slipped through; webs half as long; 2026-12-23 another 10 mm, less wide) [est]'),
    ('post_h_max', 22.0, 'Vertical part of the posts at most this high (builder 2026-12-21: half or less, then not so wide: 14 gives 48 mm instead of 61; 22 since 2026-12-22 for longer, softer arms, with post_h_min); the posts move out until the V clears the heads'),
    ('v_deg',    35.0, 'V underside against the horizontal, deg (builder 2026-12-21: flatter than 45; 55 deg overhang in print) [est]'),
    ('apex_t',    5.0, 'Gable thickness at the apex, string hole to top (builder 2026-12-21: only the gable thick, the legs thin; 9 before, builder 2026-12-22: less clunky) [est]'),
    ('apex_w',    9.0, 'Gable width [est]; 14 before 2026-12-22'),
    ('hole_d',    2.5, 'String hole [est]; string 1.40 mm (calibration book 2026-12-21)'),
    ('round_out', 3.0, 'Rounding of outer frame corners [est]'),
    ('round_in',  2.0, 'Rounding of inner frame corners [est]'),
    ('bend_r',   12.0, 'Inner radius of the bends post to V (outer = bend_r + post_w), builder 2026-12-21: rounder; 8, then 9 before; 12 since 2026-12-22 [est]'),
    ('rho',       material.RHO, 'Print material density g/cm3, material.py'),
]
P = {n: v for n, v, _ in PARAMS}


def derive():
    P['r1'] = (P['neck1_d'] + P['fit']) / 2          # jaw inner radius (1000 g neck)
    P['r2'] = (P['neck2_d'] + P['fit']) / 2          # 200 g neck with play
    P['d'] = P['r1'] - P['r2'] + P['grip']           # jaw offset inwards at rest (preload on the 200 g neck)
    P['r_o'] = P['r1'] + P['jaw_t']
    P['zc'] = P['jaw_h'] / 2                         # neck centre height
    # posts: outside the 200 g head at rest and outside the 1000 g head when sprung out by d
    P['x_pi'] = max(P['head2_d'] / 2 + P['head_clear'], P['head1_d'] / 2 + P['head_clear'] - P['d'])
    tv = math.tan(math.radians(P['v_deg']))
    # V underside low enough for short posts: move the posts out until it clears both heads.
    # With the 1000 g each half springs out by d at the post and hardly at the stiff apex:
    # shift(x) = d x / x_pi in between (eyeballed).
    while True:
        need = 0.0
        for k in range(0, 101):
            x = P['x_pi'] * k / 100
            r1 = x + P['d'] * x / P['x_pi']
            h = max(head1(r1), head2(x)) + P['top_clear'] - (P['x_pi'] - x) * tv
            need = max(need, h)
        if need <= P['post_h_max'] or P['x_pi'] > 60: break
        P['x_pi'] += 0.5
    P['z_v_need'] = need
    P['x_po'] = P['x_pi'] + P['post_w']
    P['x_web'] = -P['d'] + P['r_o'] - 1.0            # web starts inside the jaw, behind its nose
    P['z_v'] = max(P['z_v_need'], P['jaw_h'] + 2.0, P['post_h_min'])          # V underside starts at the post inside
    tv = math.tan(math.radians(P['v_deg']))
    P['z_vi_top'] = P['z_v'] + P['x_pi'] * tv        # inner V apex
    # outer line: post_w (perpendicular) above the underside, legs of even width up to the
    # gable, a block apex_w wide and apex_t thick over the inner apex
    off = P['post_w'] / math.cos(math.radians(P['v_deg']))
    P['z_vo'] = P['z_v'] - P['post_w'] * tv + off
    P['z_g'] = P['z_vi_top'] - P['apex_w'] / 2 * tv + off      # outer leg line at the gable side
    P['z_top'] = max(P['z_vi_top'] + P['apex_t'], P['z_vi_top'] + off)


def head1(r):
    """Height of the 1000 g head above the bed at radius r (rounded top edge), 0 outside."""
    R, rr, top = P['head1_d'] / 2, P['head1_round'], P['zc'] + P['head1_top']
    if r > R: return 0.0
    if r <= R - rr: return top
    return top - rr + math.sqrt(max(rr * rr - (r - (R - rr)) ** 2, 0.0))


def head2(r):
    """Height of the 200 g head (flat top to the edge, conservative), 0 outside."""
    return P['zc'] + P['head2_top'] if r <= P['head2_d'] / 2 else 0.0


def fillet_pts(pts, radii, n=10):
    out = []
    for i, p1 in enumerate(pts):
        r = radii.get(i)
        if not r:
            out.append(p1); continue
        p0, p2 = pts[i - 1], pts[(i + 1) % len(pts)]
        a = (p0[0] - p1[0], p0[1] - p1[1]); b = (p2[0] - p1[0], p2[1] - p1[1])
        la, lb = math.hypot(*a), math.hypot(*b)
        a = (a[0] / la, a[1] / la); b = (b[0] / lb, b[1] / lb)
        ang = math.acos(max(-1.0, min(1.0, a[0] * b[0] + a[1] * b[1])))
        t = r / math.tan(ang / 2)
        bis = (a[0] + b[0], a[1] + b[1]); lbis = math.hypot(*bis); bis = (bis[0] / lbis, bis[1] / lbis)
        c = (p1[0] + bis[0] * r / math.sin(ang / 2), p1[1] + bis[1] * r / math.sin(ang / 2))
        s, e = (p1[0] + a[0] * t, p1[1] + a[1] * t), (p1[0] + b[0] * t, p1[1] + b[1] * t)
        a0, a1 = math.atan2(s[1] - c[1], s[0] - c[0]), math.atan2(e[1] - c[1], e[0] - c[0])
        da = a1 - a0
        while da > math.pi: da -= 2 * math.pi
        while da < -math.pi: da += 2 * math.pi
        out += [(c[0] + r * math.cos(a0 + da * k / n), c[1] + r * math.sin(a0 + da * k / n)) for k in range(n + 1)]
    return out


def face_xz(pts):
    return Part.Face(Part.makePolygon([V(x, 0, z) for x, z in pts] + [V(pts[0][0], 0, pts[0][1])]))


def frame():
    """Frame plate: one outline, open at the bottom between the webs."""
    xw, xi, xo = P['x_web'], P['x_pi'], P['x_po']
    hj, zv, zvo, zt, rf, zg = P['jaw_h'], P['z_v'], P['z_vo'], P['z_top'], P['apex_w'] / 2, P['z_g']
    zi = P['z_vi_top']
    # posts lean in by post_in at the foot; outer line parallel, post_w measured perpendicular
    sl = P['post_in'] / zv                               # dx/dz of the post lines
    xo = xi + P['post_w'] * math.sqrt(1 + sl * sl)
    tv = math.tan(math.radians(P['v_deg'])); xo0 = P['x_po']
    zvo = (zvo + (xo0 - xo + P['post_in']) * tv) / (1 + sl * tv)   # outer post line meets the outer V line
    xo_t = xo - P['post_in'] + sl * zvo
    xi_h = xi - P['post_in'] + sl * hj
    pts = [(xw, 0), (xo - P['post_in'], 0), (xo_t, zvo), (rf, zg), (rf, zt), (-rf, zt), (-rf, zg), (-xo_t, zvo), (-xo + P['post_in'], 0), (-xw, 0),
           (-xw, hj), (-xi_h, hj), (-xi, zv), (0, zi), (xi, zv), (xi_h, hj), (xw, hj)]
    ro, ri = P['round_out'], P['round_in']
    bi, bo = P['bend_r'], P['bend_r'] + P['post_w']
    pts = fillet_pts(pts, {2: bo, 3: ri, 4: ro, 5: ro, 6: ri, 7: bo, 11: ri, 12: bi, 14: bi, 15: ri})
    s = face_xz(pts).extrude(V(0, P['frame_t'], 0))
    s.translate(V(0, -P['frame_t'] / 2, 0))
    return s


def jaw(side):
    """C jaw: nose profile revolved about its own centre (x = -side*d), cut to +-jaw_span
    about the side direction."""
    r1, ro, hj, zc, na = P['r1'], P['r_o'], P['jaw_h'], P['zc'], P['nose_a']
    fl = zc - na                                         # 45 degree flank run
    prof = [(r1, zc - na), (r1, zc + na), (r1 + fl, hj), (ro, hj), (ro, 0), (r1 + fl, 0)]
    ring = face_xz(prof).revolve(V(0, 0, 0), V(0, 0, 1), 360)
    a = math.radians(P['jaw_span']); L = 2 * ro
    wedge = Part.Face(Part.makePolygon([V(0, 0, -1), V(L * math.cos(a), L * math.sin(a), -1),
                                        V(L, 0, -1), V(L * math.cos(a), -L * math.sin(a), -1), V(0, 0, -1)])).extrude(V(0, 0, hj + 2))
    slab = Part.makeBox(2 * L, P['frame_t'], hj + 2, V(-L, -P['frame_t'] / 2, -1))
    j = ring.common(wedge).common(slab)                  # nothing past the frame faces (print bed lying)
    if side < 0: j.rotate(V(0, 0, 0), V(0, 0, 1), 180)
    j.translate(V(-side * P['d'], 0, 0))
    return j


def build(doc):
    shape = frame().fuse(jaw(+1)).fuse(jaw(-1))
    shape = shape.cut(Part.makeCylinder(P['hole_d'] / 2, P['z_top'] + 10, V(0, 0, P['z_vi_top'] - 5)))
    shape = shape.removeSplitter()
    o = doc.addObject('Part::Feature', 'WeightClipV'); o.Shape = shape
    return o


def check(s):
    ok = True
    def bad(m):
        nonlocal ok; ok = False; print('ERROR ' + m)
    inside = lambda x, y, z: s.isInside(V(x, y, z), 1e-6, True)
    zc = P['zc']
    # 200 g neck at rest: both jaws reach grip into it (preload), never further
    r2g = P['r2'] - P['grip']
    for side in (1, -1):
        if not inside(side * (r2g + 0.3), 0, zc): bad('jaw nose missing at the 200 g neck')
    for ang in range(0, 360, 5):
        for rr in (r2g - 0.05, r2g * 0.6):
            if inside(rr * math.cos(math.radians(ang)), rr * math.sin(math.radians(ang)), zc): bad('200 g neck cut at %d deg' % ang)
    # heads: 200 g at rest, 1000 g with each half sprung out by d (checked on the rest shape
    # shifted inwards by d per side)
    # head surfaces (rest shape; 1000 g shifted back by the spring-out model of derive())
    for name, R, hf, sprung in (('200 g', P['head2_d'] / 2, head2, False), ('1000 g', P['head1_d'] / 2, head1, True)):
        for k in range(0, 46):
            r = R * k / 45
            z = hf(r) - 0.2
            if z <= P['jaw_h']: continue
            x = r / (1 + P['d'] / P['x_pi']) if sprung else r
            if r >= R - 0.01 and sprung: x = r - P['d']
            for y in (-3.5, 0.0, 3.5):
                for sd in (1, -1):
                    if inside(sd * x, y, z): bad('%s head hits the frame at r=%.1f z=%.1f' % (name, r, z))
    if not inside(P['hole_d'], 0, P['z_top'] - 1): bad('roof missing')
    if inside(0, 0, P['z_top'] - 1): bad('string hole missing')
    return ok


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    derive()
    doc = App.newDocument('weight-clip-v')
    sh = doc.addObject('Spreadsheet::Sheet', 'Parameter')
    for r, (n, v, note) in enumerate(PARAMS, start=1):
        sh.set('A%d' % r, n); sh.set('B%d' % r, str(v)); sh.set('C%d' % r, note)
    obj = build(doc)
    ok = check(obj.Shape)                                # in design coordinates
    s = obj.Shape.copy()
    s.rotate(V(0, 0, 0), V(1, 0, 0), 90)                 # lying: frame face y = -t/2 onto the bed
    s.translate(V(0, 0, -s.BoundBox.ZMin))
    obj.Shape = s
    doc.recompute()
    doc.saveAs(os.path.join(here, 'weight-clip-v.FCStd'))
    Part.export([obj], os.path.join(here, 'weight-clip-v.step'))
    s = obj.Shape; bb = s.optimalBoundingBox()
    print('Outer size  %.1f x %.1f x %.1f mm' % (bb.XLength, bb.YLength, bb.ZLength))
    print('Volume      %.1f cm3, solid %s %.1f g' % (s.Volume / 1000, material.NAME, s.Volume / 1000 * P['rho']))
    print('Valid       %s, solids %d' % (s.isValid(), len(s.Solids)))
    print('Plausible   %s' % ok)
    # Snap travel per jaw: tip half gap at rest vs neck radius
    a = math.radians(P['jaw_span'])
    tip = -P['d'] + P['r1'] * math.cos(a)
    L = P['z_v'] + P['x_pi'] / math.cos(math.radians(P['v_deg']))   # springing length: post plus V leg (the apex is stiff)
    for name, rn, extra in (('200 g', P['neck2_d'] / 2, 0.0), ('1000 g', P['neck1_d'] / 2, 0.0)):
        sp = max(0.0, rn - tip)
        print('Snap %-6s each jaw opens %.1f mm going in; strain approx. %.1f %% (cantilever %.0f mm, %.1f mm thick)'
              % (name, sp, 300 * P['post_w'] * sp / (2 * L * L), L, P['post_w']))
    print('Rest        jaws %.1f mm inwards (200 g: %.1f mm preload per jaw); 1000 g holds with each jaw %.1f mm out' % (P['d'], P['grip'], P['d']))
    print('Posts       inside at x %.1f, vertical part %.1f mm (limit %.1f)' % (P['x_pi'], P['z_v'], P['post_h_max']))
    print('Heights     neck centre z %.1f, V underside from z %.1f, apex inside %.1f, top %.1f' % (P['zc'], P['z_v'], P['z_vi_top'], P['z_top']))


if __name__ == '__main__':
    main()
