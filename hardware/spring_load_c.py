#!/usr/bin/env python3
"""Wheel load, option C as chosen (builder 2026-12-23): spring and actuator in the drum's plane, in front of
drum and wheel. Concept sketch, side view, mm; options A-D in spring_load_concept.py.

The arm (fork beams) gets a pivoting tab at x = TAB_X in front of the drum. A rod in line with the actuator
passes through a hole in the tab:
  - above the tab a compression spring on the rod, held by a plate and nut at the rod's top end and
    preloaded (start load about 28 kg): the actuator pulls the rod down, the spring presses on the tab
    -> wheel load;
  - below the tab a stop nut a little below it: the actuator pushes the rod up, the nut lifts the tab
    -> wheel off the drum (lost motion between the two).
The actuator stands on a post at the front and is clamped at a height set per wheel size (349 to 622: the
axle moves about 180 mm), so its stroke only covers lift and load.

Parts (sources in the docstrings of the parts list, 2026-12-23):
  spring    Gutekunst compression spring strand KM-3446 (d 3, De 35, Dm 32, pitch 14.8, R1 25.183 N/mm per coil,
            Fn 278.7 N), cut to N_COILS coils
  actuator  12 V linear actuator, 500 mm stroke, 30 mm/s, 250 N (eBay 860139776183, values from the listing)

Lever q = (TAB_X - pivot x) / 205 (LOAD_ARM_A_M). Spring force at the rod = load at the axle / q.

    .venv/bin/python hardware/spring_load_c.py

Produces hardware/spring-load-c.pdf and .png.
"""
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle

G = 9.81
DRUM_Z, DRUM_R, FLOOR_Z, MAST_X = 550, 465, 40, -240         # docs/08-stand.md §2, D = 930
A_ARM = 205                                                   # config.h LOAD_ARM_A_M
M_EMPTY = 7.0                                                 # kg at the axle, arm + fork + wheel (LOAD_EMPTY_KG 6.97)
LOAD_MIN, LOAD_MAX = 28.0, 52.0                               # kg at the drum, 30..50 with margin
LIFT = 70.0                                                   # mm at the axle: > 50 above the drum + tyre deflection + margin
GAP = 30.0                                                    # mm stop-nut play + margin
TAB_X = 500                                                   # clear of the drum (x 465)
R1, PITCH, D_WIRE, DE, FN = 25.183, 14.8, 3.0, 35.0, 278.7    # KM-3446
N_COILS = 30
STROKE, SPEED, F_ACT = 500.0, 30.0, 250.0                     # actuator (listing)
WHEELS = ((622, 340, "-"), (349, 200, "--"))                  # (ISO, radius drawn, line)

piv_x = -A_ARM
q = (TAB_X - piv_x) / A_ARM
R = R1 / N_COILS
L0 = N_COILS * PITCH + D_WIRE
f0 = (LOAD_MIN - M_EMPTY) * G / q
f1 = (LOAD_MAX - M_EMPTY) * G / q
s0, s1 = f0 / R, f1 / R
k_axle = R * q * q
use = q * LIFT + (s1 - s0) + GAP

C_ARM, C_SPR, C_ACT, C_STAND, C_NOTE = "#2b3a46", "#2f6f99", "#c0392b", "#8a96a0", "#51606d"
fig, ax = plt.subplots(figsize=(11, 13))

ax.add_patch(Circle((0, DRUM_Z), DRUM_R, fill=False, ec=C_STAND, lw=1.5))
ax.text(0, DRUM_Z, "drum", ha="center", va="center", color=C_STAND)
ax.plot([-430, 650], [FLOOR_Z, FLOOR_Z], color=C_STAND, lw=4, alpha=.6)
ax.plot([MAST_X, MAST_X], [FLOOR_Z, 1560], color=C_STAND, lw=3, alpha=.4)
ax.text(MAST_X - 10, 300, "mast + slider", rotation=90, ha="right", color=C_STAND, fontsize=8)

for iso, r, ls in WHEELS:
    axle_z = DRUM_Z + DRUM_R + r
    pz = axle_z + 30
    ax.add_patch(Circle((0, axle_z), r, fill=False, ec=C_STAND, lw=1, ls=ls))
    lw = 4 if ls == "-" else 2
    ax.plot([piv_x, TAB_X + 30], [pz, pz], color=C_ARM, lw=lw, ls=ls, solid_capstyle="round")
    ax.plot([0, 0], [pz, axle_z], color=C_ARM, lw=lw / 2, ls=ls)
    ax.plot([piv_x], [pz], "o", color=C_ARM, ms=7 if ls == "-" else 5)
    ax.text(TAB_X + 45, pz, "arm, %d wheel" % iso, va="center", fontsize=8, color=C_ARM)

# 622 drawn in detail, loaded
pz = DRUM_Z + DRUM_R + 340 + 30
ax.plot([piv_x], [pz], "o", color=C_ARM, ms=7)
ax.text(piv_x, pz + 30, "pivot", ha="center", fontsize=8, color=C_ARM)
# pivoting tab
ax.add_patch(Rectangle((TAB_X - 28, pz - 6), 56, 12, fc="#d6dde3", ec=C_ARM, lw=1.5))
ax.plot([TAB_X], [pz], "o", color=C_ARM, ms=4)
ax.text(TAB_X - 40, pz + 20, "pivoting tab\nwith hole", ha="right", fontsize=8, color=C_ARM)
# spring above the tab, compressed to its load length
l_load = L0 - s1
top = pz + 6 + l_load
n = 16
xs = [TAB_X + (24 if i % 2 else -24) * (0 < i < 2 * n) for i in range(2 * n + 1)]
zs = [pz + 6 + l_load * i / (2 * n) for i in range(2 * n + 1)]
ax.plot(xs, zs, color=C_SPR, lw=1.6)
ax.plot([TAB_X - 30, TAB_X + 30], [top + 4, top + 4], color=C_ACT, lw=4)
ax.text(TAB_X + 40, top + 4, "plate + nut", va="center", fontsize=8, color=C_ACT)
ax.text(TAB_X + 40, pz + l_load / 2, "compression spring\nKM-3446, %d coils\nL0 %.0f mm" % (N_COILS, L0), fontsize=8, color=C_SPR, va="center")
# rod
rod_bot = pz - 330
ax.plot([TAB_X, TAB_X], [rod_bot, top + 10], color=C_ACT, lw=2.5)
ax.plot([TAB_X - 14, TAB_X + 14], [pz - 6 - 18, pz - 6 - 18], color=C_ACT, lw=4)
ax.text(TAB_X - 22, pz - 30, "stop nut\n(gap: lifts when pushed)", ha="right", va="top", fontsize=8, color=C_ACT)
# actuator on a post, height clamp
body_top = rod_bot
body_bot = body_top - 560
ax.add_patch(Rectangle((TAB_X - 20, body_bot), 40, body_top - body_bot, fc="#f3d9d5", ec=C_ACT, lw=1.5))
ax.text(TAB_X - 30, (body_top + body_bot) / 2, "actuator 500 mm, 30 mm/s, 250 N", rotation=90,
        ha="right", va="center", fontsize=8, color=C_ACT)
post_x = TAB_X + 60
ax.plot([post_x, post_x], [FLOOR_Z, body_top + 60], color=C_STAND, lw=6, alpha=.7)
for zc in (body_bot + 40, body_top - 40):
    ax.add_patch(Rectangle((TAB_X + 20, zc - 12), post_x - TAB_X - 14, 24, fc="#c3ccd4", ec=C_STAND))
ax.annotate("", xy=(post_x + 30, body_bot + 180), xytext=(post_x + 30, body_bot),
            arrowprops=dict(arrowstyle="<->", color=C_STAND, lw=1.5))
ax.text(post_x + 40, body_bot + 90, "clamp height\nper wheel size\n(180 mm, 349 ... 622)", fontsize=8, color=C_STAND, va="center")
ax.text(post_x + 10, FLOOR_Z + 15, "post on the front\nfloor beams", fontsize=8, color=C_STAND)

txt = ("Lever q = %.2f (tab at x = %d, pivot at %d; axle 205)\n"
       "Spring KM-3446 cut to %d coils: L0 %.0f mm, R %.2f N/mm (%.1f N/mm at the axle = %.1f kg per mm tyre)\n"
       "  %0.f kg load: %.0f N, compressed %.0f mm (preload)    %0.f kg: %.0f N, compressed %.0f mm    Fn %.0f N at %.0f mm\n"
       "Actuator stroke used: lift %.0f + load %.0f + gap %.0f = %.0f mm of %.0f  (lift %.0f s, load %.0f s at %.0f mm/s)\n"
       "Actuator force: pull at most %.0f N of %.0f; push to lift about %.0f N (arm and wheel)"
       % (q, TAB_X, piv_x, N_COILS, L0, R, k_axle, k_axle / G, LOAD_MIN, f0, s0, LOAD_MAX, f1, s1, FN, FN / R,
          q * LIFT, s1 - s0, GAP, use, STROKE, q * LIFT / SPEED, (s1 - s0) / SPEED, SPEED, f1, F_ACT, M_EMPTY * G / q))
ax.text(-430, -330, txt, fontsize=8.5, color=C_NOTE, va="top", family="monospace",
        bbox=dict(fc="white", ec="#d6dde3"))
ax.set_title("Wheel load by spring + actuator, option C (side view, mm)  ·  As of 2026-12-23\n"
             "Source: hardware/spring_load_c.py  ·  622 wheel solid (loaded), 349 dashed", fontsize=11)
ax.set_xlim(-450, 900); ax.set_ylim(-520, 2100); ax.set_aspect("equal"); ax.axis("off")
fig.tight_layout()
fig.savefig("hardware/spring-load-c.pdf")
fig.savefig("hardware/spring-load-c.png", dpi=110)
print("q %.2f  R %.3f  k_axle %.1f  f %.0f..%.0f N  s %.0f..%.0f mm  stroke %.0f" % (q, R, k_axle, f0, f1, s0, s1, use))
