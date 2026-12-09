#!/usr/bin/env python3
"""Wiring of the wheel-lift actuator and the valve-bleeder servo — wire by wire.

Parts with their terminals and every wire individually, like hardware/brake_wiring.py.
Proposal of 2026-12-09, not built; text docs/04-hardware.md §16.1 and §17, pins
firmware/src/config.h (PIN_LIFT_UP 41, PIN_LIFT_DOWN 42, PIN_BLEED_SERVO 14).

The source is this text; the PDF is generated from it:

    .venv/bin/python hardware/lift_servo_wiring.py

Produces hardware/lift-servo-wiring.pdf and hardware/lift-servo-wiring.png.
Values not known yet are TBD (actuator current, fuse F2, converter, servo supply).
"""
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, FancyBboxPatch

INK  = "#1b2328"
MUT  = "#6b7a85"
SIG  = "#1f6f8b"   # logic 3.3 V
AUX  = "#4a7a2a"   # ground / option
PWR  = "#9c3524"   # bus voltage / power path
LINE = "#c9d2d8"

PITCH = 0.62
HEAD  = 1.25
FOOT  = 0.35
W     = 16.0
MONO  = {"family": "DejaVu Sans Mono"}
LINE_H = 0.40

fig, ax = plt.subplots(figsize=(13.5, 21))


def module(x, ytop, w, title, subtitle, left=None, right=None, colour=INK):
    left  = left or []
    right = right or []
    rows = max(len(left), len(right))
    h = HEAD + PITCH * rows + FOOT
    ax.add_patch(FancyBboxPatch((x, ytop - h), w, h,
                                boxstyle="round,pad=0,rounding_size=0.12",
                                linewidth=1.8, edgecolor=colour, facecolor="white", zorder=2))
    ax.text(x + 0.25, ytop - 0.42, title, fontsize=10.5, weight="bold", color=colour,
            va="center", zorder=3)
    if subtitle:
        ax.text(x + 0.25, ytop - 0.85, subtitle, fontsize=7.4, color=MUT,
                va="center", zorder=3)
    anchors = {}
    for side, pins in (("left", left), ("right", right)):
        for i, (nr, name, pc) in enumerate(pins):
            py = ytop - HEAD - i * PITCH
            edge = x if side == "left" else x + w
            if nr is not None:
                bx = x + 0.10 if side == "left" else x + w - 0.50
                ax.add_patch(Rectangle((bx, py - 0.17), 0.40, 0.34, linewidth=0.9,
                                       edgecolor=MUT, facecolor="#eef2f4", zorder=3))
                ax.text(bx + 0.20, py, str(nr), fontsize=7.2, ha="center", va="center",
                        color=INK, zorder=4, **MONO)
            tx = x + 0.64 if side == "left" else x + w - 0.64
            ax.text(tx, py, name, fontsize=8.2, color=pc, zorder=3, **MONO,
                    ha="left" if side == "left" else "right", va="center")
            sx = edge - 0.30 if side == "left" else edge + 0.30
            ax.plot([edge, sx], [py, py], color=pc, linewidth=1.3, zorder=2)
            anchors[name] = (sx, py)
    return anchors, h


def bundle(pairs):
    n = len(pairs)
    xs = [p[0][0] for p in pairs] + [p[1][0] for p in pairs]
    x_left, x_right = min(xs), max(xs)
    span = x_right - x_left
    for i, (a, b, label, colour) in enumerate(pairs):
        (x1, y1), (x2, y2) = a, b
        xm = x_left + span * (i + 1) / (n + 1)
        ax.plot([x1, xm, xm, x2], [y1, y1, y2, y2], color=colour, linewidth=1.5,
                zorder=1, solid_capstyle="round")
        ax.text(xm + 0.10, (y1 + y2) / 2, label, fontsize=7.4, color=colour,
                va="center", ha="left", zorder=4, **MONO,
                bbox=dict(boxstyle="round,pad=0.14", fc="white", ec="none"))


def heading(y, number, title, note=None):
    y -= 0.35
    ax.plot([0.2, W - 0.2], [y, y], color=LINE, linewidth=2.4, zorder=0)
    ax.text(0.2, y - 0.45, f"{number}  {title}", fontsize=11.5, weight="bold",
            color=INK, va="center")
    if note:
        ax.text(W - 0.2, y - 0.45, note, fontsize=7.8, color=PWR,
                ha="right", va="center")
    return y - 1.05


def footnote(y, text, colour=PWR):
    ax.text(0.4, y, text, fontsize=7.8, color=colour, va="top", linespacing=1.5)
    return y - LINE_H * (text.count("\n") + 1) - 0.30



# ============================================================ header
y = 0.0
ax.text(0.2, y, "Wheel lift and valve servo — wiring", fontsize=17, color=INK, va="top")
y -= 0.70
ax.text(0.2, y, "Proposal 2026-12-09, not built  ·  Source: hardware/lift_servo_wiring.py  ·  "
                "Text docs/04-hardware.md §16.1, §17  ·  Pins firmware/src/config.h",
        fontsize=8, color=MUT, va="top")
y -= 0.45

# ============================================================ 1 12 V supply
y = heading(y, "1", "12 V supply for the actuator (in the PSU/relay box, §7.16)",
                 "F2 and converter rating TBD from the actuator current")

bus, h1 = module(0.4, y, 3.8, "Controller FSESC 4.20", "battery terminals, behind 15 A fuse",
                 right=[(None, "BATT +", PWR), (None, "BATT −  (star point)", AUX)])
cv, h2 = module(6.6, y, 4.0, "Step-down 36 → 12 V", "model TBD · in the PSU/relay box",
                left=[(None, "IN +", PWR), (None, "IN −", AUX)],
                right=[(None, "OUT +  (+12 V)", PWR), (None, "OUT −  (GND)", AUX)])
bl, h3 = module(13.0, y, 2.8, "+12 V rail", "to section 3",
                left=[(None, "+12 V", PWR), (None, "GND", AUX)])
bundle([(bus["BATT +"], cv["IN +"], "F2 ? A", PWR), (bus["BATT −  (star point)"], cv["IN −"], "bus −", AUX)])
bundle([(cv["OUT +  (+12 V)"], bl["+12 V"], "+12 V", PWR), (cv["OUT −  (GND)"], bl["GND"], "GND", AUX)])
y -= max(h1, h2, h3) + 0.35
y = footnote(y, "F2 directly at the tap BATT +, value TBD from the actuator current (datasheet or ammeter). Wire size from the same current.\n"
                "C1 470 µF / 25 V electrolytic across OUT +/− only if the converter has little output capacitance (proposal).", MUT)

# ============================================================ 2 relay board logic side
y = heading(y, "2", "Relay board, logic side",
                 "JUMPER ON H  ·  high = pulled in, low / reset = released")
esp, h1 = module(0.4, y, 4.2, "ESP32-S3 DevKitC-1", "3.3 V logic, 5V pin fed by XL7015",
                 right=[(41, "PIN_LIFT_UP", SIG), (42, "PIN_LIFT_DOWN", SIG),
                        (None, "5V", AUX), (None, "GND", AUX)])
rb, h2 = module(10.8, y, 4.8, "Relay board", "RUNCCI-YUN 2-ch 5 V, SRD-05VDC-SL-C · jumper H",
                left=[(None, "IN1  (raise)", SIG), (None, "IN2  (lower)", SIG),
                      (None, "DC+ / VCC", AUX), (None, "DC− / GND", AUX)])
bundle([(esp["PIN_LIFT_UP"], rb["IN1  (raise)"], "GPIO 41", SIG),
        (esp["PIN_LIFT_DOWN"], rb["IN2  (lower)"], "GPIO 42", SIG),
        (esp["5V"], rb["DC+ / VCC"], "5 V", AUX),
        (esp["GND"], rb["DC− / GND"], "GND", AUX)])
y -= max(h1, h2) + 0.35
y = footnote(y, "R1 10 kΩ GPIO 41 → GND, R2 10 kΩ GPIO 42 → GND, at the board's input header: both relays stay released during reset and boot.\n"
                "Coil current about 72 mA per relay at 5 V (Songle datasheet): fits the XL7015's 0.8 A. Coil flyback diodes are on the board —\n"
                "check that one is fitted next to each relay. On L, a 3.3 V high leaves 1.7 V across the optocoupler LED and need not release.", MUT)

# ============================================================ 3 bridge
y = heading(y, "3", "Contact side: H-bridge from the two changeover relays",
                 "released: both wires on GND = stands and brakes")
rl, h1 = module(0.4, y, 4.2, "+12 V rail", "from section 1",
                right=[(None, "+12 V  → NO1", PWR), (None, "GND   → NC1", AUX),
                       (None, "+12 V  → NO2", PWR), (None, "GND   → NC2", AUX)])
kc, h2 = module(6.4, y, 4.2, "Relay board", "screw terminals per relay",
                left=[("NO", "K1 make", PWR), ("NC", "K1 break", AUX),
                      ("NO", "K2 make", PWR), ("NC", "K2 break", AUX)],
                right=[("C", "K1 COM", PWR), ("C", "K2 COM", PWR)])
act, h3 = module(12.6, y, 3.2, "Linear actuator", "DCHOUSE 12 V · end switches inside",
                 left=[(None, "wire A", PWR), (None, "wire B", PWR)])
bundle([(rl["+12 V  → NO1"], kc["K1 make"], "+12", PWR), (rl["GND   → NC1"], kc["K1 break"], "GND", AUX),
        (rl["+12 V  → NO2"], kc["K2 make"], "+12", PWR), (rl["GND   → NC2"], kc["K2 break"], "GND", AUX)])
bundle([(kc["K1 COM"], act["wire A"], "A", PWR), (kc["K2 COM"], act["wire B"], "B", PWR)])
y -= max(h1, h2, h3) + 0.35
y = footnote(y, "Proposal, at the actuator terminals: D1 wire A → +12 V, D2 GND → wire A, D3 wire B → +12 V, D4 GND → wire B (anode → cathode),\n"
                "Schottky e.g. 1N5822 (3 A 40 V) if the actuator current allows (TBD): they clamp the spike while a changeover contact is in\n"
                "transit. C2 100 nF ceramic across A–B for EMC (drum Hall crosstalk). Raises the wrong way: tick Setup → Wheel lift → Reverse direction.", MUT)

ax.text(0.4, y, "IN1 IN2   wire A  wire B   result\n"
                " 0   0     GND     GND     stands, braked (reset, idle)\n"
                " 1   0     +12 V   GND     raise\n"
                " 0   1     GND     +12 V   lower\n"
                " 1   1     +12 V   +12 V   stands, no short — firmware never does it; LIFT_REVERSE_MS pause before reversing",
        fontsize=8.0, color=INK, va="top", linespacing=1.55, **MONO)
y -= LINE_H * 5 + 0.7

# ============================================================ 4 servo
y = heading(y, "4", "Valve bleeder servo: 12 g digital servo",
                 "5 V of its own, not from the DevKit · GND common")
esp2, h1 = module(0.4, y, 4.2, "ESP32-S3 DevKitC-1", "3.3 V logic",
                  right=[(14, "PIN_BLEED_SERVO", SIG), (None, "GND", AUX)])
sv, h2 = module(5.6, y, 6.2, "Servo", "3-pin plug · colours: check on the part",
                left=[(None, "signal (orange/white)", SIG), (None, "GND (brown/black)", AUX)],
                right=[(None, "+5 V (red)", PWR), (None, "GND", AUX)])
ps, h3 = module(12.6, y, 3.2, "5 V supply servo", "source TBD (§16.1)",
                left=[(None, "+5 V", PWR), (None, "GND", AUX)])
bundle([(esp2["PIN_BLEED_SERVO"], sv["signal (orange/white)"], "GPIO 14", SIG),
        (esp2["GND"], sv["GND (brown/black)"], "GND", AUX)])
bundle([(sv["+5 V (red)"], ps["+5 V"], "+5 V", PWR), (sv["GND"], ps["GND"], "GND", AUX)])
y -= max(h1, h2, h3) + 0.35
y = footnote(y, "R3 10 kΩ GPIO 14 → GND: the line is low during reset, the servo does not twitch. 3.3 V level: whether the servo takes it, TBD on the bench.\n"
                "C3 470 µF / 10 V electrolytic across +5 V/GND at the servo plug (proposal, against dips when it starts).\n"
                "Servo GND, supply GND and ESP GND meet at one point. Supply current TBD from the servo's datasheet.", MUT)

# ============================================================ wire list
y -= 0.35
ax.plot([0.2, W - 0.2], [y, y], color=LINE, linewidth=2.4)
y -= 0.80
ax.text(0.2, y, "Wire list and parts", fontsize=11.5, weight="bold", color=INK, va="top")
y -= 0.85
ax.text(0.2, y,
        "1  Controller BATT + → F2 → converter IN +           size by actuator current (TBD)\n2  Controller BATT - (star) → converter IN -         \n3  Converter OUT + → K1 NO, K2 NO                    +12 V, actuator current\n4  Converter OUT - → K1 NC, K2 NC                    GND, actuator current\n5  K1 COM → actuator wire A, K2 COM → wire B         D1-D4, C2 at the actuator\n6  ESP GPIO 41 → IN1, GPIO 42 → IN2                  R1, R2 10 kΩ to GND at the header\n7  ESP 5V → board DC+, ESP GND → board DC-           ~150 mA with both relays in\n8  ESP GPIO 14 → servo signal, ESP GND → servo GND   R3 10 kΩ to GND\n9  5 V servo supply → servo +5 V and GND             C3 at the plug\n"
        "Parts: R1 R2 R3 10 kΩ · D1-D4 1N5822 (proposal) · C1 470 µF 25 V (option) · C2 100 nF · C3 470 µF 10 V (proposal) · F2 TBD",
        fontsize=8.2, color=INK, va="top", linespacing=1.6, **MONO)
y -= LINE_H * 11 + 0.6
y = footnote(y, "Before connecting the actuator: jumper on H; ESP reset → both relays released, both COM measure 0 V to GND.\n"
                "GPIO 41 high → K1 clicks, COM1 = +12 V; GPIO 42 high → K2 clicks, COM2 = +12 V. Then the actuator, first move short.")

ax.set_xlim(0, W)
ax.set_ylim(y, 0.6)
ax.axis("off")
fig.savefig("hardware/lift-servo-wiring.pdf", bbox_inches="tight")
fig.savefig("hardware/lift-servo-wiring.png", dpi=130, bbox_inches="tight")
print(f"ok — drawing height {abs(y):.1f} units")
