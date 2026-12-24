# -*- coding: utf-8 -*-
"""
Fork for the spring drum (builder 2026-12-11): two identical cheeks, one on each side face of a 40 x 40
Nut 8 aluminium profile (item), rising above its top; the spring drum (spring_drum.py) between them above
the profile.

    Cheek   a plate on the profile's side face with a plain rib that sits in the side slot's 8 mm opening
            without play (builder 2026-12-15: the earlier claw never reached behind the lip, and a T-nut fits
            under a plain rib). The rib is 2.5 deep, deeper than the lip (builder 2026-12-15): the T-nut
            bears on the rib's end, not on the lip. An M6 through the rib's middle into the T-nut holds the
            cheek; the rib takes the spring's pull on the lip edges.
    Axle    an M6 bolt through both cheeks (builder 2026-12-11: "then M6 is enough"). Each cheek carries a
            10 mm stub for its bearing's inner ring, with a shoulder (spacer) that presses the INNER ring
            only. The stubs stop just short of each other: tightening the M6 pulls both cheeks onto the
            profile's side faces (clamp) instead of onto each other, and never loads the bearings (drum:
            outer rings on their shoulders, a little axial play).
            Second version (builder 2026-12-15: the stub's wall round the 6.4 clearance is thin): the axle
            hole a printed M6 thread (builder 2026-12-15), right-hand, the axis vertical in print; the bolt comes through the plain cheek on the other side and
            screws into it, no nut there. Rib, T-nut hole and outline as the plain cheek.
    Fit     the profile is 40 wide, the drum 33 long: 3.5 mm per side, the shoulder bridges it.

PRINT  lying on the outer face, rib, shoulder and stub up, no support. PLA (material.py).

Frame: x across the profile = drum axis, x = 0 the profile's (and drum's) middle; y along the profile;
z up, z = 0 the profile's top face; the cheek on the +x side face (the other one is the same part).
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/spring_fork.py
Produces hardware/spring-fork.FCStd and spring-fork-cheek{,-m6}.step
"""
import math
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import FreeCAD as App
import Part
from FreeCAD import Vector as V

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from printed_thread import internal_thread

_src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'spring_drum.py')).read()
D = {}
exec(_src[_src.index('P = dict('):_src.index('p = type(')], {}, D)   # the drum's parameters: one place
d = type('D', (), D['P'])

P = dict(
    prof=40.0,                     # [spec] item profile 40 x 40, Nut 8
    slot_w=8.0,                    # [spec] Nut 8: slot opening 8 mm
    slot_z=-20.0,                  # [spec] slot in the middle of the side face
    lip_t=2.2,                     # TBD: wall (lip) thickness at the slot opening, measure on the profile; assumed
    slot_fit=0.0,                  # [est] the rib as high as the opening: no play (builder 2026-12-11)
    rib_d=2.5,                     # [spec] rib depth into the opening, as the claw's stem was (builder 2026-12-15)
    m6_washer=12.0,                # [spec] M6 washer DIN 125 outside diameter, must fit on the plate below the axle eye
    t=6.0,                         # [est] cheek thickness
    w=30.0,                        # [est] cheek width along the profile
    below=8.0,                     # [est] cheek reaches this far below the slot's middle (short: it flexes for the nose)
    flank_clear=2.0,               # [est] the drum's flanks clear the profile's top by this
    shoulder_d=12.0,               # [est] presses the inner ring only (6800: inner ring face about 10 to 12.5 [est], outer ring from about 16)
    boss_play=0.3,                 # [est] axial play of the drum between the shoulders, per side: the bearings never bind (builder 2026-12-11; 0.1 first)
    stub_fit=0.15,                 # [est] stub under 10 mm by this: the inner ring slides on it (printed outside diameters come out large)
    stub_gap=0.2,                  # [est] each stub stops this short of the middle: the M6 clamps the cheeks onto the profile
    m6_hole=6.4,                   # [spec] M6 clearance through cheek and stub
    m6_d=6.0, m6_pitch=1.0,        # [spec] M6 coarse (ISO 261): the second version's printed thread
    thread_clr=0.2,                # [est] printed thread this much over size on both diameters (printed holes come out small)
    cb_d=11.0,                     # [est] counterbore for the T-nut M6's head (ISO 7380 dk 10.5, DIN 912 dk 10; as the M6 counterbore elsewhere)
    cb_floor=2.0,                  # builder 2026-12-20: the head rests 2 mm above the profile's face (counterbore depth t - this)
    eye_r=9.0,                     # [est] material round the axle at the top
)
p = type('P', (), P)


def box(x0, x1, y0, y1, z0, z1):
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def cylx(dia, x0, x1, y=0.0, z=0.0):
    return Part.makeCylinder(dia / 2, x1 - x0, V(x0, y, z), V(1, 0, 0))


def thread_m6(x0, x1, z):
    """The cut for the printed right-hand M6 internal thread along x from x0 to x1 at height z (printed_thread.py).
    Cut in segments of whole pitches (the helix keeps its phase): printed_thread's fuse fails from about 26 mm length
    (one cut of 26.01 mm gave an invalid or unchanged solid)."""
    seg = 13 * p.m6_pitch
    cuts, a = [], 0.0
    while a < x1 - x0:
        b = x1 - x0 if x1 - x0 - (a + seg) < p.m6_pitch else a + seg   # no sliver of a last segment
        c = internal_thread(p.m6_d, p.m6_pitch, b - a, p.thread_clr)
        c.rotate(V(0, 0, 0), V(0, 1, 0), 90)               # z -> x
        c.translate(V(x0 + a, 0, z))
        cuts.append(c)
        a = b
    return cuts


drum_len = d.flank_root + (d.sp_w + 2 * d.play) + d.flank_root   # spring_drum.py body length h
xi = p.prof / 2                                # cheek's inner face = the profile's side face
xd = drum_len / 2 + p.boss_play                # shoulder face
za = d.flank_d / 2 + p.flank_clear             # axle above the profile's top
z0, z1 = p.slot_z - p.below, za + p.eye_r
assert xd < xi, "the drum fits between the cheeks"

plate = box(xi, xi + p.t, -p.w / 2, p.w / 2, z0, za)
plate = plate.fuse(cylx(2 * p.eye_r, xi, xi + p.t, 0, za).common(box(xi, xi + p.t, -p.w / 2, p.w / 2, za, z1)))
# rib: fills the slot opening at the face, 2.5 deep; M6 through its middle into a T-nut
zt = p.slot_z + (p.slot_w - p.slot_fit) / 2    # upper edge of the opening
zb = p.slot_z - (p.slot_w - p.slot_fit) / 2    # lower edge
rib = box(xi - p.rib_d, xi + 0.01, -p.w / 2, p.w / 2, zb, zt)
shoulder = cylx(p.shoulder_d, xd, xi + 0.01, 0, za)
stub = cylx(d.axle_d - p.stub_fit, p.stub_gap, xd + 0.01, 0, za)
cheek = plate.fuse(rib).fuse(shoulder).fuse(stub)
blank = cheek.cut(cylx(p.m6_hole, xi - p.rib_d - 1, xi + p.t + 1, 0, p.slot_z))
blank = blank.cut(cylx(p.cb_d, xi + p.cb_floor, xi + p.t + 1, 0, p.slot_z))   # flat counterbore: the T-nut M6 gets 4 mm nearer
assert p.slot_z - p.cb_d / 2 - 2.0 >= z0, "wall under the counterbore"
cheek = blank.cut(cylx(p.m6_hole, 0, xi + p.t + 1, 0, za))
tc = thread_m6(0, xi + p.t + 0.01, za)
cheek_m6 = blank
for c in tc:
    cheek_m6 = cheek_m6.cut(c)
assert cheek_m6.isValid() and cheek_m6.Volume > cheek.Volume, "thread cut"

assert p.slot_z - p.m6_washer / 2 >= z0, "washer on the plate"
cheek = cheek.removeSplitter()

assert p.shoulder_d < (d.brg_od - d.brg_fit) - 2 * 1.6, "shoulder stays off the outer ring"
bolt = 2 * (xi + p.t)
print("T-nut M6: counterbore %.0f x %.1f deep, head rests %.1f above the profile, grip to the rib's end %.1f mm" % (p.cb_d, p.t - p.cb_floor, p.cb_floor, p.cb_floor + p.rib_d))
print("cheek %.0f x %.0f, %.0f thick; rib %.1f high (opening %.1f), %.1f deep (lip %.1f, TBD); M6 into a T-nut %.0f below the profile's top; axle %.1f above it"
      % (p.w, z1 - z0, p.t, zt - zb, p.slot_w, p.rib_d, p.lip_t, -p.slot_z, za))
print("shoulder %.0f, %.2f high (drum %.1f long, %.1f play per side); stub 10 x %.1f, %.1f gap in the middle; M6 bolt: %.0f mm grip, about %.0f to %.0f long with washer and nut"
      % (p.shoulder_d, xi - xd, drum_len, p.boss_play, xd - p.stub_gap, 2 * p.stub_gap, bolt, bolt + 8, bolt + 12))
bb = cheek.BoundBox
print("cheek %.1f x %.1f x %.1f mm, %.2f cm3; print 2 plain, or 1 plain + 1 M6 (stub wall %.2f, under the printed thread %.2f)" % (bb.XLength, bb.YLength, bb.ZLength, cheek.Volume / 1000,
      (d.axle_d - p.stub_fit - p.m6_hole) / 2, (d.axle_d - p.stub_fit - p.m6_d - p.thread_clr) / 2))

out = os.path.dirname(os.path.abspath(__file__))
doc = App.newDocument('SpringFork')
o = doc.addObject('Part::Feature', 'Cheek'); o.Shape = cheek
o6 = doc.addObject('Part::Feature', 'Cheek_M6'); o6.Shape = cheek_m6.rotated(V(0, 0, 0), V(0, 0, 1), 180)   # turned, not mirrored: stays right-hand
# not printed: the profile, the M6 and the drum, for the eye
ref = box(-p.prof / 2, p.prof / 2, -40, 40, -p.prof, 0)
for s in (-1, 1):
    ref = ref.cut(box(s * p.prof / 2 - 3, s * p.prof / 2 + 3, -41, 41, p.slot_z - p.slot_w / 2, p.slot_z + p.slot_w / 2))
doc.addObject('Part::Feature', 'Profile_reference').Shape = ref
doc.addObject('Part::Feature', 'Bolt_reference').Shape = cylx(6.0, -xi - p.t - 4, xi + p.t + 6, 0, za)
doc.addObject('Part::Feature', 'Drum_reference').Shape = cylx(d.flank_d, -drum_len / 2, drum_len / 2, 0, za).cut(cylx(d.axle_d + 1, -30, 30, 0, za))
doc.recompute()
doc.saveAs(os.path.join(out, 'spring-fork.FCStd'))
Part.export([o], os.path.join(out, 'spring-fork-cheek.step'))
cheek_m6.exportStep(os.path.join(out, 'spring-fork-cheek-m6.step'))
