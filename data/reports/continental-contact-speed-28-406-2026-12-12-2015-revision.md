# Revision of run continental-contact-speed-28-406-2026-12-12-2015

Revised: J_wheel 0.0400 kg·m² taken from the Schwalbe SX-R 42-406 on the same rim and hub (Alexrims MD25, Sturmey Archer 90; bifilar, run 2026-11-30-1135), not measured on this wheel (was 0.0612 estimated), wheel-loss model ×0.653.

J_wheel not measured on this wheel yet: taken from the Schwalbe SX-R 42-406 on the same rim and hub (Alexrims MD25, Sturmey Archer 90; bifilar, run 2026-11-30-1135) (builder: about as heavy). The spin-down fit gives A1/J and B1/J, so A1 and B1 scale with J. A1 / B1 now 0.014640 / 0.00002606. The stand's protocol.md and points.csv are unchanged.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.2562 | 0.0018 | 2.411 | 0.00797 | 0.00714 | ± 0.00030 | 5 | 0.16 % |
| 28.8 | 2/3 | 1.4312 | 0.0006 | 2.570 | 0.00909 | 0.00762 | ± 0.00032 | 5 | 0.18 % |
| 40.0 | 3/3 | 1.6000 | 0.0046 | 2.680 | 0.01016 | 0.00795 | ± 0.00033 | 5 | 0.14 % |
| 65.0 | 0/0 | — | — | — | — | — | ± — | 0 | — % |
