# Revision of run michelin-blue-flange-44-406-2026-11-29-1830

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², idle loss at one speed, drift normalisation, full uncertainty budget, hub entry corrected, measured wheel load).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Correction: Wheel load: 49.08 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.360 kg; the run had 49.8 kg entered.

Correction: the stand's parts list had the wrong hub entry for this wheel. Hub: Sturmey Archer 90 (32 spokes, 15 mm thru-axle, brake drum with cooling fins, no drive, silver)

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 3/3 | 1.0143 | 0.0008 | 1.878 | 0.00466 | 0.00390 | ± 0.00007 | 2 | 0.06 % | 1.0003 | 0.00390 | 7 |
