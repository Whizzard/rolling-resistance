# Test procedure (SOP)

Bare list. Not a word of justification here — that lives in the **Notes** at the end,
linked from each step by the marker `(n)`, and in full in
[09-measurement-theory](09-measurement-theory.md). Numerical values appear here only
where they are needed to act; `firmware/src/config.h` and
[03-parameters](03-parameters.md) are authoritative.

| Block | when |
|---|---|
| **A1** Geometry | after every intervention on the lever arm or the drum surface |
| **A2** Load cell | after every intervention on the cell, the cradle or their cables |
| **A3** Drive | once per motor/controller configuration |
| **A4** Set up wheel load | once, then only when the swing arm is rebuilt |
| **A5** Inertia and loss models | drum: after every change. Wheel: per wheel |
| **B** Measurement | every measurement series |

---

## A Calibrate

Firmware: variant `esp32s3-vesc` (motor controller + load cell + Setup page). Commands
are the same on the serial console and in the web UI.

### A0 Connect

1. Flash the test variant: `cd firmware && pio run -e esp32s3-vesc -t upload -t monitor`.
2. Join Wi-Fi `Pruefstand` — QR `hardware/qr-wlan.png`, password in `firmware/src/secrets.h` (both outside the repo).
3. Open the web UI: `http://tire.local/` or `http://4.3.2.1/` — QR
   `hardware/qr-ui.png`. Tab **Setup**.
4. Enter `i`. Motor controller, load cell and control connection must **all three** be
   present. (1)

### A1 Geometry

1. Tape measure around the drum, average three measurements → `d<m>`. Current value
   2.934 m (drum 2.0). (2)
2. Cell arm, drum axis to the cable axis at the cell, **±0.1 mm** → `a<m>`. Current
   value 0.084 m (not yet measured to that accuracy). **It enters every torque 1:1.** (4)

### A2 Load cell and torque chain

As of 2026-11-28: **directly at the cell**, Setup → Calibration (console `C…`,
[10-firmware](10-firmware.md)). (3)

1. **Lift the arm** off the Bowden cable, hang the **stirrup** on the cable. Stand idle,
   no run open.
2. **Zero** (`C0`): reads 5 s with the stirrup only.
3. Hang **200, 500, 1000, 2000 g** one after the other in the stirrup, each followed by its
   button (`Cm<kg>`). Hands off while it reads. **At most 5 kg** (cell full scale). (5)
4. **Zero again** (`Cz`), optional: gives zero return and hysteresis.
5. **Evaluate** (`Ce`): factor, linearity in % of load and % FS, graphic of counts against
   load and of the residuals per load.
6. **Accept** (`Ca`): factor and calibration record into NVS, one row into the calibration
   book `/vmrr/calibration.md` on the SD, mirrored in the flash (history of the factor, to see drift). (6)
7. Lower the arm onto the cable again.

### A3 Characterize the drive

1. Drum free, nothing in contact.
2. Direction of rotation: `l`, then turn the drum **by hand in the measuring direction**,
   ≥ 2 km/h.
3. Breakaway torque: `x`. Do not touch the drum. Duty cycle rises at 0.01/s, abort at
   0.15.
4. Compare the measured breakaway torque against `DRUM_LOSS_CONST_NM`. (7)

### A4 Set up wheel load

Since 2026-11-30: with the wheel removed, measure the load at the axle once with the hanging
scale and enter it in Setup → *Load without wheel* (console `An<kg>`). Every run adds the
weighed wheel of its profile, step 1 only shows the sum (since 2026-12-02); measure again after moving the sliding weight.

1. Measure distance `a` horizontally, ±0.5 mm (current value 0.202 m).
2. Stick a tape measure onto the beam, zero **on the pivot axis**. Punch an index mark on
   the sliding weight. (8)
3. Place the gantry over the wheel axle, check the hanging scale with the 1 kg check
   weight.
4. **Weigh** the wheel → `m_wheel`, weigh the tire → `m_tire` (for J_wheel, A5.4).

### A5 Inertia and loss models

1. **Drum spin-down:** wheel lifted, up to 60 km/h, `c`, record the speed trace down to
   standstill → `M_verlust(ω) = −J · dω/dt`.
2. Compare the result against the idle-loss curve from B5. Both routes must agree. (9)
3. `J` from the same experiment with a known added mass. **Superseded 2026-12-08:** the
   firmware learns the drum's inertia (drum and motor rotor) from the load cell in every
   run-up, per drum; it enters the result via the per-point inertia correction with ±5 %
   (`UNC_J_REL`). Drum 2.0: 1.56 to 2.06 kg·m² so far.
4. **Bifilar pendulum** per wheel → `J_wheel`: two threads of equal length at opposite
   points of the rim, 20 oscillations, amplitude < 10°, tire mounted and inflated.
   Procedure and sketch in [08-stand](08-stand.md) §6.2. Enter mass, string spacing,
   string length, n and time under *Create run* (step 1 of the guided run), which
   computes J and stores it; or the result directly with `Y<kgm2>` or *Setup → J_wheel
   measured*. **Open** — without it the firmware uses 0.85·m·r² with ±10 % and states
   so in the report.
5. **Wheel spin-down** per wheel → `A₁`, `B₁`: step 6 of the guided run (*Measure new*), or
   standalone as *Wizard coast-down + no-load* under Setup — same mechanics, same result;
   the setup entry stays for a wheel check without a full run.
   Drum with the wheel resting on it up to 40 km/h, lift the wheel **while running**; the
   firmware fits `A₁ + B₁·ω²` over the **whole** spin-down (integral method) and prints
   residual and support points. (10)
6. Reference run with a rigid roller: open, [06-open-questions](06-open-questions.md) A11.

---

## B Measurement

Firmware: main variant `esp32s3` (state machine, plateaus, report) — see **Status
today** at the end. About two hours, of which 10 to 30 min warm-up. (11)

> **Since 2026-11-23 the firmware guides through B3 to B9:** *Measurement* in the web UI
> opens the guided measurement run (`run.h`, [11-review](11-review.md) §3).
> Before starting it checks motor controller, cell, noise, calibration status, lever arm
> and models, tares with the wheel lifted (the step stops if fewer than `TARE_SAMPLES`
> values came from the cell), runs the idle pre-run baseline if needed, then on its own
> warm-up, reference point, plateaus with three points each, reference point and stop,
> optionally zero check and post-run baseline, and stores report and data under
> `/vmrr/<id>/`. Every point is corrected by `J·dω/dt`; pressure and tire temperature come
> from the AirSpy ([11-review](11-review.md)). The steps below
> remain the reference for what the human does meanwhile. **Not yet run on the stand.**
>
> **As of 2026-11-29:** the Measurement tab is gone; since 2026-12-02 the button *Measure*
> sits at the top right, set apart from the tabs. The run shows one page per step: title, the steps as a
> bar, "Step k of N" and the remaining machine time (learned from the last three runs,
> `firmware/src/calc/runtime.h`, `/vmrr/timing.md`). No visual-check page (B0 is the
> operator's), the wheel-model page only when the model is missing. STOP is shown in the run
> window only while the drum turns; **STOP or a fault ends only the current step**: the drum
> brakes, then Repeat (the whole step again, in B6 all plateaus), Back or Cancel run. A **pressure
> drop** in the measurement is no stop (2026-12-12, W29): the drum brakes, what was measured stays;
> at or above the series' end pressure the series goes on at the next stage the tire still holds,
> below it the run ends with the post-run. No question asked.
> The system check holds only what is vital and follows live (no Again): controller, motor
> and emergency stop, load cell (with its load in % of full scale, preload included),
> calibration, AirSpy (up to `RUN_CHECK_ALIVE_MS` = 1 min old green, up to
> `RUN_CHECK_AIRSPY_MS` = 5 min orange, older red: turn the wheel), storage when not
> ready (orange) or when the SD takes no new file (write test, red, blocks the run; since 2026-12-21). Drum and wheel Hall are not checked here since 2026-11-30 (a missing drum pulse stops
> the spin-up, a missing wheel pulse shows in the spin-down). The quarter-turn zero check and
> the end-stop step are gone (the end stop is tested in every spin-up, see B5). A red AirSpy
> can be acknowledged (tick *Acknowledge*, then Next; W24 in the protocol); red controller,
> emergency stop, load cell or calibration cannot. Wheel load and pressure are checked in step 1. Cancel run closes straight to Manual.

| # | Step | Duration |
|---|---|---|
| B0 | Before switching on | 5 min |
| B1 | Insert wheel, set geometry | 10 min |
| B2 | Prepare tire | 5 min |
| B3 | Static tare `t`, wheel lifted | 1 min |
| B4 | Pre-run baseline `b`, wheel lifted | 15 min |
| B5 | Warm-up, wheel lowered | 10–30 min |
| B6 | Measurement run: reference 28.8 → plateaus with 28.8 between two → reference 28.8 | 10 min |
| B7 | Check zero, post-run baseline `b`, wheel lifted | 5 min |
| B8 | Let spin down | 5–30 min |
| B9 | Evaluation | 2 min |

### B0 Before switching on

- [ ] Emergency stop reachable and function-tested
- [ ] Drum visually inspected: cracks, joint of the shell sheet, loose screws, magnet
      screws tight
- [ ] Weighing part moves freely, end stops not touching, nothing snagging on the cable
- [ ] Coupling free of play
- [ ] Test wheel secured, locking wedge removed
- [ ] Nothing loose in the test area, no loose clothing, safety glasses
- [ ] Time budgeted for the spin-down (12)
- [ ] Ambient temperature noted (start; once more at the end, step 13 asks)
- [ ] AirSpy awake: turn the wheel once, pressure appears on the Manual page; with several in range check the serial of the connected one against the tire (step 1 lists them)

### B1 Insert wheel and set geometry

- [ ] Thru-axle Ø12 with matching bushings, wheel secured **positively**
- [ ] Wheel **centered on the drum**
- [ ] Clamp the outrigger so that the fork blade is **horizontal** (spirit level) (13)
- [ ] Wheel axle vertically above the drum axle, x = 0 ± 2 mm
- [ ] Turn the wheel by hand: runs freely, no wobble, tire does not run over the drum edge
- [ ] Weigh the wheel load: sliding weight in position, eccentric released, hanging scale
      on the gantry **vertical** at the wheel axle, lift until the wheel just no longer
      touches the drum, read → `l<kg>`; note the position of the sliding weight on the
      tape measure (14)

### B2 Prepare tire

- [ ] Weigh the tire → `J_wheel = J_ref + (m_tire − m_ref) · r_tire²`, `Y<kgm2>`
- [ ] Set pressure cold by gauge; the AirSpy shows it on the Manual page, otherwise
      enter `p<bar>`
- [ ] The firmware measures the tire circumference from the speed ratio (Setup → Wheel)
- [ ] Enter the wheel load from B1, `l<N>` — default `STANDARD_LOAD_N` = **416.9 N**
      (42.5 kg), currently set to 494 N (15)

### B3 Static tare

1. **Lift the wheel.** Nudge the drum by hand, let it settle, stationary. (20)
2. `t`. `TARE_SAMPLES` = 80 samples, 1 s at full rate; with a browser polling, 2 to 4 s.
3. *(Dropped 2026-11-28: the quarter-turn cross-reading. The cogging offset it showed, up to
   0.1 N on F_roll, cancels in Crr because idle-loss curve and measurement share the zero; drift
   is caught by the zero check after the run, W14.)*
4. Repeat after **every** mechanical intervention, including after changing the outrigger
   height or rerouting a cable.

### B4 Pre-run baseline

1. **Lift** the wheel with the eccentric lever.
2. Idle-loss run (console `m0`; in the guided run step 4). The firmware runs through all
   measurement speeds from the settings in order (default `PLATEAUS_KMH`: 15, 28.8, 40,
   50, 60 km/h), waits `SETTLE_MS` at each and averages over `AVG_REVS_PER_POINT`
   **whole** revolutions.
3. Result `M_idle(ω)` → fit `A₀ + B₀·ω²`. Do not skip. (16)

### B5 Warm-up

1. Lower the wheel.
2. **At 28.8 km/h until settled** (17): at least `WARMUP_MIN_MS` = 10 min, then it ends as
   soon as the last `WARMUP_STABLE_MIN` minute values of M span at most `WARMUP_STABLE_NM` and
   the tire temperature has stopped rising; at most `WARMUP_MS` = 30 min. Only runs whose
   warm-up ran to its own end (not cut short by the operator) feed the warm-up reference
   (reference curves of earlier runs, `refruns.h`; 2026-12-06).

**End-stop test (2026-12-03, builder).** Every spin-up tests it by itself, in the run and in manual
driving: the cell torque must follow the motor current (`STOPTEST_*`), from `STOPTEST_MIN_KMH` until
`STOPTEST_END_KMH` below the target. If the load arm is on its stop, the cell falls behind: FAULT "load arm on
its stop", the drum is braked; in a run the step waits (W23). Free the arm or move the stop out, then
*Repeat*. The page shows the test and then its finding: lowest cell/motor ratio and highest cell load.
"Not judged": too short or too little current.
The cell goes to about 85 % of full scale, not to 100 %: the ramp is held there and `MAX_FORCE_N` ends
every drive at 92 %, so a stop above that never disturbs a measurement. At steady speed W25 goes on watching.

### B6 Measurement run

1. *Measure* at the top right (console `m1`), enter the wheel load first.
   **The same list** as in B4 — there is only one. Only the ticked speeds are driven
   (since 2026-12-08). The reference speed is the ticked one closest to 28.8 km/h: the warm-up
   runs there, the guided run drives it straight out of the warm-up, then the list with the
   reference again between two plateaus, then once more; the difference is the drift of the
   run. A single ticked speed is the reference itself (one block, thirds for the drift). Since 2026-11-28 every plateau is normalised with these reference points to the tire
   state after the warm-up (`firmware/src/calc/drift.h`, column "Crr norm." in the protocol):
   the anchor had been lower after the plateaus in all 8 runs of that day. (21)
2. Pressure after the warm-up is in the report (AirSpy); without the sensor, read it now.
3. During the run:
   - [ ] do not touch the rig, do not lean on it
   - [ ] do not change doors or ventilation
4. Pressure series only at 28.8 km/h, **5 min settling time** per step, then measure.
5. Load series only at 28.8 km/h and 4 bar, three loads.
   Support points of both series: [09-measurement-theory](09-measurement-theory.md) §7.1.

### B7 Zero and post-run baseline

1. Lift the wheel. (Since 2026-11-25 there is no room temperature entry; start and end temperature come from the AirSpy, which sits in the room at the valve. It reads about the air temperature, not the tread's (builder 2026-11-30); the protocol and vmrr.de call it air temperature since then, and the warm-up effectively settles on the torque.)
2. The firmware reads the zero (drum stationary, wheel free): deviation from the offset
   > 0.25 N on F_roll is drift of the cell, cable or preload (W14); the fine check is the post-run baseline.
3. `b`, immediately afterwards, in the warm state.

### B8 Spin down and strip down

1. `s`, then **let it spin down freely. Do not brake by hand.**
2. Continue working only when the drum is **visibly stationary**.
3. Before working on the rig: locking wedge between frame and spoke.

### B9 Evaluation and acceptance

1. `python3 analysis/crr.py data/<file>.csv`
2. **Reject** if the post-run baseline deviates from the pre-run baseline at any support
   point by more than **0.04 N** (referred to `F_roll`; 0.02 N until 2026-11-30) (W08), or if zero (W13, W14) or
   reference point (W04) exceed the limit. `crr.py` shows the warnings. (18)
3. Per comparison **A/B/A**: reference tire — test tire — reference tire, in **one**
   session, same load, same pressure.
4. At least three repetitions per tire, state the scatter. Repeats with remounting the
   wheel feed `UNC_REMOUNT_REL` ([03-parameters](03-parameters.md)).
5. Once, run a tire with a published value, 42.5 kg and 28.8 km/h. (19)
6. **Publication** (builder, 2026-11-30): every run goes to vmrr.de/logs, also aborted
   (W06, no result) and invalid ones (W08); the list marks them, the chart leaves them out.
   Every result is evaluated the same way, `tools/report_pdf --uniform` (revision R3, run by
   `tools/sync_runs.py`); the stand's protocol.md and points.csv stay as written. Measure only
   with committed firmware: a "-dirty" build writes W26, its source cannot be recovered.

### B9a Pressure series

As of 2026-11-30. One wheel at several pressures, **high to low** (lower pressure heats the tire
more, so each step warms it further instead of waiting for it to cool). Tick *Pressure series* in
step 1. Zeroing, idle loss before and wheel model run once as usual. After each measurement the
drum stops and the page *Next pressure* shows the next pressure (one *Step* lower), what is still to
go and the pressure live. The wheel stays down (builder 2026-12-03; until then it was lifted for a
zero check between the pressures). *Pressure set, start*: the warm-up starts at once, with a minimum of
`WARMUP_SERIES_MIN_MS` and the usual settle test, then the measurement. *End series* instead
of the next pressure runs the post-run (zero, idle loss) once for all pressures (a shifted zero: W14 in every report); each pressure
gets its own report and upload, with the shared idle loss before and after (W08 applies to the
whole series). Cancel run drops the finished pressures (W27). Raw data of the whole series lie in
the first pressure's directory.

### B9b Automatic pressure series

As of 2026-12-03, not yet run on the stand; needs the valve bleeder ([04-hardware](04-hardware.md)
§16) and a live AirSpy. Enter an *End pressure* under *Pressure series* in step 1; empty = by hand
as in B9a. *Step* (`BLEED_STEP_BAR`) and *Window* (`BLEED_WIN_BAR`) can be changed per run.
A new run has the series ticked, every Setup speed and the end pressure `RUN_SERIES_END_BAR` = 3 bar
preselected (builder 2026-12-12). *Start pressure* (builder 2026-12-11) is empty by default = start where
the tire is; entered, the tire is let down to it first. The targets are counted down from the start pressure,
not from the reading; the last one is the end pressure. All letting-down and the bleed test run at
`BLEED_KMH` = 15 km/h.

0. Tire above the start pressure's window: before the first warm-up the stand lets it down at
   `BLEED_KMH` as in step 3. Not reached (failure, *Skip rest*): the warm-up follows anyway, at the
   pressure there is (W28).
1. Warm-up and measurement at the first pressure as usual. The drum then does not stop; it slows
   down to `BLEED_KMH`, the wheel stays down.
2. The AirSpy is read: at least `BLEED_WAIT_MIN_MS`, until the value has stood still for
   `BLEED_STABLE_MS`, at most `BLEED_WAIT_MAX_MS`.
3. Dose: the slider is pressed for a whole number of wheel turns, from wheel pulse to wheel pulse.
   The servo's travel time delays both ends alike and cancels out. First a probe of `BLEED_PROBE_TURNS`
   (1) turn, then step 2 again; the next dose follows from the measured drop per turn, at most `BLEED_RAMP`
   (2) × the last dose's passes: `BLEED_GAIN_FIRST`
   (50 %) of what is missing in one go, then 80 % of the rest (`BLEED_GAIN_SECOND`), then the rest
   (`BLEED_GAIN`). Later pressures of the series start at 80 % from the valve constant learned so far.
   Landing below the window by at most half a step (`BLEED_UNDER_STEP`) counts as reached: the
   pressure is measured where it is (air cannot be put back). The AirSpy tile shows start, now and target on a scale.
4. In the window: next pressure. No new full warm-up, but at least `WARMUP_SERIES_MIN_MS` (2 min) at 28.8 km/h
   and the settle test on values every 30 s, the last 4 of them (builder 2026-12-11; 5 min with minute values before): the tire has cooled at low speed and works harder at the lower
   pressure ([09-measurement-theory](09-measurement-theory.md) §7.1). *Skip rest* cuts it short (W11).
5. At the end pressure the drum stops; post-run once for all. The zero is checked there, not
   between the pressures (the wheel is not lifted); W14 then goes into every report it applies to.

**Given up (W28, push message)** when too much air went out (more than half a step below the target, or the floor), none after `BLEED_NO_DROP_MAX` doses,
the target is not reached after `BLEED_TRIES_MAX`, the value does not settle, no AirSpy value or no
wheel pulse comes, or on *By hand*. The drum stops, the finished pressures stay, and the series goes on
by hand on the page *Next pressure* (B9a). There (builder 2026-12-13) *Automatic* hands the series back to
the servo: a retry from where the tire is, or, after a step made by hand, automatic from here on (below
the window the pressure counts as set). *Bleed* (drum standing) pushes the valve once for
`BLEED_MANUAL_MS`, to try it.

### B10 What a change entails

| changed | to be redone |
|---|---|
| Speed, pressure, load | nothing; for pressure and load, 5 min re-warming |
| **Tire** | correct `J_wheel` (B2), **new baseline**, **full 30 min** warm-up |
| **Wheel** | additionally A5.4 (bifilar) and A5.5 (wheel spin-down) |

---

## As of 2026-11-24: what is still missing before the first measurement run

- **Wire the Hall sensor to the 8 drum marks** (`PIN_MARK`; the magnets are mounted).
  Without the sensor the "10 revolutions" are computed from the controller speed and can
  be off by up to one revolution; with the mark Hall sensor every 8th edge counts as a
  real revolution, plus speed, standstill check and angle bins. For a fixed angular zero
  and a self-correcting count, optionally an **intermediate magnet** centered in one 45°
  gap plus counterweight ([04-hardware](04-hardware.md) §8.6); the firmware detects it on
  its own. There is no separate index Hall (removed 2026-12-07).
- **Bifilar pendulum** (A5.4) → `Y<kgm2>`; until then ±3.5 % on the wheel model.
- **Calibrate directly** (A2, since 2026-11-28); a lever calibration from before counts as unknown.
- **Weigh the wheel load** (B1) instead of calculating it; the default 494 N is
  calculated.
- There is no mechanical brake — [07-safety](07-safety.md) §3.

## Notes

1. If the cell is missing, `i` reports the HX711 with pin numbers; if the motor controller
   is missing, it is the UART. Resolve both before the first weight.
2. 1 mm error on the circumference is 0.03 %. Drum 2.0: 2.934 m (2026-12-07); drum 1.x 2.842 m (2026-11-23, A14 done);
   redo after every change to the surface.
3. Since 2026-11-28 the cell alone is calibrated (force at the cell, F = m·g); the torque is
   that force times the cell arm. The lever calibration over the calibration arm and the
   check weight in every run were dropped. [09-measurement-theory](09-measurement-theory.md) §5.1.
4. 1 mm on 84 mm is 1.2 % on every torque. [09-measurement-theory](09-measurement-theory.md) §5.1.
5. 2000 g are 19.6 N = 40 % of full scale; the measuring range lies at 44 to 59 %. The
   stirrup stays on during the zero, so only the weights are measured.
6. The factor is displayed, **not** automatically written to `config.h`
   ([10-firmware](10-firmware.md) W4). It is stored in NVS nonetheless; `r` resets it.
7. The breakaway torque is static friction plus cogging torque, `DRUM_LOSS_CONST_NM` the
   running friction. If breakaway is far above it, something is binding.
8. This makes the lever balance reproducibly adjustable, even without weighing. The
   position read goes into the CSV; if it deviates, something has changed on the wheel,
   the tire or the mechanics.
9. The spin-down yields `M_verlust` **without** the load cell. Its agreement with the
   idle-loss curve is the sharpest available test of the whole system —
   [09-measurement-theory](09-measurement-theory.md) §9.1.
10. Without this run the wheel loss sits unseparated in the result: 0.25 Nm is an apparent
    Crr of 0.00129, half of the best racing tire.
    [09-measurement-theory](09-measurement-theory.md) §9.3.
11. Shortcuts backfire: the differences to be measured are smaller than the effects of a
    skipped step. Two good racing tires are separated by 0.2 N of tangential force.
12. No brake. At 60 km/h about 1.3 kJ is stored; depending on the drag torque the
    spin-down takes 3 to 80 min — [09-measurement-theory](09-measurement-theory.md) §8.9.
13. A horizontal blade means: pivot at wheel-axle height, the tangential force has no
    lever, the correction term vanishes. [08-stand](08-stand.md) §5.2.
14. Pull vertically (5° of tilt is 0.4 %) and lift only 1 to 2 mm so that the arm stays in
    the measuring position. Route b, later: two load cells at the axle.
    [09-measurement-theory](09-measurement-theory.md) §5.2.
15. 416.9 N (42.5 kg) is the load of the published Crr database, so that the values are
    comparable.
16. Static tare and idle-loss curve capture different things and do not replace each
    other: the tare the ADC offset and the dead weight, the curve the aerodynamics.
    [09-measurement-theory](09-measurement-theory.md) §5.3.
17. 30 min is what the commercial reference test rig allows. Its temperature stability of
    ±0.5 °C cannot be achieved in the workshop — which is why the A/B/A protocol carries
    the weight.
18. 0.02 N is 1.3 % of the racing-tire signal. Usual causes for a divergence: temperature
    drift of the bearings, a changed cable, draught.
    [09-measurement-theory](09-measurement-theory.md) §8.8.
19. The absolute values will not match exactly
    ([09-measurement-theory](09-measurement-theory.md) §10), but the order of magnitude
    must fit and the ranking of several tires must be right. Expectation from the
    curvature approximation: 3 to 4 % below the database
    ([11-review](11-review.md) D5).
20. At standstill the arm carries the motor's cogging torque if the tire's static friction
    holds the rotor at an arbitrary angle — up to 0.2 Nm in the offset. Left free, the
    rotor drops into a detent position, where it is zero.
    [09-measurement-theory](09-measurement-theory.md) §5.3.
21. The tire cools at 15 km/h and warms beyond the warm-up state up to 60 km/h. The
    reference point immediately after the warm-up is the comparison value against the
    database; the second one measures the drift of the whole run.
    [09-measurement-theory](09-measurement-theory.md) §7.1.
