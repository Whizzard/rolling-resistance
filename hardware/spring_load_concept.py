#!/usr/bin/env python3
"""Concept sketch: wheel load by a coil spring and ONE linear actuator in series (builder 2026-12-23).

Replaces the sliding weight. The actuator sets the load (30 to 50 kg at the drum) and also lifts the wheel
more than 50 mm off the drum: past the spring's free length a rigid stop (lost motion) takes over and the
actuator moves the arm directly. Spring and actuator are anchored on the stand, NOT on the height slider,
so the actuator also takes up the wheel size (349 to 622: axle height changes by about 180 mm).

Four options, side view (x forward, z up, mm; stand coordinates of docs/08-stand.md §2, drum D = 930):
  A  tension spring under the arm, beside the drum (y outside the drum's 250 mm), at the axle (q = 1)
  B  compression spring in a push-pull cage, same place
  C  in the drum's plane, in FRONT of drum and wheel (q about 3.4): the only free spot under the arm there
  D  in the drum's plane, BEHIND the pivot: the spring pushes a rear extension of the arm up (q about 0.7)

q = lever of the spring / lever of the axle (205 mm, LOAD_ARM_A_M). Referred to the axle: spring rate
k = 5 N/mm, spring force 206 to 451 N (28 to 52 kg at the drum with the 7 kg of arm, fork and wheel).
At the spring: force / q, rate / q^2, way * q. Actuator stroke = 180 (wheel size) + q (70 lift + 90 spring).

All dimensions of the stand from docs/08-stand.md; spring and actuator sizes are sketches only.

    .venv/bin/python hardware/spring_load_concept.py

Produces hardware/spring-load-concept.pdf and .png.
"""
import math
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle, FancyBboxPatch

# stand (docs/08-stand.md §2, D = 930)
DRUM_Z, DRUM_R = 550, 465
MAST_X = -240
A_ARM = 205                      # pivot -> axle (config.h LOAD_ARM_A_M)
R_WHEEL = 340                    # 622 wheel, drawn
AXLE_Z = DRUM_Z + DRUM_R + R_WHEEL
PIV_X, PIV_Z = -A_ARM, AXLE_Z + 30
FLOOR_Z = 40
K_AXLE, F_MAX, LIFT, SIZE = 5.0, 451.0, 70.0, 180.0   # N/mm, N, mm, mm (see the docstring)

C_ARM, C_SPR, C_ACT, C_STAND, C_NOTE = "#2b3a46", "#2f6f99", "#c0392b", "#8a96a0", "#51606d"


def numbers(q):
    return F_MAX / q, K_AXLE / q ** 2, q * F_MAX / K_AXLE, SIZE + q * (LIFT + F_MAX / K_AXLE)


def stand(ax):
    ax.add_patch(Circle((0, DRUM_Z), DRUM_R, fill=False, ec=C_STAND, lw=1.5))
    ax.text(0, DRUM_Z, "drum", ha="center", va="center", color=C_STAND, fontsize=9)
    ax.add_patch(Circle((0, AXLE_Z), R_WHEEL, fill=False, ec=C_STAND, lw=1, ls="--"))
    ax.plot([MAST_X, MAST_X], [FLOOR_Z, 1500], color=C_STAND, lw=3, alpha=.5)
    ax.text(MAST_X - 15, 700, "mast\n(y = -230)", ha="right", va="top", color=C_STAND, fontsize=7)
    ax.plot([-420, 620], [FLOOR_Z, FLOOR_Z], color=C_STAND, lw=3, alpha=.5)
    ax.plot([PIV_X], [PIV_Z], "o", color=C_ARM, ms=7)
    ax.text(PIV_X, PIV_Z + 25, "pivot\n(slider)", ha="center", va="bottom", fontsize=7, color=C_ARM)
    ax.plot([0], [AXLE_Z], "o", color=C_ARM, ms=5, mfc="white")


def arm(ax, x0, x1):
    ax.plot([x0, x1], [PIV_Z, PIV_Z], color=C_ARM, lw=4, solid_capstyle="round")
    ax.plot([0, 0], [PIV_Z, AXLE_Z], color=C_ARM, lw=2)   # fork down to the axle


def zigzag(ax, x, z0, z1, n=9, w=22, color=C_SPR):
    zs = [z0 + (z1 - z0) * i / (2 * n) for i in range(2 * n + 1)]
    xs = [x + (w if i % 2 else -w) * (0 < i < 2 * n) for i in range(2 * n + 1)]
    ax.plot(xs, zs, color=color, lw=1.8)


def actuator(ax, x, z0, z1):
    """Body from z0 up to the middle, rod to z1."""
    zm = z0 + (z1 - z0) * 0.55
    ax.add_patch(Rectangle((x - 18, z0), 36, zm - z0, fc="#f3d9d5", ec=C_ACT, lw=1.5))
    ax.plot([x, x], [zm, z1], color=C_ACT, lw=3)
    ax.text(x + 26, (z0 + zm) / 2, "actuator", rotation=90, va="center", color=C_ACT, fontsize=7)


def anchor(ax, x, z):
    ax.plot([x - 30, x + 30], [z, z], color=C_STAND, lw=4)
    for i in range(5):
        ax.plot([x - 30 + 15 * i, x - 40 + 15 * i], [z, z - 12], color=C_STAND, lw=1)


def cage(ax, x, z_top, z_bot, w=34):
    ax.add_patch(Rectangle((x - w, z_bot), 2 * w, z_top - z_bot, fill=False, ec=C_ARM, lw=1.5))


def panel(ax, title, q, notes):
    stand(ax)
    F, k, xs, T = numbers(q)
    ax.set_title(title, fontsize=10, loc="left")
    txt = ("q = %.2f   spring %.0f N max, %.1f N/mm, way %.0f mm\nactuator stroke about %.0f mm\n" % (q, F, k, xs, T)) + notes
    ax.text(0.01, 0.01, txt, transform=ax.transAxes, fontsize=7, color=C_NOTE, va="bottom",
            bbox=dict(fc="white", ec="#d6dde3"))
    ax.set_xlim(-440, 640); ax.set_ylim(-260, 1560); ax.set_aspect("equal"); ax.axis("off")


fig, axs = plt.subplots(2, 2, figsize=(13, 13))

# A: tension spring beside the drum at the axle, guide rod with a stop for lifting
ax = axs[0][0]
x = 0
panel(ax, "A  Tension spring beside the drum, at the axle", 1.0,
      "y outside the drum (|y| > 125, the bearings sit at 170: outrigger at about 200).\n"
      "A rod from the actuator runs up inside the spring through an eye on the arm;\n"
      "its nut ABOVE the eye lifts the arm when the actuator pushes (lost motion).\n"
      "Two springs, one each side, or one on one side (twists the fork).")
arm(ax, PIV_X, 120)
zt = AXLE_Z - 30
zigzag(ax, x, zt - 30, zt - 330)
ax.plot([x, x], [zt + 25, zt - 330], color=C_ACT, lw=1, ls=":")
ax.plot([x - 14, x + 14], [zt + 25, zt + 25], color=C_ACT, lw=3)
ax.text(x + 30, zt + 25, "stop nut", fontsize=7, color=C_ACT, va="center")
actuator(ax, x, 350, zt - 330)
anchor(ax, x, 350)
ax.text(x + 30, zt - 180, "tension\nspring", fontsize=8, color=C_SPR)

# B: compression spring in a push-pull cage, same place
ax.text(60, 420, "beside the drum\n(y about +-200)", fontsize=8, color=C_ACT)
ax = axs[0][1]
panel(ax, "B  Compression spring in a cage, beside the drum, at the axle", 1.0,
      "Cage hangs from the arm; the actuator rod enters from below, a plate on its top end.\n"
      "Pull: the plate presses the spring onto the cage bottom -> load. Push: the plate hits\n"
      "the cage roof -> lift. Spring guided inside (no buckling); a breaking spring stays caged.\n"
      "The eBay spring 5 x 50 x 200 fits this (rate about 5.5 to 6.5 N/mm, estimated).")
arm(ax, PIV_X, 120)
zt = AXLE_Z - 30
cage(ax, x, zt, zt - 290)
ax.plot([x - 30, x + 30], [zt - 60, zt - 60], color=C_ACT, lw=3)
ax.text(x + 40, zt - 60, "plate", fontsize=7, color=C_ACT, va="center")
zigzag(ax, x, zt - 70, zt - 285)
ax.plot([x, x], [zt - 60, zt - 330], color=C_ACT, lw=2)
actuator(ax, x, 350, zt - 330)
anchor(ax, x, 350)
ax.text(x + 45, zt - 200, "compression\nspring", fontsize=8, color=C_SPR)
ax.text(60, 420, "beside the drum\n(y about +-200)", fontsize=8, color=C_ACT)

# C: in the drum's plane, in front of drum and wheel
ax = axs[1][0]
xs_c = 500
q_c = (xs_c - PIV_X) / A_ARM
panel(ax, "C  In the drum's plane, in front of drum and wheel", q_c,
      "Under the arm the drum fills x = -465 ... +465, around the axle the wheel: in the\n"
      "drum's plane the only free spot below is in front. Long lever: low force, but a\n"
      "soft and very long spring and the longest stroke. Fork beams reach x = +745.")
arm(ax, PIV_X, xs_c + 40)
zt = PIV_Z - 30
zigzag(ax, xs_c, zt - 20, zt - 560, n=14)
ax.plot([xs_c, xs_c], [zt + 25, zt - 560], color=C_ACT, lw=1, ls=":")
ax.plot([xs_c - 14, xs_c + 14], [zt + 25, zt + 25], color=C_ACT, lw=3)
actuator(ax, xs_c, FLOOR_Z, zt - 560)
anchor(ax, xs_c, FLOOR_Z)

# D: in the drum's plane behind the pivot, pushing a rear extension up
ax = axs[1][1]
xs_d = -355
q_d = (PIV_X - xs_d) / A_ARM
panel(ax, "D  In the drum's plane, behind the pivot (pushes up)", q_d,
      "The arm gets a rear extension past the pivot (over the rear cross beam, x = -360).\n"
      "Spring and actuator stand on the cross beam and PUSH up: the wheel goes down.\n"
      "Cage as in B, upside down. Check: the slider and mast must leave y = 0 free\n"
      "behind the pivot; the strut is about 1.2 m long (a tube between actuator and cage).")
arm(ax, xs_d - 30, 120)
zt = PIV_Z
cage(ax, xs_d, zt - 10, zt - 300)
ax.plot([xs_d - 30, xs_d - 30 + 60], [zt - 250, zt - 250], color=C_ACT, lw=3)
zigzag(ax, xs_d, zt - 240, zt - 20)
ax.plot([xs_d, xs_d], [zt - 250, zt - 700], color=C_ACT, lw=2)
actuator(ax, xs_d, FLOOR_Z, zt - 700)
anchor(ax, xs_d, FLOOR_Z)
ax.annotate("", xy=(0, AXLE_Z - 60), xytext=(0, AXLE_Z + 60),
            arrowprops=dict(arrowstyle="->", color=C_SPR, lw=2))
ax.annotate("", xy=(xs_d, zt + 70), xytext=(xs_d, zt - 40),
            arrowprops=dict(arrowstyle="->", color=C_SPR, lw=2))

fig.suptitle("Wheel load by spring + one actuator in series: options (side view, mm)  ·  As of 2026-12-23\n"
             "Source: hardware/spring_load_concept.py  ·  blue = spring, red = actuator / rod, grey = stand, drum, wheel (622, dashed)",
             fontsize=11)
fig.tight_layout(rect=(0, 0, 1, 0.95))
fig.savefig("hardware/spring-load-concept.pdf")
fig.savefig("hardware/spring-load-concept.png", dpi=110)
for name, q in (("A/B", 1.0), ("C", q_c), ("D", q_d)):
    F, k, x, T = numbers(q)
    print("%-4s q %.2f  spring %.0f N  %.2f N/mm  way %.0f mm  stroke %.0f mm" % (name, q, F, k, x, T))
