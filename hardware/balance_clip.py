# -*- coding: utf-8 -*-
"""
Balance clip, one version per rim (builder 2026-12-19; 2026-12-24: one per rim, the first fitted the Fratelli but
not the MD25 nor the wide 30 mm rim). DRAFT: values marked [est] are placeholders.

    Saddle   sits on the rim's inner face (spoke side) between two spokes, opposite the valve. Cross-section a U
             over the rim: the bridge on the rim bed, two long thin legs down the rim's flanks, angled inwards,
             so they spring open on the rim and grip it with a little preload. Along the rim curved to the rim's
             bed radius (the largest of its range): it bears in the middle, under the screw head.
    Slits    one at each end, open at the end, along the rim: the nipple shanks pass through them as the clip is
             pushed onto the rim and clamp it. The slit length takes the rim's nipple pitch over its bed range.
    Boss     in the middle: an M5 button head screw (ISO 7380) from the rim side, its head flush in a flat
             counterbore in the bridge's underside and so on the rim (builder 2026-12-24: button head with a flat
             counterbore, no countersunk head), the thread standing inwards for the weights (body washers) and a
             nut. Outside a cone 13 mm at the root (M12 washer bore) to 9 mm (M8), inside a printed M5 thread. The
             weights' centrifugal force goes through the screw head straight into the rim; the clip only locates.

Rims: the rims of vmrr.de /admin/parts (api/parts, 2026-12-24) with their spoke counts from the wheels there;
outer width and height from the rim makers' or dealers' data (source in RIMS), bed radius from the bead seat,
the height and an estimated hook height.

PRINT  standing on one end (builder 2026-12-19: on its side), the boss's axis horizontal, hence the cone. PETG.

Frame: x along the rim (tangent at the clip's middle), y along the axle, z radially inwards (towards the hub),
z = 0 the rim bed under the clip's middle; the legs reach to z < 0.
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/balance_clip.py
Produces hardware/balance-clip.FCStd (all versions) and balance-clip-<rim>.step per rim
"""
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import FreeCAD as App
import Part
from FreeCAD import Vector as V

here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
from printed_thread import internal_thread

# rim: bead seat, spoke counts, outer width at the legs (a range: they spring open over it), height (spoke face to
# the top of the flank); None = take the bed range and leg length from 'bed_r' / 'leg_l'; tip_grip overrides P's
RIMS = {
    # first clip, fits (builder 2026-12-24); 18 mm inside [vmrr.de parts], outer width and holes not found: kept as
    # the first clip had them, for 32 and 36 spokes, 19 to 25 mm
    'fratelli-fx18xcr': dict(name='Fratelli FX18XCR', bsd=406, spokes=(36, 32), w=(19.0, 25.0), h=None, bed_r=(186.0, 196.0), leg_l=17.0, tip_grip=0.5),
    # 32 spokes [vmrr.de wheels: SA 90, black hub]; 25 inside, 30 outside, 19 high [meinhartje.com, Alexrims MD25 29"
    # article MD25 29" 32H; the same extrusion assumed for 406]
    'alexrims-md25': dict(name='Alexrims MD25', bsd=406, spokes=(32,), w=(30.0, 30.0), h=19.0),
    # 36 spokes [vmrr.de wheels: SA 90/36]; 21 inside, 26 outside, 22 deep [spacycles.co.uk, Kinlin TL-21]
    'kinlin-tl21-406': dict(name='Kinlin TL-21', bsd=406, spokes=(36,), w=(26.0, 26.0), h=22.0),
    # 32 spokes [vmrr.de wheels: drive hub 32]; profile as above
    'kinlin-tl21-584': dict(name='Kinlin TL-21 584', bsd=584, spokes=(32,), w=(26.0, 26.0), h=22.0),
    # 32 spokes [vmrr.de wheels: drive hub 32]; 20 inside, 23.5 (some dealers 24) outside, 18 high, ERD 606
    # [steedcycles.com, starbike.com, incycle.com, DT Swiss XR 331 29"]
    'dt-swiss-xr331': dict(name='DT Swiss XR 331', bsd=622, spokes=(32,), w=(23.5, 24.0), h=18.0),
}

P = dict(
    hook_h=6.0,                    # [est] bead seat above the rim's spoke face less its height: bed r = bsd/2 + hook_h - h
    bed_tol=2.0,                   # [est] bed radius +- this (estimate, rims differ)
    tire_clr=2.0,                  # [est] leg tips this far short of the top of the flank (tire)
    leg_max=17.0,                  # builder 2026-12-22: 17 (12 before)
    nip_d=3.9,                     # [est] TBD measure: nipple shank diameter where it leaves the rim bed
    slit_grip=0.2,                 # [est] slit this much under the shank: it clamps
    slit_lead=0.8,                 # [est] lead-in chamfer at the slit's open end, per side
    slit_tine=2.0,                 # [est] material beyond the far nipple's edge
    t_b=2.0,                       # [est] bridge thickness
    t_leg=0.8,                     # [est] leg thickness: two perimeters
    root_clr=0.5,                  # [est] legs' root this much wider than the widest rim
    tip_grip=1.0,                  # [est] legs' tips this much narrower than the narrowest rim: preload (builder 2026-12-24: keep some)
    r_in=5.0,                      # [est] TBD measure: inner corner radius, not over the rims' corner radius (the bridge must bear on the bed)
    m5_d=5.0, m5_pitch=0.8,        # [spec] M5 coarse (ISO 261)
    thread_clr=0.2,                # [est] as spring_fork.py
    m5_dk=9.5, m5_k=2.75,          # [spec] ISO 7380 M5 button head: diameter, height
    cb_clr=0.5,                    # [est] flat counterbore over the head's diameter
    boss_d0=13.0, boss_d1=9.0,     # builder 2026-12-19: root as an M12 washer's bore, top as M8
    boss_h=4.5,                    # [est] boss above the bridge ("a few mm")
    strain_max=0.03,               # [est] leg root strain on the widest rim, PETG once-on clip
)
p = type('P', (), P)
Y, Z = V(0, 1, 0), V(0, 0, 1)


def build(rim):
    """the clip for one rim; returns (body, lines to print)"""
    q = RIMS[rim]
    if q['h'] is None:
        bed, leg_l = q['bed_r'], q['leg_l']
    else:
        b = q['bsd'] / 2 + p.hook_h - q['h']
        bed, leg_l = (b - p.bed_tol, b + p.bed_tol), min(p.leg_max, q['h'] - p.tire_clr)
    w_lo, w_hi = q['w']
    # nipple centres from the clip's middle (half the chord between neighbours) over the bed range and spoke counts
    half = [r * math.sin(math.pi / n) for r in bed for n in q['spokes']]
    w_s = p.nip_d - p.slit_grip
    x_a = min(half)                                   # slit's closed end: centre of its round bottom
    x_b = max(half) + p.nip_d / 2 + p.slit_tine       # clip's end
    R = max(bed)                                      # the clip's curvature: never tighter than the bed, so it bears in the middle

    # --- cross-section in the plane x = 0, revolved about the hub axis (parallel to y through z = R)
    g_root = w_hi + p.root_clr
    g_tip = w_lo - q.get('tip_grip', p.tip_grip)
    yb = g_root / 2 + p.t_leg                         # leg's outer face at the bed level
    yo = yb + (yb - g_tip / 2 - p.t_leg) / leg_l * p.t_b   # leg's outer face carried up to the bridge top: no side face
    pts = [V(0, -yo, p.t_b), V(0, yo, p.t_b)]
    for s, rev in ((1, False), (-1, True)):
        yr, yt = s * g_root / 2, s * g_tip / 2
        seq = [V(0, yt + s * p.t_leg, -leg_l), V(0, yt, -leg_l), V(0, yr, 0)]   # straight to the tip (builder 2026-12-19: no flare)
        pts += seq[::-1] if rev else seq
    pts.append(pts[0])
    blank = Part.Face(Part.makePolygon(pts)).extrude(V(10, 0, 0)).translated(V(-5, 0, 0))

    def along_x(y, z):
        return [e for e in blank.Edges if abs(e.Vertexes[0].Point.x - e.Vertexes[1].Point.x) > 1
                and abs(e.Vertexes[0].Point.y - y) < 1e-6 and abs(e.Vertexes[0].Point.z - z) < 1e-6]

    blank = blank.makeFillet(p.r_in, along_x(g_root / 2, 0) + along_x(-g_root / 2, 0))
    blank = blank.makeFillet(p.r_in + p.t_leg, along_x(yo, p.t_b) + along_x(-yo, p.t_b))
    face = Part.Face(blank.slice(V(1, 0, 0), 0)[0])
    th = math.degrees(math.asin((x_b + 2) / R))      # a little beyond the ends, trimmed flat below: it stands on one
    body = face.revolve(V(0, 0, R), Y, 2 * th)
    body.rotate(V(0, 0, R), Y, -th)
    body = body.common(Part.makeBox(2 * x_b, 4 * yo, 60, V(-x_b, -2 * yo, -30)))

    # --- slits at both ends, through the bridge only
    for s in (1, -1):
        xs0 = s * x_a
        cut = Part.makeCylinder(w_s / 2, 20, V(xs0, 0, -5), Z)
        cut = cut.fuse(Part.makeBox(x_b - x_a + 1, w_s, 20, V(min(xs0, s * (x_b + 1)), -w_s / 2, -5)))
        lead = Part.Face(Part.makePolygon([V(s * (x_b - p.slit_lead - 0.01), -w_s / 2, -5), V(s * (x_b + 0.01), -w_s / 2 - p.slit_lead, -5),
                                           V(s * (x_b + 0.01), w_s / 2 + p.slit_lead, -5), V(s * (x_b - p.slit_lead - 0.01), w_s / 2, -5),
                                           V(s * (x_b - p.slit_lead - 0.01), -w_s / 2, -5)])).extrude(V(0, 0, 20))
        body = body.cut(cut.fuse(lead))
        assert x_b - x_a > 0 and abs(xs0) + w_s / 2 < x_b

    # --- boss: cone on the bridge, flat counterbore for the button head from the rim side, printed M5
    zt = p.t_b + p.boss_h
    body = body.fuse(Part.makeCone(p.boss_d0 / 2, p.boss_d1 / 2, p.boss_h + 0.5, V(0, 0, p.t_b - 0.5), Z))
    d_cb = p.m5_dk + p.cb_clr
    body = body.cut(Part.makeCylinder(d_cb / 2, p.m5_k + 1, V(0, 0, -1), Z))          # head flush with the underside
    body = body.cut(internal_thread(p.m5_d, p.m5_pitch, zt - p.m5_k + 0.02, p.thread_clr).translated(V(0, 0, p.m5_k - 0.01)))
    body = body.removeSplitter()

    # --- checks
    def sag(r):
        return r - math.sqrt(r ** 2 - x_b ** 2)

    r_boss_cb = p.boss_d0 / 2 - (p.boss_d0 - p.boss_d1) / 2 * max(0.0, p.m5_k - p.t_b) / p.boss_h
    assert body.isValid() and len(body.Solids) == 1, rim
    assert w_s / 2 < g_root / 2 - p.r_in, "slit inside the bridge"
    assert r_boss_cb - d_cb / 2 >= 1.0, "boss wall round the counterbore"
    assert d_cb / 2 < g_root / 2, "counterbore inside the bridge"
    d_wide = (w_hi - g_tip) / 2                      # tip deflection on the widest rim
    strain = 1.5 * p.t_leg * d_wide / leg_l ** 2     # cantilever, end load: eps = 3 t d / (2 L^2)
    assert strain <= p.strain_max, "leg strain %.3f" % strain
    turns = (zt - p.m5_k) / p.m5_pitch
    bb = body.optimalBoundingBox()
    out = ["%s (%d, %s spokes): bed r %.0f to %.0f; nipples at %.1f to %.1f mm from the middle, slit %.1f wide from %.1f to the end at %.1f; curved to r %.0f, ends %.2f off the r %.0f bed"
           % (q['name'], q['bsd'], '/'.join(str(n) for n in q['spokes']), bed[0], bed[1], min(half), max(half), w_s, x_a, x_b, R, sag(bed[0]) - sag(R), bed[0]),
           "  legs %.0f long, %.1f thick: root %.1f apart, tips %.1f on a %.1f to %.1f rim: tips open %.2f to %.2f each, root strain %.1f %%"
           % (leg_l, p.t_leg, g_root, g_tip, w_lo, w_hi, (w_lo - g_tip) / 2, d_wide, 100 * strain),
           "  counterbore %.1f x %.2f for the ISO 7380 head, printed M5 %.1f long (%.1f turns); %.1f x %.1f x %.1f mm, %.2f cm3, about %.1f g PETG"
           % (d_cb, p.m5_k, zt - p.m5_k, turns, bb.XLength, bb.YLength, bb.ZLength, body.Volume / 1000, body.Volume / 1000 * 1.27)]
    return body, out


if __name__ == '__main__':
    doc = App.newDocument('BalanceClip')
    for k in RIMS:
        body, out = build(k)
        print('\n'.join(out))
        o = doc.addObject('Part::Feature', 'Clip_' + k.replace('-', '_')); o.Shape = body
        body.exportStep(os.path.join(here, 'balance-clip-%s.step' % k))
    doc.recompute(); doc.saveAs(os.path.join(here, 'balance-clip.FCStd'))
