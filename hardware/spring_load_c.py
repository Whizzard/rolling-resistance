#!/usr/bin/env python3
"""Wheel load by springs + actuator, option C, side view with dimensions (builder 2026-12-23, updated 2027-01-01).
Concept sketch, mm; options A-D in spring_load_concept.py.

State of the decisions (builder, up to 2027-01-01):
  - springs: 2 x Sist-Parts Druckfeder Nr. 455 (3.2 x 35.2 x 280 mm, eBay 233187964879), IN SERIES on one rod,
    centring washer between them, guided on a tube hanging from the top plate, not cut, NO preload;
  - the fork beams end just in front of the drum; a 40 x 5 aluminium flat bar on edge, screwed to their end faces,
    is the cross bar; on its front a tab on a PTFE-lined spherical plain bearing carries the rod (it turns 20 deg over the
    lift, and the tire runout swings it at 1/rev);
  - the slider sits left of the mast, away from the drum (builder 2027-01-01); a bracket carries the pivot;
  - the actuator (eBay 860139776183, 12 V, 500 mm stroke, 30 mm/s, 250 N, end switch) pulls the rod down: spring
    on the tab -> wheel load; it pushes up: the stop nut under the tab lifts the arm. Its foot pivots on a clevis
    (the tab moves 43 mm towards the pivot over the full lift), clamped on a post at a height set per wheel size;
  - homing on the end switch, contact and load timed by the wheel load cells.

Frame and parts in sketch_util.py; a 205 (config LOAD_ARM_A_M). Values marked [est] are estimates; the
spring rate is NOT stated by the seller (coils counted on the photo), the actuator's retracted length is TBD.

    .venv/bin/python hardware/spring_load_c.py

Produces hardware/spring-load-c.pdf and .png.
"""
import math
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle, Polygon
from sketch_util import (DRUM_GAP, G, PROF, SLIDER_X, BEAM_Z0, M_EMPTY, K_ONE, WASHER, L_FREE, N_ACT, STROKE, SPEED, F_ACT,
                         BODY_L, LIFT, GAP, LOADS, WHEELS, C_ARM, C_SPR, C_ACT, C_STAND, C_NOTE, C_DIM, DRUM_Z, DRUM_R,
                         FLOOR_Z, axle_z as axle_of, lever, dim, spring_stack, frame, slider)

# arm
A_ARM = 205                                        # pivot -> axle (config LOAD_ARM_A_M)
PIV_X = -A_ARM
BEAM_END_X = 500                                   # fork beams cut here [est]: drum edge 467 + clearance
BEAM_OLD_L = 950                                   # today's fork beams (08-stand §2.1)
BAR_T = 5                                          # 40 x 5 flat bar on the end faces
ROD_X = 530                                        # rod axis: tab 25 mm in front of the flat bar [est]
K_ROD = K_ONE / 2                                  # two in series

q, theta, dx_tab = lever(ROD_X, A_ARM)
k_axle = K_ROD * q * q
def f_rod(kg): return (kg - M_EMPTY) * G / q
s = {kg: f_rod(kg) / K_ROD for kg in LOADS}
rod_lift = q * LIFT
stroke_use = rod_lift + s[LOADS[-1]] + GAP
stack_free = 2 * L_FREE + WASHER

fig, ax = plt.subplots(figsize=(12, 15))
frame(ax)

for iso, r, ls in WHEELS:
    main = ls == "-"
    axle_z = axle_of(r)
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
    slider(ax, piv_z, ls, label=main)
    ax.plot([SLIDER_X, PIV_X], [piv_z + PROF / 2] * 2, color=C_ARM, lw=3 if main else 1.5, ls=ls)
    if not main:
        ax.text(PIV_X - 60, bz0 + 10, "349", fontsize=7.5, color=C_ARM, ha="right")
        continue
    # ---- 622 in detail ----
    ax.text(0, axle_z + r + 15, "622 wheel (r 368), loaded", ha="center", fontsize=8, color=C_ARM)
    ax.add_patch(Rectangle((BEAM_END_X, bz0), BEAM_OLD_L - (BEAM_END_X - PIV_X + 40), PROF, fc="none",
                           ec=C_STAND, lw=1, ls=":"))
    ax.text(BEAM_END_X + 60, bz0 + PROF + 8, "today's beam to 950, cut off", fontsize=7, color=C_STAND)
    ax.text(PIV_X - 10, piv_z + PROF + 38, "pivot", fontsize=8, color=C_ARM, ha="center")
    # flat bar and tab
    ax.add_patch(Rectangle((BEAM_END_X, bz0), BAR_T, PROF, fc=C_ARM, ec=C_ARM))
    tab_z = bz0 + PROF / 2
    ax.add_patch(Polygon([(BEAM_END_X + BAR_T, tab_z - 8), (ROD_X + 22, tab_z - 8), (ROD_X + 22, tab_z + 8),
                          (BEAM_END_X + BAR_T, tab_z + 8)], fc="#d6dde3", ec=C_ARM))
    ax.add_patch(Circle((BEAM_END_X + 14, tab_z), 7, fc="#222", ec="#222"))
    ax.text(ROD_X + 45, bz0 - 125, "flat bar 40 x 5 on the beam end faces (M8)\n"
            "tab on a PTFE spherical bearing", fontsize=7.5, color=C_ARM, ha="left", va="top")
    # spring stack, loaded at LOADS[1]
    l_load = stack_free - s[LOADS[1]]
    z_sp0 = tab_z + 8
    z_mid = spring_stack(ax, ROD_X, z_sp0, l_load)
    z_top = z_sp0 + l_load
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
    dim(ax, PIV_X, pz, 0, pz, "a = %d" % A_ARM, off=-75)
    dim(ax, 0, pz, ROD_X, pz, "%d" % ROD_X, off=-75)
    dim(ax, PIV_X, pz, ROD_X, pz, "%d  (q = %.2f)" % (ROD_X - PIV_X, q), off=-115)
    dim(ax, 0, DRUM_Z, DRUM_R, DRUM_Z, "r 467")
    ax.text(0, 8, "drum bottom 30 above the floor", ha="center", fontsize=7, color=C_STAND)
    dim(ax, DRUM_R, DRUM_Z - 120, ROD_X, DRUM_Z - 120, "%d" % (ROD_X - DRUM_R), fs=7)
    dim(ax, -420, 0, -420, DRUM_Z, "%d" % DRUM_Z, horiz=False)
    dim(ax, -420, DRUM_Z, -420, axle_z, "%d" % (axle_z - DRUM_Z), horiz=False)
    dim(ax, ROD_X - 70, z_sp0, ROD_X - 70, z_top, "%.0f loaded\n(%.0f free)" % (l_load, stack_free),
        horiz=False, off=-45, fs=7)
    dim(ax, ROD_X + 200, z_nut, ROD_X + 200, tab_z - 8, "%.0f" % s[LOADS[1]], horiz=False, fs=7)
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
          "Frame from 08-stand (drawing, not re-measured), drum 30 above the floor (builder); actuator retracted length TBD, body drawn %d" % BODY_L]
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
