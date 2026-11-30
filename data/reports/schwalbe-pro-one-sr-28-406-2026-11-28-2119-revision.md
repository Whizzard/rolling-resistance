# Revision of run schwalbe-pro-one-sr-28-406-2026-11-28-2119

Revised 2026-11-30: uniform evaluation (measured drum inertia 1.82 kg·m², drift normalisation, full uncertainty budget, hub entry corrected).

Every published run is evaluated the same way with the constants of config.h as of 2026-11-30 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one drum revision) and the calibration above 9.8 N (TBD). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Correction: the stand's parts list had the wrong hub entry for this wheel. Hub: Sturmey Archer 90/36 (36 spokes, 15 mm thru-axle, brake drum without cooling fins, no drive, silver)

Evaluated with tools/report_pdf, commit 9dcf1608-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.2240 | 0.0041 | 2.462 | 0.00554 | 0.00504 | ± 0.00010 | 8 | 0.18 % | 0.9965 | 0.00503 | 8 |
| 28.8 | 3/3 | 1.4217 | 0.0019 | 2.702 | 0.00644 | 0.00554 | ± 0.00011 | 8 | 0.16 % | 0.9925 | 0.00549 | 8 |
| 40.0 | 3/3 | 1.5946 | 0.0033 | 2.833 | 0.00722 | 0.00580 | ± 0.00011 | 8 | 0.15 % | 0.9987 | 0.00580 | 7 |
| 60.0 | 3/3 | 1.9335 | 0.0038 | 2.934 | 0.00875 | 0.00601 | ± 0.00012 | 8 | 0.15 % | 1.0071 | 0.00606 | 8 |
