# -*- coding: utf-8 -*-
"""
Pendulum arm, two-part variant (builder 2026-12-23): the arm of pendulum_arm.py cut below the hub, so the lower part
comes off the axle without tools. DRAFT: values marked [est] are placeholders. Finger plate as pendulum_arm.py.

    Upper    hub (61902 seat, M3 as the one-piece arm) and a stub at most 40 mm beyond the hub. Its outer half
             (the bed side, -z) is the backing; on it, towards the wheel (+z), a dovetail seat: two lips with
             undercut flanks either side of a channel that narrows outwards (builder 2026-12-24: dovetail on the
             wheel side, the part prints on its bed face like the one-piece arm, nothing bridges).
    Lower    the arm from below the stub on, with a tongue: a plate half the arm's thickness on the wheel side
             whose beveled edges fit the lips, wide at the top and narrow at the bottom (builder 2026-12-23: cone,
             slender dovetail). No bleeder spoke slot (builder 2026-12-24: not needed). Finger plate hole 20 mm
             further up than on the one-piece arm (builder 2026-12-24).
    Joint    The tongue goes in from the wheel side (+z) a travel higher than seated: the taper over the travel is
             larger than the undercut, so it passes between the lips. It slides the travel down; a lug on the
             backing meets the closed top end of a pocket in the tongue (the stop down, defines r), a nub on a
             spring tongue in the backing, on the centre line, drops into a shallow dimple (flat detent). Its
             preload presses the tongue's bevels onto the lips' flanks: centred and free of play across and through
             the arm. Lift the travel and it comes out towards the wheel.

Frame as pendulum_arm.py: origin = axle axis on the bed face, +z towards the wheel, the arm along -y, r = -y.
Prints: the upper part on its bed face (-z; backing on the bed, the lips stand up), the lower part on its wheel face
(+z, the tongue plate on the bed).
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/pendulum_arm_split.py
Produces hardware/pendulum-arm-split.FCStd, pendulum-arm-split-upper.step, pendulum-arm-split-lower.step
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pendulum_arm as pa
import FreeCAD as App
import Part
from FreeCAD import Vector as V

here = pa.here
p, B, cyl, ruled = pa.p, pa.B, pa.cyl, pa.ruled

J = dict(
    t=10.0,                 # arm thickness (builder 2026-12-23: may be 2 mm thicker); the lip under the bearing takes the 2 mm
    stub_l=40.0,            # stub beyond the hub's edge (builder 2026-12-23: at most 40)
    travel=10.0,            # the tongue goes in this much higher and slides down (builder 2026-12-23: 1 cm)
    fin_up=20.0,            # finger plate hole this much nearer the axle than on the one-piece arm (builder 2026-12-24: 30, then 1 cm lower)
    end_clr=0.3,            # [est] end clearances on the travel
    neck=2.0,               # [est] full-thickness stub between hub and the free end of the tongue's way in
    pl_t=5.0,               # [est] tongue plate thickness = dovetail depth; the backing is the rest
    dt_a=12.0,              # [est] flank undercut, deg from the face normal (prints without support at 12)
    w0=24.0,                # [est] channel width at the tongue's top end, backing face
    lip_w=3.0,              # [est] lip width at the backing face
    ins_clr=0.2,            # [est] per side: tongue's widest edge to the lips' mouth while it goes in
    fit=0.05,               # [est] TBD first print: per side, seated; the detent's preload takes it up
    lug_top=4.0,            # [est] tongue solid above its pocket
    lug_w=6.0, lug_l=4.0, lug_h=2.0, lug_clr=0.2,   # [est] stop lug on the backing, its pocket clearance
    det_rgap=1.5,           # [est] nub's way on the tongue clear of the pocket's end
    det_w=5.0, det_t=1.5, det_a=10.0, det_gap=0.8,  # [est] spring tongue in the backing: width, thickness, root to nub, slot around
    nub_d=3.0, nub_h=0.8, nub_pre=0.5,              # [est] nub stands out of the backing face; stays this much deflected seated
    root_ch=6.0,            # [est] lower part: thickness grows 45 deg from the tongue over this length
)
j = type('J', (), J)
T, ta, t = j.travel, math.tan(math.radians(j.dt_a)), j.t
ro = pa.ro
zf = t - j.pl_t                                 # backing face; the channel and the tongue are zf..t
r_u = ro + j.neck                               # upper part full thickness ends here
r_p = r_u + T + j.end_clr                       # tongue's top end, seated
r_b = ro + j.stub_l                             # stub's end
r_l = r_b + T + j.end_clr                       # lower part full thickness from here
tp = (j.pl_t * ta + j.ins_clr) / T              # taper per side per mm: over the travel more than the undercut
g5 = lambda r: j.w0 - 2 * tp * (r - r_p)        # channel width at the backing face
r_s = r_p + j.lug_top                           # stop: lug's top face = pocket's top end
pk_l = j.lug_l + T + j.lug_clr                  # pocket length
nr = j.nub_d / 2
r_n = r_s + pk_l + j.det_rgap + nr              # nub on the centre line, beyond the pocket
fin_r = pa.fin_r - j.fin_up

A = pa.build(t, spoke_slot=False, fin_r_=fin_r)  # the one-piece arm at this thickness
arm = A['arm']
big = 400.0


def trap(r, hw5, z0, z1):                       # cross-section at r: half width hw5 at the backing face, flanks undercut
    return [V(-(hw5 - (z0 - zf) * ta), -r, z0), V(hw5 - (z0 - zf) * ta, -r, z0), V(hw5 - (z1 - zf) * ta, -r, z1), V(-(hw5 - (z1 - zf) * ta), -r, z1)]


def prism_xy(pts, z0, z1):                       # outline in (x, r), extruded in z
    return Part.Face(Part.makePolygon([V(x, -r, z0) for x, r in pts + pts[:1]])).extrude(V(0, 0, z1 - z0))


# --- upper part
Wt, Wb = g5(r_p) + 2 * j.lip_w, g5(r_b) + 2 * j.lip_w
up = cyl(2 * ro, t).fuse(prism_xy([(-Wt / 2, 0), (Wt / 2, 0), (Wt / 2, r_p), (Wb / 2, r_b), (-Wb / 2, r_b), (-Wt / 2, r_p)], 0, t))
up = up.cut(pa.hub_cut(t))
up = up.cut(prism_xy([(-g5(r_p) / 2, r_u), (g5(r_p) / 2, r_u), (g5(r_p) / 2, r_p + 0.01), (-g5(r_p) / 2, r_p + 0.01)], zf, t + 1))  # way in
up = up.cut(ruled(trap(r_p, g5(r_p) / 2, zf, t + 1), trap(r_b + 1, g5(r_b + 1) / 2, zf, t + 1)))                                     # dovetail seat
up = up.fuse(Part.makeBox(j.lug_w, j.lug_l, j.lug_h + 0.5, V(-j.lug_w / 2, -(r_s + j.lug_l), zf - 0.5)))                             # stop lug
d_r0, d_r1 = r_n - j.det_a, r_n + nr + 1                                    # spring tongue: root (hub side), free end
hw_c = j.det_w / 2 + j.det_gap
cav = [(-hw_c, d_r0), (hw_c, d_r0), (hw_c, d_r1 + j.det_gap), (-hw_c, d_r1 + j.det_gap)]
up = up.cut(prism_xy(cav, j.det_t, zf + 0.01))
up = up.cut(prism_xy(cav, -1, j.det_t + 0.01).cut(prism_xy([(-j.det_w / 2, d_r0 - 1), (j.det_w / 2, d_r0 - 1), (j.det_w / 2, d_r1), (-j.det_w / 2, d_r1)], -2, j.det_t + 1)))
nub = Part.makeCone(j.det_w / 2 - 0.2, nr, zf - j.det_t + 0.01, V(0, -r_n, j.det_t - 0.01)).fuse(   # cone from the spring's full width (builder 2026-12-24: the cylinder broke off)
    Part.makeCone(nr, nr - j.nub_h, j.nub_h, V(0, -r_n, zf)))
up = up.fuse(nub).removeSplitter()

# --- lower part
low = arm.common(Part.makeBox(big, big, t + 2, V(-big / 2, -(r_l + big), -1)))
hw_l = g5(r_l) / 2 - j.fit
low = low.common(prism_xy([(-hw_l, r_l), (hw_l, r_l), (hw_l + big, r_l + big), (-hw_l - big, r_l + big)], -1, t + 1))   # width 45 deg
low = low.common(Part.Face(Part.makePolygon([V(big, -r_l, t + 1), V(big, -r_l, zf), V(big, -(r_l + j.root_ch), zf - j.root_ch), V(big, -(r_l + big), zf - j.root_ch),
                                             V(big, -(r_l + big), t + 1), V(big, -r_l, t + 1)])).extrude(V(-2 * big, 0, 0)))  # thickness 45 deg
low = low.fuse(ruled(trap(r_p, g5(r_p) / 2 - j.fit, zf, t), trap(r_l + 1, g5(r_l + 1) / 2 - j.fit, zf, t)))   # tongue
pk_w = j.lug_w + 2 * j.lug_clr
low = low.cut(Part.makeBox(pk_w, pk_l, j.lug_h + j.lug_clr + 1, V(-pk_w / 2, -(r_s + pk_l), zf - 1)))
dim_h = j.nub_h - j.nub_pre                                                # dimple: the nub's cone, nub_pre shallower
low = low.cut(Part.makeCone(nr - j.nub_pre + 0.5, nr - j.nub_h, dim_h + 0.5, V(0, -r_n, zf - 0.5))).removeSplitter()

# --- checks
for n, s in (('upper', up), ('lower', low)):
    assert s.isValid() and len(s.Solids) == 1, n
up_rigid = up.cut(prism_xy(cav, -1, zf + j.nub_h + 1))                      # without the spring tongue and nub


def clash(dr, dz):                                                          # lower part moved dr towards the hub, dz towards the wheel
    return low.translated(V(0, dr, dz)).common(up_rigid).Volume


assert clash(0, 0) < 1e-3, "seated"
assert max(clash(T * k / 10, 0) for k in range(11)) < 1e-3, "slides the travel"
assert max(clash(T, dz) for dz in (0.5, 1, 2, 3, 5, 8, 12)) < 1e-3, "comes out sideways a travel higher"
assert clash(-0.3, 0) > 0 and clash(0, 1) > 0, "stop and dovetail hold"
hw_mouth = lambda r: g5(r) / 2 - j.pl_t * ta                                # lips' inner edge at the wheel face
assert all(hw_mouth(r - T) - (g5(r) / 2 - j.fit) >= j.ins_clr - 1e-9 for r in (r_p + T, r_b, r_l))
assert r_n - nr - (r_s + pk_l) >= j.det_rgap - 1e-9 and d_r0 >= r_s + j.lug_l + 1, "nub's way clear of the pocket, spring clear of the lug"
assert g5(r_n + T) / 2 - j.fit - j.pl_t * ta - nr >= 1.0, "nub on the tongue's face on the way in"
assert d_r1 + j.det_gap <= r_b - 1 and hw_c <= g5(d_r1) / 2 - 1, "spring tongue inside the backing under the channel"
assert fin_r - p.w_hole / 2 >= r_l + zf, "finger plate hole where the arm has its full thickness"
strain = 3 * j.det_t * j.nub_h / (2 * j.det_a ** 2)
assert strain <= 0.02
I_d = j.det_w * j.det_t ** 3 / 12
F = lambda d: 3 * A['E_petg'] * I_d * d / j.det_a ** 3
take_up = j.fit / ta                                                       # bevels meet when the tongue moves this far out
assert j.nub_pre > take_up, "detent preload centres the tongue on the flanks"

print("arm %.0f thick (lip %.0f under the bearing); stub to r %.1f (%.0f beyond the hub), %.1f to %.1f wide; lower part from r %.1f, tongue r %.1f to %.1f; finger plate hole r %.1f"
      % (t, t - p.brg_w, r_b, j.stub_l, Wt, Wb, r_l, r_p, r_l, fin_r))
print("dovetail %.0f deep, flanks %.0f deg, taper %.2f mm per side per 10 mm (%.1f deg); channel %.1f to %.1f at the backing face; tongue %.1f at its root (%.1f at the wheel face)"
      % (j.pl_t, j.dt_a, tp * 10, math.degrees(math.atan(tp)), g5(r_p), g5(r_b), 2 * hw_l, 2 * hw_l - 2 * j.pl_t * ta))
print("travel %.0f: stop lug %.0f x %.0f x %.0f at r %.1f; detent nub %.0f on the centre line at r %.1f, %.1f out, %.1f deep dimple; spring %.1f x %.0f, %.0f to the root: strain %.1f %%, %.1f N going in, %.1f N seated (%.2f of %.2f left after the bevels meet)"
      % (T, j.lug_w, j.lug_l, j.lug_h, r_s, j.nub_d, r_n, j.nub_h, dim_h, j.det_t, j.det_w, j.det_a, strain * 100, F(j.nub_h), F(j.nub_pre - take_up), j.nub_pre - take_up, j.nub_pre))
print("weakest: upper r %.1f to %.1f backing only %.0f x %.1f; lower r %.1f to %.1f tongue only %.0f x %.1f"
      % (r_u, r_p, zf, Wt, r_b, r_l, j.pl_t, 2 * hw_l))

doc = App.newDocument('PendulumArmSplit')
for n, s, f in (('Upper', up, 'pendulum-arm-split-upper'), ('Lower', low, 'pendulum-arm-split-lower')):
    o = doc.addObject('Part::Feature', n); o.Shape = s
    s.exportStep(os.path.join(here, f + '.step'))
    bb = s.BoundBox
    print("%-8s %.1f x %.1f x %.1f mm, %.1f cm3" % (n, bb.XLength, bb.YLength, bb.ZLength, s.Volume / 1000))
doc.recompute(); doc.saveAs(os.path.join(here, 'pendulum-arm-split.FCStd'))
