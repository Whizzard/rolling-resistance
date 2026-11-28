# Bifilar pendulum, wheel Schwalbe SX-R 42-406 — 2026-11-28

Wheel: Schwalbe SX-R 42-406, Vittoria latex tube, Alexrims MD25, Sturmey Archer 90 drum-brake
hub; tire mounted and inflated. Method: [09-measurement-theory](../../docs/09-measurement-theory.md) §9.2.
Values as given by the builder.

| Quantity | Value |
|---|---|
| m, whole wheel (weighed) | 1.435 kg |
| d, spacing of the threads | 0.21 m (b = 0.105 m) |
| L, thread length | 0.59 m |
| 10 periods | 24.5 s → T = 2.45 s |

J_wheel = m · g · b² · T² / (4 π² · L) = 1.435 · 9.81 · 0.105² · 2.45² / (4π² · 0.59) = **0.0400 kg·m²**

Uncertainty about 2 % (k = 1), mainly time (±0.2 s on 24.5 s → 1.6 % in J) and thread
spacing (±1 mm on 210 mm → 1 % in J). Estimate before: 0.85 · m · r² = 0.0693 kg·m² (+73 %).

Entered on the stand 2026-11-28 with `Y0.0400`. The stored wheel-loss model (spin-down of
run 2026-11-28-1319, fitted with the estimated J) scaled by 0.0400/0.0693:
A1 0.01547 → 0.008929 Nm, B1 0.00003745 → 0.00002162 Nm/(rad/s)², set with `w`.
Runs 2026-11-28-1319 and -1709 were evaluated with the estimated J; their wheel-loss
correction is too large by the factor 1/0.577.
