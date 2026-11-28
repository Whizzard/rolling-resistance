# Revision of run schwalbe-sx-r-42-406-2026-11-28-1806

Revised 2026-11-28: J_wheel 0.0400 kg·m² bifilar (was 0.0700 estimated), wheel-loss model ×0.571.

J_wheel measured with the bifilar pendulum on the same wheel; the spin-down fit gives A1/J and B1/J, so A1 and B1 scale with J. A1 / B1 now 0.011326 / 0.00002397. The stand's protocol.md and points.csv are unchanged. Source: data/2026-11-28-bifilar/README.md of the stand repository.

## Result per plateau
u(Crr) with k = 1, J_wheel measured.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.0573 | 0.0037 | 2.185 | 0.00479 | 0.00448 | ± 0.00008 | 8 | 0.15 % |
| 28.8 | 3/3 | 1.2485 | 0.0027 | 2.401 | 0.00565 | 0.00492 | ± 0.00008 | 8 | 0.13 % |
| 40.0 | 3/3 | 1.4214 | 0.0015 | 2.523 | 0.00643 | 0.00516 | ± 0.00008 | 8 | 0.12 % |
| 60.0 | 3/3 | 1.7484 | 0.0008 | 2.571 | 0.00792 | 0.00526 | ± 0.00008 | 8 | 0.12 % |
