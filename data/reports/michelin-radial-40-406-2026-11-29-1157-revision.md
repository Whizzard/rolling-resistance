# Revision of run michelin-radial-40-406-2026-11-29-1157

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², drift normalisation, full uncertainty budget, hub entry corrected, measured wheel load, W08 lifted).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

W08 lifted: idle-loss drift 0.032 N within 0.04 N (criterion raised from 0.02 N on 2026-11-30), the run counts as valid. The pre-run and post-run idle loss differ systematically (post-run lower at every speed: the bearings run warm), not by noise; docs/09-measurement-theory.md §8.8 of the stand repository.

Correction: Wheel load: 49.56 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.835 kg; the run had 49.8 kg entered.

Correction: the stand's parts list had the wrong hub entry for this wheel. Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver)

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.1658 | 0.0025 | 2.171 | 0.00531 | 0.00447 | ± 0.00009 | 8 | 0.14 % | 0.9872 | 0.00441 | 10 |
| 28.8 | 3/3 | 1.4407 | 0.0021 | 2.580 | 0.00655 | 0.00531 | ± 0.00013 | 8 | 0.12 % | 0.9736 | 0.00517 | 19 |
| 40.0 | 3/3 | 1.6303 | 0.0013 | 2.746 | 0.00742 | 0.00565 | ± 0.00013 | 8 | 0.11 % | 0.9803 | 0.00554 | 16 |
| 60.0 | 3/3 | 1.9588 | 0.0033 | 2.815 | 0.00891 | 0.00579 | ± 0.00012 | 8 | 0.11 % | 1.0059 | 0.00582 | 12 |
