# Revision of run schwalbe-sx-r-42-406-2026-11-28-1319

Revised 2026-11-28: J_wheel 0.0400 kg·m² bifilar (was 0.0700 estimated), wheel-loss model ×0.571.

J_wheel measured with the bifilar pendulum on the same wheel; the spin-down fit gives A1/J and B1/J, so A1 and B1 scale with J. A1 / B1 now 0.008838 / 0.00002139. The stand's protocol.md and points.csv are unchanged. Source: data/2026-11-28-bifilar/README.md of the stand repository.

## Result per plateau
u(Crr) with k = 1, J_wheel measured.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.1345 | 0.0040 | 2.228 | 0.00514 | 0.00457 | ± 0.00007 | 8 | 0.21 % |
| 28.8 | 3/3 | 1.3198 | 0.0008 | 2.440 | 0.00597 | 0.00499 | ± 0.00008 | 8 | 0.19 % |
| 40.0 | 3/3 | 1.4903 | 0.0029 | 2.563 | 0.00675 | 0.00524 | ± 0.00008 | 8 | 0.18 % |
| 60.0 | 3/3 | 1.8300 | 0.0051 | 2.667 | 0.00828 | 0.00546 | ± 0.00009 | 8 | 0.17 % |
