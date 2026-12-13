# Revision of run schwalbe-sx-r-42-406-2026-11-30-1101

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², drift normalisation, full uncertainty budget, measured wheel load, W08 lifted).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

W08 lifted: idle-loss drift 0.036 N within 0.04 N (criterion raised from 0.02 N on 2026-11-30), the run counts as valid. The pre-run and post-run idle loss differ systematically (post-run lower at every speed: the bearings run warm), not by noise; docs/09-measurement-theory.md §8.8 of the stand repository.

Correction: Wheel load: 49.16 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.435 kg; the run had 49.8 kg entered.

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 0.9826 | 0.0027 | 1.950 | 0.00451 | 0.00404 | ± 0.00008 | 8 | 0.10 % | 0.9984 | 0.00404 | 9 |
| 28.8 | 3/3 | 1.1633 | 0.0011 | 2.150 | 0.00534 | 0.00446 | ± 0.00011 | 8 | 0.09 % | 0.9968 | 0.00444 | 22 |
| 40.0 | 3/3 | 1.3350 | 0.0004 | 2.274 | 0.00612 | 0.00472 | ± 0.00011 | 8 | 0.09 % | 0.9996 | 0.00472 | 19 |
| 60.0 | 3/3 | 1.6791 | 0.0011 | 2.374 | 0.00770 | 0.00492 | ± 0.00012 | 8 | 0.08 % | 1.0072 | 0.00496 | 19 |
