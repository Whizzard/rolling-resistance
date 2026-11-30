# Revision of run michelin-radial-40-406-2026-11-29-1615

Revised 2026-11-29: idle loss 0.0912 Nm at 28.9 km/h from the one-speed pre-run subtracted (the run subtracted none, W12).

The idle-loss pre-run had one speed only (one plateau), so no A0/B0 model could be fitted and the stand subtracted no idle loss. The mean of the pre-run points is the idle loss at that speed (A0 = mean, B0 = 0), valid there only, which is all the run measures (calc/loss.h idleOneSpeed). The warm-up values are moved from the stored model to this one. The stand's protocol.md and points.csv are unchanged.

## Result per plateau
u(Crr) with k = 1.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |
|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 3/3 | 1.0759 | 0.0018 | 2.050 | 0.00487 | 0.00420 | ± 0.00007 | 2 | 0.11 % |
