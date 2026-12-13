# Revision of run schwalbe-sx-r-42-406-2026-11-28-1925

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², drift normalisation, full uncertainty budget, measured wheel load).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Correction: Wheel load: 49.16 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.435 kg; the run had 49.8 kg entered.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.0180 | 0.0026 | 2.083 | 0.00467 | 0.00432 | ± 0.00008 | 8 | 0.13 % | 0.9974 | 0.00431 | 9 |
| 28.8 | 3/3 | 1.1988 | 0.0020 | 2.287 | 0.00550 | 0.00475 | ± 0.00009 | 8 | 0.12 % | 0.9944 | 0.00472 | 8 |
| 40.0 | 3/3 | 1.3696 | 0.0007 | 2.416 | 0.00628 | 0.00501 | ± 0.00010 | 8 | 0.12 % | 0.9968 | 0.00500 | 8 |
| 60.0 | 3/3 | 1.6859 | 0.0029 | 2.475 | 0.00773 | 0.00514 | ± 0.00010 | 8 | 0.11 % | 1.0004 | 0.00514 | 8 |
