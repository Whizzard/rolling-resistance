# Revision of run continental-contact-speed-28-406-2026-12-12-1937

Revised: J_wheel 0.0400 kg·m² taken from the Schwalbe SX-R 42-406 on the same rim and hub (Alexrims MD25, Sturmey Archer 90; bifilar, run 2026-11-30-1135), not measured on this wheel (was 0.0612 estimated), wheel-loss model ×0.653.

The stand never wrote a result for this run: pressure 1 of series continental-contact-speed-28-406-2026-12-12-1937, cancelled after a pressure drop at a later pressure; the stand dropped the finished pressures (W27) The points (speed, loss-corrected torque, validity as the stand judged it) are taken from the raw stream's point notes, the result per plateau is computed with the firmware's calc::plateauStat. Not in the points: the spread within a point and the synchronisation residual (their share of u is left out, small against type B), and the idle loss after the run where the series had none (its criterion stands in).

J_wheel not measured on this wheel yet: taken from the Schwalbe SX-R 42-406 on the same rim and hub (Alexrims MD25, Sturmey Archer 90; bifilar, run 2026-11-30-1135) (builder: about as heavy). The spin-down fit gives A1/J and B1/J, so A1 and B1 scale with J. A1 / B1 now 0.014640 / 0.00002606. The stand's protocol.md and points.csv are unchanged.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.9560 | 0.0021 | 1.770 | 0.00607 | 0.00525 | ± 0.00024 | 8 | 0.34 % |
| 28.8 | 3/3 | 1.1196 | 0.0081 | 1.904 | 0.00711 | 0.00564 | ± 0.00025 | 8 | 0.31 % |
| 40.0 | 3/3 | 1.2557 | 0.0040 | 1.943 | 0.00797 | 0.00576 | ± 0.00026 | 8 | 0.31 % |
| 65.0 | 3/3 | 1.6397 | 0.0030 | 1.883 | 0.01041 | 0.00558 | ± 0.00025 | 8 | 0.32 % |
