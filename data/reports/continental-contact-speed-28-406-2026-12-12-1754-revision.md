# Revision of run continental-contact-speed-28-406-2026-12-12-1754

Revised: J_wheel 0.0400 kg·m² taken from the Schwalbe SX-R 42-406 on the same rim and hub (Alexrims MD25, Sturmey Archer 90; bifilar, run 2026-11-30-1135), not measured on this wheel (was 0.0633 estimated), wheel-loss model ×0.632.

The stand never wrote a result for this run: the measurement before the Repeat of run continental-contact-speed-28-406-2026-12-12-1754 (the Repeat threw its points away) The points (speed, loss-corrected torque, validity as the stand judged it) are taken from the raw stream's point notes, the result per plateau is computed with the firmware's calc::plateauStat. Not in the points: the spread within a point and the synchronisation residual (their share of u is left out, small against type B), and the idle loss after the run where the series had none (its criterion stands in).

J_wheel not measured on this wheel yet: taken from the Schwalbe SX-R 42-406 on the same rim and hub (Alexrims MD25, Sturmey Archer 90; bifilar, run 2026-11-30-1135) (builder: about as heavy). The spin-down fit gives A1/J and B1/J, so A1 and B1 scale with J. A1 / B1 now 0.012805 / 0.00002581. The stand's protocol.md and points.csv are unchanged.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.9705 | 0.0025 | 1.831 | 0.00616 | 0.00543 | ± 0.00024 | 5 | 0.33 % |
| 28.8 | 3/3 | 1.1349 | 0.0074 | 1.979 | 0.00720 | 0.00587 | ± 0.00026 | 5 | 0.31 % |
| 40.0 | 2/3 | 1.2813 | 0.0012 | 2.044 | 0.00813 | 0.00606 | ± 0.00027 | 5 | 0.37 % |
| 65.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % |
