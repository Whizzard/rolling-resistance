# -*- coding: utf-8 -*-
"""
Balance clip for 406, 584 and 622 rims, 32 or 36 spokes (builder 2026-12-19). DRAFT: values marked [est] are placeholders.

    Saddle   sits on the rim's inner face (spoke side) between two spokes, opposite the valve. Cross-section a U
             over the rim: the bridge on the rim bed, two long thin legs down the rim's flanks, angled inwards,
             so they spring open and grip slim and somewhat wider rims (30 mm rims need their own version).
             Along the rim curved to the widest 622 bed (builder 2026-12-19): on every bed it bears in the middle,
             under the screw head; on the tighter 584 and 406 beds its ends stand off a little.
    Slits    one at each end, open at the end, along the rim: the nipple shanks pass through them as the clip is
             pushed onto the rim and clamp it. The slit length takes the nipple pitch of 36 and 32 spokes on all three
             rim sizes.
    Boss     in the middle: an M5 countersunk screw from the rim side, the head flush in the bridge's underside and
             so on the rim, the thread standing inwards for the weights (body washers) and a nut. Outside a cone
             13 mm at the root (M12 washer bore) to 9 mm (M8), inside a printed M5 thread. The weights' centrifugal
             force goes through the screw head straight into the rim; the clip only locates.

PRINT  standing on one end (builder 2026-12-19: on its side), the boss's axis horizontal, hence the cone. PETG.

Frame: x along the rim (tangent at the clip's middle), y along the axle, z radially inwards (towards the hub),
z = 0 the rim bed under the clip's middle; the legs reach to z < 0.
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/balance_clip.py
Produces hardware/balance-clip.FCStd, balance-clip.step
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

P = dict(
    bed_r={406: (186.0, 196.0),    # [est] TBD measure: radius of the rim bed per rim size (range covered by the slits)
           584: (275.0, 290.0),
           622: (293.0, 305.0)},
    spokes=(36, 32),               # builder 2026-12-19
    rim_w=(19.0, 25.0),            # [est] TBD measure: rim width at the legs' contact, slim and wider rim
    nip_d=3.9,                     # [est] TBD measure: nipple shank diameter where it leaves the rim bed
    slit_grip=0.2,                 # [est] slit this much under the shank: it clamps
    slit_lead=0.8,                 # [est] lead-in chamfer at the slit's open end, per side
    slit_tine=2.0,                 # [est] material beyond the 32-spoke nipple's far edge
    t_b=2.0,                       # [est] bridge thickness
    t_leg=0.8,                     # [est] leg thickness: two perimeters (1.0 bent 3.4 % on the wider rim)
    leg_l=17.0,                    # [est] TBD: leg length up the rim flank, short of the tire (12 before; builder 2026-12-22: 5 mm higher)
    root_clr=0.5,                  # [est] legs' root this much wider than the wider rim
    tip_grip=0.5,                  # [est] legs' tips this much narrower than the slim rim
    r_in=5.0,                      # [est] TBD measure: inner corner radius, not over the rims' corner radius (the bridge must bear on the bed); 3 before, builder 2026-12-22: less boxy
    m5_d=5.0, m5_pitch=0.8,        # [spec] M5 coarse (ISO 261)
    thread_clr=0.2,                # [est] as spring_fork.py
    m5_dk=10.0, m5_k=2.8,          # [spec] DIN 7991 M5 countersunk head: diameter, height (90 deg)
    sink_clr=0.3,                  # [est] countersink over the head's diameter: the head sits flush
    boss_d0=13.0, boss_d1=9.0,     # builder 2026-12-19: root as an M12 washer's bore, top as M8
    boss_h=4.5,                    # [est] boss above the bridge ("a few mm")
    strain_max=0.03,               # [est] leg root strain on the wider rim, PETG once-on clip
)
p = type('P', (), P)
Y, Z = V(0, 1, 0), V(0, 0, 1)

# nipple centres from the clip's middle (half the chord between neighbours) over all bed radii and spoke counts
half = [r * math.sin(math.pi / n) for rr in p.bed_r.values() for r in rr for n in p.spokes]
w_s = p.nip_d - p.slit_grip
x_a = min(half)                                   # slit's closed end: centre of its round bottom
x_b = max(half) + p.nip_d / 2 + p.slit_tine       # clip's end
R = max(p.bed_r[622])                             # the clip's curvature: never tighter than a bed, so it bears in the middle
R_min = min(min(rr) for rr in p.bed_r.values())   # tightest bed: largest stand-off at the ends

# --- cross-section in the plane x = 0, revolved about the hub axis (parallel to y through z = R)
g_root = max(p.rim_w) + p.root_clr
g_tip = min(p.rim_w) - p.tip_grip
yb = g_root / 2 + p.t_leg                         # leg's outer face at the bed level
yo = yb + (yb - g_tip / 2 - p.t_leg) / p.leg_l * p.t_b   # leg's outer face carried up to the bridge top: no side face
# order: bridge top -y..+y, the +y leg's outer face down, its tip, inner face up to the root, across the underside,
# the -y leg the same way back
pts = [V(0, -yo, p.t_b), V(0, yo, p.t_b)]
for s, rev in ((1, False), (-1, True)):
    yr, yt = s * g_root / 2, s * g_tip / 2
    seq = [V(0, yt + s * p.t_leg, -p.leg_l), V(0, yt, -p.leg_l), V(0, yr, 0)]   # straight to the tip (builder 2026-12-19: no flare)
    pts += seq[::-1] if rev else seq
pts.append(pts[0])
# corners rounded (builder 2026-12-19: hardly any rim is that boxy): filleted on a straight blank, its section revolved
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
body = body.common(Part.makeBox(2 * x_b, 4 * yb, 60, V(-x_b, -2 * yb, -30)))

# --- slits at both ends, through the bridge only (z from below the bed to above the bridge at the end)
for s in (1, -1):
    xs0 = s * x_a
    cut = Part.makeCylinder(w_s / 2, 20, V(xs0, 0, -5), Z)
    cut = cut.fuse(Part.makeBox(x_b - x_a + 1, w_s, 20, V(min(xs0, s * (x_b + 1)), -w_s / 2, -5)))
    lead = Part.Face(Part.makePolygon([V(s * (x_b - p.slit_lead - 0.01), -w_s / 2, -5), V(s * (x_b + 0.01), -w_s / 2 - p.slit_lead, -5),
                                       V(s * (x_b + 0.01), w_s / 2 + p.slit_lead, -5), V(s * (x_b - p.slit_lead - 0.01), w_s / 2, -5),
                                       V(s * (x_b - p.slit_lead - 0.01), -w_s / 2, -5)])).extrude(V(0, 0, 20))
    body = body.cut(cut.fuse(lead))
    assert x_b - x_a > 0 and abs(xs0) + w_s / 2 < x_b

# --- boss: cone on the bridge, countersink from the rim side, printed M5
zt = p.t_b + p.boss_h
body = body.fuse(Part.makeCone(p.boss_d0 / 2, p.boss_d1 / 2, p.boss_h + 0.5, V(0, 0, p.t_b - 0.5), Z))
dk = p.m5_dk + p.sink_clr
r5 = (p.m5_d + p.thread_clr) / 2
z_sink = dk / 2 - r5                              # 90 deg: depth to the clearance radius
body = body.cut(Part.makeCone(dk / 2 + 1, r5, z_sink + 1, V(0, 0, -1), Z))
body = body.cut(internal_thread(p.m5_d, p.m5_pitch, zt - z_sink + 0.02, p.thread_clr).translated(V(0, 0, z_sink - 0.01)))
body = body.removeSplitter()

# --- checks
def sag(r):
    return r - math.sqrt(r ** 2 - x_b ** 2)


assert body.isValid() and len(body.Solids) == 1
assert w_s / 2 < g_root / 2 - p.r_in, "slit inside the bridge"
assert z_sink + 0.5 < zt and p.m5_k <= z_sink + 0.3, "head flush, thread above it"
d_wide = (max(p.rim_w) - g_tip) / 2               # tip deflection on the wider rim
strain = 1.5 * p.t_leg * d_wide / p.leg_l ** 2    # cantilever, end load: eps = 3 t d / (2 L^2)
assert strain <= p.strain_max, "leg strain %.3f" % strain
turns = (zt - z_sink) / p.m5_pitch
print("nipples at %.1f to %.1f mm from the middle (36 and 32 spokes, bed r %.0f to %.0f): slit %.1f wide from %.1f to the end at %.1f; curved to r %.0f, ends %.1f off the %.0f bed"
      % (min(half), max(half), R_min, R, w_s, x_a, x_b, R, sag(R_min) - sag(R), R_min))
print("legs %.0f long, %.1f thick: root %.1f apart, tips %.1f (rims %.0f to %.0f); on the %.0f rim the tips open %.2f each, root strain %.1f %%"
      % (p.leg_l, p.t_leg, g_root, g_tip, min(p.rim_w), max(p.rim_w), max(p.rim_w), d_wide, 100 * strain))
print("boss cone %.0f to %.0f, %.1f above a %.1f bridge; countersink %.1f deep for the %.0f head; printed M5 %.1f long (%.1f turns)"
      % (p.boss_d0, p.boss_d1, p.boss_h, p.t_b, z_sink, p.m5_dk, zt - z_sink, turns))
bb = body.optimalBoundingBox()
print("clip %.1f x %.1f x %.1f mm, %.2f cm3, about %.1f g PETG" % (bb.XLength, bb.YLength, bb.ZLength, body.Volume / 1000, body.Volume / 1000 * 1.27))

doc = App.newDocument('BalanceClip')
o = doc.addObject('Part::Feature', 'BalanceClip'); o.Shape = body
rim = Part.makeBox(2 * x_b + 20, min(p.rim_w), p.leg_l + 3, V(-x_b - 10, -min(p.rim_w) / 2, -p.leg_l - 3))   # not printed: slim rim, flat, for the eye
doc.addObject('Part::Feature', 'Rim_reference').Shape = rim
doc.recompute(); doc.saveAs(os.path.join(here, 'balance-clip.FCStd'))
body.exportStep(os.path.join(here, 'balance-clip.step'))
