"""Shared parts of the matplotlib side-view sketches of the wheel load (spring_load_c.py, spring_load_rear.py):
frame from docs/08-stand.md §2.1/§3 (drawing of 2026-10/11, not re-measured), springs, colours, dimension lines.
Side view, mm, x along the stand (drum axis at 0, +x to the front), z up."""
import math
from matplotlib.patches import Circle, Rectangle

G = 9.81
# frame (docs/08-stand.md)
FLOOR_Z, DRUM_R = 40, 467                         # floor beam top, drum 2.0 radius
DRUM_GAP = 30                                      # drum bottom above the floor (builder 2027-01-01; 08-stand: axis 550)
DRUM_Z = DRUM_GAP + DRUM_R                         # drum axis
MAST_X, MAST_TOP, PROF = -240, 1200, 40            # mast axis and head, item 40 profile
SLIDER_L, SLIDER_TRAVEL = 550, 195
SLIDER_X = MAST_X - PROF                           # slider axis: left of the mast, away from the drum (builder 2027-01-01)
BEAM_Z0 = 30                                       # axle axis -> fork profile underside (wheel_load_cells.py prof_z0)
M_EMPTY = 7.0                                      # kg at the axle (config LOAD_EMPTY_KG 6.97, today's arm)
# springs: Sist-Parts Druckfeder Nr. 455 (eBay 233187964879), rate [est] from d 3.2, Dm 32, about 16 active
# coils counted on the photo, G 81.5 GPa; the seller states no rate
D_WIRE, D_MEAN, N_ACT, L_FREE = 3.2, 32.0, 16, 280.0
K_ONE = 81500 * D_WIRE ** 4 / (8 * D_MEAN ** 3 * N_ACT)   # N/mm per spring
WASHER = 5                                         # centring washer between two springs [est]
# actuator (eBay 860139776183, values from the listing)
STROKE, SPEED, F_ACT = 500.0, 30.0, 250.0
BODY_L = 600                                       # [meas] body top (rod exit) to the lower end: retracted 600 hole to hole,
                                                   # 620 overall, the rod 20 out of the body (builder 2027-01-01)
ROD_EYE = 10                                       # [meas] rod eye hole above the body top when retracted (same)
# operation
LIFT = 70.0                                        # at the axle (builder: > 50 mm)
GAP = 30.0                                         # rod travel reserve beyond the load point
LOADS = (30.0, 52.0, 60.0)                         # kg on the drum: range, top with margin, cell limit [est]
WHEELS = ((622, 368, "-"), (349, 205, "--"))       # ISO, tire radius (622-57 from 08-stand §3; 349 [est])

C_ARM, C_SPR, C_ACT, C_STAND, C_DIM, C_NOTE = "#2b3a46", "#2f6f99", "#c0392b", "#8a96a0", "#6b4fa0", "#51606d"


def axle_z(r):
    return DRUM_Z + DRUM_R + r


def lever(rod_x, a):
    """Lever q, rate at the axle per N/mm at the rod, rod force and spring travel per load, lift at the rod,
    tab shift towards the pivot over the lift."""
    q = abs(rod_x + a) / a
    theta = math.asin(LIFT / a)
    return q, theta, abs(rod_x + a) * (1 - math.cos(theta))


def dim(ax, x1, z1, x2, z2, text, off=0.0, horiz=True, fs=7.5):
    """Dimension line with arrows, text at the middle; off shifts it perpendicular."""
    if horiz:
        z1 = z2 = z1 + off
    else:
        x1 = x2 = x1 + off
    ax.annotate("", xy=(x1, z1), xytext=(x2, z2), arrowprops=dict(arrowstyle="<->", color=C_DIM, lw=0.9))
    xm, zm = (x1 + x2) / 2, (z1 + z2) / 2
    ax.text(xm, zm + (8 if horiz else 0), text, color=C_DIM, fontsize=fs, ha="center" if horiz else "left",
            va="bottom" if horiz else "center", bbox=dict(fc="white", ec="none", pad=0.5))


def spring(ax, x, z0, z1, n, w=17.6, **kw):
    zs = [z0 + (z1 - z0) * i / (2 * n) for i in range(2 * n + 1)]
    xs = [x + (w if i % 2 else -w) * (0 < i < 2 * n) for i in range(2 * n + 1)]
    ax.plot(xs, zs, color=C_SPR, lw=1.4, **kw)


def spring_stack(ax, x, z0, length):
    """Two springs in series with the centring washer between them, from z0 upwards; returns the washer z."""
    z_mid = z0 + length / 2
    spring(ax, x, z0, z_mid - WASHER / 2, 9)
    spring(ax, x, z_mid + WASHER / 2, z0 + length, 9)
    ax.plot([x - 24, x + 24], [z_mid, z_mid], color=C_SPR, lw=3)
    return z_mid


def frame(ax, x0=-450, x1=650):
    """Floor, casters, mast, drum (the diagonal of 08-stand is left out: the drum sits lower now)."""
    ax.plot([x0, x1], [FLOOR_Z, FLOOR_Z], color=C_STAND, lw=5, alpha=.6)
    ax.text(x0 + 10, FLOOR_Z + 12, "floor beam z 40 (08-stand; casters not drawn)", fontsize=7.5, color=C_STAND)
    ax.add_patch(Rectangle((MAST_X - PROF / 2, FLOOR_Z), PROF, MAST_TOP - FLOOR_Z, fc="#e4e8ec", ec=C_STAND))
    ax.plot([x0, x1], [0, 0], color=C_STAND, lw=1, ls="--")
    ax.text(x1, 8, "floor", fontsize=7, color=C_STAND, ha="right")
    ax.text(MAST_X + 30, 120, "mast beside the drum (y -230)", fontsize=7, color=C_STAND)
    ax.add_patch(Circle((0, DRUM_Z), DRUM_R, fill=False, ec=C_STAND, lw=1.8))
    ax.plot([0], [DRUM_Z], "+", color=C_STAND, ms=10)
    ax.text(0, DRUM_Z - 60, "drum 2.0\nØ 934", ha="center", fontsize=8, color=C_STAND)


def slider(ax, piv_z, ls="-", label=False):
    """Slider left of the mast (away from the drum), its top just above the pivot."""
    top = piv_z + PROF + 20
    ax.add_patch(Rectangle((SLIDER_X - PROF / 2, top - SLIDER_L), PROF, SLIDER_L, fc="none", ec=C_ARM, lw=1, ls=ls))
    if label:
        ax.text(SLIDER_X - PROF / 2 - 10, top - SLIDER_L + 60, "slider %d\ntravel %d" % (SLIDER_L, SLIDER_TRAVEL),
                fontsize=7.5, color=C_ARM, ha="right", va="center")
    return top
