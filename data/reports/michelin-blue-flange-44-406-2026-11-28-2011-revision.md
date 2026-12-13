# Revision of run michelin-blue-flange-44-406-2026-11-28-2011

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², drift normalisation, full uncertainty budget, measured wheel load).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Correction: Wheel load: 49.08 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.360 kg; the run had 49.8 kg entered.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.0512 | 0.0023 | 2.073 | 0.00483 | 0.00430 | ± 0.00008 | 8 | 0.12 % | 0.9979 | 0.00429 | 7 |
| 28.8 | 3/3 | 1.2183 | 0.0021 | 2.251 | 0.00559 | 0.00468 | ± 0.00009 | 8 | 0.11 % | 0.9960 | 0.00466 | 7 |
| 40.0 | 3/3 | 1.3836 | 0.0020 | 2.369 | 0.00635 | 0.00492 | ± 0.00009 | 8 | 0.10 % | 0.9996 | 0.00492 | 7 |
| 60.0 | 3/3 | 1.7060 | 0.0010 | 2.452 | 0.00783 | 0.00509 | ± 0.00010 | 8 | 0.10 % | 1.0054 | 0.00512 | 7 |
