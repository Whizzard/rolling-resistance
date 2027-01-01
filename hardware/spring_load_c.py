#!/usr/bin/env python3
"""Wheel load by springs + actuator, option C, side view with dimensions (builder 2026-12-23, updated 2027-01-01).
Concept sketch, mm; options A-D in spring_load_concept.py.

State of the decisions (builder, up to 2027-01-01):
  - springs: 2 x Sist-Parts Druckfeder Nr. 455 (3.2 x 35.2 x 280 mm, eBay 233187964879), IN SERIES on one rod,
    centring washer between them, guided on a tube hanging from the top plate, not cut, NO preload;
  - the fork beams end just in front of the drum; a 40 x 5 aluminium flat bar on edge, screwed to their end faces,
    is the cross bar; on its front a tab on a rubber-metal bush carries the rod (the tire runout swings it at 1/rev);
  - the actuator (eBay 860139776183, 12 V, 500 mm stroke, 30 mm/s, 250 N, end switch) pulls the rod down: spring
    on the tab -> wheel load; it pushes up: the stop nut under the tab lifts the arm. Its foot pivots on a clevis
    (the tab moves 43 mm towards the pivot over the full lift), clamped on a post at a height set per wheel size;
  - homing on the end switch, contact and load timed by the wheel load cells.

Frame from docs/08-stand.md §2.1/§3 (drawing of 2026-10/11, not re-measured), drum 2.0 r 467 (config), a 205
(config LOAD_ARM_A_M), empty load 7 kg at the axle (LOAD_EMPTY_KG 6.97). Values marked [est] are estimates; the
spring rate is NOT stated by the seller (coils counted on the photo), the actuator's retracted length is TBD.

    .venv/bin/python hardware/spring_load_c.py

Produces hardware/spring-load-c.pdf and .png.
"""
import math
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle, Polygon

G = 9.81
# frame (docs/08-stand.md)
FLOOR_Z, DRUM_Z, DRUM_R = 40, 550, 467            # floor beam top, drum axis, drum 2.0 radius
MAST_X, MAST_TOP, PROF = -240, 1200, 40            # mast axis and head, item 40 profile
SLIDER_L, SLIDER_TRAVEL = 550, 195
CASTER_X = (-360, 560)                             # cross beams with casters
# arm
A_ARM = 205                                        # pivot -> axle (config LOAD_ARM_A_M)
PIV_X = -A_ARM
BEAM_Z0 = 30                                       # axle axis -> profile underside (wheel_load_cells.py prof_z0)
BEAM_END_X = 500                                   # fork beams cut here [est]: drum edge 467 + clearance
BEAM_OLD_L = 950                                   # today's fork beams (08-stand §2.1)
BAR_T = 5                                          # 40 x 5 flat bar on the end faces
ROD_X = 530                                        # rod axis: tab 25 mm in front of the flat bar [est]
M_EMPTY = 7.0                                      # kg at the axle
# springs: 2 x Nr. 455 in series, rate [est] from d 3.2, Dm 32, about 16 active coils, G 81.5 GPa
D_WIRE, D_MEAN, N_ACT, L_FREE = 3.2, 32.0, 16, 280.0
K_ONE = 81500 * D_WIRE ** 4 / (8 * D_MEAN ** 3 * N_ACT)   # N/mm per spring
K_ROD = K_ONE / 2                                  # two in series
WASHER = 5                                         # centring washer between them [est]
# actuator (listing)
STROKE, SPEED, F_ACT = 500.0, 30.0, 250.0
BODY_L = 600                                       # drawn only: retracted length TBD (not in the listing)
# operation
LIFT = 70.0                                        # at the axle (builder: > 50 mm)
GAP = 30.0                                         # rod travel reserve below the load point
LOADS = (30.0, 52.0, 60.0)                         # kg at the drum: range, top with margin, cell limit [est]
WHEELS = ((622, 368, "-"), (349, 205, "--"))       # ISO, tire radius (622-57 from 08-stand §3; 349 [est])

q = (ROD_X - PIV_X) / A_ARM
k_axle = K_ROD * q * q
def f_rod(kg): return (kg - M_EMPTY) * G / q
s = {kg: f_rod(kg) / K_ROD for kg in LOADS}
rod_lift = q * LIFT
stroke_use = rod_lift + s[LOADS[-1]] + GAP
theta = math.asin(LIFT / A_ARM)
dx_tab = (ROD_X - PIV_X) * (1 - math.cos(theta))
stack_free = 2 * L_FREE + WASHER

C_ARM, C_SPR, C_ACT, C_STAND, C_DIM, C_NOTE = "#2b3a46", "#2f6f99", "#c0392b", "#8a96a0", "#6b4fa0", "#51606d"
fig, ax = plt.subplots(figsize=(12, 15))


def dim(x1, z1, x2, z2, text, off=0.0, horiz=True, fs=7.5):
    """Dimension line with arrows, text at the middle; off shifts it perpendicular."""
    if horiz:
        z1 = z2 = z1 + off
    else:
        x1 = x2 = x1 + off
    ax.annotate("", xy=(x1, z1), xytext=(x2, z2), arrowprops=dict(arrowstyle="<->", color=C_DIM, lw=0.9))
    xm, zm = (x1 + x2) / 2, (z1 + z2) / 2
    ax.text(xm, zm + (8 if horiz else 0), text, color=C_DIM, fontsize=fs, ha="center" if horiz else "left",
            va="bottom" if horiz else "center", rotation=0, bbox=dict(fc="white", ec="none", pad=0.5))


def spring(x, z0, z1, n, w=17.6, **kw):
    zs = [z0 + (z1 - z0) * i / (2 * n) for i in range(2 * n + 1)]
    xs = [x + (w if i % 2 else -w) * (0 < i < 2 * n) for i in range(2 * n + 1)]
    ax.plot(xs, zs, color=C_SPR, lw=1.4, **kw)


# floor, beams, casters
ax.plot([-450, 650], [FLOOR_Z, FLOOR_Z], color=C_STAND, lw=5, alpha=.6)
for cx in CASTER_X:
    ax.add_patch(Rectangle((cx - 20, FLOOR_Z - 40), 40, 40, fc="#c3ccd4", ec=C_STAND))
    ax.add_patch(Circle((cx, FLOOR_Z - 60), 18, fill=False, ec=C_STAND))
ax.text(-440, FLOOR_Z + 12, "floor beam, z 40", fontsize=7.5, color=C_STAND)
# mast, diagonal, drum
ax.add_patch(Rectangle((MAST_X - PROF / 2, FLOOR_Z), PROF, MAST_TOP - FLOOR_Z, fc="#e4e8ec", ec=C_STAND))
ax.plot([232, -200], [60, 1180], color=C_STAND, lw=2, alpha=.5)
ax.text(120, 330, "diagonal", rotation=69, fontsize=7.5, color=C_STAND)
ax.text(-270, 120, "mast and diagonal\nbeside the drum (y -230)", fontsize=7, color=C_STAND, ha="right")
ax.add_patch(Circle((0, DRUM_Z), DRUM_R, fill=False, ec=C_STAND, lw=1.8))
ax.plot([0], [DRUM_Z], "+", color=C_STAND, ms=10)
ax.text(0, DRUM_Z - 60, "drum 2.0\nØ 934", ha="center", fontsize=8, color=C_STAND)

for iso, r, ls in WHEELS:
    main = ls == "-"
    axle_z = DRUM_Z + DRUM_R + r
    bz0 = axle_z + BEAM_Z0
    piv_z = bz0
    lw = 1.6 if main else 1.0
    ax.add_patch(Circle((0, axle_z), r, fill=False, ec=C_ARM, lw=lw, ls=ls))
    ax.plot([0], [axle_z], "o", color=C_ARM, ms=4 if main else 3)
    # fork beam (cut) and the old length
    ax.add_patch(Rectangle((PIV_X - 40, bz0), BEAM_END_X - PIV_X + 40, PROF, fc="#d6dde3" if main else "none",
                           ec=C_ARM, lw=lw, ls=ls))
    ax.plot([PIV_X], [piv_z + PROF / 2], "o", color=C_ARM, ms=7 if main else 5)
    # slider on the mast's front face, pivot near its top
    sl_top = piv_z + PROF + 20
    ax.add_patch(Rectangle((MAST_X + PROF / 2, sl_top - SLIDER_L), 30, SLIDER_L, fc="none", ec=C_ARM, lw=1, ls=ls))
    if not main:
        ax.text(PIV_X - 60, bz0 + 10, "349", fontsize=7.5, color=C_ARM, ha="right")
        continue
    # ---- 622 in detail ----
    ax.text(0, axle_z + r + 15, "622 wheel (r 368), loaded", ha="center", fontsize=8, color=C_ARM)
    ax.add_patch(Rectangle((BEAM_END_X, bz0), BEAM_OLD_L - (BEAM_END_X - PIV_X + 40), PROF, fc="none",
                           ec=C_STAND, lw=1, ls=":"))
    ax.text(BEAM_END_X + 60, bz0 + PROF + 8, "today's beam to 950, cut off", fontsize=7, color=C_STAND)
    ax.text(PIV_X - 10, piv_z + PROF + 38, "pivot", fontsize=8, color=C_ARM, ha="center")
    ax.text(MAST_X - 30, sl_top - SLIDER_L / 2, "slider %d\ntravel %d" % (SLIDER_L, SLIDER_TRAVEL),
            fontsize=7.5, color=C_ARM, ha="right", va="center")
    ax.text(MAST_X - 30, 700, "mast", fontsize=8, color=C_STAND, ha="right")
    # flat bar and tab
    ax.add_patch(Rectangle((BEAM_END_X, bz0), BAR_T, PROF, fc=C_ARM, ec=C_ARM))
    tab_z = bz0 + PROF / 2
    ax.add_patch(Polygon([(BEAM_END_X + BAR_T, tab_z - 8), (ROD_X + 22, tab_z - 8), (ROD_X + 22, tab_z + 8),
                          (BEAM_END_X + BAR_T, tab_z + 8)], fc="#d6dde3", ec=C_ARM))
    ax.add_patch(Circle((BEAM_END_X + 14, tab_z), 7, fc="#222", ec="#222"))
    ax.text(ROD_X + 45, bz0 - 125, "flat bar 40 x 5 on the beam end faces (M8)\n"
            "tab on a rubber-metal bush", fontsize=7.5, color=C_ARM, ha="left", va="top")
    # spring stack, loaded at LOADS[1]
    l_load = stack_free - s[LOADS[1]]
    z_sp0 = tab_z + 8
    z_mid = z_sp0 + l_load / 2
    z_top = z_sp0 + l_load
    spring(ROD_X, z_sp0, z_mid - WASHER / 2, 9)
    spring(ROD_X, z_mid + WASHER / 2, z_top, 9)
    ax.plot([ROD_X - 24, ROD_X + 24], [z_mid, z_mid], color=C_SPR, lw=3)
    ax.plot([ROD_X - 30, ROD_X + 30], [z_top + 4, z_top + 4], color=C_ACT, lw=4)
    tube_l = 0.9 * (stack_free - s[LOADS[-1]])
    ax.plot([ROD_X + 9, ROD_X + 9], [z_top, z_top - tube_l], color=C_ACT, lw=1, ls="--")
    ax.text(ROD_X + 45, z_top + 4, "top plate + nut", va="center", fontsize=7.5, color=C_ACT)
    ax.text(ROD_X + 45, z_top - 60, "guide tube on the rod\n(%.0f, ends above the tab)" % tube_l,
            fontsize=7, color=C_ACT, va="center")
    ax.text(ROD_X + 45, z_mid, "centring washer", va="center", fontsize=7.5, color=C_SPR)
    ax.text(ROD_X - 40, z_mid + 90, "2 x Nr. 455 in series\n3.2 x 35.2 x 280\nno preload",
            fontsize=7.5, color=C_SPR, ha="right")
    # rod, stop nut, actuator
    z_nut = tab_z - 8 - s[LOADS[1]]
    ax.plot([ROD_X - 12, ROD_X + 12], [z_nut, z_nut], color=C_ACT, lw=4)
    ax.text(ROD_X + 45, z_nut, "stop nut (lifts when pushed)", va="center", fontsize=7.5, color=C_ACT)
    act_top = z_nut - 80
    act_bot = act_top - BODY_L
    ax.plot([ROD_X, ROD_X], [act_top, z_top + 12], color=C_ACT, lw=2.2)
    ax.add_patch(Rectangle((ROD_X - 22, act_bot), 44, BODY_L, fc="#f3d9d5", ec=C_ACT, lw=1.4))
    ax.text(ROD_X, (act_top + act_bot) / 2, "actuator\n500 stroke\n30 mm/s\n250 N\nend switch",
            ha="center", va="center", fontsize=7, color=C_ACT)
    ax.add_patch(Circle((ROD_X, act_bot - 12), 8, fill=False, ec=C_ACT, lw=1.5))
    post_x = ROD_X + 60
    ax.add_patch(Rectangle((post_x - 20, FLOOR_Z), PROF, act_bot + 60 - FLOOR_Z, fc="#e4e8ec", ec=C_STAND))
    ax.plot([ROD_X, post_x - 20], [act_bot - 12, act_bot - 12], color=C_ACT, lw=3)
    ax.text(post_x + 30, act_bot - 12, "clevis foot, clamp\nheight per wheel size", fontsize=7.5,
            color=C_STAND, va="center")
    ax.text(post_x + 30, FLOOR_Z + 120, "post on the front\ncross beam", fontsize=7.5, color=C_STAND)
    # lifted arm, dotted
    pz = piv_z + PROF / 2
    for sgn in (0,):
        ex, ez = ROD_X - PIV_X, 0.0
        x2 = PIV_X + ex * math.cos(theta)
        z2 = pz + ex * math.sin(theta)
        ax.plot([PIV_X, x2], [pz, z2], color=C_ARM, lw=1, ls=":")
        ax.text(x2 - 60, z2 + 25, "lifted %.0f at the axle (%.0f°):\nrod +%.0f, tab %.0f towards the pivot"
                % (LIFT, math.degrees(theta), rod_lift, dx_tab), fontsize=7, color=C_ARM, ha="right")
    # ---- dimensions ----
    dim(PIV_X, pz, 0, pz, "a = %d" % A_ARM, off=-75)
    dim(0, pz, ROD_X, pz, "%d" % ROD_X, off=-75)
    dim(PIV_X, pz, ROD_X, pz, "%d  (q = %.2f)" % (ROD_X - PIV_X, q), off=-115)
    dim(0, DRUM_Z, DRUM_R, DRUM_Z, "r 467")
    dim(DRUM_R, DRUM_Z - 120, ROD_X, DRUM_Z - 120, "%d" % (ROD_X - DRUM_R), fs=7)
    dim(-420, FLOOR_Z, -420, DRUM_Z, "550", horiz=False)
    dim(-420, DRUM_Z, -420, axle_z, "%d" % (axle_z - DRUM_Z), horiz=False)
    dim(ROD_X - 70, z_sp0, ROD_X - 70, z_top, "%.0f loaded\n(%.0f free)" % (l_load, stack_free),
        horiz=False, off=-45, fs=7)
    dim(ROD_X + 200, z_nut, ROD_X + 200, tab_z - 8, "%.0f" % s[LOADS[1]], horiz=False, fs=7)
    ax.text(ROD_X + 240, (z_nut + tab_z) / 2 - 10, "spring travel\nat %.0f kg" % LOADS[1], fontsize=6.5,
            color=C_DIM)
    ax.text(-440, axle_z + 10, "axle z %.0f" % axle_z, fontsize=7, color=C_ARM)
    ax.text(ROD_X - 20, z_top + 40, "top z %.0f, lifted %.0f" % (z_top, z_top + rod_lift), fontsize=7,
            color=C_ACT, ha="right")

lines = ["Lever q = %.2f (rod %d from the pivot, axle %d)" % (q, ROD_X - PIV_X, A_ARM),
         "Springs 2 x Nr. 455 in series: %.2f N/mm at the rod [est, %.1f N/mm each, %d active coils counted on the photo],"
         % (K_ROD, K_ONE, N_ACT),
         "  %.1f N/mm at the axle = %.2f kg per mm tire deflection; stack %.0f free, no preload" % (k_axle, k_axle / G, stack_free)]
for kg in LOADS:
    lines.append("  %2.0f kg on the drum: rod %3.0f N, spring travel %3.0f mm" % (kg, f_rod(kg), s[kg]))
lines += ["Actuator stroke at %.0f kg: lift %.0f + spring %.0f + reserve %.0f = %.0f of %.0f mm  (%.0f s at %.0f mm/s)"
          % (LOADS[-1], rod_lift, s[LOADS[-1]], GAP, stroke_use, STROKE, stroke_use / SPEED, SPEED),
          "Actuator force at %.0f kg: %.0f N of %.0f (80 %% = %.0f N)" % (LOADS[-1], f_rod(LOADS[-1]), F_ACT, 0.8 * F_ACT),
          "Limit: wheel load cells 2 x 40 kg -> about 60 kg on the drum [est]",
          "Frame from 08-stand (drawing, not re-measured); actuator retracted length TBD, body drawn %d" % BODY_L]
ax.text(-540, -140, "\n".join(lines), fontsize=8, color=C_NOTE, va="top", family="monospace",
        bbox=dict(fc="white", ec="#d6dde3"))
ax.set_title("Wheel load by springs + actuator, option C, side view (mm)  ·  As of 2027-01-01\n"
             "Source: hardware/spring_load_c.py  ·  622 wheel solid (loaded at %.0f kg), 349 dashed" % LOADS[1],
             fontsize=11)
ax.set_xlim(-560, 1000); ax.set_ylim(-470, 2150); ax.set_aspect("equal"); ax.axis("off")
fig.tight_layout()
fig.savefig("hardware/spring-load-c.pdf")
fig.savefig("hardware/spring-load-c.png", dpi=110)
print("q %.2f  k_rod %.2f  k_axle %.1f  s %s  stroke %.0f  dx_tab %.0f" % (q, K_ROD, k_axle, s, stroke_use, dx_tab))
