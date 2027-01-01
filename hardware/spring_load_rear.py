#!/usr/bin/env python3
"""Wheel load by springs + actuator BEHIND the pivot, pushing (option E, builder 2027-01-01), side view with
dimensions. Concept sketch, mm; option C (in front of the drum, pulling) in spring_load_c.py, A-D in
spring_load_concept.py.

  - the pivot moves closer to the axle (a 150 instead of 205) and the fork beams run on behind it; their rear
    end faces carry a 40 x 5 aluminium flat bar, behind it the tab on a PTFE-lined spherical plain bearing (it turns 28 deg over the lift and swings
    with the tire runout), b 400 behind the pivot;
  - spring: ONE Sist-Parts Nr. 455, no preload, UNDER the tab on a lower plate fixed to the rod, guided by a
    tube standing on that plate; two in series (565 mm) put the actuator below the floor (builder 2027-01-01);
  - the actuator (500 mm, 250 N, end switch) pushes the rod up: the springs push the tab up, the front goes down
    -> wheel load; it pulls down: the stop nut above the tab pulls the rear down -> wheel lifted;
  - the actuator is EXTENDED under load and retracted when lifted; it hangs from a trunnion clamp at the top of
    its body (builder 2027-01-01) on a bracket fixed to the slider, so it moves with the wheel size (no clamp
    height), and swings freely below (the tab moves towards the pivot over the lift);
  - the slider sits left of the mast, away from the drum (builder 2027-01-01); a bracket carries the pivot.
The fork beams pass the mast beside it (beams y +-100, mast y -230). a 150 is less than the 622 tire radius:
the pivot shaft must not cross the wheel plane, as today with a 205.
The forward ends of the beams only need to reach the wheel load cells just ahead of the axle [est].

    .venv/bin/python hardware/spring_load_rear.py

Produces hardware/spring-load-rear.pdf and .png.
"""
import math
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle, Polygon
from sketch_util import (DRUM_GAP, spring, G, PROF, SLIDER_X, SLIDER_L, BEAM_Z0, M_EMPTY, K_ONE, WASHER, L_FREE, N_ACT, STROKE,
                         SPEED, F_ACT, BODY_L, LIFT, GAP, LOADS, WHEELS, C_ARM, C_SPR, C_ACT, C_STAND, C_NOTE, C_DIM,
                         DRUM_Z, DRUM_R, FLOOR_Z, axle_z, lever, dim, spring_stack, frame, slider)

A_ARM = 150                                        # pivot -> axle, moved closer (builder 2027-01-01, value [est])
B_ROD = 400                                        # pivot -> rod behind it [est]
PIV_X = -A_ARM
ROD_X = PIV_X - B_ROD
BAR_T = 5                                          # 40 x 5 flat bar on the rear end faces
BAR_X = ROD_X + 30                                 # rear end faces of the beams, tab 30 behind [est]
BEAM_FRONT_X = 60                                  # beam front ends just past the axle (wheel load cells) [est]
K_ROD = K_ONE                                      # one spring
ROD_EYE = 40                                       # rod eye above the body top when retracted [est]
ROD_LOW = 60                                       # rod from the lower plate down to the rod eye [est]

q, theta, dx_tab = lever(ROD_X, A_ARM)
k_axle = K_ROD * q * q
def f_rod(kg): return (kg - M_EMPTY) * G / q
s = {kg: f_rod(kg) / K_ROD for kg in LOADS}
rod_lift = q * LIFT
stroke_use = rod_lift + s[LOADS[-1]] + GAP
stack_free = L_FREE

BOT = []
fig, ax = plt.subplots(figsize=(12, 13))
frame(ax, x0=-700)

for iso, r, ls in WHEELS:
    main = ls == "-"
    az = axle_z(r)
    bz0 = az + BEAM_Z0
    pz = bz0 + PROF / 2
    lw = 1.6 if main else 1.0
    ax.add_patch(Circle((0, az), r, fill=False, ec=C_ARM, lw=lw, ls=ls))
    ax.plot([0], [az], "o", color=C_ARM, ms=4 if main else 3)
    ax.add_patch(Rectangle((BAR_X, bz0), BEAM_FRONT_X - BAR_X, PROF, fc="#d6dde3" if main else "none",
                           ec=C_ARM, lw=lw, ls=ls))
    sl_top = slider(ax, bz0, ls, label=main)
    ax.plot([SLIDER_X, PIV_X], [pz, pz], color=C_ARM, lw=3 if main else 1.5, ls=ls)
    ax.plot([PIV_X], [pz], "o", color=C_ARM, ms=7 if main else 5)
    # tab, springs under it, rod, actuator on its frame from the slider
    tab_z = pz
    l_load = stack_free - s[LOADS[1]]
    z_plate = tab_z - 8 - l_load
    ext = rod_lift + s[LOADS[1]]                   # extension under load: lift + spring travel from retracted
    eye_z = z_plate - ROD_LOW
    act_top = eye_z - ROD_EYE - ext                # trunnion at the body top
    act_bot = act_top - BODY_L
    BOT.append(act_bot)
    sl_bot = sl_top - SLIDER_L
    fx = ROD_X + 50
    ax.plot([SLIDER_X - PROF / 2, fx, fx, ROD_X + 22], [sl_bot + 20, sl_bot + 20, act_top, act_top],
            color=C_STAND if main else C_STAND, lw=4 if main else 1.5, ls=ls, alpha=.8)
    if not main:
        ax.text(PIV_X + 20, bz0 - 25, "349", fontsize=7.5, color=C_ARM)
        continue
    # ---- 622 in detail ----
    ax.text(0, az + r + 15, "622 wheel (r 368), loaded", ha="center", fontsize=8, color=C_ARM)
    ax.text(PIV_X, pz + 40, "pivot", fontsize=8, color=C_ARM, ha="center")
    ax.add_patch(Rectangle((BAR_X - BAR_T, bz0), BAR_T, PROF, fc=C_ARM, ec=C_ARM))
    ax.add_patch(Polygon([(BAR_X - BAR_T, tab_z - 8), (ROD_X - 22, tab_z - 8), (ROD_X - 22, tab_z + 8),
                          (BAR_X - BAR_T, tab_z + 8)], fc="#d6dde3", ec=C_ARM))
    ax.add_patch(Circle((BAR_X - 14, tab_z), 6, fc="#222", ec="#222"))
    spring(ax, ROD_X, z_plate, z_plate + l_load, 9)
    z_mid = z_plate + l_load / 2
    ax.plot([ROD_X - 30, ROD_X + 30], [z_plate - 4, z_plate - 4], color=C_ACT, lw=4)
    tube_l = 0.9 * (stack_free - s[LOADS[-1]])
    ax.plot([ROD_X - 9, ROD_X - 9], [z_plate, z_plate + tube_l], color=C_ACT, lw=1, ls="--")
    z_nut = tab_z + 8 + s[LOADS[1]]
    ax.plot([ROD_X, ROD_X], [act_top, z_nut + 25], color=C_ACT, lw=2.2)
    ax.plot([ROD_X], [eye_z], "o", color=C_ACT, ms=5)
    ax.plot([ROD_X - 12, ROD_X + 12], [z_nut, z_nut], color=C_ACT, lw=4)
    ax.add_patch(Rectangle((ROD_X - 22, act_bot), 44, BODY_L, fc="#f3d9d5", ec=C_ACT, lw=1.4))
    ax.text(ROD_X, (act_top + act_bot) / 2, "actuator\n500 stroke\n30 mm/s\n250 N\nend switch",
            ha="center", va="center", fontsize=7, color=C_ACT)
    ax.add_patch(Circle((ROD_X, act_top - 15), 8, fc="white", ec=C_ACT, lw=1.5))
    # labels, left side
    lx = ROD_X - 90
    ax.text(lx, z_nut + 30, "stop nut (pulls the rear down: lift)", ha="right", va="center", fontsize=7.5,
            color=C_ACT)
    ax.text(lx, tab_z + 20, "tab, PTFE spherical bearing\nflat bar 40 x 5 on the beam ends (M8)", ha="right",
            va="center", fontsize=7.5, color=C_ARM)
    ax.text(lx, z_mid - 5, "1 x Nr. 455 (3.2 x 35.2 x 280)\nno preload, pushes up", ha="right", va="center",
            fontsize=7.5, color=C_SPR)
    ax.text(lx, z_plate + 35, "guide tube on the plate (%.0f)" % tube_l, ha="right", va="center", fontsize=7.5,
            color=C_SPR)
    ax.text(lx, z_plate - 10, "lower plate + nut on the rod", ha="right", va="center", fontsize=7.5, color=C_ACT)
    ax.text(ROD_X - 40, act_top - 30, "trunnion clamp at the body top,\nbracket from the slider\n(moves with the "
            "wheel size);\nbody hangs free\n\nextended %.0f at %.0f kg,\nretracted when lifted" % (ext, LOADS[1]),
            ha="right", va="top", fontsize=7.5, color=C_STAND)
    # lifted arm, dotted: front up, rear down
    xr = PIV_X - B_ROD * math.cos(theta); zr = pz - B_ROD * math.sin(theta)
    xf = PIV_X + A_ARM * math.cos(theta); zf = pz + A_ARM * math.sin(theta)
    ax.plot([xr, xf], [zr, zf], color=C_ARM, lw=1, ls=":")
    ax.text(xf + 20, zf + 10, "lifted %.0f at the axle (%.0f°):\nrod -%.0f, tab %.0f towards the pivot"
            % (LIFT, math.degrees(theta), rod_lift, dx_tab), fontsize=7, color=C_ARM)
    # dimensions
    dim(ax, ROD_X, pz, PIV_X, pz, "b = %d" % B_ROD, off=-75)
    dim(ax, PIV_X, pz, 0, pz, "a = %d" % A_ARM, off=-75)
    ax.text(-260, pz + 130, "q = b / a = %.2f" % q, fontsize=8, color=C_DIM, ha="center")
    dim(ax, 0, DRUM_Z, DRUM_R, DRUM_Z, "r 467")
    ax.text(0, 8, "drum bottom 30 above the floor", ha="center", fontsize=7, color=C_STAND)
    dim(ax, -660, 0, -660, DRUM_Z, "%d" % DRUM_Z, horiz=False)
    dim(ax, -660, DRUM_Z, -660, az, "%d" % (az - DRUM_Z), horiz=False)
    ax.text(20, az - 35, "axle z %.0f" % az, fontsize=7, color=C_ARM)
    dim(ax, ROD_X + 45, z_plate, ROD_X + 45, tab_z - 8, "%.0f loaded (%.0f free)" % (l_load, stack_free),
        horiz=False, fs=7)
    dim(ax, ROD_X + 45, tab_z + 8, ROD_X + 45, z_nut, "%.0f spring travel at %.0f kg" % (s[LOADS[1]], LOADS[1]),
        horiz=False, fs=7)
    ax.text(ROD_X + 30, z_nut + 35, "rod top z %.0f" % (z_nut + 25), fontsize=7, color=C_ACT)
    dim(ax, ROD_X, FLOOR_Z - 110, -400, FLOOR_Z - 110, "%d beyond the floor beams" % (-400 - ROD_X), fs=7)

lines = ["Lever q = b / a = %d / %d = %.2f" % (B_ROD, A_ARM, q),
         "Spring 1 x Nr. 455: %.2f N/mm at the rod [est, %d active coils counted on the photo]," % (K_ROD, N_ACT),
         "  %.1f N/mm at the axle = %.2f kg per mm tire deflection; %.0f free, no preload" % (k_axle, k_axle / G, stack_free)]
for kg in LOADS:
    lines.append("  %2.0f kg on the drum: rod %3.0f N, spring travel %3.0f mm" % (kg, f_rod(kg), s[kg]))
lines += ["Actuator stroke at %.0f kg: lift %.0f + spring %.0f + reserve %.0f = %.0f of %.0f mm  (%.0f s at %.0f mm/s)"
          % (LOADS[-1], rod_lift, s[LOADS[-1]], GAP, stroke_use, STROKE, stroke_use / SPEED, SPEED),
          "Actuator force at %.0f kg: %.0f N of %.0f (80 %% = %.0f N)" % (LOADS[-1], f_rod(LOADS[-1]), F_ACT, 0.8 * F_ACT),
          "Tab and spring ends count q^2 = %.1f x at the axle (option C: 12.9 x)" % (q * q),
          "Empty load 7 kg at the axle assumed; the beams behind the pivot lower it (TBD), the rod force rises",
          "Actuator body bottom at %.0f kg: z %.0f (622), z %.0f (349) with the body drawn %d" % (LOADS[1], BOT[0], BOT[1], BODY_L),
          "Limit: wheel load cells 2 x 40 kg -> about 60 kg on the drum [est]",
          "Frame from 08-stand (drawing, not re-measured), drum 30 above the floor (builder); actuator retracted length TBD, body drawn %d" % BODY_L]
ax.text(-690, -200, "\n".join(lines), fontsize=8, color=C_NOTE, va="top", family="monospace",
        bbox=dict(fc="white", ec="#d6dde3"))
ax.set_title("Wheel load by springs + actuator behind the pivot, pushing (option E), side view (mm)  ·  "
             "As of 2027-01-01\nSource: hardware/spring_load_rear.py  ·  622 wheel solid (loaded at %.0f kg), "
             "349 dashed" % LOADS[1], fontsize=11)
ax.set_xlim(-720, 700); ax.set_ylim(-520, 2050); ax.set_aspect("equal"); ax.axis("off")
fig.tight_layout()
fig.savefig("hardware/spring-load-rear.pdf")
fig.savefig("hardware/spring-load-rear.png", dpi=110)
print("q %.2f  k_axle %.1f  s %s  stroke %.0f  dx_tab %.0f  F60 %.0f" % (q, k_axle, s, stroke_use, dx_tab,
                                                                        f_rod(LOADS[-1])))
