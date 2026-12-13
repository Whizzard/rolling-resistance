# Revision of run continental-contact-urban-32-32-406-2026-11-30-1957

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², drift normalisation, full uncertainty budget, measured wheel load).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Correction: Wheel load: 49.20 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.480 kg; the run had 49.8 kg entered.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.6526 | 0.0016 | 3.442 | 0.00757 | 0.00714 | ± 0.00014 | 8 | 0.12 % | 0.9949 | 0.00710 | 8 |
| 28.8 | 3/3 | 1.8976 | 0.0048 | 3.790 | 0.00870 | 0.00786 | ± 0.00016 | 8 | 0.11 % | 0.9893 | 0.00777 | 11 |
| 40.0 | 3/3 | 2.0789 | 0.0042 | 3.945 | 0.00953 | 0.00818 | ± 0.00016 | 8 | 0.11 % | 1.0006 | 0.00818 | 9 |
| 60.0 | 3/3 | 2.4033 | 0.0015 | 4.022 | 0.01101 | 0.00834 | ± 0.00021 | 8 | 0.11 % | 1.0293 | 0.00859 | 22 |
