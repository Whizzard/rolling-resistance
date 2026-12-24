# -*- coding: utf-8 -*-
"""
Pendulum arm, two-part variant (builder 2026-12-23): the arm of pendulum_arm.py cut below the hub, so the lower part
comes off the axle without tools. DRAFT: values marked [est] are placeholders. Finger plate as pendulum_arm.py.

    Upper    hub (61902 seat, M3 as the one-piece arm) and a stub at most 40 mm beyond the hub. Its bed side
             (-z, 4 of the 10 mm: the lips carry much of it, builder 2026-12-24) is the backing; on it, towards the wheel (+z), a dovetail seat: two lips with
             undercut flanks either side of a channel that narrows outwards (builder 2026-12-24: dovetail on the
             wheel side, the part prints on its bed face like the one-piece arm, nothing bridges).
    Lower    the arm from below the stub on, with a tongue: a 6 mm plate on the wheel side (builder 2026-12-24: thicker, the long arm hangs on it)
             whose beveled edges fit the lips, wide at the top and narrow at the bottom (builder 2026-12-23: cone,
             slender dovetail). No bleeder spoke slot (builder 2026-12-24: not needed). Finger plate hole 20 mm
             further up than on the one-piece arm (builder 2026-12-24).
    Joint    The tongue goes in from the wheel side (+z) a travel higher than seated: the taper over the travel is
             larger than the undercut, so it passes between the lips. It slides the travel down until a nose on the free end of a
             spring tongue in the backing, a ridge across the spring's full width, drops into a flat groove across the tongue.
             The nose is square towards the axle: the groove's wall meets it and stops the way down (defines r; the pull on
             the spring then bends it into the groove); its lower side is rounded, so lifting rides it out (builder 2026-12-24:
             no separate stop, the detent is the stop; spring rooted at the stub's end so lifting drags it). The groove's lower
             flank sits a little nearer the hub and shallower than the nose's, so the nose rests on it and draws the tongue onto
             the wall. Its preload presses the tongue's bevels onto the lips' flanks: centred and free of play across and through
             the arm. Lift the travel and it comes out towards the wheel.

Frame as pendulum_arm.py: origin = axle axis on the bed face, +z towards the wheel, the arm along -y, r = -y.
Prints: the upper part on its bed face (-z; backing on the bed, the lips stand up), the lower part on its wheel face
(+z, the tongue plate on the bed).
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/pendulum_arm_split.py
Produces hardware/pendulum-arm-split.FCStd, pendulum-arm-split-upper.step, pendulum-arm-split-lower.step,
pendulum-arm-split-ring.step

    Ring     (builder 2026-12-24: the joint sits a little loose) a sleeve pushed up from below over the stub's lower
             end, tapered like the stub so it wedges there, outside rounded. Its wheel-side wall is bowed in: pushed
             flat it presses the tongue and the lips onto the backing. Slip it over the tongue before the lower part
             goes in, park it on the arm, push it up once the tongue is seated. Prints lying on its wide end.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import material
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
    pl_t=6.0,               # [est] tongue plate thickness = dovetail depth; the backing is the rest
    dt_a=12.0,              # [est] flank undercut, deg from the face normal (prints without support at 12)
    w0=26.0,                # [est] channel width at the tongue's top end, backing face
    lip_w=3.0,              # [est] lip width at the backing face
    ins_clr=0.2,            # [est] per side: tongue's widest edge to the lips' mouth while it goes in
    fit=0.05,               # [est] TBD first print: per side, seated; the detent's preload takes it up
    stop_wall=3.7,          # [est] tongue left between its top end and the groove, whose square hub-side wall is the stop down
    det_w=13.0, det_t=2.2, det_gap=0.8,             # [est] spring tongue in the backing: width, thickness, slot around
    det_end=2.0,            # [est] backing left beyond the spring's root at the stub's end (builder 2026-12-24: root at the bottom, so lifting drags the spring, sliding in pushes it)
    nose_h=1.4,                                     # [est] nose stands out of the backing face (builder 2026-12-24: groove a little deeper)
    nose_a_pull=50.0,                               # [est] lower side (crossed going in and out): an arc from the top down to this angle at its foot (builder 2026-12-24: rounder, flatter)
                                                    # hub side square (builder 2026-12-24: sharp edge towards the axle, the stop down once it snaps in)
    nose_pre=0.3, nose_s=0.2, nose_clr=0.2,         # [est] groove: its lower flank this much shallower and this much nearer the hub than the nose's (so it draws the tongue onto the square wall); clearance per side across
    ring_h=10.0, ring_w=2.0, ring_bow=1.0,          # clamp ring (builder 2026-12-24: the joint still sits a little loose): height along r, wall (2 to 3), wheel-side wall bowed in this much
    ring_clr=0.1, ring_zclr=0.1, ring_ci=0.6,       # [est] per side across, on the faces; inner corner reliefs (the stub's corners are sharp)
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
cot = lambda a: 1 / math.tan(math.radians(a))
r_n0 = r_s = r_p + j.stop_wall                  # nose's square hub-side face = the groove's wall seated: the stop down
k_st = zf - j.det_t                              # stem from the spring up to the backing face, 45 deg on the hub side
d_tip, d_root = r_n0 - k_st - 0.5, r_b - j.det_end   # spring tongue: free end (hub side, under the stem), root (stub's end)
r_n = r_n0                                       # its top edge, square
R_n = j.nose_h / (1 - math.cos(math.radians(j.nose_a_pull)))   # pull side: arc tangent to the face direction at the top
r_n1 = r_n + R_n * math.sin(math.radians(j.nose_a_pull))       # foot on the pull side
arc = [(r_n + R_n * math.sin(math.radians(j.nose_a_pull) * i / 12), j.nose_h - R_n * (1 - math.cos(math.radians(j.nose_a_pull) * i / 12))) for i in range(13)]
prof = [(r_n0, 0.0)] + arc                       # nose height above the backing face along r: square hub face, lower flank to its foot
groove_z = lambda r: z_at(prof, r + j.nose_s) - j.nose_pre if r >= r_n0 else 0.0   # groove depth seated: square wall at the nose's face, the lower flank shifted
det_a = d_root - r_n                            # root to the nose
nose_w, groove_w = j.det_w - 0.4, j.det_w - 0.4 + 2 * j.nose_clr


def z_at(pts, r):                                # piecewise linear, 0 outside
    for (r0, z0), (r1, z1) in zip(pts, pts[1:]):
        if r0 <= r <= r1:
            if r1 == r0:
                return max(z0, z1)
            return z0 + (z1 - z0) * (r - r0) / (r1 - r0)
    return 0.0


def contact_at(dr):                              # nose deflection with the lower part dr towards the hub, and the contact's height on the nose
    rs = [r_n0 + 1e-6 + (r_n1 - r_n0) * i / 400 for i in range(401)]
    return max((z_at(prof, r) - max(0.0, groove_z(r + dr)), z_at(prof, r)) for r in rs)


defl_at = lambda dr: contact_at(dr)[0]
defl = defl_at(0)                                # seated: the nose rides up the groove's pull flank by this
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
hw_c = j.det_w / 2 + j.det_gap
cav = [(-hw_c, d_tip - j.det_gap), (hw_c, d_tip - j.det_gap), (hw_c, d_root), (-hw_c, d_root)]
up = up.cut(prism_xy(cav, j.det_t, zf + 0.01))
up = up.cut(prism_xy(cav, -1, j.det_t + 0.01).cut(prism_xy([(-j.det_w / 2, d_tip), (j.det_w / 2, d_tip), (j.det_w / 2, d_root + 1), (-j.det_w / 2, d_root + 1)], -2, j.det_t + 1)))


def prism_rz(pts, w):                            # outline in (r, z), w wide across x, centred
    return Part.Face(Part.makePolygon([V(-w / 2, -r, z) for r, z in pts + pts[:1]])).extrude(V(w, 0, 0))


nose = prism_rz([(r_n0 - k_st, j.det_t - 0.01), (r_n1 + 1, j.det_t - 0.01)] + [(r, zf + z) for r, z in reversed(prof)], nose_w)
up = up.fuse(nose).removeSplitter()

# --- lower part
low = arm.common(Part.makeBox(big, big, t + 2, V(-big / 2, -(r_l + big), -1)))
hw_l = g5(r_l) / 2 - j.fit
low = low.common(prism_xy([(-hw_l, r_l), (hw_l, r_l), (hw_l + big, r_l + big), (-hw_l - big, r_l + big)], -1, t + 1))   # width 45 deg
low = low.common(Part.Face(Part.makePolygon([V(big, -r_l, t + 1), V(big, -r_l, zf), V(big, -(r_l + j.root_ch), zf - j.root_ch), V(big, -(r_l + big), zf - j.root_ch),
                                             V(big, -(r_l + big), t + 1), V(big, -r_l, t + 1)])).extrude(V(-2 * big, 0, 0)))  # thickness 45 deg
low = low.fuse(ruled(trap(r_p, g5(r_p) / 2 - j.fit, zf, t), trap(r_l + 1, g5(r_l + 1) / 2 - j.fit, zf, t)))   # tongue
e = 0.5                                                                    # groove: the nose's profile, nose_pre shallower, nose_s nearer the hub, cut square at the nose's face
groove = prism_rz([(r_n0, zf - e), (r_n1 + e * cot(j.nose_a_pull), zf - e)] + [(r, zf + z) for r, z in reversed(prof)],
                  groove_w).translated(V(0, j.nose_s, -j.nose_pre)).common(Part.makeBox(groove_w + 2, big, t, V(-groove_w / 2 - 1, -r_n0 - big, 0)))
low = low.cut(groove).removeSplitter()

# --- clamp ring: sections across the arm (x, z) at r, lofted along r; the stub's half width falls linearly from r_p to r_b
hw_stub = lambda r: Wt / 2 + (Wb - Wt) / 2 * (r - r_p) / (r_b - r_p)
zb, zt = -j.ring_zclr, t + j.ring_zclr


def ring_wires(r, bow):
    hi = hw_stub(r) + j.ring_clr
    y = -r
    P = lambda x, z: V(x, y, z)
    top = Part.Arc(P(hi, zt), P(0, zt - bow), P(-hi, zt)).toShape() if bow > 0 else Part.makeLine(P(hi, zt), P(-hi, zt))
    base = Part.Wire([Part.makeLine(P(-hi, zb), P(hi, zb)), Part.makeLine(P(hi, zb), P(hi, zt)), top, Part.makeLine(P(-hi, zt), P(-hi, zb))])
    outer = base.makeOffset2D(j.ring_w, 0)                        # arc joins: outside rounded with the wall's radius
    return base, outer


def ring_solid(bow):
    r0, r1 = r_b - j.ring_h, r_b
    (b0, o0), (b1, o1) = ring_wires(r0, bow), ring_wires(r1, bow)
    s_ = Part.makeLoft([o0, o1], True, True).cut(Part.makeLoft([b0, b1], True, True))
    circ = lambda x, r, z: Part.Wire(Part.makeCircle(j.ring_ci, V(x, -r, z), V(0, 1, 0)))
    for sx in (-1, 1):                                            # corner reliefs along the inner corners
        for zc in (zb, zt):
            ra, rb_ = r0 - 0.5, r1 + 0.5
            s_ = s_.cut(Part.makeLoft([circ(sx * (hw_stub(ra) + j.ring_clr), ra, zc), circ(sx * (hw_stub(rb_) + j.ring_clr), rb_, zc)], True, True))
    return s_.removeSplitter()


ring = ring_solid(j.ring_bow)
ring_flat = ring_solid(0)

# --- checks
for n, s in (('upper', up), ('lower', low)):
    assert s.isValid() and len(s.Solids) == 1, n
up_rigid = up.cut(prism_xy(cav, -1, zf + j.nose_h + 1))                     # without the spring tongue and nose


def clash(dr, dz):                                                          # lower part moved dr towards the hub, dz towards the wheel
    return low.translated(V(0, dr, dz)).common(up_rigid).Volume


assert clash(0, 0) < 1e-3, "seated"
assert max(clash(T * k / 10, 0) for k in range(11)) < 1e-3, "slides the travel"
assert max(clash(T, dz) for dz in (0.5, 1, 2, 3, 5, 8, 12)) < 1e-3, "comes out sideways a travel higher"
assert clash(0, 1) > 0, "dovetail holds"
hw_mouth = lambda r: g5(r) / 2 - j.pl_t * ta                                # lips' inner edge at the wheel face
assert all(hw_mouth(r - T) - (g5(r) / 2 - j.fit) >= j.ins_clr - 1e-9 for r in (r_p + T, r_b, r_l))
assert r_n0 - k_st >= d_tip and r_n1 + 1 < d_root - 1, "stem on the spring, clear of its root"
assert d_tip - j.det_gap >= r_p + 0.5, "spring's slot clear of the way in"
assert g5(r_n1 + T) / 2 - j.fit - j.pl_t * ta - nose_w / 2 >= 1.0, "nose on the tongue's face on the way in"
assert g5(r_n1) / 2 - j.fit - j.pl_t * ta - groove_w / 2 >= 1.0, "groove inside the tongue's face"
nose_at = lambda dz, dr=0: nose.translated(V(0, 0, -dz)).common(low.translated(V(0, dr, 0))).Volume   # nose deflected dz, lower part dr towards the hub
assert nose_at(defl + 0.02) < 1e-3 and nose_at(defl - 0.05) > 0, "seated: the nose rests on the groove's pull flank"
assert nose_at(defl, 0.3) > 0, "lifting the lower part makes the nose climb"
assert nose_at(defl, -0.1) > 0 and nose_at(j.nose_h - 0.1, -0.1) > 0, "the groove's wall meets the nose's square face going down"
assert nose_at(j.nose_h + 0.02, 1.5) < 1e-3, "nose pressed flush rides the tongue's face"
assert d_root <= r_b - 1 and hw_c <= g5(d_root) / 2 - 1, "spring tongue inside the backing under the channel"
assert fin_r - p.w_hole / 2 >= r_l + zf, "finger plate hole where the arm has its full thickness"
assert ring.isValid() and len(ring.Solids) == 1, "ring"
assert ring_flat.common(up).Volume < 1e-3 and ring_flat.common(low).Volume < 1e-3, "ring clear of the joint but for its bowed wall"
assert ring.common(up).Volume > 0 and ring.common(low).Volume > 0, "the bowed wall presses the lips and the tongue"
assert hw_stub(r_b) + j.ring_clr - j.ring_ci > p.arm_w / 2 + 0.5, "ring passes over the lower arm"
L_bow = 2 * (hw_stub(r_b) + j.ring_clr)
ring_strain = 4 * (j.ring_bow - j.ring_zclr) * j.ring_w / L_bow ** 2       # bowed wall pushed flat, ends free to turn: curvature change 8 d / L^2
assert ring_strain <= material.STRAIN_SNAP, "ring wall strain"
ring_F = 48 * material.E * (j.ring_h * j.ring_w ** 3 / 12) * (j.ring_bow - j.ring_zclr) / L_bow ** 3   # [est] as a beam with free ends, load in the middle
strain = 3 * j.det_t * j.nose_h / (2 * det_a ** 2)
assert strain <= material.STRAIN_SNAP
I_d = j.det_w * j.det_t ** 3 / 12
F = lambda d: 3 * material.E * I_d * d / det_a ** 3
take_up = j.fit / ta                                                       # bevels meet when the tongue moves this far out
assert defl > take_up, "detent preload centres the tongue on the flanks"

print("arm %.0f thick (lip %.0f under the bearing); stub to r %.1f (%.0f beyond the hub), %.1f to %.1f wide; lower part from r %.1f, tongue r %.1f to %.1f; finger plate hole r %.1f"
      % (t, t - p.brg_w, r_b, j.stub_l, Wt, Wb, r_l, r_p, r_l, fin_r))
print("dovetail %.0f deep, flanks %.0f deg, taper %.2f mm per side per 10 mm (%.1f deg); channel %.1f to %.1f at the backing face; tongue %.1f at its root (%.1f at the wheel face)"
      % (j.pl_t, j.dt_a, tp * 10, math.degrees(math.atan(tp)), g5(r_p), g5(r_b), 2 * hw_l, 2 * hw_l - 2 * j.pl_t * ta))
mu = 0.3                                                                   # [est] PLA on PLA
# Lifting the lower part: the nose climbs the groove's flank. The pull along r acts on the nose at the contact's height above the spring's
# axis; with the root at the stub's end it drags the free end and bends it out of the groove (sign +1), with the root on the hub side it
# would push the free end and bend it into the groove (-1, nearly self-locking at the flank's steep foot).
def pull_est(sgn):
    cs = [contact_at(i * 0.02) for i in range(200)]
    best = 0.0
    for (d0, zc), (d1, _) in zip(cs, cs[1:]):
        if d1 <= d0:
            continue
        tt = math.tan(math.atan((d1 - d0) / 0.02) + math.atan(mu))
        den = 1 + sgn * 1.5 * (zf + zc - j.det_t / 2) * tt / det_a
        best = max(best, F(d0 - take_up) * tt / den if den > 0 else float('inf'))
    return best


pull, pull_rev = pull_est(+1), pull_est(-1)
stop_hgt = min(groove_z(r_n0 + 1e-6), j.nose_h - defl)                      # square faces overlap this much
print("travel %.0f: detent nose %.1f wide at r %.1f to %.1f, %.1f out, square towards the hub (the stop down, %.2f high on the groove's wall, face at r %.1f), "
      "rounded R %.1f to %.0f deg at the lower foot; seated %.2f deflected; spring %.2f x %.1f, root at r %.1f, %.1f to the nose: strain %.1f %%, %.1f N flush, "
      "%.1f N seated (%.2f of %.2f left after the bevels meet); pull to unlatch about %.0f N (mu %.1f; %.0f N with the root on the hub side)"
      % (T, nose_w, r_n0, r_n1, j.nose_h, stop_hgt, r_s, R_n, j.nose_a_pull, defl,
         j.det_t, j.det_w, d_root, det_a, strain * 100, F(j.nose_h), F(defl - take_up), defl - take_up, defl, pull, mu, pull_rev))
print("ring %.0f high, wall %.1f, %.1f to %.1f wide inside (r %.1f to %.1f), %.1f across the faces, wheel-side wall bowed %.1f: about %.0f N clamping [rough], %.1f %% strain; outside %.1f x %.1f"
      % (j.ring_h, j.ring_w, 2 * (hw_stub(r_b - j.ring_h) + j.ring_clr), 2 * (hw_stub(r_b) + j.ring_clr), r_b - j.ring_h, r_b, zt - zb, j.ring_bow, ring_F, ring_strain * 100,
         2 * (hw_stub(r_b - j.ring_h) + j.ring_clr + j.ring_w), zt - zb + 2 * j.ring_w))
print("weakest: upper r %.1f to %.1f backing only %.0f x %.1f; lower r %.1f to %.1f tongue only %.0f x %.1f"
      % (r_u, r_p, zf, Wt, r_b, r_l, j.pl_t, 2 * hw_l))

doc = App.newDocument('PendulumArmSplit')
for n, s, f in (('Upper', up, 'pendulum-arm-split-upper'), ('Lower', low, 'pendulum-arm-split-lower'), ('Ring', ring, 'pendulum-arm-split-ring')):
    o = doc.addObject('Part::Feature', n); o.Shape = s
    s.exportStep(os.path.join(here, f + '.step'))
    bb = s.BoundBox
    print("%-8s %.1f x %.1f x %.1f mm, %.1f cm3" % (n, bb.XLength, bb.YLength, bb.ZLength, s.Volume / 1000))
doc.recompute(); doc.saveAs(os.path.join(here, 'pendulum-arm-split.FCStd'))
