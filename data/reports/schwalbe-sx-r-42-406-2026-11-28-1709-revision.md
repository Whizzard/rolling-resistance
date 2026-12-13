# Revision of run schwalbe-sx-r-42-406-2026-11-28-1709

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², measured J_wheel, drift normalisation, full uncertainty budget, measured wheel load).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Correction: Wheel load: 49.12 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.400 kg; the run had 49.8 kg entered.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.1982 | 0.0052 | 2.380 | 0.00550 | 0.00495 | ± 0.00010 | 6 | 0.22 % | 0.9973 | 0.00493 | 9 |
| 28.8 | 3/3 | 1.3916 | 0.0033 | 2.608 | 0.00638 | 0.00541 | ± 0.00011 | 6 | 0.20 % | 0.9942 | 0.00538 | 9 |
| 40.0 | 3/3 | 1.5723 | 0.0035 | 2.751 | 0.00722 | 0.00571 | ± 0.00011 | 6 | 0.19 % | 0.9996 | 0.00571 | 9 |
| 60.0 | 1/3 | 1.9239 | — | 2.912 | 0.00883 | 0.00605 | ± 0.00012 | 6 | 0.31 % | 1.0054 | 0.00608 | 9 |
| 100.0 | 0/3 | — | — | — | — | — | ± — | 0 | — % |
