# Revision of run schwalbe-sx-r-42-406-2026-11-28-1319

Revised 2026-11-30: uniform evaluation (measured drum inertia 1.82 kg·m², measured J_wheel, drift normalisation, full uncertainty budget).

Every published run is evaluated the same way with the constants of config.h as of 2026-11-30 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one drum revision) and the calibration above 9.8 N (TBD). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Evaluated with tools/report_pdf, commit 9dcf1608-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.1349 | 0.0040 | 2.229 | 0.00514 | 0.00457 | ± 0.00009 | 8 | 0.21 % | 0.9962 | 0.00455 | 9 |
| 28.8 | 3/3 | 1.3184 | 0.0008 | 2.437 | 0.00596 | 0.00499 | ± 0.00010 | 8 | 0.19 % | 0.9918 | 0.00495 | 9 |
| 40.0 | 3/3 | 1.4895 | 0.0029 | 2.561 | 0.00675 | 0.00524 | ± 0.00010 | 8 | 0.18 % | 0.9957 | 0.00522 | 8 |
| 60.0 | 3/3 | 1.8301 | 0.0051 | 2.667 | 0.00828 | 0.00546 | ± 0.00011 | 8 | 0.17 % | 1.0019 | 0.00547 | 8 |
