# Revision of run continental-contact-speed-28-406-2026-12-12-2007

Revised: J_wheel 0.0400 kg·m² taken from the Schwalbe SX-R 42-406 on the same rim and hub (Alexrims MD25, Sturmey Archer 90; bifilar, run 2026-11-30-1135), not measured on this wheel (was 0.0612 estimated), wheel-loss model ×0.653.

The stand never wrote a result for this run: pressure 3 of series continental-contact-speed-28-406-2026-12-12-1937, cancelled after a pressure drop at a later pressure; the stand dropped the finished pressures (W27) The points (speed, loss-corrected torque, validity as the stand judged it) are taken from the raw stream's point notes, the result per plateau is computed with the firmware's calc::plateauStat. Not in the points: the spread within a point and the synchronisation residual (their share of u is left out, small against type B), and the idle loss after the run where the series had none (its criterion stands in).

J_wheel not measured on this wheel yet: taken from the Schwalbe SX-R 42-406 on the same rim and hub (Alexrims MD25, Sturmey Archer 90; bifilar, run 2026-11-30-1135) (builder: about as heavy). The spin-down fit gives A1/J and B1/J, so A1 and B1 scale with J. A1 / B1 now 0.014640 / 0.00002606. The stand's protocol.md and points.csv are unchanged.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.0864 | 0.0012 | 2.048 | 0.00690 | 0.00607 | ± 0.00027 | 8 | 0.25 % |
| 28.8 | 3/3 | 1.2539 | 0.0050 | 2.190 | 0.00796 | 0.00649 | ± 0.00028 | 8 | 0.23 % |
| 40.0 | 3/3 | 1.3996 | 0.0025 | 2.250 | 0.00889 | 0.00667 | ± 0.00029 | 8 | 0.23 % |
| 65.0 | 3/3 | 1.7901 | 0.0060 | 2.225 | 0.01136 | 0.00660 | ± 0.00029 | 8 | 0.23 % |
