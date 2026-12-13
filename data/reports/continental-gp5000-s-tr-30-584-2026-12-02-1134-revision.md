# Revision of run continental-gp5000-s-tr-30-584-2026-12-02-1134

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², drift normalisation, full uncertainty budget, measured wheel load).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Correction: Wheel load: 48.80 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.080 kg; the run had 49.8 kg entered.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.9999 | 0.0012 | 1.989 | 0.00462 | 0.00415 | ± 0.00008 | 8 | 0.22 % | 0.9922 | 0.00412 | 9 |
| 28.8 | 3/3 | 1.1813 | 0.0028 | 2.206 | 0.00546 | 0.00461 | ± 0.00010 | 8 | 0.20 % | 0.9847 | 0.00454 | 13 |
| 40.0 | 3/3 | 1.3372 | 0.0059 | 2.316 | 0.00617 | 0.00484 | ± 0.00011 | 8 | 0.19 % | 0.9863 | 0.00477 | 13 |
| 60.0 | 3/3 | 1.6646 | 0.0012 | 2.431 | 0.00769 | 0.00508 | ± 0.00011 | 8 | 0.18 % | 0.9931 | 0.00505 | 12 |
