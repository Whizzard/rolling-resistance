# -*- coding: utf-8 -*-
"""
Fork for the spring drum (builder 2026-12-11): two identical cheeks, one on each side face of a 40 x 40
Nut 8 aluminium profile (item), rising above its top; the spring drum (spring_drum.py) between them above
the profile.

    Cheek   a plate on the profile's side face, hung into the side slot by a hook (builder 2026-12-11: holds
            as soon as it is put on): the hook's stem goes through the slot opening, its tip drops behind the
            LOWER lip, so the cheek hangs by itself. In use the spring pulls up: the stem's top bears on the
            upper lip's edge (a positive stop), the M6 clamp keeps the cheek against the face. Put on: hook
            into the opening, let it drop. An M8 hole for a T-nut stays as an option (builder: if at all,
            one side only).
    Axle    an M6 bolt through both cheeks (builder 2026-12-11: "then M6 is enough"). Each cheek carries a
            10 mm stub for its bearing's inner ring, with a shoulder (spacer) that presses the INNER ring
            only. The stubs stop just short of each other: tightening the M6 pulls both cheeks onto the
            profile's side faces (clamp) instead of onto each other, and never loads the bearings (drum:
            outer rings on their shoulders, a little axial play).
    Fit     the profile is 40 wide, the drum 33 long: 3.5 mm per side, the shoulder bridges it.

PRINT  lying on the outer face, hook, shoulder and stub up, no support (the tip is a short overhang). PETG.

Frame: x across the profile = drum axis, x = 0 the profile's (and drum's) middle; y along the profile;
z up, z = 0 the profile's top face; the cheek on the +x side face (the other one is the same part).
Invocation:  /Applications/FreeCAD.app/Contents/Resources/bin/python hardware/spring_fork.py
Produces hardware/spring-fork.FCStd and spring-fork-cheek.step
"""
import os
import sys

sys.path.append('/Applications/FreeCAD.app/Contents/Resources/lib')
import FreeCAD as App
import Part
from FreeCAD import Vector as V

_src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'spring_drum.py')).read()
D = {}
exec(_src[_src.index('P = dict('):_src.index('p = type(')], {}, D)   # the drum's parameters: one place
d = type('D', (), D['P'])

P = dict(
    prof=40.0,                     # [spec] item profile 40 x 40, Nut 8
    slot_w=8.0,                    # [spec] Nut 8: slot opening 8 mm
    slot_z=-20.0,                  # [spec] slot in the middle of the side face
    lip_t=2.2,                     # TBD: wall (lip) thickness at the slot opening, measure on the profile; assumed
    lip_clear=0.3,                 # [est] the stem is this much longer than the lip is thick
    hook_dn=1.5,                   # [est] the tip reaches this far down behind the lower lip
    hook_t=1.6,                    # [est] tip thickness behind the lip
    hook_clear=0.4,                # [est] the stem plus the tip passes the opening with this to spare
    m8_hole=8.4,                   # [spec] M8 clearance, optional T-nut (builder: if at all, one side)
    t=6.0,                         # [est] cheek thickness
    w=30.0,                        # [est] cheek width along the profile
    below=8.0,                     # [est] cheek reaches this far below the slot's middle (short: it flexes for the nose)
    flank_clear=2.0,               # [est] the drum's flanks clear the profile's top by this
    shoulder_d=12.0,               # [est] presses the inner ring only (6800: inner ring face about 10 to 12.5 [est], outer ring from about 16)
    boss_play=0.3,                 # [est] axial play of the drum between the shoulders, per side: the bearings never bind (builder 2026-12-11; 0.1 first)
    stub_fit=0.15,                 # [est] stub under 10 mm by this: the inner ring slides on it (printed outside diameters come out large)
    stub_gap=0.2,                  # [est] each stub stops this short of the middle: the M6 clamps the cheeks onto the profile
    m6_hole=6.4,                   # [spec] M6 clearance through cheek and stub
    eye_r=9.0,                     # [est] material round the axle at the top
)
p = type('P', (), P)


def box(x0, x1, y0, y1, z0, z1):
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def cylx(dia, x0, x1, y=0.0, z=0.0):
    return Part.makeCylinder(dia / 2, x1 - x0, V(x0, y, z), V(1, 0, 0))


drum_len = d.flank_root + (d.sp_w + 2 * d.play) + d.flank_root   # spring_drum.py body length h
xi = p.prof / 2                                # cheek's inner face = the profile's side face
xd = drum_len / 2 + p.boss_play                # shoulder face
za = d.flank_d / 2 + p.flank_clear             # axle above the profile's top
z0, z1 = p.slot_z - p.below, za + p.eye_r
assert xd < xi, "the drum fits between the cheeks"

plate = box(xi, xi + p.t, -p.w / 2, p.w / 2, z0, za)
plate = plate.fuse(cylx(2 * p.eye_r, xi, xi + p.t, 0, za).common(box(xi, xi + p.t, -p.w / 2, p.w / 2, za, z1)))
# hook, drawn in use (spring pulling up): stem top on the upper lip's edge; hung on gravity the cheek
# sits hook_dn + hook_clear lower, the tip behind the lower lip
zt = p.slot_z + p.slot_w / 2                   # upper edge of the opening
stem_h = p.slot_w - p.hook_dn - p.hook_clear   # stem and tip pass the opening straight
xs = xi - (p.lip_t + p.lip_clear)              # stem's inner end = the tip's face against the lip's back
stem = box(xs, xi + 0.01, -p.w / 2, p.w / 2, zt - stem_h, zt)
tip = box(xs - p.hook_t, xs + 0.01, -p.w / 2, p.w / 2, zt - stem_h - p.hook_dn, zt)
wedge = stem.fuse(tip)
shoulder = cylx(p.shoulder_d, xd, xi + 0.01, 0, za)
stub = cylx(d.axle_d - p.stub_fit, p.stub_gap, xd + 0.01, 0, za)
cheek = plate.fuse(wedge).fuse(shoulder).fuse(stub)
cheek = cheek.cut(cylx(p.m8_hole, xi - 5, xi + p.t + 1, 0, p.slot_z))
cheek = cheek.cut(cylx(p.m6_hole, 0, xi + p.t + 1, 0, za))
cheek = cheek.removeSplitter()

assert p.shoulder_d < (d.brg_od - d.brg_fit) - 2 * 1.6, "shoulder stays off the outer ring"
bolt = 2 * (xi + p.t)
print("cheek %.0f x %.0f, %.0f thick; hook: stem %.1f high through the %.1f lip (TBD), tip %.1f down behind it, %.1f into the profile (M8 optional); axle %.1f above the profile's top (flanks clear %.1f)"
      % (p.w, z1 - z0, p.t, stem_h, p.lip_t, p.hook_dn, xi - xs + p.hook_t, za, p.flank_clear))
print("shoulder %.0f, %.2f high (drum %.1f long, %.1f play per side); stub 10 x %.1f, %.1f gap in the middle; M6 bolt: %.0f mm grip, about %.0f to %.0f long with washer and nut"
      % (p.shoulder_d, xi - xd, drum_len, p.boss_play, xd - p.stub_gap, 2 * p.stub_gap, bolt, bolt + 8, bolt + 12))
bb = cheek.BoundBox
print("cheek %.1f x %.1f x %.1f mm, %.2f cm3, print 2" % (bb.XLength, bb.YLength, bb.ZLength, cheek.Volume / 1000))

out = os.path.dirname(os.path.abspath(__file__))
doc = App.newDocument('SpringFork')
o = doc.addObject('Part::Feature', 'Cheek'); o.Shape = cheek
doc.addObject('Part::Feature', 'Cheek_mirrored').Shape = cheek.mirror(V(0, 0, 0), V(1, 0, 0))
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
