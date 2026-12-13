# Revision of run continental-contact-urban-32-32-406-2026-11-30-2042

Revised 2026-12-01: uniform evaluation (measured drum inertia 1.82 kg·m², drift normalisation, full uncertainty budget, air temperature added, measured wheel load).

Every published run is evaluated the same way with the constants of config.h as of 2026-12-01 (review of vmrr.de, docs/11-review.md §8): inertia correction with the drum inertia measured from the ramps (CELL_INERTIA_KGM2); idle loss at the reference speed from the one-speed pre-run where no model could be fitted (W12, calc/loss.h idleOneSpeed); drift normalisation with the reference points (calc/drift.h; runs before 2026-11-28 only have the reference before and after the plateaus, so the drift is interpolated linearly in time); type B budget incl. remounting (UNC_REMOUNT_REL) and the drift normalisation (UNC_DRIFT_FRAC · |k − 1|); ν_eff after Welch-Satterthwaite. Not included: the drum surface (compare only within one stand revision) and forces above the largest calibration load (calibration book). Replaces earlier revisions of this run. The stand's protocol.md and points.csv are unchanged.

Correction: Wheel load: 49.20 kg = 47.72 kg without wheel (hanging scale, 2026-12-01) + wheel 1.480 kg; the run had 49.8 kg entered.

Correction: no air temperature in the protocol. Air temperature: 13.0 °C (the AirSpy was switched off; taken from the runs before and after in the same series, continental-contact-urban-32-32-406-2026-11-30-2026 and -2056, both 13.0 °C after warm-up; this run's own start value 13.1 °C; builder 2026-11-30 and 2026-12-03)

Evaluated with tools/report_pdf, commit fw-2026-12-13-dirty.

## Result per plateau
u(Crr) with k = 1; Crr norm. = Crr corr. · k drift, u of the normalised value = u · k; ν_eff after Welch-Satterthwaite.

| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 28.8 | 9/9 | 1.5723 | 0.0016 | 3.105 | 0.00721 | 0.00644 | ± 0.00012 | 8 | 0.04 % | 1.0014 | 0.00645 | 6 |
