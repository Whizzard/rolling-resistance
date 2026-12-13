# Revision of run michelin-blue-flange-44-406-2026-11-28-2034

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², drift normalisation, full uncertainty budget, measured wheel load).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Correction: Wheel load: 49.08 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.360 kg; the run had 49.8 kg entered.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.9221 | 0.0019 | 1.903 | 0.00423 | 0.00395 | ± 0.00007 | 8 | 0.14 % | 1.0004 | 0.00395 | 7 |
| 28.8 | 3/3 | 1.0876 | 0.0013 | 2.079 | 0.00500 | 0.00432 | ± 0.00012 | 8 | 0.13 % | 1.0008 | 0.00432 | 32 |
| 40.0 | 3/3 | 1.2527 | 0.0019 | 2.205 | 0.00576 | 0.00458 | ± 0.00012 | 8 | 0.12 % | 1.0030 | 0.00459 | 28 |
| 60.0 | 3/3 | 1.5742 | 0.0030 | 2.287 | 0.00723 | 0.00476 | ± 0.00012 | 8 | 0.12 % | 1.0056 | 0.00478 | 27 |
