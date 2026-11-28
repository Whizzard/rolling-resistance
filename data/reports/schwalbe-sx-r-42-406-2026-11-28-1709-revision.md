# Revision of run schwalbe-sx-r-42-406-2026-11-28-1709

Revised 2026-11-28: J_wheel 0.0400 kg·m² bifilar (was 0.0693 estimated), wheel-loss model ×0.577.

J_wheel measured with the bifilar pendulum on the same wheel; the spin-down fit gives A1/J and B1/J, so A1 and B1 scale with J. A1 / B1 now 0.008935 / 0.00002163. The stand's protocol.md and points.csv are unchanged. Source: data/2026-11-28-bifilar/README.md of the stand repository.

## Result per plateau
u(Crr) with k = 1, J_wheel measured.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.1977 | 0.0052 | 2.379 | 0.00542 | 0.00488 | ± 0.00008 | 6 | 0.22 % |
| 28.8 | 3/3 | 1.3927 | 0.0033 | 2.611 | 0.00630 | 0.00534 | ± 0.00009 | 6 | 0.20 % |
| 40.0 | 3/3 | 1.5740 | 0.0035 | 2.755 | 0.00713 | 0.00564 | ± 0.00009 | 6 | 0.19 % |
| 60.0 | 1/3 | 1.9223 | — | 2.909 | 0.00870 | 0.00596 | ± 0.00010 | 6 | 0.31 % |
| 100.0 | 0/3 | — | — | — | — | — | ± — | 0 | — % |
