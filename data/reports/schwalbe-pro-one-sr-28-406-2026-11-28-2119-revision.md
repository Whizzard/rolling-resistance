# Revision of run schwalbe-pro-one-sr-28-406-2026-11-28-2119

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², drift normalisation, full uncertainty budget, hub entry corrected, rim entry corrected, measured wheel load).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Correction: Wheel load: 48.97 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.245 kg; the run had 49.8 kg entered.

Correction: the stand's parts list had the wrong hub entry for this wheel. Hub: Sturmey Archer 90/36 (36 spokes, 15 mm thru-axle, brake drum without cooling fins, no drive, silver)

Correction: the stand's parts list had the wrong rim entry for this wheel. Rim: Kinlin TL-21 (21 mm inner width, BSD 406 mm)

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 15.0 | 3/3 | 1.2240 | 0.0041 | 2.462 | 0.00564 | 0.00513 | ± 0.00010 | 8 | 0.18 % | 0.9965 | 0.00511 | 8 |
| 28.8 | 3/3 | 1.4217 | 0.0019 | 2.702 | 0.00655 | 0.00563 | ± 0.00011 | 8 | 0.16 % | 0.9925 | 0.00559 | 8 |
| 40.0 | 3/3 | 1.5946 | 0.0033 | 2.833 | 0.00735 | 0.00590 | ± 0.00011 | 8 | 0.15 % | 0.9987 | 0.00589 | 7 |
| 60.0 | 3/3 | 1.9335 | 0.0038 | 2.934 | 0.00890 | 0.00612 | ± 0.00012 | 8 | 0.15 % | 1.0071 | 0.00616 | 8 |
