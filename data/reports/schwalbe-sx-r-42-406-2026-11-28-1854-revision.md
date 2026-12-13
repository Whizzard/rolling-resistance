# Revision of run schwalbe-sx-r-42-406-2026-11-28-1854

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², drift normalisation, full uncertainty budget, measured wheel load).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Correction: Wheel load: 49.16 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.435 kg; the run had 49.8 kg entered.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.1520 | 0.0034 | 2.346 | 0.00528 | 0.00487 | ± 0.00009 | 8 | 0.13 % | 0.9987 | 0.00486 | 7 |
| 28.8 | 3/3 | 1.3371 | 0.0025 | 2.559 | 0.00613 | 0.00530 | ± 0.00010 | 8 | 0.12 % | 0.9973 | 0.00529 | 8 |
| 40.0 | 3/3 | 1.5169 | 0.0007 | 2.707 | 0.00695 | 0.00562 | ± 0.00011 | 8 | 0.11 % | 1.0012 | 0.00562 | 8 |
| 60.0 | 3/3 | 1.8542 | 0.0023 | 2.805 | 0.00850 | 0.00582 | ± 0.00011 | 8 | 0.11 % | 1.0074 | 0.00586 | 8 |
