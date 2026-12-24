# Parameters

Mirrors `firmware/src/config.h` 1:1. Every change here **and** there.

Origin: `meas` = measured · `calc` = calculated · `DS` = datasheet · `est` = estimated ·
`spec` = specified (design decision) · `TBD` = to be determined. Two tags joined by `+` name
both parts (e.g. a measured value with an estimated margin). The same tags stand in `config.h`.

## 0 Physics and units

| Symbol | Constant | Value | Unit | Origin | Determination |
|---|---|---|---|---|---|
| g | `GRAVITY_MS2` | 9.80665 | m/s² | spec | Standard gravity (CGPM 1901). The only place it is written (2026-11-30); before, 14 copies in code and UI. |
| p_atm | `ATM_BAR` | 1.01325 | bar | spec | Standard atmosphere (ISO 2533). Absolute pressure = gauge + this, for the dose model of the automatic pressure series (`calc/bleed.h`, 2026-12-07). Tire pressures stay gauge bar like the AirSpy's; only the ratio of two absolute pressures enters, so the day's air pressure (±3 %) shifts a dose by well under 1 %. |
| π | `PI_F` | 3.14159265358979 | – | spec | π as float, because `config.h` is Arduino-free since 2026-11-30 (host tests, `tools/report_pdf` and `calc/` include it) and Arduino's `PI` is not available there. |

## 1 Geometry

| Symbol | Constant | Value | Unit | Origin | Determination |
|---|---|---|---|---|---|
| U | `DRUM_CIRCUMFERENCE_M` | **2.934** | m | meas | **Drum 2.0 (plywood), 2026-12-07: 2934 mm, Ø 933.9 mm**, as the builder set it on the stand (settings). Drum 1.x (aluminium): **2026-11-23 with the tape measure around the finished surface: 2842 mm**, Ø 904.6 mm. For a while this said 2.931 (Ø 933) while `config.h` carried 2.837 — both replaced ([09-measurement-theory](09-measurement-theory.md) §1.5). The earlier value 3.000 applied to the planned Ø-955 drum and was 2.4 % too large. Re-measure after every change to the surface: tape measure around the drum, average 3 measurements. 1 mm error = 0.03 %. |
| r | `DRUM_RADIUS_M` | **0.4670** | m | calc | U / 2π with U = 2.934 m (drum 2.0, since 2026-12-07). Drum 1.x: 0.4523 m (U = 2.842 m); the worked examples in the documents dated before 2026-12-07 keep it. The radius enters every torque and every tangential force; an error here is 1:1 an error on Crr. |
| L | `TORQUE_ARM_M` | **0.084** | m | **meas** | **On the build 2026-11-23: 84 mm** drum axis to scale, stated by the builder at the rig; the ±0.1 mm check with a caliper is still open ([06-open-questions](06-open-questions.md) A12). **The stand works with the arm from its settings (NVS): 85.0 mm** in every calibration and run since 2026-11-27 (column "Cell arm mm" of [../data/sd/vmrr/calibration.md](../data/sd/vmrr/calibration.md), `arm_m` in the raw-log JSON); this default applies only without a stored value. Previously planned 0.080. Applies to the **5-kg cell**. Design case steady-state 1.83 Nm → 21.8 N = 44 % FS; including ramp 2.43 Nm → 28.9 N = 59 %. Derivation [08-stand](08-stand.md) §5.2. **Since 2026-11-28 L enters every torque 1:1:** the cell is calibrated directly (weights on the Bowden cable, arm lifted, `k = m·g / Δcounts`), the torque is `M = counts·k·L`. 1 mm on 84 mm = 1.2 %, so L has to be measured to ±0.1 mm (method: caliper, drum axis to the cable axis at the cell); budget item `UNC_ARM_REL`. Until 2026-11-28 the lever calibration over `CALIB_ARM_M` (dropped) made L cancel out ([11-review](11-review.md) D2). |
| — | `CELL_INERTIA_KGM2` | **1.82** | kg·m² | meas | Inertia **as the load cell sees it**, wheel lifted (2026-11-29, after the external review): step of the cell torque at the start of every upward plateau change divided by the ramp's angular acceleration, `analysis/j_from_ramps.py` over the raw logs of 2026-11-28 — 36 ramps, median 1.823, quartiles 1.817–1.861. 6 % below the drum 1.x geometry value 1.94 kg·m² (`DRUM_INERTIA_KGM2`, unused since 2026-12-08 and removed 2026-12-21). The inertia correction per point uses this value; with the wheel turning the ramps give 1.97, the wheel's share 0.15 as `J_wheel·(r/r_wheel)²` expects. **Since 2026-12-08 only the start value** until the run-ups have learned the drum's inertia (drum and motor rotor, the wheel taken off while it turns; `speedctl.cpp` learnedInertia, NVS `j_cell` per drum circumference). Point correction, auto zero, coast time, energy and the protocol use the learned value. Drum 2.0 with the motor rotor: 1.56 to 2.06 in the protocols of 2026-12-08 to 2026-12-12, 1.565 after 124 run-ups. |
| — | `UNC_J_REL` | 0.05 | – | est | Relative uncertainty of `CELL_INERTIA_KGM2`: quartile half range 1.2 % plus about 1 % from the loss curve rising over the ramp span, rounded up (0.05 estimated until 2026-11-29). Residual of the inertia correction in the budget. 2026-12-08: 0.05 [est] for the learned inertia — single run-ups on drum 2.0 lifted gave 1.49 to 1.73 (about ±7 %), the running mean over several is taken; until the scatter of that mean is known. |
| — | `DRUM_J_LEARN_WEIGHT` | 0.3 | – | est | Weight of a new run-up in the running mean of the learned drum inertia (first run-up on a drum taken whole). |
| — | `DRUM_LOSS_CONST_NM` | **0.472** | Nm | **meas** | Constant part of the idle loss torque from the spin-down: drum bearings **and** motor friction, not separable in the spin-down. In the cradle measurement only the **motor part** cancels out (motor bearings, cogging torque, iron losses act between stator and rotor). The **drum bearings** are two pillow-block bearings for the 15-mm shaft on the stand; the motor is only flanged on and has no suspension apart from its two inner bearings — so they lie **outside** and are measured along. Their share sits in the A₀ of the idle-loss curve and is subtracted with it; the load-dependent increase under wheel load remains as `UNC_BEARING_REL` ([06-open-questions](06-open-questions.md) A11). |
| — | `DRUM_LOSS_OMEGA2_NM` | **3.178·10⁻⁴** | Nm·s² | **meas** | Factor of the ω² part: **aerodynamic drag of the drum**, the part that does *not* cancel out. Both values determined on 2026-11-17 from the **free spin-down**: 97 → 29 km/h in 140 s, eight support points, M = J·dω/dt, fit M = a + b·ω². At 60 km/h this gives 0.43 Nm of aerodynamic drag — [09-measurement-theory](09-measurement-theory.md) quotes 0.27 Nm for it, the measured value is **1.6 times larger**. Against a useful signal of 1.32 Nm (Crr 0.007 at 417 N) that is 33 % instead of 20 %, at 100 km/h even 91 %. Re-record as soon as anything changes on the drum surface or enclosure. **Since 2026-12-08 both `DRUM_LOSS_*` are only the last fallback** (drum 1.x): where no baseline was measured, the idle loss learned from the last free coast-down on this drum is used (`COAST_LOSS_*`). |
| — | `COAST_LOSS_BLOCK_S` | 2.0 | s | est | Idle loss learned from every free coast-down with the wheel lifted (calc/coastfit.h, 2026-12-08): M = J·Δω/T per block of this length, fitted as a0 + b0·ω². Used where no baseline was measured (coast time of the descent decision); NVS `loss_*` per drum circumference. |
| — | `COAST_LOSS_MIN_POINTS` | 5 | – | est | Blocks a coast-down needs for a fit. |
| — | `COAST_LOSS_SPREAD_W2` | 40 | (rad/s)² | est | ... spreading by at least this in ω² (standard deviation); 28.8 to 8 km/h spans 23 to 293 on drum 2.0. |
| i | `BELT_RATIO` | 1.00 | – | spec | **Direct drive**: drum on the motor rotor, no transmission. Constant stays for the case of a later belt. |

## 2 Torque measurement

| Symbol | Constant | Value | Unit | Origin | Determination |
|---|---|---|---|---|---|
| — | `LOADCELL_CAPACITY_N` | 49.03 | N | est | **5 kg** as stated by the builder 2026-11-16. The documents said 10 kg until then — read the nameplate, then set to DS. |
| — | `LOADCELL_TYPE` | "5 kg (nameplate not read)" | – | spec | Load-cell type for the protocol's "Stand build" section. Nameplate still to be read. |
| — | `LOADCELL_AMP` | "HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26" | – | spec | Amplifier board as fitted, for the protocol; [04-hardware](04-hardware.md) §5.5. |
| — | `STAND_REV_LEN` | 160 | characters | spec | Longest stand revision text (Setup → Stand, console `B`). |
| — | `PROFILE_NAME_MAX_LEN` | 40 | characters | spec | Longest part name of a profile; longer is cut (display, run header). |
| — | `LOADCELL_N_PER_COUNT` | **0.00002668** | N/count | **meas** | **Calibrated 2026-11-23** with the lever calibration (dropped 2026-11-28): certified 1-kg weight at 330 mm, cell arm 84 mm → 38.53 N at the cell. One weight, linearity not checked. **Since 2026-11-28 determined directly at the cell:** arm lifted, stirrup on the Bowden cable, 200 / 500 / 1000 / 2000 g, least-squares line, factor = 1/slope ([05-test-procedure](05-test-procedure.md) A2, [09-measurement-theory](09-measurement-theory.md) §5.1). **The stand works with the factor of its last calibration from its settings (NVS): 0.00002369 N/count, direct, 2026-12-02** ([../data/sd/vmrr/calibration.md](../data/sd/vmrr/calibration.md)); this default applies only without one. Enter the value of a direct calibration here and in `config.h`. |
| — | `HX711_GAIN_PULSES` | 1 | – | DS | 1 = channel A gain 128, 3 = channel B gain 32 |
| — | `HX711_RATE_SPS` | 80 | 1/s | DS | RATE pin to VCC. At 60 km/h ≈ 14 samples per revolution. |
| — | `HX711_RATE_MIN_REL` | 0.95 | – | est | Rate watch (2026-12-23, `calc/ratewatch.h`): a measuring point with fewer load-cell values per second than this fraction of the rate measured at calibration (never below `HX711_RATE_SPS`, the nominal one without a calibration) lost values to a slow main loop → W30 with the longest loop round and the longest timed section of that point; the point stays valid, the protocol states the lowest point rate. 94 protocols up to 2026-12-22: 83.0 to 84.0 values/s over the run. |
| — | `TARE_SAMPLES` | 80 | – | est | static tare, 1 s at 80 SPS (200 until 2026-11-24: the noise does not need it, 143 counts peak-to-peak are 0.001 N on F_roll; in practice the main loop sets the pace, it polls the HX711 and with a browser attached only 20 to 40 values per second get through) |
| — | `VESC_TACHO_PER_REV` | 90 | – | meas | 6 tachometer steps per electrical revolution × 15 pole pairs; 900 steps over 10 revolutions ([../hardware/vesc-config-fw7.01/README](../hardware/vesc-config-fw7.01/README.md)). The controller counts them even when the drum is turned by hand; the quarter-turn zero check that used this was dropped 2026-11-28 |
| — | `RUN_TURN_DEG` | 90 | ° | est | Quarter-turn zero check, dropped from the firmware 2026-11-28 (the cogging offset cancels in Crr); only `tools/fake_stand.py` still reads it. `RUN_TURN_TOL_DEG` and `RUN_TURN_STANDSTILL_MS` were removed 2026-12-06. |
| — | `AZ_POSITIONS` | 2 | – | est | **Console `Z` only since 2026-11-28** (comparison of zero methods; never sets the tare; not used by calibration or run; kept 2026-12-06, its crawl drive is gated like every drive, [07-safety](07-safety.md) §4). Automatic zero by the drum motor (autozero.h, method of 2026-11-27): readings, alternating in direction (+, −); must be even. Mean = zero (cogging ripple and drum friction cancel), half the difference = drum friction. |
| — | `AZ_SPIN_KMH` | 10 | km/h | spec | Drum speed of the readings. Builder 2026-11-27: "10 or 15 km/h would be fine". Drum losses there hardly above standstill (0.472 Nm + 3.178e-4·ω² Nm, [12-logbook](12-logbook.md) 2026-11-17: ω² part 0.012 Nm at 10 km/h). |
| — | `AZ_SPIN_REVS` | 5 | – | est | Whole drum revolutions averaged per direction (about 5 s at 10 km/h). |
| — | `AZ_SPIN_TOL_KMH` | 1.0 | km/h | est | Band around `AZ_SPIN_KMH` that counts as steady. |
| — | `AZ_SPIN_STEADY_MS` | 3000 | ms | est | Steady this long before the duty is frozen and the reading starts. |
| — | `AZ_SPIN_DRIFT_KMH` | 0.05 | km/h | est | Speed of the first against the last revolution of a reading (from the revolution times); more and the reading is repeated. 0.05 km/h over the 5 s are about 0.012 Nm with `DRUM_INERTIA_KGM2`, 0.4 % of the 1 kg torque. |
| — | `AZ_MIN_WINDOW_S` | 0.2 | s | est | Shorter between first and last revolution of a reading: no inertia correction. |
| — | `AZ_POS_TIMEOUT_MS` | 60000 | ms | est | A reading (stop, spin-up, revolutions) not finished after this long stops the procedure. |
| — | `AZ_WHEEL_PULSES_MAX` | 1 | – | est | Test-wheel pulses during the procedure that mean "wheel on the drum". At 10 km/h a wheel resting on the drum turns along at once. |
| — | `CRAWL_KMH_MAX` | 15 | km/h | spec | Highest speed `speedctl::crawl` accepts (builder 2026-11-27). |
| — | `CRAWL_DUTY_MAX` | 0.15 | – | est | Duty limit of the crawl; 15 km/h needs 0.136 at the 33.8 V sag of 2026-11-17 (`MOTOR_NO_LOAD_RPM_PER_V`). Above it the crawl ends. |
| — | `CRAWL_RAMP_PER_S` | 0.02 | 1/s | est | Duty ramp of the crawl towards feed-forward plus trim. |
| — | `CRAWL_TRIM_PER_KMH_S` | 0.002 | 1/(km/h·s) | est | Integral trim of the crawl on the speed error, frozen while reading. |
| — | `CRAWL_MAX_FACTOR` | 1.5 | – | est | Faster than this times the crawl speed ends the crawl. |
| — | `TARE_TIMEOUT_MS` | 15000 | ms | est | Abort the tare if not enough values arrive (5000 until 2026-11-24: with a browser polling, the main loop only picks up 20 to 40 cell values per second, and the tare ended by the clock after about 50 of 200 values). The progress bar follows whichever end comes first. Since 2026-11-20 the tare runs **non-blocking** (`tareBegin`/`tareBusy`/`tareCount`); without an abort a silent HX711 would occupy the `TARE` state forever. |
| — | `TRACE_N` | 160 | – | spec | Live curve of the raw values in the guided run while zeroing (step 4) and at the zero point after the run: the last 160 values, 2 s at 80 SPS. Display only. |
| — | `DISPLAY_AVG_N` | 40 | – | spec | Moving average for the **display**, 0.5 s at 80 SPS. A number jittering at 80 Hz is neither readable nor meaningful ([10-firmware](10-firmware.md) W5, D6). Has nothing to do with the revolution-synchronous averaging of the **measurement** (`AVG_REVS_PER_POINT`) — the two run independently. |

> No forces and no Crr without a valid factor: `settings::calibrated()` is false while the active
> factor (NVS, else `LOADCELL_N_PER_COUNT`) is 0, and a new factor is taken only within
> 0 < k < `LOADCELL_NPC_MAX`. Uncalibrated, `torque::` returns NAN and only raw values are output.
> That is intentional.

## 3 Speed sensors

| Symbol | Constant | Value | Unit | Origin | Determination |
|---|---|---|---|---|---|
| k | `MARKS_PER_REV` | 8 | – | spec | screwed-on magnets on the pitch circle of the 8 spacer blocks, [04-hardware](04-hardware.md) §9 (mounted). More marks bring no accuracy, only latency. **Since 2026-11-24 the firmware counts every 8th edge as a full revolution without a separate index sensor** — exact, independent of the pitch. A single Hall at the 8 marks is therefore enough for the measurement. The never-fitted index Hall (`PIN_INDEX`, GPIO 5) was removed on 2026-12-07 (builder). **Since 2026-12-08 only the start value:** the count is learned from the motor at steady speed (direct drive: marks over motor revolutions, `state.cpp` learnMarks) and stored per drum circumference; a window with a missed or extra pulse counts for nothing. |
| — | `MARKS_PER_REV_MIN` | 2 | – | spec | Range a learned mark count may take. |
| — | `MARKS_PER_REV_MAX` | 32 | – | spec | ... and its top; the torque bins per mark are sized for it. |
| — | `MARKS_LEARN_REVS` | 20 | – | est | Motor revolutions at steady speed per count; a different count is taken when two windows agree. |
| — | `MARKS_LEARN_TOL_REL` | 0.02 | – | est | Marks per motor revolution must be this close to a whole number. |
| — | `MARK_PATTERN_INDEX` | false | – | spec | **Off since 2026-11-30: ninth magnet removed (builder), only the 8 marks.** Detection of the optional **intermediate magnet** ([04-hardware](04-hardware.md) §8.6): a ninth magnet centred in a 45° gap gives the single mark Hall a fixed angular zero and lets the revolution count re-lock every revolution. Automatic; without the magnet the firmware counts every 8th edge. |
| — | `MARK_SHORT_RATIO` | 0.7 | – | est | An interval below this fraction of the reference (`MARK_REF_N`, median) counts as a half (22.5°). The ramp changes a 20-ms interval by 0.1 %, pitch errors of the marks are a few percent — 0.7 separates safely. |
| — | `MARK_MISSED_RATIO` | 1.6 | – | est | Above this an edge counts as swallowed (counter *swallowed* on the sensor side). |
| — | `MARK_FAULT_REVS` | 20 | – | est | Magnet check (calc/markcheck.h, 2026-12-07, a magnet mounted the wrong way round): window in drum revolutions while the ramp is at the target and the controller speed above `MARK_PATTERN_MIN_KMH` (not the mark speed or its dv/dt: a bad mark makes both jump and would reset the check). |
| — | `MARK_FAULT_MAX` | 2 | – | est | More missing (above `MARK_MISSED_RATIO`) plus extra (below `MARK_SHORT_RATIO`) marks than this in the window is a FAULT. A wrong-way magnet misses once per revolution and trips in the third; one extra edge (two short intervals) does not. |
| — | `MARK_PATTERN_CONFIRM` | 2 | – | est | This many times "short, short" must come at a spacing of exactly 9 pulses before the pattern is accepted — a single spurious pulse produces it too, but not periodically. |
| — | `WHEEL_MARKS_PER_REV` | **1** | – | spec | Magnets on the spokes of the test wheel, sensor at the dropout, [09-measurement-theory](09-measurement-theory.md) §4. Since 2026-11-22 **one** magnet is fitted. Speed over a window of one full revolution; more magnets would bring no accuracy, only a faster update. The value must match the wheel, otherwise speed and wheel circumference are wrong by this factor. |
| — | `WHEEL_CIRC_WINDOW_REVS` | 10 | – | spec | moving window for the wheel circumference, in wheel revolutions; recalculated on every pulse ([04-hardware](04-hardware.md) §14.1). At 15 km/h that is about 4 s. |
| — | `WHEEL_CIRC_GAP_MS` | 3000 | ms | est | without a wheel pulse the wheel counts as stationary, the window expires |
| — | `WHEEL_CIRC_SLIP_REL` | 0.03 | — | est | Slip / wheel lifted: the circumference from the last single wheel revolution may deviate from the window mean by at most this much, otherwise the window is discarded and the display goes blank (2026-11-26). Check on the stand: steady running must stay well below. |
| — | `WHEEL_ON_DRUM_TOL_REL` | 0.1 | – | est | The wheel counts as rolling on the drum when its surface speed is within this of the drum's (`speedctl.cpp` wheelOnDrum, 2026-12-08): only then its J comes off the run-up's measured J; a lifted wheel spinning on its own stops the drum J being learned from that run-up. |
| — | `DRUMLEARN_KMH` | 28.8 | km/h | spec | Learning a drum by itself (Setup "Learn drum", console `b`, calc/drumlearn.h, 2026-12-08): the speed of its run-ups. |
| — | `DRUMLEARN_RUNS` | 1 | – | est | Run-ups, relay stop between; the last coasts down freely (idle loss). One since 2026-12-08: every measuring run-up refines J afterwards (EMA `DRUM_J_LEARN_WEIGHT`), the marks and the idle loss are learned in normal runs too; a J error of a few % barely matters on a plateau (dv/dt about 0). |
| — | `DRUMLEARN_HOLD_S` | 16 | s | est | At speed per run-up, at least: JFit needs 6 s after arrival, the marks two windows of `MARKS_LEARN_REVS` (about 15 s at 28.8 km/h on drum 2.0). |
| — | `DRUMLEARN_TIMEOUT_S` | 400 | s | est | Per step; the free coast-down from 28.8 km/h took about 200 s on drum 2.0. |
| — | `LIFT_TRAVEL_MIN_S`, `LIFT_TRAVEL_MAX_S` | 1, 120 | s | est | Plausible travel time in Setup ([10-firmware](10-firmware.md) §7.3), margin included; the time itself is set there (NVS `lift`), TBD until measured. One time since 2026-12-09 (builder): the separate buffer was dropped, an old one is added to the travel time once. |
| — | `LIFT_REVERSE_MS` | 300 | ms | est | Both relays released before the other one pulls in. |
| — | `LIFT_LOWER_KMH` | 10 | km/h | spec | The drum runs up to this with the wheel lifted, then the wheel is lowered (breakaway under load, logbook 2026-11-28; builder 2026-12-08). Also the speed at which the wheel is turned for the AirSpy. |
| — | `LIFT_LOWER_TOL_KMH` | 1.0 | km/h | est | This close to `LIFT_LOWER_KMH`: lower. |
| — | `LIFT_SEE_KMH` | 3.0 | km/h | est | Drum at least this fast: the wheel against the drum tells contact. |
| — | `LIFT_CONTACT_MS` | 5000 | ms | est | Lowered but not rolling this long after the move: the drive stops, "Wheel not on drum". |
| — | `LIFT_FREE_TIMEOUT_MS` | 30000 | ms | est | Lifted in the wizard, but the wheel still not slower than the drum (`WIZ_SLIP_RATIO`): stop, "Wheel not lifted". |
| — | `LIFT_AIRSPY_TIMEOUT_MS` | 90000 | ms | est | Turning the wheel for the AirSpy before the run, counted from wheel contact (since 2026-12-10): then give up, pressure by hand. |
| — | `MIN_PULSE_US` | 800 | µs | calc | Shortest spacing at 8 marks and U = 2.934 m: 60 km/h → 22.0 ms, 103 km/h (`MAX_DRUM_RPM`) → 12.8 ms. 800 µs safely filters only interference. |
| — | `MARK_ECHO_GROWTH_PCT` | 150 | % | est | The echo reference (last accepted mark spacing) grows by at most this per spacing (calc/markspeed.h, 2026-11-29). Run 2026-11-29-1857: the Hall missed two pulses per revolution, the 132 ms gap became the reference and the next real mark (45 ms) was discarded as an echo (116 echoes). |
| — | `MARK_WHEEL_COUPLE_US` | 50 | µs | measured | Crosstalk: a drum edge this close to any wheel edge (phantom ones included) that also splits a mark interval (below `MARK_WHEEL_COUPLE_PCT`) is withdrawn. Run schwalbe-pro-one-sr-28-406-2026-12-08-1219: about 85 extra drum edges in 10 min of warm-up, 2 to 3 µs (once 38 µs) before a real or phantom wheel edge, none with the wheel lifted; the 4.7 nF at the sensors are missing. |
| — | `HALL_PCNT_DEFAULT` | false | — | spec | Hall glitch filter off by default (builder 2026-12-10): on only while the lift actuator is not suppressed, and only if the stand test shows it helps. Switched in Setup → Sensors (console `gf1` / `gf0`), kept in the NVS (`hall_pcnt`), survives a settings reset. |
| — | `HALL_PCNT_FILTER_US` | 12 | µs | est | Drum and wheel edges through the pulse counters (PCNT): low pulses shorter than this are ignored. The lift actuator's spikes are a few µs wide (raw logs 2026-12-10-001553/-001739/-001904); a real mark holds the line low for milliseconds. Just below the counter's longest filter. |
| — | `HALL_PCNT_APB_HZ` | 80 000 000 | Hz | datasheet | APB clock of the ESP32-S3, the PCNT filter's time base. |
| — | `HALL_PCNT_FILTER_MAX_CYC` | 1023 | cycles | datasheet | 10-bit filter threshold of the ESP32-S3 PCNT: 12.79 µs at 80 MHz. |
| — | `MARK_WHEEL_COUPLE_PCT` | 85 | % | est | Split-interval limit of that check: the coupled edges split 0.35 to 0.74 of an interval, a real mark has a whole one within a few % of pitch error. |
| — | `IDLE_ONE_SPEED_TOL_KMH` | 1.0 | km/h | est | Idle-loss pre-run with all points within this span = one speed: their mean is the idle loss at that speed (A0, B0 = 0, calc/loss.h `idleOneSpeed`, 2026-11-29). Before, a run with only one plateau had no idle loss subtracted (W12): all runs on drum 0.2 on 2026-11-29 lacked 0.09–0.14 Nm, Crr 0.0004–0.0006 too high. |
| — | `MARK_SPAN_TOL_REL` | 0.05 | – | est | Drum speed: the time over the last revolution's pulses must agree with `MARKS_PER_REV` median spacings to 5 %, else pulses are missing and the median gives the revolution (calc/markspeed.h, 2026-11-29). Regular spacings scatter ±2.5 % (raw log 2026-11-29); a missed intermediate pulse makes +12.5 %. Run 1857 read 16.5 instead of 28.8 km/h and tripped the wheel circumference check four times. |
| `MARK_SPAN_MAX_US` | 1000000 | µs | est | Longest span the drum speed is taken over (calc/markspeed.h `markSpanCount`): a whole revolution (cancels the magnet spacing, drum 2.0 −2.6 to +2.0 %) up to this, below as many spacings as fit. Braking below 3 km/h the whole revolution lagged 3.5 s and took turns with the overdue-mark bound: 3.8, 2.9, 3.4, 2.2, 3.1 km/h (builder 2026-12-07, raw_2026-12-07-234225). |
| — | `MARK_REF_N` | 9 | – | spec | Reference "regular mark spacing" for the intermediate-magnet pattern = median of the last 9 spacings (at most 2 of 9 are halves). Until 2026-11-25 a moving mean of regular spacings only: if it started with a slow spacing at start-up (817 ms), every later spacing counted as short, the mean was never updated again, and the intermediate magnet was never detected. |
| — | `MARK_PATTERN_MIN_KMH` | 6 | km/h | est | Below this no spacing is classified (short/missed): at start-up the speed changes too much within one revolution. Below it the pattern is neither confirmed nor checked; the speed window keeps the confirmed 9 pulses. |
| — | `MARK_CLASSIFY_MAX_US` | 1000000 | µs | est | A longer mark interval is not classified as short or missed. |
| — | `MARK_ECHO_PCT` | 35 | % | est | **Double pulse filter** on the drum marks: an edge after less than 35 % of the last mark spacing is an echo of the same mark and is discarded (counted, shown in `i`). Found on 2026-11-25: three jumps of the mark speed by exactly one extra pulse, e.g. 99.4 → 113.8 km/h = 8/7 at 100 km/h. `MIN_PULSE_US` does not catch it. 35 % lets the intermediate magnet (half spacing) through. Active from the second spacing after a standstill. |
| — | `WHEEL_ECHO_PCT` | 50 | % | est | A test-wheel edge after less than 50 % of the last wheel interval is a phantom and is rejected (bit 7 in the raw log). Found 2026-11-26: the brake relays dropping put a second pulse 5 and 17 ms after a real one; in the spin-down that made the wheel model about eight times too high. |
| — | `SPEED_STALE_GRACE_US` | 100000 | µs | est | The last pulse may be this much older than two **mark spacings**; beyond that the drum counts as standing and the speed is 0. Until 2026-11-25 the yardstick was two revolutions: in the brake comparison the display hung at 1.7 km/h for 12 s after the drum had stopped, and the relay brake waited that long for "standstill". |
| — | `SPEED_STOP_US` | 2000000 | µs | est | Drum: no mark for this long and the speed is 0 (2026-12-06). Before that an overdue mark caps the speed at one mark spacing over its age, so a roll-out falls smoothly (0.66 km/h at 2 s on drum 2.0); until 2026-12-06 the drum used `SPEED_STALE_INTERVALS` and the display jumped between 0 and 2.2 km/h below 3 km/h. |
| — | `SPEED_STALE_INTERVALS` | 2 | – | est | The test wheel (since 2026-12-06 only the wheel; before, the drum too) counts as standing when the last pulse is older than this many mark intervals plus `SPEED_STALE_GRACE_US`. |
| — | `STALL_TIMEOUT_MS` | 2000 | ms | calc | The limiting case is not 10 km/h (128 ms at 8 marks) but the run-up: at 1 km/h it is 1.28 s. 2000 ms means *slower than 0.64 km/h counts as standstill*; the ramp is above that after 1.3 s. |
| — | `SLIP_TOLERANCE` | 0.05 | – | est | Permissible relative deviation of the drum's revolutions (marks) against the motor's / i (controller tachometer since 2026-12-08, `calc/tachoslip.h`). Replay of the 20 raw logs of drum 2.0 while driven: 0.987 to 1.013 (1st to 99th percentile). |
| — | `SLIP_MIN_RPS` | 0.2 | 1/s | est | Below this on the drum the slip check is not made, too slow to tell ([07-safety](07-safety.md) §4). |
| — | `SLIP_TACHO_STEPS` | 90 | steps | calc | A window of the slip check closes at this many tachometer steps, one motor revolution: 1.1 % quantisation against 5 % tolerance. The motor Hall at the ESP32 (GPIO 7) was never wired (2026-12-08). |
| — | `SLIP_WINDOW_MAX_MS` | 5000 | ms | calc | A window that needs longer starts again without a verdict: at `SLIP_MIN_RPS` 18 steps/s, 90 steps in 5 s. |
| — | `SLIP_BAD_WINDOWS` | 2 | – | meas | Bad windows in a row before the fault: a missed mark is counted only when the next one comes and makes one bad window (replay of run 2026-12-08-1219). |
| — | `SLIP_EXTRAP_MARKS` | 4 | marks | est | The drum position runs on from the last mark by the last interval, at most this far (a missing mark is counted late). |
| — | `SLIP_PACKET_GAP_MS` | 600 | ms | est | = 3 × `VESC_POLL_MS`. A longer gap between controller packets restarts the slip window. |
| p | `MOTOR_POLE_PAIRS` | **15** | – | **meas** | **Measured 2026-11-17** via the Hall sensors: over 10 marked hand turns the controller's tachometer counter rose by exactly **900** steps, without a single backward step. 6 steps per electrical revolution → 900/10/6 = 15 pole pairs (30 poles). The scaling "6 per electrical revolution" was checked on the same data set against the ERPM integral (6.31; the excess is jitter). A first attempt **sensorless** gave 16.5 and was not reproducible — the position observer wobbles at hand speed; only with Hall sensors is the counter a measurement. Until then the controller was set to `si_motor_poles` = 14 — that is the **factory default** of the VESC firmware, proven on the controller freshly flashed to 7.01 (it shows 14 again there). The firmware does **not** determine the pole count, it is typed in; without an entry it stays at 14, and every mechanical speed derived from it is wrong. |

## 4 Drive

**Installed is the 6.5″ hoverboard drive wheel, 36 V / 350 W** (procured 2026-10-28),
plus an **FSESC 4.20 / 50 A** as controller ([04-hardware](04-hardware.md) §10).

| Quantity | Value | Unit | Origin | Note |
|---|---|---|---|---|
| Type | 6.5″ hoverboard hub motor | – | listing | |
| Rated voltage / power | 36 / 350 | V / W | listing | |
| No-load speed at 42 V | **589** | rpm | meas | bare drum above 100 km/h, 2026-11-03 |
| Continuous torque `P/ω` | **6.96** | Nm | calc | factor 2.8 above the design case of 2.51 Nm |
| n → drum at 36 V | 505 rpm → **86 km/h** | – | calc | 60 km/h needs 352 rpm, so 43 % reserve |
| kv | **14.0** | rpm/V | meas | 589 rpm at 42 V — **this is a system quantity**, measured with the drum mounted and hence against its aerodynamic drag, not a motor constant. The motor constant is in §4.1: 19.1 rpm per bus volt on the free motor. |
| kt | 0.68 | Nm/A | calc | 9.55 / kv — **superseded**, because calculated from the system quantity kv. Measured is **0.389 Nm/A**, see §4.1. |
| Mass | 2.26 | kg | listing | enters the natural frequency of the cradle |
| Hall sensors | yes, 3 on a board in the stator | – | photo of the opened motor | 3 blade connectors (yellow/green/blue) + white JST with 6 wires, pinout in [04-hardware](04-hardware.md) §11 |
| Temperature sensor | **10-k NTC** | – | **meas** | White wire on the Hall connector, runs into the winding pack. Confirmed three ways on 2026-11-17 (A5 done): open terminal −75.5 °C, 1.6 K offset to the on-board FET sensor, monotonic rise under hot air against a flat reference. `m_motor_temp_sens_type` = NTC 10K. Only the **limit value** remains open. |
| **Mechanical brake** | **no** | – | – | Braking is done by **shorting the three phases** via relay (installed and measured: 3.25 Nm) or via the controller with `VESC_BRAKE_CURRENT_STOP`. The relays act when de-energised, see [07-safety](07-safety.md) §3. |
| Pole count | **30** (15 pole pairs) | – | **meas** | counted 2026-11-17 via the Hall sensors, see `MOTOR_POLE_PAIRS` in §3 |
| Phase resistance | **0.2387** | Ω | **meas** | see `MOTOR_R_OHM` in §4.1 |

### Not installed: scooter motor (DAAO)

The following table was the alternative and is now only of interest as a comparison.
Data from the nameplate.

| Quantity | Value | Unit | Origin | Note |
|---|---|---|---|---|
| Manufacturer | DAAO Electric Co. Ltd | – | nameplate | |
| Type | 23328N36A28G001 | – | nameplate | |
| Rated voltage | 36 | V | nameplate | |
| Rated power | 350 | W | nameplate | |
| Peak power | 800 | W | seller | starting reserve for the flywheel mass |
| **Rated speed** | **605** | **rpm** | **nameplate** | the design figure |
| Tire | 9.0 × 2.125 | inch | tire sidewall | solid rubber |
| Wheel circumference | 0.718 | m | calc | Ø 9.0″ = 228.6 mm |
| kv at the wheel | 16.8 | rpm/V | calc | 605 / 36 |
| kt | 0.568 | Nm/A | calc | 9.55 / kv |
| Rated torque | 5.52 | Nm | calc | 350 W / 63.4 rad/s |
| Peak torque | ≈ 12.6 | Nm | calc | 800 W at rated speed |
| Torque at the drum | 5.52 | Nm | calc | 5.52 · i, **i = 1.00** (direct drive) |
| Mechanical brake | drum brake | – | description | **the installed hoverboard motor does not have one** |
| Connector | Julet 9-pin | – | photo | 3 phases + 5 Hall + PTC expected — **verify with the meter** |
| Hall sensors | yes | – | connector pinout | 9-pin Julet, expected 3 phases + 5 Hall + PTC |
| Temperature sensor | PTC | – | description | white cable; characteristic **TBD** |
| Brake | drum brake integrated | – | description | mechanical braking path, see [07-safety](07-safety.md) |
| Pole count | **TBD** | – | TBD | turn the motor one revolution by hand, count Hall edges |
| Phase resistance | **TBD** | Ω | TBD | four-wire measurement between each pair of phases |
| Mass | **TBD** | kg | TBD | weigh — enters the natural frequency of the cradle |

### Selection criterion for a hub motor

Should the motor ever have to be replaced: **the rated power alone says nothing.**
Two motors with the same nameplate deliver different torque depending on rated
speed. Two quantities have to be checked:

```
T_cont = P_rated / (2π · n_rated / 60)   ≥ 2.51 Nm   (design case including the ramp, §6)
kv      = n_rated / U_rated               = 14…20 1/min/V
```

The kv window follows from the drum speed: 341 rpm at 60 km/h, divided by
36 V bus voltage, gives 9.25 rpm/V as the absolute lower limit — in practice 14 to 20 with
voltage reserve for the current. Listings with 100 kv or more are motors meant to be
geared down, not direct drive.

From this the minimum power:

The following table is still calculated with the **old** MTB design case (3.53 Nm) and
is therefore conservative by a factor of 1.4. For today's design case of 2.51 Nm, 71 % of the
quoted values suffice — the recommendation still stands, because nameplate data of
cheap motors are optimistic.

| n_rated at 36 V | ω | Minimum (old, 3.53 Nm) | with 50 % reserve |
|---|---|---|---|
| 400 rpm | 41.9 rad/s | 148 W | 222 W |
| 500 rpm | 52.4 rad/s | 185 W | 277 W |
| **605 rpm** (installed motor) | 63.4 rad/s | **224 W** | **336 W** |
| 700 rpm | 73.3 rad/s | 259 W | 388 W |

In practice: **250 W minimum, 350 W right.** Below 400 rpm rated speed it gets
tight regardless of power, because hardly any voltage reserve remains above the 341 rpm
needed for 60 km/h.

The reason for the apparently large gap between the 123 W of mechanical demand (§4 in
[09-measurement-theory](09-measurement-theory.md)) and the required 224 W rated power: the test stand
is **torque-limited, not power-limited**. At 341 rpm the motor runs at 55 %
of its rated speed and can deliver at most 55 % of its rated power.

> Nameplate data of cheap motors are optimistic; the thermal continuous rating
> is frequently lower. The table applies to 42.5 kg wheel load and the old Crr limit
> of 0.015. Only
> racing tires (Crr ≤ 0.008) would get by with 2.06 Nm and thus 200 W; 100 kg wheel load
> doubles everything.

### Speed reserve

With **direct drive** the speed is not voltage-limited. Drum and
motor speed are identical; 605 rpm rated speed at 36 V already gives
**109 km/h** at the drum — almost twice the permitted 60 km/h.

| | n_motor = n_drum | v at the drum |
|---|---|---|
| Rated speed at 36 V | 605 rpm | 109 km/h |
| **permitted** | **341 rpm** | **60 km/h** |

So the limit is **mechanical**, not electrical: balance quality and strength of the
wooden structure, see [07-safety](07-safety.md) §5 and A2 in
[06-open-questions](06-open-questions.md). A higher bus voltage gains nothing as long as
this release is not in place.

Conversely this means: at 341 rpm the motor runs at 55 % of its rated speed, and the
usable power is capped accordingly — the test stand is torque-limited, not
speed-limited.

### Alternative: 6.5″ hoverboard hub motor

TY36VH25B350W, 36 V / 350 W, 2.26 kg. Rated speed ≈ 480 rpm (**derived** from the
usual hoverboard top speed, not on the nameplate — the 605 rpm
of the DAAO motor, by contrast, are printed on it).

| | Hoverboard 6.5″ | Scooter 9.5″ (DAAO) |
|---|---|---|
| Continuous torque `P/ω_rated` | **6.96 Nm** | 5.52 Nm |
| Hall sensors | yes — 3 thick phases (yellow/green/blue) + white JST with 5 thin wires | yes |
| n_rated → drum max | 480 rpm → 86 km/h | 605 rpm → 109 km/h |
| Temperature sensor | probably yes — white wire into the winding pack, type **TBD** (A5) | PTC |
| Mechanical brake | **no** | drum brake |
| Peak load | unknown | 800 W |
| Mass | 2.26 kg | heavier, **TBD** |
| Bolt circle for the drum adapter | 6.5″ | 9.5″, stiffer |

Both meet even the old requirement of 3.53 Nm with reserve, today's of
2.51 Nm all the more. The earlier assessment that the
"6-wire cable whip" made Hall sensors doubtful has been settled by the listing photos:
there are 8 conductors, the description only counted the Hall strand.

What remains as a difference is the **mechanical brake**, and with 13 minutes of
free spin-down (see [09-measurement-theory](09-measurement-theory.md) §8.9) that is not a comfort feature.
It can be retrofitted, though: band brake or brake caliper on a disc on the
drum shaft.

**Decision rule:** If the hoverboard wheel is clearly cheaper, take it and plan a
brake on the drum. If the prices are close, take the scooter motor and
save yourself the two side projects brake and temperature sensor.

The axle question A6 — bearings on both sides — applies equally to both and decides
about the direct drive, not about the motor choice.

## 4.1 Motor, electrically measured

Everything determined on **2026-11-17** on the installed motor, controller FSESC 4.20 (at that time still
firmware 5.02).

The controller held a **foreign configuration**. Which values in it were really foreign
could only be separated after flashing to 7.01 — the factory state has been known since:

| | found | factory | |
|---|---|---|---|
| `si_motor_poles` | 14 | **14** | factory default |
| `si_wheel_diameter` | 0.083 m | **0.083 m** | factory default |
| `s_pid_kp` / `ki` / `kd` / `min_erpm` | 0.004 / 0.004 / 0.0001 / 900 | **same** | factory default |
| `si_gear_ratio` | 2.769 | 3.0 | set by hand |
| R / L / λ | 0.0147 Ω / 2.02 µH / 1.65 mWb | 0.015 / 7 µH / 2.45 mWb | **detection on a different motor** |
| `foc_openloop_rpm` | 700 | 1500 | set by hand |

So a motor detection had been run on a foreign motor, and two values were
typed in. *Earlier versions of this document called everything a
"skateboard configuration" across the board — that was overreaching.*

| Symbol | Constant | Value | Unit | Origin | Determination |
|---|---|---|---|---|---|
| λ | `MOTOR_FLUX_LINKAGE_WB` | **0.017287** | Wb | **meas** | Detected by the controller (`foc_detect_apply_all` with 50 W loss limit). Peak value of the phase flux linkage. Cross-check: 763 rpm give 20.7 V phase peak voltage with it, and 40 V bus delivers at most 40/√3 = 23.1 V via space-vector modulation — ratio 0.90, consistent with full modulation. |
| kt | `MOTOR_KT_NM_PER_A` | **0.389** | Nm/A | calc | kt = 3/2 · p · λ for a three-phase PMSM under field-oriented control. Cross-check on the run-up: 3 A gave 1.17 Nm, and the drum accelerated as expected from `DRUM_INERTIA_KGM2`. |
| R | `MOTOR_R_OHM` | **0.2387** | Ω | **meas** | `measure_res_ind` with **direct** wiring: 237.2 mΩ; the detection entered 238.7 mΩ. **With** the short-circuit relay block in the path 251.9 mΩ (mean of four runs, scatter ±1.5 mΩ), i.e. 14.7 mΩ contact resistance. That is an efficiency item and does **not** appear at the load cell — electrical losses are no mechanical reaction torque. |
| — | `MOTOR_NO_LOAD_RPM_PER_V` | **19.1** | rpm/V | **meas** | No-load speed per bus volt, on the **free** motor over ten support points from duty cycle 0.50 to 0.95 at 40 V, strictly linear (11384 to 11450 ERPM per unit of duty cycle). Extrapolated 11450 ERPM = **763 rpm** at full modulation, 130 km/h at the drum. **Not** to be confused with the "kv = 14" from [06-open-questions](06-open-questions.md) A13: that is the top speed of the system **with** drum, i.e. against its aerodynamic drag — a system quantity, not a motor constant. |
| L | — | *(open)* | H | **TBD** | `measure_res_ind` scattered over four runs from **305 to 377 µH**; the detection entered 403.8 µH. With ±13 % scatter no number may stand here. Needs a different method (LCR bridge at 1 kHz, rotor in a defined position). |

## 5 Measurement operation

| Constant | Value | Unit | Origin | Note |
|---|---|---|---|---|
| `V_MIN_KMH` | 5 | km/h | spec | Lowest test speed and speed button. Builder 2026-12-04 (10 until then). Below `TIRE_MIN_KMH` (10) the tire watch does not check circumference and wheel standstill, and below `MARK_PATTERN_MIN_KMH` (6) the drum marks are not classified. |
| `V_MAX_KMH` | **100** | km/h | spec | **100 since 2026-11-25**, decision of the builder, entry in [07-safety](07-safety.md) §5; 60 until then. `MAX_DRUM_RPM` and `VESC_ERPM_MAX` follow it. |
| `PLATEAUS_KMH` | 15, **28.8**, 40, 50, 60 | km/h | spec | **Default** of the measurement speeds; since 2026-11-23 the valid list lives in the settings (NVS) and is maintained via *Setup → Measurement*, sorted, with `h<kmh>` / `h-<kmh>`. 28.8 km/h is the reference speed of the published Crr database — together with 42.5 kg load a directly comparable point; 60 km/h was `V_MAX_KMH` until 2026-11-25, the default list still ends there. Baseline run and measurement run drive the same list. |
| `PLATEAU_MAX` | 16 | – | spec | Room for measurement speeds in the settings |
| `PLATEAU_SAME_KMH` | 0.05 | km/h | spec | Two speeds closer than this are the same plateau (28.8 next to 28.80001). |
| `SEQ_MAX` | 2 · `PLATEAU_MAX` + 1 | – | calc | Measurement drive: plateaus with the reference point between them (2026-11-28, calc/drift.h). |
| `RAMP_KMH_PER_S` | 0.5 | km/h/s | est | 2 min from 0 to 60 |
| `SETTLE_MS` | 15000 | ms | est | Settling after plateau change, **minimum time**. Since 2026-11-24 settling does not end by the clock but by state (next three rows): the control loop needs 17 to 22 s to reach the target (§8.2), 15 s alone were too short ([11-review](11-review.md) D5). |
| `SETTLE_TOL_KMH` | 0.3 | km/h | est | Band around the setpoint within which the actual value must lie for settling to count as finished. Since 2026-11-28 measured against the target, and only once the ramp has reached it: before, following the ramp counted as steady, and in run 2026-11-28-1709 the points at 60 and 100 km/h were taken during acceleration (W03). |
| `SPEED_TOLERANCE_KMH` | 0.5 | km/h | est | SPINUP ends when the drum is within this of the ramp (until 2026-11-30 local in `state.cpp`). |
| `SETTLE_RESPIN_FACTOR` | 2 | – | est | In SETTLE a drum more than this times `SPEED_TOLERANCE_KMH` away from the ramp goes back to SPINUP. |
| `RAMP_AT_TARGET_KMH` | 0.05 | km/h | est | The inner ramp counts as arrived at the target within this (2026-11-30): settling (`calc/settle.h`), live values, tire watch, the speed control's D term and hold preset. Before, 0.01 in `live.cpp` and `speedctl.cpp`, 0.05 in `settle.h` and `state.cpp`. |
| `RUN_TARE_SETTLE_MS` | 300 | ms | est | Guided run: wait this long after the tare before the zero check starts. |
| `RUN_WARM_LIVE_MAX_MS` | 60000 | ms | est | Guided run, warm-up table: a live value older than this is not entered. |
| `LIVE_MIN_N` | 3 | – | est | Fewer values in the live window are no mean. |
| `WIZ_TOL_KMH` | 1.0 | km/h | est | Wizard: this close to `WIZ_KMH` counts as "on it". |
| `WIZ_WHEEL_MIN_RPS` | 0.5 | 1/s | est | Wizard: below this the wheel is not turning along, no wheel/drum ratio is formed. |
| `WIZ_DRUM_MIN_RPS` | 0.5 | 1/s | est | The same for the drum while the wizard waits for the lift: below this no ratio is formed. |
| `FAULT_SHOW_MS` | 30000 | ms | est | Console and UI: a controller fault stays in the status line this long (the controller itself clears it after 500 ms). |
| `NOTE_SHOW_MS` | 5000 | ms | est | Console and UI: an error message stays this long. |
| `VSYNC_FLASH_MS` | 400 | ms | spec | Video sync mark: every open page flashes white this long (a few camera frames at 25 to 60 fps). |
| `VSYNC_SHOW_MS` | 3000 | ms | spec | Then the number of the mark and the stand time stay this long. |
| `HTTP_SUMMARY_MS` | 5000 | ms | est | Period of the HTTP summary line on the console. |
| `CONSOLE_LIVE_PERIOD_MS` | 200 | ms | est | Period of the live telemetry `j<s>`. |
| `CONSOLE_LIVE_DEFAULT_S` | 5 | s | est | `j` without a number. |
| `CONSOLE_BAUD` | 115200 | Bd | spec | USB console; native USB CDC ignores the rate. `tools/console.py` reads it from `config.h`. |
| `TEXT_VIEW_MAX_BYTES` | 16384 | B | est | Largest text file shown in one piece: web file viewer and console `D<name>`. |
| `CONSOLE_TX_BUF_BYTES` | 8192 | B | est | Serial transmit buffer; with timeout 0 a missing reader never blocks the main loop (2026-11-24, [07-safety](07-safety.md) §10). |
| `BOOT_SERIAL_WAIT_MS` | 200 | ms | est | Wait after `Serial.begin` at boot (setup only, not the main path). |
| `GET_CHUNK_MAX` | 16384 | B | est | Console file transfer `G`: raw bytes per request (2026-11-26; 3 kB before ran at 8 kB/s). `tools/console.py` reads it. |
| `GET_ZCHUNK_MAX` | 32768 | B | est | The same for the compressed transfer `Gz`, about 9 kB on the line. |
| `HX711_FRESH_MS` | 1000 | ms | est | No cell value for this long = "HX711 not responding" (80 values at 80 SPS). |
| `MOTOR_TEMP_WARN_C` | 80 | °C | est | Web UI: the motor temperature tile warns above this. Display only; the controller limits by itself. |
| `FET_TEMP_WARN_C` | 80 | °C | est | The same for the controller's FETs. |
| `SENSOR_ACTIVE_MS` | 1500 | ms | est | Wiring test in the web UI: a pulse within this counts as running. |
| `SPIN_ETA_SAMPLE_S` | 0.5 | s | est | Web UI estimate of the wheel spin-down (time to rest and to the end of the fit): spacing of the trace. |
| `SPIN_ETA_MIN_PTS` | 6 | – | est | … at least this many trace points … |
| `SPIN_ETA_MIN_S` | 10 | s | est | … over at least this long ("estimate after 10 s"); … |
| `SPIN_ETA_HALF_S` | 2 | s | est | … local slope over ± this around each point … |
| `SPIN_ETA_LOCAL_N` | 4 | – | est | … from at least this many points … |
| `SPIN_ETA_FIT_N` | 5 | – | est | … and at least this many slopes for the fit dv/dt = −(a + b v²). |
| `NOLOAD_VIN_FLOOR_V` | 10 | V | est | The no-load speed is computed with the momentary bus voltage; below this floor it is not divided (a controller without voltage reports 0 V, not "no value"). |
| `SETTLE_STEADY_MS` | 5000 | ms | est | It must have stayed within the band continuously for this long. |
| `SETTLE_DVDT_KMH_S` | 0.010 | km/h/s | calc | Since 2026-11-29 the net dv/dt over that window (line fit v(t)) must also be below this, otherwise the window starts again; = `DVDT_CONST_KMH_PER_S`. The control never brakes and creeps up from below: run 2026-11-28-2011 was in the band at 0.03 km/h/s, and the J·dω/dt correction made up to 4.7 % of M (all eight runs: median 0.7–1.6 %). `SETTLE_MAX_MS` still ends it. |
| `SETTLE_MAX_MS` | 60000 | ms | est | Counted from the moment the ramp has reached the target (since 2026-11-28; a 40 km/h step at `RAMP_KMH_PER_S` takes 80 s on its own). After this the measurement proceeds anyway; the point is then judged by net dv/dt and marked invalid if necessary. |
| `SETTLE_GIVEUP_MS` | 240000 | ms | est | Absolute limit of settling from the plateau change (2026-11-28). The ramp runs only `SPEEDCTL_LEAD_KMH` ahead of the drum, so a target the drum cannot reach is never reached by the ramp and `SETTLE_MAX_MS` would never start; 0 to 100 km/h at `RAMP_KMH_PER_S` takes 200 s. After it the point is judged by net dv/dt. |
| `WHEEL_CIRC_MAX_CHANGE_REL` | 0.05 | – | est | A wheel circumference measured while rolling is stored only within this relative change of the stored value, only while the drum drives the resting wheel and never during a spin-down (2026-11-28, `calc::wheelCircStorable`). At the end of the spin-down of run schwalbe-sx-r-42-406-2026-11-28-1806 the lifted wheel turned faster than the coasting drum and 0.8485 instead of 1.524 m went into the profile. Pressure changes the circumference by well under 1 %; a new wheel starts without a stored value. |
| `WHEEL_CIRC_MIN_M` | 0.5 | m | est | Plausible wheel circumference, lower end (`calc::wheelCircPlausible`): settings, measurement while rolling, inertia of the wheel in the point correction (there 0.1 until 2026-11-30). A wheel turned by hand with the drum standing gives 0 m. |
| `WHEEL_CIRC_MAX_M` | 3.0 | m | est | Upper end of the same range. |
| `WHEEL_CIRC_STORE_MS` | 10000 | ms | est | The settings get a new wheel circumference at most this often … (written to NVS only at standstill since 2026-12-06, `settings::service()`) |
| `WHEEL_CIRC_STORE_MIN_M` | 0.001 | m | est | … and only on a change above this, not on every revolution. |
| `TIRE_DROP_BAR` | 0.5 | bar | spec | Tire watch (docs/07-safety.md §4): FAULT when the AirSpy pressure stays this far below the run's first fresh value for `TIRE_HOLD_MS`. Builder 2026-11-28: at least 0.5 bar. |
| `TIRE_CIRC_REL` | 0.08 | – | est | Tire watch: FAULT when single wheel revolutions deviate this much from the run's reference circumference at steady speed. Flat on the rim about −13 %; stored vs live differed 2.1 % in run 1854. |
| `TIRE_MIN_KMH` | 10 | km/h | est | Tire watch: below this no circumference and no still check. |
| `TIRE_HOLD_MS` | 2000 | ms | est | Tire watch: a pressure or circumference criterion must hold this long (AirSpy sends at 2 Hz). |
| `TIRE_STILL_MS` | 2000 | ms | est | Tire watch: FAULT when no wheel revolution comes this long above `TIRE_MIN_KMH` (one revolution takes 0.55 s at 10 km/h). |
| `BLEED_KMH` | 15.0 | km/h | spec | Every pressure change and the bleed test run at this speed (builder 2026-12-11; 12 until then, 10 to 15 at first) |
| `BLEED_STEP_BAR` | 1.0 | bar | spec | Automatic pressure series (2026-12-03): default pressure step, set in step 1 (builder) |
| `BLEED_WIN_BAR` | 0.1 | bar | spec | Automatic pressure series (2026-12-03): default window around the target, +- (builder) |
| `BLEED_MIN_END_BAR` | 1.5 | bar | est | Automatic pressure series (2026-12-03): lowest end pressure accepted |
| `BLEED_MIN_DROP_BAR` | 0.02 | bar | est | Automatic pressure series (2026-12-03): a smaller drop counts as none; also the smallest window |
| `BLEED_MANUAL_MS` | 180 | ms | spec | Manual *Bleed* and the *Bleed* of the run page "Next pressure" with the wheel standing (builder 2026-12-11): the servo opens and closes at once, no wheel timing (turning: one pass timed from the magnet, as in a dose); 120 ms until 2026-12-13, then 1.5 times (builder) |
| `BLEED_PROBE_TURNS` | 1 | passes | spec | Pressure change: the probe dose that measures the valve constant, measured before anything more (builder 2026-12-11; 3 from 2026-12-10: 0.134 of 0.356 bar unmeasured on 2026-12-11 11:51, "close"; 1 before) |
| `BLEED_RAMP` | 2.0 | – | spec | A dose after a measured one has at most this many times its passes: 1, 2, 4, ... (builder 2026-12-11: cautious); the stage's first dose is not capped |
| `BLEED_GAIN_FIRST` | 0.5 | – | spec | Pressure change: the first planned dose (after the probe) aims at this share of the missing drop, all its passes in one go (builder 2026-12-10; 0.8 the same day: 23 passes let out 1.65 × the probe's rate, 5.74 instead of 6.15 bar at 20:36). A later stage of a series, planned from the series' c, starts with `BLEED_GAIN_SECOND` |
| `BLEED_GAIN_SECOND` | 0.8 | – | spec | Pressure change: the second planned dose, share of what is left (builder 2026-12-10) |
| `BLEED_GAIN` | 1.0 | – | spec | Pressure change: every later dose aims at the rest, rounded down to whole turns (0.7 for all doses until 2026-12-10) |
| `BLEED_NEAR_WINS` | 3 | – (windows) | spec | Pressure change: within this many windows above the target (0.3 bar at ±0.1) a dose is planned smaller, see `BLEED_GAIN_NEAR` (builder 2026-12-12) |
| `BLEED_GAIN_NEAR` | 0.5 | – | spec | Near the target a dose aims at no more than this share of what is left: 3 to 4 passes at 0.2 bar above the target were too bold (builder 2026-12-12) |
| `BLEED_UNDER_STEP` | 0.5 | – (of the step) | spec | Pressure change: below the window by at most this part of the step counts as reached, the run measures at the AirSpy's pressure; further below, or more than `TIRE_DROP_BAR` under the target, given up (builder 2026-12-10) |
| `BLEED_GROW` | 4.0 | – | est | Automatic pressure series (2026-12-03): a dose is at most this many times the last one |
| `BLEED_TURNS_MAX` | 30 | passes | est | Longest dose, its passes one after the other without waiting for the AirSpy (2026-12-10; 1 from 2026-12-09, 40 before). 2026-12-10, run -1352: 0.05 to 0.1 bar per pass at 8 bar on a 28-406. |
| `BLEED_TRIES_MAX` | 30 | – | est | Automatic pressure series (2026-12-03): doses per pressure, then give up; 15 until 2026-12-11 (builder: go on as long as it drops, `BLEED_NO_DROP_MAX` stops it) |
| `BLEED_PASS_FAILS_MAX` | 3 | – | est | Valve passes in a row that miss their wheel pulses, then give up; a failed pass is repeated (2026-12-11; until then the first one gave up) |
| `BLEED_NO_DROP_MAX` | 4 | – | est | Automatic pressure series (2026-12-03): doses in a row without a drop, then give up |
| `BLEED_WAIT_MIN_MS` | 13000 | ms | meas | Wait for the AirSpy after a dose. Run -1352 (2026-12-10): one value a second, the drop shows 1 to 5 s after the pass, the value climbs back 0.02 to 0.03 bar at +10.7 to +14.6 s (the let-out air cooled the rest). 30000 until then. Only the default: set in *Setup → Valve servo* (NVS `bleed`). Not before the first dose of a stage: nothing has moved the pressure yet, one fresh value is enough (builder 2026-12-12). |
| `BLEED_WAIT_MAX_MS` | 103000 | ms | est | No steady value by then: give up (90 s after the default wait, as before). With a wait set in Setup the give-up moves alike (`calc::bleedCfgWait`). |
| `BLEED_WAIT_SET_MIN_MS`, `BLEED_WAIT_SET_MAX_MS` | 5000, 180000 | ms | est | Range of the wait after a dose in Setup (builder 2026-12-09: AirSpy lag to be tested) |
| `BLEED_STABLE_MS` | 3000 | ms | meas | The value stands still this long (three AirSpy values; 10000 until 2026-12-10) ... |
| `BLEED_STABLE_BAR` | 0.02 | bar | est | Automatic pressure series (2026-12-03): ... within this |
| `BLEED_EST_S` | 90.0 | s | meas | Automatic pressure series (2026-12-03): one pressure change, for the remaining time only. Measured 64 to 125 s, mean 82 s, over the series of 2026-12-12 (SX-R 1250, Vittoria 1527); 240 s until then. Also the pre-bleed to the start pressure. |
| `BLEED_C_LEARN_W` | 0.5 | – | est | Dose model (2026-12-07): weight of the valve constant measured from one dose in the series' c, `c ← c + w (c_dose − c)`; the first dose of a series is taken as it is. c is learned **per series only** and never stored: valve, set-up and the slider adjustment differ at every attempt (builder 2026-12-07, confirmed 2026-12-09): every series and every bleed test starts with a probe dose of one turn, then feels its way to the target. An underestimated c overshoots the first dose of a stage (host test `test_bleed_model_run`: 1.4× too small still fine, 3× too small too much). |
| `BLEED_C_MIN_M3` | 1e-8 | m³/turn | est | Dose model: smallest plausible valve constant; a dose giving less is not learned. The smallest measurable one is about 2e-7 (`BLEED_MIN_DROP_BAR` over `BLEED_TURNS_MAX` turns at 6 bar, 2.6 l). |
| `BLEED_C_MAX_M3` | 2e-4 | m³/turn | est | Dose model: largest plausible valve constant, choked flow through 3 mm² open for 0.3 s at about 200 m/s. A dose giving more (sensor jump, tire off the rim) is not learned. |
| `BLEED_VOL_MIN_M3` | 2e-4 | m³ | est | Dose model: smallest plausible air volume from the ETRTO size (torus `2π² R r²`; 18-622 gives 5.1e-4). Outside: no volume, the dose falls back to the drop per turn. |
| `BLEED_VOL_MAX_M3` | 3e-2 | m³ | est | Dose model: largest plausible air volume (100-559 gives 1.6e-2). |
| `BLEED_ZERO_US` | 1620 | µs | meas | Rest: bearing concentric, valve not touched; taught at the stand by the builder, good (2026-12-10). Default only: kept in the settings (NVS), *Setup → Valve servo* or `Vz<us>`. [04-hardware](04-hardware.md) §16.1 |
| `BLEED_PRESS_US` | 1930 | µs | meas | Press: valve pushed once per turn; taught at the stand by the builder, good (2026-12-10). Default only: NVS, *Setup → Valve servo* or `Vp<us>`. [04-hardware](04-hardware.md) §16.1 |
| `BLEED_US_MIN` | 800 | µs | est | Automatic pressure series (2026-12-03): range of the Setup sliders, of `V<us>` and of a stored position |
| `BLEED_US_MAX` | 2200 | µs | est | Automatic pressure series (2026-12-03): upper end of that range |
| `BLEED_US_STEP` | 10 | µs | spec | Setup → Valve servo: fine step of the buttons (sliders until 2026-12-09); the LEDC resolves 1.2 µs |
| `BLEED_US_COARSE` | 50 | µs | est | Setup → Valve servo (2026-12-09): coarse step of the buttons |
| `BLEED_PASS_HALF_DEG` | 45 | ° | est | Valve pass (2026-12-09): pushed from this many wheel degrees before the valve angle (set in Setup, NVS `bleed`) to this many after it (`calc::bleedPassWin`) |
| `BLEED_LEAD_MS` | 22 | ms | est | Valve pass: default servo latency, the push starts this much earlier; builder 10 to 20° at 10 km/h on a 406 wheel (about 1.5 m, 0.54 s a turn: 15° = 22 ms). Set in Setup; in ms so it scales with wheel size and speed. |
| `BLEED_LEAD_MAX_MS` | 150 | ms | est | Valve pass: range of the latency in Setup |
| `BLEED_SERVO_HZ` | 50 | Hz | spec | Automatic pressure series (2026-12-03): analog servo frame rate |
| `BLEED_SERVO_OFF_MS` | 3000 | ms | est | At rest the signal goes off this long after the last move or pressure-change step; held during a change (1000 until 2026-12-10: the servo had not got back, the unpowered slider kept the valve open, 7.96 to 6.42 bar in 7 s) |
| `BLEED_LEDC_CH` | 0 | – | spec | Automatic pressure series (2026-12-03): only LEDC user |
| `BLEED_LEDC_BITS` | 14 | bit | spec | Automatic pressure series (2026-12-03): highest resolution of the S3: 1.2 us at 50 Hz |
| `RUN_REF_MATCH_KMH` | 0.5 | km/h | spec | A plateau this close to the reference speed counts as the reference: no extra reference point beside it (2026-11-28, named 2026-11-29). |
| `WHEEL_CMP_KMH` | 30 | km/h | spec | Speed at which a fresh wheel model is compared with the previous one of the same wheel (loss at the wheel in Nm; event `wheel_model`, wheel-model page). |
| `RT_SAME_KMH` | 1.0 | km/h | spec | Remaining-time model: a plateau change with \|Δv\| below this is "same speed" (settle only); also the floor for v in `RT_POINT_KMH_S` / v. |
| `RT_STOP_MIN_KMH` | 5.0 | km/h | spec | Braking to rest is learned only from above this speed (and only when braked, not coasting). |
| `RT_SETTLE_S` | 15.0 | s | meas | Remaining-time estimate of the guided run (`calc/runtime.h`, 2026-11-29), start value until three runs have been measured; then the mean of the last three runs (NVS, mirrored to `/vmrr/timing.md`). Plateau change without a speed change. All `RT_*`: mean of the console logs 2026-11-28 g, h, j, `analysis/run_timing.py`. |
| `RT_UP_S_PER_KMH` | 0.60 | s/(km/h) | meas | Plateau change upwards, wheel lifted: `RT_SETTLE_S` + this · Δv. |
| `RT_UPLOAD_S_PER_KMH` | 1.13 | s/(km/h) | meas | The same with the wheel on the drum. |
| `RT_DOWN_S_PER_KMH` | 0.71 | s/(km/h) | meas | Plateau change downwards. |
| `RT_STOP_S_PER_KMH` | 0.41 | s/(km/h) | meas | Braking to standstill. |
| `RT_POINT_KMH_S` | 99.8 | km/h · s | meas | One measuring point takes this / v (`AVG_REVS_PER_POINT` drum revolutions). |
| `POINT_TIMEOUT_FACTOR` | 3 | – | est | A measuring point that takes this many times its expected time (`AVG_REVS_PER_POINT` revolutions at the plateau speed) plus `POINT_TIMEOUT_MARGIN_MS` stops the step with the reason (W23, Repeat offered). Since 2026-11-30: a run hung in its first point because no revolutions were counted. |
| `POINT_TIMEOUT_MARGIN_MS` | 5000 | ms | est | Margin of the point timeout above. |
| `RT_WARMUP_S` | 600 | s | meas | Warm-up including the spin-up; all three runs settled at `WARMUP_MIN_MS`. |
| `RT_WIZUP_S` | 27.1 | s | meas | Wizard spin-up with the wheel resting until "Lift wheel now". |
| `AVG_REVS_PER_POINT` | 10 | – | est | at 60 km/h ≈ 1.8 s, at 10 km/h ≈ 10.8 s |
| `WARMUP_MS` | 1800000 | ms | spec | **30 min**, as on the reference test rig. Crr drops markedly with tire temperature. |
| `WARMUP_MIN_MS` | 600000 | ms | est | The warm-up may end early only after 10 min. Since 2026-11-26. |
| `WARMUP_SERIES_MIN_MS` | 120000 | ms | spec | Warm-up minimum after a pressure change in a series (since 2026-11-30): the tire is warm and only has to settle again. `WARMUP_SERIES_STABLE_N` × `WARMUP_SERIES_STEP_MS`, because the settle test needs that many values anyway (5 min with minute values until 2026-12-11) |
| `WARMUP_SERIES_STEP_MS` | 30000 | ms | spec | Warm-up after a pressure change in a series: one value of M every this long instead of every minute (builder 2026-12-11) |
| `WARMUP_SERIES_STABLE_N` | 4 | – | spec | ... settled when the last this many values lie within `WARMUP_STABLE_NM` and the AirSpy temperature rises at most `WARMUP_TTIRE_K_PER_MIN` (builder 2026-12-11; the first warm-up keeps `WARMUP_STABLE_MIN` minute values) |
| `WARMUP_STABLE_MIN` | 5 | min | est | Number of last minute values of M compared. |
| `WARMUP_STABLE_NM` | 0.025 | Nm | est | Settled when max − min of those minute values of the corrected torque M ≤ 0.025 Nm (0.055 N on F_roll, Crr 0.0001 at 49.8 kg). Absolute, since M is the small remainder after the losses. Run 2026-11-26-1542: minutes 8–12 and 13–17 spanned 0.014 Nm, minutes 1–5 0.06 Nm. To be checked over further runs.
| `WARMUP_TTIRE_K_PER_MIN` | 0.2 | K/min | est | And the AIRSPY tire temperature rises by at most this per minute over the window (skipped without sensor). |
| `WARMUP_KMH` | 28.8 | km/h | spec | Preferred reference speed. Identical to `PLATEAUS_KMH[1]` and for the same reason: it is the support point of the published database. Since 2026-12-08 only selected speeds are driven: warm-up and reference points run at the selected speed closest to this one (`calc::anchorFor`); 65 km/h alone warms up and measures at 65 km/h only. |
| `REFRUN_BAR_TOL` | 0.15 | bar | est | Earlier runs of the same tire count as a reference in the warm-up when their cold pressure lies within ± this (calc/refruns.h, 2026-12-05). The pressures set by hand scatter by about 0.1 bar around the nominal one (data/sd/vmrr, e.g. 4.02–4.12 bar). |
| `REFRUN_MAX` | 8 | – | est | At most this many reference runs in the warm-up, newest first. |
| `REFRUN_FILE` | /vmrr/refruns.csv | – | spec | Index of the runs for that list, one line per run, appended at the end of every run; built once from the protocols when a card lacks it. |
| `WARMUP_TOL_KMH` | 1.0 | km/h | est | Band around the warm-up speed within which time is credited. Wider than `SPEED_TOLERANCE_KMH`, because here we are warming, not measuring. |
| `DVDT_WINDOW_MS` | 1000 | ms | spec | Window for dv/dt. `revsrc.cpp` stores eight samples in it and fits a straight line — a difference of two samples is too noisy for a validity decision. |
| `DVDT_N` | 8 | – | spec | Samples of the speed in the dv/dt window (`revsrc.cpp`). |
| `DVDT_MIN_N` | 3 | – | spec | Fewer samples are no line; dv/dt is then unknown. |
| `DVDT_FIT_MIN_DEN` | 1e-9 | s² | spec | Degeneracy guard of the dv/dt line (`calc::LinFit::slope`): sample times spread less than this give no slope. Far below the spread of a `DVDT_WINDOW_MS` window; named 2026-12-06, value unchanged. |
| `DVDT_CONST_KMH_PER_S` | 0.010 | km/h/s | **calc** | Acceleration whose apparent torque `J·dω/dt` amounts to 1 % of the signal of a good racing tire: 0.012 Nm over `J` = 1.94 kg·m² (drum 1.x) is 0.0062 rad/s² ([10-firmware](10-firmware.md) §7.1, L9); drum 2.0 (J 1.565 learned, r 0.467 m) gives 0.013 km/h/s, 0.010 stays as the stricter. **Since 2026-11-24 the apparent torque is subtracted per point, not just gated** ([11-review](11-review.md) K1): what counts is the net acceleration over the averaging window, as the slope of the regression line v(t) over the point. Until then the gate in the code stood at `STEADY_DVDT_KMH_S` = 0.3 km/h/s peak value, which would have been 51 % of the signal; that constant is now only a display criterion. |
| `POINT_DVDT_HYST` | 2.0 | – | spec | A point is valid up to this multiple of `SETTLE_DVDT_KMH_S` (2026-11-29, external review): settling and point share one limit, with room for noise in the fit. |
| `POINT_DVDT_NET_MAX_KMH_S` | **derived** → 0.020 | km/h/s | calc | `SETTLE_DVDT_KMH_S · POINT_DVDT_HYST`. Until 2026-11-29 `DVDT_CONST_KMH_PER_S / UNC_J_REL` = 0.2 km/h/s, twenty times the settle limit: during the point the speed could run off unnoticed. Points above are marked invalid, not discarded (W03). Since 2026-12-13 only in the baseline run (wheel lifted); the measurement run uses `POINT_INERT_RESID_MAX`. |
| `POINT_INERT_RESID_MAX` | 0.002 | – | spec | Since 2026-12-13 (builder and Julian Kraft): a point of the measurement run is valid while `UNC_J_REL · |M_inert| / |M|` stays below this fraction of M (calc/settle.h `pointValid`). Replaces the fixed dv/dt limit there: it threw away 65 km/h points of the SX-R at −0.024 km/h/s with 0.09 % residual (2026-12-12). Invalid points: W03 with the residual. |
| `BASELINE_DVDT_REL` | 0.5 | – | est | Baseline run (wheel lifted): settle and point limits are this fraction of the above, and only accepted points enter the A0/B0 fit (2026-11-29). The idle-loss signal is small and carries the loss model. Check at the stand how long settling takes then. |
| `POINT_DVDT_MIN_N` | 10 | – | est | Net dv/dt of a point: at least this many speed samples for the line, otherwise unknown. |
| `POINT_DVDT_VAR_MIN_S2` | 0.02 | s² | est | … and a time variance of the samples of at least this (T²/12, about 0.5 s of data); the degeneracy limit of the fit. |

## 6 Test specimen and load

| Quantity | Constant | Value | Unit | Origin | Note |
|---|---|---|---|---|---|
| Lever balance, empty weight | `LOAD_EMPTY_KG` | 6.97 | kg | meas | Wheel, arm and fork without the sliding weight, referred to the axle: the builder measured 1.7 kg preload at 84 cm (2026-11-26), × 0.84 / 0.205. Until then 7.2 kg weighed at the axle. Runtime value under Setup → Load (`Ae<kg>`). |
| Lever balance, sliding weight | `LOAD_WEIGHT_KG` | 10.46 | kg | meas | `Aw<kg>`. 10.4 kg until 2026-11-26. |
| Lever balance, wheel arm a | `LOAD_ARM_A_M` | 0.205 | m | meas | Pivot to wheel axle, horizontal. `Aa<m>`. 0.202 m until 2026-11-26. |
| Sliding-weight position, default | `LOAD_POS_DEFAULT_M` | 0.84 | m | meas | Position b of the sliding weight as of 2026-11-23. In the guided run the operator enters b; the firmware computes N = (m_empty + m_weight · b / a) · g (`settings::loadFromPosN`, `Ap<m>`). A hanging-scale measurement entered as well overrides the calculation and its deviation goes into the report as a check of the lever model. |
| Load without wheel | `LOAD_NO_WHEEL_KG` | **47.72** | kg | **meas** | Hanging scale at the axle, wheel removed, lever as set on 2026-11-26 (sliding weight at 84 cm), builder 2026-12-01. Wheel load of a run = this + the weighed wheel of its profile ([06-open-questions](06-open-questions.md) E4). On the stand the default since 2026-12-02, overridden in Setup → Load without wheel (`An<kg>`); also the value `tools/sync_runs.py` re-evaluates every run with (revision R4, `report_pdf --load0`). Until 2026-12-02 every run had 49.8 kg entered (the value was never set on the stand): with wheels of 1.245 to 1.835 kg the real load was 48.97 to 49.56 kg, so the stand's Crr was 0.5 to 1.7 % too low. Valid as long as the lever setting stays. |
| Wheel load, default | `LOAD_DEFAULT_N` | **488.7** | N | **calc** | From the four rows above. **49.8 kg, as of 2026-11-26:** (10.46 kg + 1.7 kg fork preload) at 84 cm over the wheel arm of 20.5 cm, lever ratio 4.10. Until 2026-11-26: 494.3 N = 50.4 kg from 7.2 kg empty plus 10.4 kg at 84 cm over 20.2 cm, lever ratio 4.16 — **calculated from the lever geometry**, not weighed ([11-review](11-review.md) D4). Default for the setting, changeable at the stand; for 416.9 N (42.5 kg) the weight would have to hang at 69.7 cm. **Since 2026-11-24 the load is weighed with gantry and hanging scale at the wheel axle** (next row); the weighed value replaces the calculation. |
| Plausibility, drum circumference | `DRUM_CIRC_MIN_M` | 0.30 | m | est | Plausibility limits of entered settings (`settings.cpp`), deliberately wide: they catch typos by powers of ten. Lower end. |
| | `DRUM_CIRC_MAX_M` | 6.00 | m | est | Upper end. |
| Plausibility, torque arm | `TORQUE_ARM_MIN_M` | 0.005 | m | est | |
| | `TORQUE_ARM_MAX_M` | 1.00 | m | est | |
| Plausibility, calibration factor | `LOADCELL_NPC_MAX` | 10 | N/count | est | Above 0. |
| Plausibility, idle-loss model | `IDLE_A0_MAX_NM` | 20 | Nm | est | \|A0\|. |
| | `IDLE_B0_MAX` | 0.1 | Nm/(rad/s)² | est | \|B0\|. |
| Plausibility, wheel-loss model | `WHEEL_A1_MAX_NM` | 5 | Nm | est | \|A1\|. |
| | `WHEEL_B1_MAX` | 0.1 | Nm/(rad/s)² | est | \|B1\|. |
| Plausibility, wheel mass | `WHEEL_MASS_MIN_KG` | 0.3 | kg | est | |
| | `WHEEL_MASS_MAX_KG` | 10 | kg | est | |
| Plausibility, lever balance | `LOAD_MASS_MAX_KG` | 100 | kg | est | Empty weight and sliding weight; also the load without wheel. |
| Load sent back unchanged | `LOAD_ENTRY_TOL_KG` | 0.05 | kg | spec | Step 1 shows the wheel load with one decimal and sends it back; within this of load without wheel + wheel it stays the computed load, otherwise it counts as entered. |
| | `LOAD_ARM_MIN_M` | 0.02 | m | est | Wheel arm a. |
| | `LOAD_ARM_MAX_M` | 2.0 | m | est | |
| | `LOAD_POS_MAX_M` | 3.0 | m | est | Position b of the sliding weight. |
| Plausibility, wheel load | `LOAD_MAX_N` | 5000 | N | est | |
| Standard wheel load | `STANDARD_LOAD_N` | 416.9 | N | spec | 42.5 kg — the de-facto standard of the published Crr database. Suggested value only; the actual load is entered via `l<value>`. |
| Wheel-load mechanism | — | lever balance | – | built | Sliding weight 10.4 kg, `N = m_empty·g + W·b/a` with a = 0.202 m, b up to 0.84 m. Design: [08-stand](08-stand.md) §5. Enters Crr **linearly** → needs to be accurate to 1 %. **Weighing (path a, since 2026-11-24):** gantry above the wheel axle, hanging scale pulls the axle vertically upward with the arm free until the wheel just lifts off the drum — the value read is the wheel load including wheel and arm. The formula then serves only as a plausibility check. **Path b, later:** two load cells directly at the axle (`PIN_WLOAD_*`, planned 2026-12-23, one HX711 per side with its own clock), live display. |
| Design Crr | `CRR_DESIGN_MAX` | **0.007** | – | spec | Fast road tires are measured, not MTB tires. The slowest tire envisaged is the Continental Contact Urban at 0.00552, leaving 27 % headroom. See table below. |
| Tire pressure | — | **SKS AirSpy, BLE** | bar | meas | Since 2026-11-24 `tirepressure.cpp` reads the AirSpy at the valve (protocol §9), 2 Hz, moving average over 5 s; manual entry `p<bar>` remains as fallback. Appears per measurement point in the report, plus the value cold and after the warm-up. **[INFERRED]** Gauge pressure; absolute offset open in the sister project → `UNC_P_REL`. |
| Tire temperature | — | **AirSpy** | °C | meas | The same sensor delivers its temperature, at the valve in the rim bed: air in the tire, not the tread. Sufficient for the warm-up curve and the pressure rise; an IR sensor on the tread remains open (A5). |
| Motor temperature | — | **present** | °C | **meas** | 10-k NTC in the stator, A5 answered on 2026-11-17. Sensor is connected to the `TMP` input of the **controller**, read out via UART — [04-hardware](04-hardware.md) §11.4. Only the **shutdown limit** is still open, see [07-safety](07-safety.md) §4. |

### Measured Crr values as design basis

Uniformly taken at 42.5 kg and 28.8 km/h; torques calculated with r = 0.4523 m (drum 1.x; drum 2.0 about 3 % more) and
**without** baseline and wheel losses (those add about 0.51 Nm, see
[08-stand](08-stand.md) §5.1)
([source](https://www.bicyclerollingresistance.com/the-test)):

| Tire | Power | Crr | Torque at our drum |
|---|---|---|---|
| Vittoria Corsa Speed (best racing tire) | ~11 W | ~0.0025 | 0.47 Nm |
| typical good racing tire | 13–17 W | 0.0035–0.0040 | 0.66–0.75 Nm |
| [Schwalbe Marathon Plus](https://www.bicyclerollingresistance.com/tour-reviews/schwalbe-marathon-plus-2015) | 25.5 W | 0.00764 | 1.44 Nm |
| **Continental Contact Urban — slowest tire envisaged** | **18.4 W** | **0.00552** | **1.04 Nm** |
| **Design limit `CRR_DESIGN_MAX`** | | **0.007** | **1.32 Nm** |
| [Schwalbe Hans Dampf TrailStar, slowest MTB](https://www.bicyclerollingresistance.com/mtb-reviews) — *not envisaged* | 42.2 W | ≈ 0.0127 | 2.40 Nm |

The MTB Crr is calculated by us, because the source only quotes watts there:
`42.2 W / 8.0 m/s / (42.5 · 9.81 N) = 0.0127`.

> Caution at higher loads: at 100 kg wheel load (cargo bike, e-bike) Crr 0.0127
> gives 5.64 Nm for the tire alone and thereby approaches the continuous torque of the motor.
> The design applies to 42.5–50 kg.

> **Anyone who does want to measure MTB tires** must not only raise `CRR_DESIGN_MAX`
> again but also lengthen `TORQUE_ARM_M` — otherwise the load cell runs past its full scale
> at Crr 0.0127 including starting torque. With the 5-kg cell the
> slowest MTB tire (2.91 Nm including baseline and wheel) at 0.084 m would already be at
> 71 %. The two values belong together.

## 7 Safety limits

| Constant | Value | Unit | Origin | Rationale |
|---|---|---|---|---|
| `MAX_FORCE_N` | 45 | N | spec | 92 % of the full scale of the 5-kg cell → shutdown before saturation. **Since 2026-11-28 on the absolute cell load:** tared force + `CELL_PRELOAD_N`; before, the hidden arm preload let the cell reach about 110 % FS unnoticed. |
| `CELL_PRELOAD_N` | 9.81 | N | meas+est | Preload the zero hides: the arm alone pulls 900 g on the cell (builder 2026-11-28), taken as 1.0 kg with stirrup and margin (builder). Added to the tared force for `MAX_FORCE_N`, `SPEEDCTL_ACCEL_FORCE_N` and the utilization display. Re-measure after changes to the arm: cell reading with the arm hanging minus with the arm lifted. |
| `MAX_DRUM_RPM` | **derived** → 585 at U = 2.934 m, drum 2.0 (604 at 2.842 m until 2026-12-07, 370 until 2026-11-25) | rpm | calc | `(V_MAX_KMH + OVERSPEED_MARGIN_KMH) / 3.6 / U · 60`, i.e. 103 km/h; 100 km/h is 568 rpm, 60 km/h 341 rpm. Not hard-coded: the limit means *maximum speed at the drum surface* and follows the circumference — a fixed value would have tripped in the middle of the top plateau after a drum change. Raising `V_MAX_KMH` only after release per [07-safety](07-safety.md) §5. |
| `STALL_TIMEOUT_MS` | 2000 | ms | calc | see §3. Until 2026-11-25 also the threshold at which `revsrc` fell back from the drum marks to the controller speed; since then marks that have counted once stay the source, and a failed mark sensor is caught by "no speed pulses". |
| `STALL_DUTY_MIN` | **0.20** | – | est | **0.20 since 2026-11-23:** under 494 N wheel load the drum only breaks away at 0.139 with 8.3 A; 0.05 (determined without load) aborted every measurement run before. Duty cycle from which "driving, drum not turning" is a finding and not noise. On 2026-11-18, 0.045 duty cycle and 2.5 A motor current were present while the drum stood still — that is commutation, not load ([04-hardware](04-hardware.md) §11). Without separate drum marks this is the only way to detect standstill despite a setpoint. |
| `FAULT_SETTLE_MS` | 500 | ms | est | debouncing of the fault criteria |
| `SUPPLY_LOST_V` | 28 | V | est | **Supply lost** (2026-12-07): bus below this, or the controller silent, while the drum turns (marks) → FAULT and relay brake, in every phase. With the supply unplugged the generating motor kept bus, ESP32 and relays alive (8 V at 30 km/h, 28 V at 100 km/h) and nothing braked. Below the drive's hold voltage 33 V and the controller's cut 32 V |
| `STANDSTILL_KMH` | **3.0** | km/h | spec | **Standstill, one number for everything** (decision of the builder, 2026-11-25; 1.0 until 2026-11-29, then 3.0 by the builder: 3.3 J left in the drum, [07-safety](07-safety.md) §1): a FAULT clears itself, tare and acknowledgement are allowed, the relay brake pulls in again, a STOP ends, the start window opens, "driving but not turning", turning backwards. Until 2026-11-25 this was 0.05 1/s (0.5 km/h) here and five separate literals between 0.3 and 1 km/h in `speedctl`, `state`, `console` and `run`. |
| `STILL_STRICT_KMH` | 0.5 | km/h | est | **Strict** standstill, the exception to `STANDSTILL_KMH`: relay pulse test and console file transfer (which blocks the main loop) need the drum really still ([07-safety](07-safety.md) §4). |
| `STANDSTILL_RPS` | **derived** → 0.293 | 1/s | calc | `STANDSTILL_KMH / 3.6 / U`, for `revsrc::standing()`: the absolute `revPerSec()` below it, either direction (since 2026-12-06; before, the signed value, so turning backwards counted as standing); NAN is never standing |
| `STANDSTILL_RPM` | **derived** → 17.6 | rpm | calc | `STANDSTILL_RPS · 60`, for comparisons with the controller speed; times `MOTOR_POLE_PAIRS` for ERPM |
| `FAULT_CLEAR_STILL_MS` | 2000 | ms | est | standstill for this long, then a FAULT clears itself ([07-safety](07-safety.md) §4) |
| `ESTOP_DUTY_MIN` | 0.05 | – | est | Duty cycle from which the emergency-stop detection checks. Until the evening of 2026-11-23 it was tied to `STALL_DUTY_MIN`, and since that has stood at 0.20 it was blind below about 30 km/h (15 km/h: duty cycle 0.10; 28.8 km/h: 0.19). An emergency stop at low speed went undetected. A motor on the controller draws more than `ESTOP_IMOT_MAX_A` from 0.05 upward as soon as it delivers torque; idling is caught by the other two conditions. |
| `ESTOP_IMOT_MAX_A` | 0.3 | A | est | Motor current below which, with a duty cycle applied, **no motor is connected to the controller** (emergency stop tripped or disconnected). With the motor, the stationary drive drew 6.6 A at 0.11 duty cycle on 2026-11-23; after a tripped emergency stop from 60 km/h, Imot was at −0.2…+0.1 A while the sensors still reported speed for 25 s — hence no speed condition. |
| `ESTOP_SPEED_RATIO` | 0.6 | – | est | Emergency stop is only recognised when the speed lies below this fraction of the no-load speed for the duty cycle — together with the missing current. Idling at 28 km/h the current was 0.2 A but the speed at 100 % ([07-safety](07-safety.md) §4). |
| `ESTOP_DECEL_KMH_S` | 0.5 | km/h/s | est | second path: without current the drum decelerates faster than this and the setpoint is not falling — a connected motor would draw current immediately. After the emergency stop from 28 km/h about 3 km/h/s, the control loop oscillates with 0.1…0.2. |
| `ESTOP_RAMPDOWN_HYST_KMH` | 0.1 | km/h | est | Deceleration path of the emergency-stop detection: "the setpoint is being lowered" means the ramp lies more than this above the target ([07-safety](07-safety.md) §4). |
| `ESTOP_DETECT_MS` | 1000 | ms | est | the finding must persist for this long |
| `LINK_TIMEOUT_MS` | **10000** | ms | spec | **Dead-man switch.** 10 s since 2026-11-23, previously 2 s: the single-client web server hangs for up to 5 s on empty preconnections from iOS, and the page's polls wait that long — two runs aborted because of it. While a run is in progress the operator computer must check in; if it stays away longer, the run aborts. Same order of magnitude as `STALL_TIMEOUT_MS`. The web UI polls 5×/s, so ten polls may be missed. Does **not** apply as long as no client has ever been present — then the stand is driven via the console. [07-safety](07-safety.md) §4 |

The WiFi constants `WEBUI_*` are in [04-hardware](04-hardware.md) §13.1, because they
belong to the build and not to the physics.

## 8 Motor controller via UART

Only for the controller variant (`env:esp32s3-vesc`), see
[04-hardware](04-hardware.md) §14. The main firmware does not use them yet.

| Constant | Value | Unit | Origin | Note |
|---|---|---|---|---|
| `VESC_BAUD` | 115200 | Bd | DS | Default of the VESC firmware |
| `VESC_POLL_MS` | 200 | ms | spec | Polling of the measured values. The interval **is** at the same time the averaging window: the controller delivers currents as the mean since the last poll and resets the accumulator on read. |
| `VESC_ALIVE_MS` | 150 | ms | spec | Repetition of the setpoint. The controller shuts off if nothing arrives for longer than `timeout_msec` (set there to 300 ms); 150 ms allows two dropouts. **Measured-value polls do not reset the timeout** — only setpoints and `COMM_ALIVE`. |
| `VESC_DATA_TIMEOUT_MS` | 1000 | ms | est | **Safety limit.** No values from the controller for this long: not connected, the speed control drops out, FAULT in a driving phase ([07-safety](07-safety.md) §4). |
| `VESC_FAULT_NEW_AFTER_MS` | 2000 | ms | est | The same controller fault code counts as a new one (console line, fault counter) once it has been absent this long; while it stays it is held, not reported again. Named 2026-12-06, value unchanged. |
| `VESC_ERPM_MAX` | **derived** → 9060 (5295 until 2026-11-25) | ERPM | calc | `MAX_DRUM_RPM · MOTOR_POLE_PAIRS`. Since the pole-pair count is **measured** (§3), the cap follows directly from `V_MAX_KMH` and tracks it automatically. Previously this said 2400, derived from the controller's `si_motor_poles` = 14 on the assumption that this was the smallest plausible value — it was 30 poles. The drive is **not** the limiting factor: on the free motor 763 rpm at full modulation, 130 km/h at the drum; for 60 km/h a duty cycle of 0.46 suffices. No substitute for `MAX_DRUM_RPM`, but a cap ahead of it. |
| `VESC_ERPM_STEP_SMALL` | 100 | ERPM | spec | fine adjustment via ± |
| `VESC_ERPM_STEP_LARGE` | 1000 | ERPM | spec | coarse approach |
| `VESC_DIRECTION_SIGN` | **+1** | – | **meas** | Sign with which setpoints go to the controller so that the drum turns in the **measurement direction**. **+1 since 2026-11-23:** after rewiring, Hall or phase leads were placed differently, the Hall table was re-detected, and with the old −1 the drum ran backwards — seen at the stand. From 2026-11-17 until then −1, with the phase assignment checked at that time (relay block 1:1). **After every re-detection of the Hall table check the sign** (`e` turn by hand, or `e1` / `e-1` directly). Deliberately lives **here** and not as `m_invert_direction` in the controller: there the decision would not be versioned and would be lost on every re-detection. Two pitfalls: two swapped phases in the relay block reverse the direction **and** invalidate the Hall table (the motor then hums with current but without torque and reports **no** fault, [04-hardware](04-hardware.md) §10.6); and a change of direction while running is a **brake command** ([07-safety](07-safety.md) §3.3). |
| `VESC_BRAKE_CURRENT_STOP` | **20.0** | A | **meas+spec** | The **only** brake current. Decision of the builder: the fastest possible stop is always driven, never a slow one — regeneration is therefore not a selection criterion. Measured 50 → 5 km/h in **13.1 s**; 15 A would be hardly slower at 13.9 s and energy-neutral, but the requirement is fastest possible. Above 20 A the brake is saturated. **Only with the battery on the bus** — on the power supply, trip after 0.61 s with fault code 1, because the controller initially **regenerates** at high speed. Full curve in [07-safety](07-safety.md) §3.2b, the refuted counter-assumption in §3.2c. |
| `VESC_MAX_DUTY` | 0.95 | – | DS | `l_max_duty` of the controller (`hardware/vesc-config-fw7.01/mcconf.xml`); the firmware clamps its duty cycle there. |

## 8.2 Drum speed control

Applies to the **test-run variant** (`env:esp32s3-vesc`). The stand is driven via the
**duty cycle**, not via the VESC's speed controller: that one is tuned unusably for this motor,
and `s_pid_min_erpm` = 900 locks out the lowest test step
(10 km/h is 881 ERPM) — [06-open-questions](06-open-questions.md) A15.

The feedforward comes from `MOTOR_NO_LOAD_RPM_PER_V` (§4.1) times the **measured**
bus voltage, on top of which sits a slow trim. This is how the stand was driven to
99.2 km/h on 2026-11-17.

| Constant | Value | Unit | Origin | Note |
|---|---|---|---|---|
| `SPEEDCTL_RAMP_KMH_PER_S` | 4.0 | km/h/s | spec | Upper limit of the planned acceleration since 2026-12-03 (tunable `amax`); before, ramp of the inner setpoint; since 2026-11-28 4.0 (was 2.0, builder: "accelerates timidly"). The real acceleration is set by `SPEEDCTL_LEAD_KMH` and held back by the supply limit (`SPEEDCTL_ACCEL_VIN_SOFT_V` / `_HOLD_V`, until 2026-12-04 `SPEEDCTL_ACCEL_IIN_A`) / `SPEEDCTL_ACCEL_FORCE_N`; measured without wheel 2026-11-28: 1 → 27.3 km/h in 14.6 s (before 19.4 s), 30 → 57 km/h in 14.4 s (before 19.2 s). |
| `SPEEDCTL_ACCEL_VIN_SOFT_V` | 35.0 | V | est | Below this supply voltage the ramp slows linearly (3.5 V per cell of a 10S battery). Builder 2026-12-04: fixed voltages as for a 10S battery; the lab supply limits its current softly (constant current, up to 5.1 A). Replaces `SPEEDCTL_ACCEL_IIN_A` (4 A fixed, 2026-11-28 to 2026-12-04; measured peak 2.8 A at 60 km/h without wheel). |
| `SPEEDCTL_ACCEL_VIN_HOLD_V` | 33.0 | V | est | At this supply voltage the ramp holds: 1 V above the controller's undervoltage throttle `l_battery_cut_start` 32 V (10S, 3.2 V per cell) ([07-safety](07-safety.md) §4). |
| `SPEEDCTL_ACCEL_FORCE_N` | 44.1 | N | est | Absolute arm force (tared cell + `CELL_PRELOAD_N`, or kt·I if larger: an arm on its stop) above which the ramp holds (90 % FS, below `MAX_FORCE_N`): the accelerating torque J dω/dt is in the cell. From 90 % of it (81 % FS) the ramp slows; the lead is trimmed to that point. Was 41.7 (85 %) until 2026-12-03, builder: "at 80–90 % when possible". Measured peak 35.7 N (73 % FS) without wheel 2026-11-28. |
| `SPEEDCTL_FORCE_SOFT_REL` | 0.9 | – | est | The same for `SPEEDCTL_ACCEL_FORCE_N`. Tunable (`ftgt`). |
| `SPEEDCTL_KI` | 0.008 | 1/(km/h·s) | est | I term of the trim; integrates always, except into a limit the output already presses against (clamp up, no-load floor down; since 2026-12-07, before also frozen over ramps, settling, hold preset and breakaway). Until 2026-11-23 the trim was a pure integrator with 0.02: under 494 N wheel load the drum oscillated by ±0.8 km/h with a period of about 10 s. Tunable (`ki`). |
| `SPEEDCTL_KPP` | 0.016 | 1/(km/h) | meas | P term on the deviation. Tunable (`kpp`). 0.008 until 2026-12-06; drive test that day with the wheel up: 15 → 40 km/h within ±0.1 km/h after 20 instead of 30 s, 0 → 10 km/h peak 10.2 instead of 10.3, holding unchanged; `ki` 0.012 and `kd` 0.03 brought nothing. |
| `SPEEDCTL_LEAD_KMH` | 1.0 | km/h | est | The reference runs at most this far ahead of the drum (2026-12-03: 1.0 tuned at the stand, 2.3 wound the I part up against the measurement lag; 2026-11-28: 2.3, was 1.5; 4.0 gave 90 % FS and +2.2 km/h overshoot). Since 2026-12-03 only a guard for a stalled or heavy drum: the planned curve and the model keep the drum close to the reference. Tunable (`lead`). |
| `SPEEDCTL_JERK_KMH_S2` | 0.6 | km/h/s² | est | Planned speed curve (calc/accel.h, 2026-12-03): the acceleration changes by at most this per second and fades to zero on the target; 2 km/h/s fade over about 3.3 km/h and 3.3 s. Replaces the linear flattening over the last 12 km/h and the force-trimmed lead (+0.7 to +1.0 km/h overshoot at 30). Tunable (`jerk`). |
| `SPEEDCTL_R_EFF_OHM` | 0.73 | Ω | meas | Duty-to-current resistance of the drive as the controller reports the current (2026-12-07, run schwalbe-pro-one-sr-28-406-2026-12-07-1937): hold 0.049 above the no-load duty at 2.8 A (0.73 Ω), run-up 0.098 at 5.4 A (0.76 Ω). Three times `MOTOR_R_OHM`; the accelerating feed-forward used that until 2026-12-07 and delivered a third of the current. Feed-forward duty = (back-EMF + R_eff·I)/Vin, I = (J·α_plan + M_load)/kt (calc/speedloop.h). |
| `SPEEDCTL_LOAD_FF` | 0.8 | – | est | Share of the measured load current (motor current minus what accelerates the drum) in the feed-forward; below 1 because the estimate feeds back on itself, the I part does the rest. Replaces the learned hold duties per mode (2026-11-29 to 2026-12-07), which a heavier drum or wheel than learned left 1.1 km/h below the target. Tunable (`lff`, at most 0.95). |
| `SPEEDCTL_LOAD_TAU_S` | 1.0 | s | est | Low-pass of the load estimate; at breakaway it starts at the current as it is, so nothing jolts. |
| `SPEEDCTL_DVDT_MIN_KMH` | 8.0 | km/h | est | Below this the mark dv/dt does not enter the load estimate: at 3 km/h a mark comes every 0.5 s and the slope jumped by 3 km/h/s on the first marks (run schwalbe-pro-one-sr-28-406-2026-12-07-2015). The D term on it (`SPEEDCTL_KD` 0.015, 2026-11-23 to 2026-12-07) is gone: at breakaway it cut the duty by 0.04, the drum stuck again and the arm hit the force limit. |
| `SPEEDCTL_J_FIT_HOLD_S` | 6.0 | s | est | The inertia fit of a run-up (calc/speedloop.h JFit) closes this long after the plan arrived. |
| `SPEEDCTL_J_FIT_AVG_S` | 2.0 | s | est | Last part of that hold whose current is the load in the fit (what the drum still gains there comes off). |
| `SPEEDCTL_J_FIT_MIN_KMH` | 5.0 | km/h | est | A run-up shorter than this measures no inertia. |
| `SPEEDCTL_J_SCALE_MIN` | 0.2 | – | est | Plausible range of a measured drum inertia over the start value `CELL_INERTIA_KGM2`; a run-up outside it is not learned (`settings.cpp`, since 2026-12-08; until then it bounded the loop's scale). 0.2 to 5 (0.36 to 9.1 kg·m²) since 2026-12-08: the sim runs drums of J 0.5 to 6.0 and U 2.0 to 4.0 m (test_other_drums). Drum 2.0 lifted: 1.6 against 1.82 (0.88). Sim: J 1.2 to 2.6 measured within 3 %. |
| `SPEEDCTL_J_SCALE_MAX` | 5.0 | – | est | See `SPEEDCTL_J_SCALE_MIN`. |
| `SPEEDCTL_ALIM_UP_PER_S` | 1.0 | 1/s | est | Acceleration limit, starting from the model (force target over J): grows per second by this fraction of `SPEEDCTL_RAMP_KMH_PER_S` per unit of relative headroom to the force/current target, only while it limits (2026-12-03). Tunable (`aup`). |
| `SPEEDCTL_ALIM_DOWN_PER_S` | 5.0 | 1/s | est | The same for shrinking above a target (2026-12-03). Tunable (`adown`). |
| `SPEEDCTL_MARK_TAU_S` | 5.0 | s | est | Time constant for learning the difference drum marks minus controller speed at steady speed (\|dv/dt\| below `SPEEDCTL_HOLD_LEARN_DVDT`); the control adds it to the controller speed. 2026-12-03: without it the drum stood +0.1 km/h off the target at 15, 40 and 60. |
| `SPEEDCTL_MARK_OFS_MAX_KMH` | 0.5 | km/h | est | Limit of that learned difference, so bad marks cannot steer the drum. |
| `SPEEDCTL_MARK_LEARN_DVDT` | 0.05 | km/h/s | est | That difference is learned only below this \|dv/dt\| (1 s window); was `SPEEDCTL_HOLD_LEARN_DVDT` until 2026-12-07. Since 2026-12-07 also only with both speeds at or above `SPEEDCTL_DVDT_MIN_KMH` and at most 2 × `SPEEDCTL_MARK_OFS_MAX_KMH` apart: starting, the marks still read 0 at 2.75 km/h, the offset ran to −0.5 and every run-up from standstill went 0.5 km/h over the target. |
| `SPEEDCTL_OFF_TARGET_KMH` | 0.3 | km/h | est | The ramp has arrived but the drum (marks) stays further off than this for `SPEEDCTL_OFF_TARGET_MS`: an error message, once per target (2026-12-07: the warm-up held 1.1 km/h below 28.8 and nothing said so). |
| `SPEEDCTL_OFF_TARGET_MS` | 30000 | ms | est | See above. |
| `TUNE_RANGE` | 4.0 | – | est | Tuned control values (tune.h, console `K<key>=<value>`) may lie between the default divided and multiplied by this (2026-12-03). |
| `BRAKE_MAX_KMH` | 45 | km/h | est | **With the power supply on the bus:** above this there is no braking but release until the drum has coasted below it. Entering braking from motion in FOC always crosses the regeneration zone (source code FW 7.01, [07-safety](07-safety.md) §3.2d); the surge grows roughly with the square of the speed. Measured 2026-11-23: entry at 54 km/h clean, at 56/58/59 km/h fault 1 (overvoltage). 45 leaves margin. Raise only in 2-km/h steps with an eye on `vin`. |
| `RUN_POINTS_PER_PLATEAU` | 3 | – | spec | Guided measurement run (`run.h`, [11-review](11-review.md) R4): three points of `AVG_REVS_PER_POINT` revolutions each per plateau, from which mean and scatter. Costs about a minute per run. |
| `RUN_REF_ONLY_POINTS` | 9 | – | spec | Run at the reference speed only (builder 2026-11-30): one block of 9 points instead of reference before + plateau + reference after (3 × 3, the same speed three times, two extra settles). First, middle and last third are the drift samples; last minus first third is the anchor comparison (W04). |
| `RUN_HIST_MS` | 2000 | ms | spec | Builder 2026-12-12: pressure (fresh AirSpy value) and drum speed of the open run sampled this often (`run.cpp` `histSample`), also while a step is stopped. |
| `RUN_HIST_N` | 1800 | – | spec | The last this many samples (60 min at `RUN_HIST_MS`); a stopped step shows them as a chart in the run window, steps marked (`/api/runhist`). |
| `RUN_HIST_SEND_N` | 300 | – | spec | At most this many points to the page: every k-th, the last always. |
| `RUN_SERIES_DEFAULT` | true | – | spec | Builder 2026-12-12: a new run has the pressure series ticked, every Setup speed preselected (only the reference speed until then) and an empty start pressure (the tire as is). |
| `RUN_SERIES_END_BAR` | 3.0 | bar | spec | Builder 2026-12-12: end pressure preselected for a new run, when the valve servo is set up (else empty = by hand). |
| `RUN_SERIES_MAX` | 8 | – | spec | Pressures per series (since 2026-11-30); each finished pressure waits as a run record in the PSRAM (about 19 kB) until the idle loss after the last one. |
| `CAL_AVG_MS` | 5000 | ms | est | Calibration procedure (calib.h, direct at the cell since 2026-11-28): averaging time per reading at rest. |
| `CAL_MAX_POINTS` | 16 | – | est | Calibration procedure: most readings (zero and loads) per calibration. |
| `CAL_SAME_KG` | 0.0001 | kg | est | Two readings closer than this are the same mass (hysteresis of the calibration). |
| `CAL_FIT_MIN_DEN_N2` | 1e-9 | N² | est | Least-squares line of the calibration (calc/linfit.h): a denominator n·ΣF² − (ΣF)² at or below this means all readings at one mass, no slope. Numerical guard only; any zero plus one load is far above it. |
| `CAL_READ_TIMEOUT_MS` | 15000 | ms | est | Web UI method comparison (test only): no reading within 3 × `CAL_AVG_MS`, give up. |
| `CAL_MASSES_G` | 200, 500, 1000, 2000 | g | spec | Calibration procedure: the masses offered in the UI, hung one after the other in the stirrup on the Bowden cable with the arm lifted (builder 2026-11-28). 1000 g certified, 2000, 500 and 200 g nominal until weighed. Console `Cm<kg>` takes any mass. 2000 g = 19.6 N = 40 % FS. |
| `CAL_DRUM_MASSES_G` | 200, 500 | g | spec | Calibration at the drum edge (method "drum", builder 2026-12-21; 1000 g dropped 2026-12-23, builder: it lies in the end stop's range, the 17:23 calibration's 1 kg point bent the fit to 0.26 % linearity): arm on the rotor stop, the weight on a string from the hook at the drum edge, cell force m g (R + d/2) / cell arm. With R 467.0 mm and arm 85.0 mm 1000 g is 53.9 N = 110 % FS tared, 130 % with the arm's preload (`CELL_PRELOAD_N`); masses are accepted up to `RUN_STOP_MAX_PCT` absolute, a reading above the stop's lower limit may sit on the stop ([07-safety](07-safety.md)). |
| `CAL_DETECT_FRAC` | 0.25 | – | est | Calibration in Setup (builder 2026-12-23): the live load counts as a mass hanging (or as the zero) within this fraction of that mass (of the smallest mass for the zero); the button reads what is recognised. |
| `CAL_STRING_D_MAX_M` | 0.005 | m | est | Drum calibration: a string diameter above this is a typo. The diameter itself is measured and entered at the start (`C0d<mm>`), kept in the calibration book. |
| `CAL_ARM_SAME_M` | 0.00005 | m | est | A drum calibration holds only for the cell arm it was made with (the factor is torque per count over that arm); another arm set makes it invalid. The arm is set in 0.1 mm. |
| `RUN_STOP_MIN_PCT` | 100 | % | spec | End-stop band of the live cell bar on the Manual page (the end-stop step 5 of the guided run was dropped 2026-11-28; the stop is checked in every spin-up, `STOPTEST_*`): the arm is pushed by hand against the stop; the peak of the cell force in % of full scale must lie above this value, otherwise the stop limits the measuring range ([08-stand](08-stand.md) §7.5). |
| `MEAS_TORQUE_MIN_NM` | 0.5 | Nm | calc | Lower end of the measurement signal (tire plus idle losses), [09-measurement-theory](09-measurement-theory.md) §5. Green band of the utilization scale under Manual, in % via torque arm and full scale. |
| `MEAS_TORQUE_MAX_NM` | 1.4 | Nm | calc | Upper end of the same signal range. |
| `RUN_STOP_MAX_PCT` | 140 | % | spec | … and below this value, otherwise the stop does not protect the cell (150 % is the cell's overload limit). W16/W17 belonged to the dropped run step. |
| `RUN_STOP_BAR_PCT` | 160 | % | spec | End of the live bar scale in the web UI. |
| `LOADCELL_OVERLOAD_PCT` | 150 | % | est | Permissible overload of the cell, % of full scale ([08-stand](08-stand.md) §7.5; nameplate not read). Upper bound behind `RUN_STOP_MAX_PCT`; the end-stop step of the guided run that stated it was dropped 2026-11-28. |
| `RUN_BASELINE_POINTS` | 2 | – | est | Idle-loss points per speed in pre- and post-run; W08 compares their means, the protocol shows the spread within each. Run 2026-11-26-1542 had one each, so W08 compared single values within the noise of one point. |
| `RUN_DRIFT_LIMIT_N` | 0.04 | N | calc | Pre-run and post-run baseline of the idle-loss curve, on F_roll, [09-measurement-theory](09-measurement-theory.md) §8.8. Above this W08 "discard series". 0.02 N until 2026-11-30: 4 of 13 runs lay above it, post-run always lower (bearings warm); also the u(Crr) fallback for a plateau without comparison. |
| `RUN_ANCHOR_WARN_N` | 0.03 | N | est | Reference point (R6): since 2026-11-24 the reference speed (since 2026-12-08 the selected speed closest to `WARMUP_KMH`) is driven **right after the warm-up and after the plateaus**; the difference is the drift of the total torque over the whole measurement run, on F_roll. Above this W04. Somewhat wider than the baseline criterion, because the tire drifts along. |
| `REPORT_URL_BASE` | https://vmrr.de/logs/ | – | spec | Base of the online copy of a run report; + run id gives the URL in `protocol.md` and in the QR code of `report.pdf` ([10-firmware](10-firmware.md) §12). Builder 2026-11-28. |
| `RUN_ZERO_LIMIT_N` | 0.25 | N | est | Two zero-point checks on F_roll ([11-review](11-review.md) K2, W6): after zeroing, turn the drum a quarter revolution further and read again (W13 if above: something is holding the rotor against the cogging torque); after the spin-down with the wheel lifted the cell must show the offset again (W14: drift of cell, cable, preload). Equal to the drift criterion. Deliberately wider than the drift criterion: at standstill the static friction of the pillow blocks holds the rotor against the cogging torque, and that much cogging (0.01 to 0.02 Nm, 0.02 to 0.05 N on F_roll) stays as an angle-dependent offset; it cancels in Crr (the tare is in baseline and measurement alike) and averages out while turning. The standstill checks catch gross faults (cable touching, arm at the stop); the fine check is pre-run versus post-run baseline. On 2026-11-24 the quarter-turn check gave +0.05 and +0.10 N: motor bearings (between rotor and stator) and pillow blocks together hold about 0.05 Nm of cogging torque, i.e. 0.1 N on F_roll, the natural blur of a standstill zero on this machine; above 0.25 N something is holding the arm. |
| `TREAD_MIN_MM` | 0.1 | mm | est | Tread thickness entered in the run header; outside this range it is unknown. In mm, as entered. |
| `TREAD_MAX_MM` | 20 | mm | est | Upper end of the same range. |
| `RUN_ZERO_AVG_MS` | 2000 | ms | est | Averaging time of the two zero-point checks, 160 cell values. |
| `REST_QUIET_MS` | 4000 | ms | est | Zero at rest (tare, post-run zero) only after no drum mark for this long; one mark every 2.6 s at `STILL_STRICT_KMH`. "Drum still" comes at 3 km/h, the drum turned 8 s longer under the shorted motor (`data/sd/vmrr/2026-12-24-082551`). |
| `REST_WIN_MS` | 1000 | ms | est | Window of the cell means compared for rest. |
| `REST_STEP_NM` | 0.004 | Nm | meas/est | Largest change between consecutive window means at rest: 0.0026 Nm at rest, 0.008 Nm and more while settling (`data/sd/vmrr/2026-12-24-082551`). |
| `REST_STEADY_N` | 2 | — | est | Steady window pairs in a row. |
| `REST_WAIT_MAX_MS` | 30000 | ms | est | The zero is read anyway after this, with the note "Zero: drum not settled". |
| `UNC_K_REL` | 0.002 | – | est | Type B share of the calibration factor for u(Crr) (R9): weights, averaging, linearity (the calibration reports linearity in % of load; replace the estimate once a few calibrations exist). Also the limit of the calibration history in Setup (drift, spread, linearity; web UI via `ui.uncK`, 2026-12-04). |
| `UNC_ARM_REL` | 0.0012 | – | est | Cell arm `TORQUE_ARM_M`: 0.1 mm on 84 mm. Since the direct calibration (2026-11-28) the arm enters every torque; replaces `UNC_LCAL_REL` (0.001 on the calibration arm, dropped with it). The run CSV writes it as `unc_arm=` (before: `unc_lcal=`). |
| `UNC_N_REL` | 0.005 | – | est | Wheel load: hanging scale on the gantry, position of the arm while weighing. |
| `UNC_P_REL` | 0.010 | – | est | Tire pressure: gauge ±0.1 bar, or the open offset of the AirSpy, at about 8 %/bar Crr sensitivity around 6 bar. The pressure rise during warm-up is measured and recorded in the report and is no longer a budget item. |
| `UNC_BEARING_REL` | 0.0065 | – | calc | Load-dependent share of the drum bearings, 4.7 mNm at 417 N ([06-open-questions](06-open-questions.md) A11), not corrected. |
| `UNC_WHEEL_REL` | 0.005 | – | calc | Wheel model with **measured** J_wheel (bifilar ±1.5 %) → 0.52 % of M_tire ([09-measurement-theory](09-measurement-theory.md) §3.2). Applies when `Y<kgm2>` is set. |
| `UNC_WHEEL_EST_REL` | 0.035 | – | calc | Wheel model with **estimated** J_wheel (`WHEEL_J_FACTOR`, ±10 %): 10 % of 0.25 Nm wheel loss is 3.5 % of the racing-tire signal. Applies as long as no measured J is entered; the report states it. |
| `UNC_REMOUNT_REL` | 0.0115 | – | meas | Reproducibility of a run after remounting the wheel (review of vmrr.de, [11-review](11-review.md) §8): the only valid repeat pair with remounting, SX-R 42-406 runs 2026-11-28-1319 (5.14 bar) and 1806 (5.07 bar), Crr norm. 0.00495 and 0.00487 at 28.8 km/h after R3, difference 1.63 %, s = d/√2 = 1.15 %. The pair 2026-11-29-1615/1724 (0.24 %) is left out, 1724 is invalid (W08). Replace with the pooled s once more repeats exist. |
| `UNC_REMOUNT_DOF` | 1 | – | meas | Degrees of freedom of `UNC_REMOUNT_REL` (one pair); enters ν_eff (Welch-Satterthwaite), which is why ν_eff is only 7 to 32. |
| `UNC_DRIFT_FRAC` | 0.5 | – | est | Uncertainty of the drift normalisation (calc/drift.h) as a fraction of the correction \|k − 1\|: it assumes the same relative drift at every speed and, before 2026-11-28, a linear drift between the reference before and after the plateaus. |
| `RELAY_BRAKE_WIRED` | **true** | – | spec | Relay brake driven by the firmware ([04-hardware](04-hardware.md) §9.4). true since the rebuild of 2026-11-25 (coil chain, emergency stop, Q1 per §9.1). **Every stop** goes via the relays, at any speed (decision of the builder, evening of 2026-11-25, after the brake comparison: controller 20 A and relay short decelerate identically at 2.8 km/h/s). Until then a threshold `RELAY_BRAKE_ABOVE_KMH` = 40 km/h existed, below which the controller braked. With false a stop brakes via the controller below `BRAKE_MAX_KMH` and coasts above. |
| `RELAY_DRIVER_OFF_MS` | 100 | ms | est | controller released → relays drop (N2: driver first, then relays; the controller reset on 2026-11-17 when the phases opened under current). One UART command and one control cycle are milliseconds; 100 is margin. |
| `RELAY_SETTLE_MS` | 100 | ms | est | after the relays pull in, no drive command for this long (contact bounce) |
| `RELAYTEST_WIN_MS` | 2000 | ms | est | Relay pulse test (console `X<n>`): quiet window and window after the brake command; covers drop and pull-in of one cycle. |
| `RELAYTEST_MAX_CYCLES` | 20 | – | est | Console `X<n>`: n is clamped to 1 … this. |
| `RELAY_RELEASE_STILL_MS` | 1000 | ms | est | drum at standstill (`STANDSTILL_KMH`) for this long, then the relays pull in again and the stand is ready; the spin-down test and the hand checks need the motor free |
| `RELAY_IDLE_DROP_MS` | 2000 | ms | est | Idle drop (builder 2026-12-23, `brake.cpp`: the pauses in Manual): drum standing and nothing driving (run, bleed test, drive mode, drum learning, relay test) for this long → the relays drop (motor shorted, hardly felt by hand), saving the coils' 140 mA; after a stop they stay dropped. A drive pulls them in and waits `RELAY_SETTLE_MS` released (`speedctl.cpp`). Only a debounce between commands. |
| `BRAKE_FAULT_HOLD_MS` | 3000 | ms | est | After a controller fault, do not brake again for this long but release. The controller itself discards all commands for 500 ms (`m_fault_stop_time_ms`); without its own hold time the firmware immediately retried afterwards, and every restart at almost the same speed faulted again (tack-tack-tack). |
| `OVERSPEED_MARGIN_KMH` | 3 | km/h | spec | Headroom of the speed limit above `V_MAX_KMH`: the top plateau lies at V_MAX, 1 km/h overshoot aborted the baseline run there. |
| `SPEEDCTL_COAST_ABOVE_KMH` | 2.0 | km/h | est | **Slowing down never brakes via the controller** (decision of the builder, 2026-11-25). If the actual value is more than 2 km/h above the setpoint, the controller is released; then either the relays brake once (`DESCENT_*`) or the drum only coasts … Until 2026-11-25 named `SPEEDCTL_BRAKE_ABOVE_KMH`, and the controller braked with `VESC_BRAKE_CURRENT_STOP` below `BRAKE_MAX_KMH`. |
| `SPEEDCTL_COAST_UNTIL_KMH` | 0.5 | km/h | est | … until 0.5 km/h above the setpoint, then the controller takes over at the actual speed. Lowering the duty cycle in FOC is regeneration into the bus: 43.8 V, fault 1 on the step 40 → 15 km/h on 2026-11-23. A relay descent was tried and dropped on 2026-11-25 ([04-hardware](04-hardware.md) §9.4). |
| `DESCENT_MIN_COAST_S` | 5 | s | est | **Descent within a run, step 1: is braking worth it?** Coasting time to the setpoint from the loss model (stored idle model, otherwise `DRUM_LOSS_*`, plus the wheel model) and `DRUM_INERTIA_KGM2`. Shorter: coast only. At most **one** relay braking per setpoint, and only with counting drum marks: the controller reports 0 rpm with the motor shorted (cause of the 26-fold chopping on 2026-11-25). |
| `DESCENT_COAST_STEPS` | 8 | – | est | Speed steps of the coast-down time integral (midpoint rule) that decides whether braking is worth it. |
| `DESCENT_RELEASE_LATENCY_S` | 0.15 | s | est | Step 3: release the relays at setpoint + deceleration × this latency + `DESCENT_COAST_REMAIN_KMH`. Loop 20 ms, contact travel, lag of the deceleration measurement. |
| `DESCENT_COAST_REMAIN_KMH` | 1.5 | km/h | est | Step 4: coasted on purpose after releasing, about 3 s, so the target is approached without braking past it. |
| `DESCENT_HANDOVER_MS` | 2000 | ms | est | Only this long after the relays pulled in, coasting and handover use the drum marks; otherwise the control runs on the controller speed. The mark speed is updated once per revolution: used as the actual value it held the ramp back, and the run-up to 100 km/h took 100 instead of 75 s (2026-11-25). The controller lagged 0.5 s after release. |
| `DESCENT_SYNC_TOL_KMH` | 1.0 | km/h | est | Handover after a descent only when the controller speed agrees with the drum marks this closely. On 2026-11-25 the controller speed lagged after the relays pulled in (63 instead of 82 km/h), the control anchored there, regenerated (45.3 V) and threw overvoltage (fault 1, 46.9 V) at the next release. Coasting and handover use the drum marks since, for `DESCENT_HANDOVER_MS`. |
| `DESCENT_BRAKE_DECEL_KMH_S` | 2.8 | km/h/s | meas | Relay brake deceleration, 30 → 10 km/h from 35.9 km/h on 2026-11-25. Used as long as the own measurement shows less (the 1 s window lags at the start of braking). |
| `SPINDOWN_MIN_KMH` | 5 | km/h | est | Wheel spin-down ends below this wheel speed; to standstill it took minutes, and the slow revolutions contribute hardly anything. |
| `WHEEL_MISS_TOL` | 0.15 | – | est | A wheel interval within this fraction of k × the one before (k ≥ 2) spans k marks: k − 1 pulses missed, counted as one interval for the speed and the spin-down fit (lifted wheel: the magnet passes farther from the sensor, the speed dropped to half for one turn, builder 2026-12-11; `calc/missedmark.h`) |
| `SPINDOWN_RESID_MAX_RADS` | 0.5 | rad/s | est | A spin-down fit with a larger residual is rejected (W19). Run 2026-11-26-1542 replayed: 0.043 rad/s clean, 32.8 rad/s with one phantom pulse. |
| `STEADY_DVDT_KMH_S` | 0.3 | km/h/s | est | **Live measurement only at constancy:** actual value within `STEADY_TOL_KMH` = 1 km/h of the setpoint, ramp arrived, and that for `STEADY_HOLD_MS` = 2000 ms; then the **net** acceleration over the averaging window (slope of the regression line, as for a measurement point) must stay below this. Until 2026-11-24 the instantaneous dv/dt was gated and every excursion cleared the window: the speed computed from the controller jitters by ±0.1 km/h between two polls at 30 km/h, so the gate tripped all the time and the warm-up never showed power or Crr. While accelerating J·dω/dt sits in the torque, while settling it oscillates. |
| `LIVE_WINDOW_MS` | 5000 | ms | est | moving average of the live measurement, up to 400 cell values; only values from the last 5 s count. |
| `ARM_WINDOW_MS` | 20000 | ms | est | Load arm on its stop (calc/armcheck.h, 2026-11-29): window in which the raw cell torque is compared with kt·I_motor at steady speed. 20 s windows separated the stop clearly in run 2026-11-29-1615. |
| `ARM_MIN_A` | 2.0 | A | est | Below this motor current the ratio is not judged: cogging and no-load points scatter (points.csv 2026-11-28/29, ratio 0.06–1.1 below 2 A). |
| `ARM_RATIO_MIN` | 0.90 | – | est | Lower limit of M_cell / (kt·I). Run 2026-11-29-1615: 0.81 with the arm on its stop, 0.96–0.98 after it was freed; all runs 2026-11-28/29 with I > 2 A 0.98–1.12, each within ±3 %. To be checked over further runs. |
| `ARM_RATIO_MAX` | 1.25 | – | est | Upper guard; highest good run 1.12 (2026-11-29-1157). Nothing seen above yet. |
| `ARM_BAD_WINDOWS` | 2 | – | est | Windows in a row outside the band before warning W25 (40 s). |
| `STOPTEST_MIN_A` | 4.0 | A | est | End-stop test in every spin-up, manual too (2026-12-03, calc/armcheck.h `StopTest`): judged above this motor current; a spin-up runs at about 6 A |
| `STOPTEST_BLOCK_MS` | 3000 | ms | est | End-stop test: block over which cell torque and kt·I_motor are compared |
| `STOPTEST_RATIO_MIN` | 0.95 | – | est | End-stop test: `STOPTEST_BAD_N` blocks in a row below this are a FAULT. Replayed over the raw logs (`data/sd/vmrr/*/raw_*.csv`), 201 spin-ups between 0 and 100 km/h: lowest block of the good ones 0.96; run 2026-11-29-1615 (arm on its stop) found in all three spin-ups from standstill, 0.92 ... 0.52 |
| `STOPTEST_BAD_N` | 2 | – | est | End-stop test: blocks in a row; with fewer blocks in all the spin-up is not judged |
| `STOPTEST_START_KMH` | 3.0 | km/h | est | End-stop test: a spin-up is driving this far below the target |
| `STOPTEST_END_KMH` | 1.0 | km/h | est | End-stop test: ends this far below the target, as replayed |
| `STOPTEST_MIN_KMH` | 2.0 | km/h | est | End-stop test: not judged below it. Run 2026-11-28-1319 stood under current at 0.8 (false alarm in the replay without it) |
| `LIVE_MIN_MS` | 1500 | ms | est | the window must span at least this before a live value appears. A fixed count would be chance: with a browser polling, the main loop sees only 20 to 40 of the 80 cell values per second. |
| `WHEEL_J_FACTOR` | 0.85 | – | est | **Estimate** J_wheel = 0.85 · m · r_wheel², [08-stand](08-stand.md) §6: rim, tire and tube almost all sit at the same radius; ±10 %. Mass via `y<kg>`, r_wheel from the measured circumference. An error on J goes 1:1 into the wheel-loss model (A₁ and B₁ both), which is up to 35 % of the racing-tire signal at 60 km/h. Enter **measured J** (bifilar pendulum, [09-measurement-theory](09-measurement-theory.md) §9.2) via `Y<kgm2>` or *Setup → J_wheel measured*; it takes precedence, and the uncertainty drops from `UNC_WHEEL_EST_REL` to `UNC_WHEEL_REL`. |
| `SPINDOWN_MIN_REVS` | 30 | – | est | fewer wheel revolutions in the spin-down are no fit. |
| `SPINDOWN_MIN_FIT_N` | 4 | – | spec | Points of the spin-down fit at least: three unknowns plus one. |
| `SPINDOWN_MIN_DT_S` | 0.001 | s | est | A shorter wheel interval is not a fit point (glitch). |
| `WHEEL_MASS_DEFAULT_KG` | 1.5 | kg | spec | Default of the wheel mass with tire; weigh at the stand and enter under *Setup*. |
| `WHEEL_J_MIN_KGM2` | 0.01 | kg·m² | est | Plausible measured J_wheel, lower end: settings, bifilar pendulum (`calc/bifilar.h`), console `Y`, Setup form. |
| `WHEEL_J_MAX_KGM2` | 2 | kg·m² | est | Upper end of the same range. |
| `BIFILAR_T_MIN_S` | 0.5 | s | est | Setup form: a bifilar period below this is flagged as unusual (check time and n). |
| `BIFILAR_T_MAX_S` | 10 | s | est | … and above this. |
| `BIFILAR_N_DEFAULT` | 20 | – | est | Oscillations suggested in the Setup form. |
| `WHEEL_MODEL_STALE_REL` | 0.005 | – | est | A stored wheel model is dropped when J (or, without a measured J, the mass) changes by more than this; the UI recomputes J on every save and the flash keeps 5 decimals (`calc/wheelmodel.h`). |
| `WIZ_KMH` | 40 | km/h | spec | Wizard spin-down + baseline: speed at which the wheel is lifted off — high enough for a long spin-down, still liftable by hand. |
| `WIZ_STEADY_MS` | 3000 | ms | est | steady at `WIZ_KMH` for this long before lifting is allowed; the wheel-circumference window (10 wheel revolutions) fills in that time |
| `WIZ_LIFT_CONFIRM_MS` | 500 | ms | est | wheel/drum ratio below `WIZ_SLIP_RATIO` for this long = lifted; shorter than a bounce of the eccentric lever, longer than one wheel revolution |
| `WIZ_SLIP_RATIO` | 0.90 | – | est | if the ratio of wheel to drum speed falls below 90 % of the value with the wheel resting, it counts as lifted off. |
| `SPEEDCTL_DUTY_UP_PER_S` | 0.30 | 1/s | spec | Maximum change of the duty cycle **upward**. |
| `SPEEDCTL_DUTY_DOWN_PER_S` | 0.06 | 1/s | spec | …and **downward**, a fifth of that. **The asymmetry is the core:** stepping down is a brake command. A duty cycle below what the current speed needs makes the controller regenerate — on the power supply that ends in overvoltage ([07-safety](07-safety.md) §3.3). **Since 2026-11-28 only below the no-load duty of the actual speed;** above it the duty falls at `SPEEDCTL_DUTY_UP_PER_S` (no regeneration there: the motor still drives). The slow way down held the accelerating share and the drum overshot. |
| `SPEEDCTL_START_DUTY` | 0.16 | – | meas | Starting window: while the drum is stationary the duty cycle may go up to here, independent of the ramp. Breakaway under 494 N at 0.139 / 8.3 A (2026-11-23); without the window it stood under current for 10 s. Since 2026-12-02 opened by the target, not the ramp: `SPEEDCTL_LEAD_KMH` kept the ramp below `STANDSTILL_KMH` and the window shut since 2026-11-28. |
| `START_TIMEOUT_MS` | 10000 | ms | est | **Safety limit** (2026-12-02): driven and still below `STANDSTILL_KMH` after this: FAULT "drum not turning". The start window is reached after about 5 s (calculated). |
| `STALL_DROPOUT_MS` | **derived** → 11000 | ms | spec | `START_TIMEOUT_MS + 2 · FAULT_SETTLE_MS`: backstop, still driven and standing this long, the speed control lets go by itself. The FAULT comes first; since 2026-12-06 also in manual driving ([07-safety](07-safety.md) §4). Named 2026-12-06, value unchanged. |
| `SPEEDCTL_CLAMP_FACTOR` | 1.08 | – | spec | Clamp against runaway of the duty cycle, as a multiple of the idle-loss curve of the **setpoint**; since 2026-12-07 at least the feed-forward plus `SPEEDCTL_CLAMP_OFFSET` (the measured load is no runaway; a heavy wheel had no reserve left to accelerate). |
| `SPEEDCTL_CLAMP_OFFSET` | **0.08** | – | meas | **0.08 since 2026-11-23:** with 494 N wheel load the clamp at setpoint 15 stood at 0.139, the drum stayed at 11.9 km/h — the voltage drop under load was missing. Overshoot at 60 km/h not yet checked with this. Load allowance of the same clamp. Without this clamp the trim integrates up to the stop as long as the current limit determines the acceleration — and the drum shoots past the setpoint as soon as the current is freed. Happened exactly like that on 2026-11-17: duty cycle 0.95 at an actual 0.26. |
| `SPEEDCTL_PERIOD_MS` | 20 | ms | spec | Period of the control loop. Faster gains nothing — the speed arrives with `VESC_POLL_MS` = 200 ms. |
| `CMD_MAX_AGE_MS` | 2000 | ms | spec | **Safety limit.** Maximum age of a command from the web UI. Every command carries the timestamp the web UI last saw; anything older is rejected with **409**. **STOP and coast are exempt** — a late STOP is harmless, a discarded one is not. Reason: on 2026-11-18, during page load, an old `v20` arrived again as a browser retry and set the drive in motion ([07-safety](07-safety.md) §6). |
| `BREAKAWAY_RATE_PER_S` | 0.01 | 1/s | spec | Rise of the duty cycle in the breakaway measurement. Slow enough that the moment of breakaway is readable. |
| `BREAKAWAY_DUTY_MAX` | 0.15 | – | spec | Upper limit of the measurement. If it has not broken away by then, the measurement is aborted and **no** value is reported — rather than inventing one. |
| `BREAKAWAY_DETECT_KMH` | 0.5 | km/h | spec | From here the drum counts as moving, the measurement ends immediately. |
| `DIRDETECT_MIN_N` | 1.0 | N | est | Direction detection (Setup → Drive direction, since 2026-11-26): change at the load cell during the slow start that counts as a clear sign; positive keeps the sign, negative reverses it, smaller leaves it unchanged. Far above the tare noise (about 0.0003 N), well below the 5.6 N at the cell that the measured idle constant 0.472 Nm means. |
| `SPEEDCTL_LEARN_MIN_KMH` | 2.0 | km/h | spec | From this speed the learning of the direction of rotation counts as unambiguous. Below it the sign could come from noise. |
| `SPEEDCTL_LEARN_TIMEOUT_MS` | 20000 | ms | spec | If nothing turns within this time, learning aborts instead of silently waiting. |
| `MOTOR_TEMP_OPEN_C` | **−20** | °C | **meas** | Below this the motor sensor is **open**, not cold. Measured 2026-11-17: open terminal −75.5 °C, connected 19.4 °C ([06-open-questions](06-open-questions.md) A5). On 2026-11-18 an unplugged sensor lead showed −82 °C. Because TMP and the three Hall wires are in the **same** connector, the open sensor is at the same time the usable indicator for the Hall sensors — the controller does not deliver the raw Hall states. |
| `SPEED_STEP_KMH` | 5 | km/h | spec | Step size of the control buttons. The grid runs from `V_MIN_KMH` to 100; steps above `V_MAX_KMH` are shown **locked** in the web UI, because the release per [07-safety](07-safety.md) §5 is missing. |

> **Three of these values are not there by taste.** Presetting the duty cycle
> from the measured speed, asymmetric rate of change and the clamp are each
> the answer to a fault that happened on 2026-11-17 on the running build.
> The rationales are given in full in `firmware/src/speedctl.h`.

## 9 Tire pressure sensor SKS AirSpy (BLE)

Protocol from the sister project `~/git/airspy`, there `docs/20-protocol.md`, measured against the
sensor (CONFIRMED, 2026-10-13). At the stand **exactly one** sensor hangs on the valve;
the first `AIRSPY-*` found is connected (`firmware/src/tirepressure.cpp`, separate
task on core 0, because the NimBLE calls block and the main loop has to serve the
controller every 150 ms).

| Constant | Value | Origin | Note |
|---|---|---|---|
| `AIRSPY_NAME_PREFIX` | `AIRSPY` | meas | Local name `AIRSPY-<Seriennummer>`; is in the scan response, so scan **actively**. No pressure data in the advertisement. |
| `AIRSPY_SVC_UUID16` | 0xFFF0 | meas | Service of the data stream. |
| `AIRSPY_CHR_UUID16` | 0xFFF4 | meas | Characteristic, notify; streams unsolicited at 2 Hz, no handshake, no pairing. |
| `AIRSPY_TAG_PRESSURE` | 0x2E | meas | Byte 14 of the first 15-byte notification; before it float32 (little endian, offset 8) in **kPa**. |
| `AIRSPY_TAG_TEMP` | 0x22 | meas | Second notification, byte 6; float32 at offset 0 in °C. |
| `AIRSPY_TAG_BATTERY` | 0x1E | meas | Second notification, byte 13; float32 at offset 7 in %. |
| `AIRSPY_AVG_N` | 1 | spec | 1 = the current value, no averaging (decision 2026-11-24: the pressure hardly varies, a fresh value is worth more than a smoothed one). Larger values give a moving average over that many samples; individual values scatter by 4.7 kPa (quantisation 16.7 hPa). |
| `RUN_CHECK_REFRESH_MS` | 1000 | spec | The system check page of the guided run is rebuilt this often (live, no Again; 2026-11-29). |
| `RUN_CHECK_STORAGE_MS` | 10000 | est | The system check's write test of the SD (a new file in /vmrr, written and removed) runs at most this often; a failed test is red and blocks the run (builder 2026-12-21, after a card that mounted but took no new files). |
| `RUN_CHECK_ALIVE_MS` | 60000 | est | System check of the guided run: an AirSpy value younger than this is green. Until 2026-11-30 also drum and wheel Hall had to report within this (builder 2026-11-29, dropped 2026-11-30). |
| `RUN_CHECK_AIRSPY_MS` | 300000 | est | System check (builder 2026-11-29): AirSpy value younger than `RUN_CHECK_ALIVE_MS` green, up to this age orange, older or none red: turn the wheel and wait for fresh values. |
| `AIRSPY_STALE_MS` | 10000 | est | Older counts as "stale": the sensor sleeps about 10 min after the last movement and then sends nothing. Turn the wheel once before the run. |
| `AIRSPY_CONN_ITVL_MIN` | 320 | spec | Connection interval, lower limit, in 1.25-ms units (400 ms). With the NimBLE defaults (30 to 50 ms) the coin cell in the sister project was empty in a day. A request to the sensor, not a mandate. |
| `AIRSPY_CONN_ITVL_MAX` | 400 | spec | … upper limit (500 ms). |
| `AIRSPY_MUTE_MS` | 6 · `AIRSPY_STALE_MS` = 60000 | est | Connected but silent this long: disconnect and scan again (the sensor sleeps, the link is dead). |
| `AIRSPY_SEEN_MS` | 3000 | est | Connect only if the sensor was heard this recently; then it answers at once. |
| `AIRSPY_RETRY_MS` | 2000 | est | Pause after a failed connection attempt. |
| `AIRSPY_RESET_AFTER_FAILS` | 3 | est | Failed connection attempts in a row before a clean BLE restart (host and controller down and up, new client). A lost connection, a silent sensor and a stale client restart at once (Rescan did until 2026-12-23; the Scan in Setup restarts only after a stale client). Since 2026-11-30: after a tire change the AirSpy never came back. |
| `AIRSPY_POLL_MS` | 500 | est | Period of the BLE task while connected. |
| `AIRSPY_TASK_MS` | 200 | est | Period of the BLE task while searching. |
| `AIRSPY_STACK` | 6144 | est | BLE task stack, bytes. |
| `AIRSPY_KPA_MIN` | −50 | est | Plausible pressure in the sensor's unit (kPa, gauge); outside it the value is dropped. |
| `AIRSPY_KPA_MAX` | 1500 | est | Upper end. |
| `AIRSPY_SCAN_ITVL_MS` | 400 | est | Active scan interval, ms. 100 until 2026-12-10: the WLAN lost the web page while scanning (30 % of the radio). |
| `AIRSPY_SCAN_WIN_MS` | 50 | est | Active scan window, ms (12.5 % of the radio with the interval). |
| `AIRSPY_CONN_LATENCY` | 4 | est | Connection events the sensor may skip. |
| `AIRSPY_CONN_SUP_10MS` | 600 | est | Supervision timeout in 10-ms units (6 s). |
| `AIRSPY_TX_POWER_DBM` | 3 | est | BLE transmit power, dBm. |
| `AIRSPY_BATT_LOW_PCT` | 25 | est | Web UI: sensor battery below this %: "replace soon". |
| `AIRSPY_LIST_MS` | 30000 | est | Several sensors (builder 2026-11-29): an AirSpy counts as in range while heard within this. With more than one in range and none chosen nothing is connected, the UI warns ("Several AirSpy: choose one", red system-check row) and lists them; the choice (`Q<name>`) is stored in the NVS and survives a settings reset. Scanning continues while connected. |
| `AIRSPY_LIST_MAX` | 6 | spec | Room in that list. |
| `AIRSPY_PROBE_LISTEN_MS` | 5000 | est | Scan in Setup › AirSpy (builder 2026-12-23): listening first; an awake sensor advertises about once a second. |
| `AIRSPY_PROBE_MS` | 4000 | est | Then each sensor heard is connected in turn for at most this long, until pressure and battery came (neither is in the advertisement; the stream sends 2 Hz, alternating). The stand holds one BLE connection, so the chosen sensor is dropped meanwhile and connects again afterwards. Refused during a run. |
| `AIRSPY_BOOK_MAX` | 16 | spec | AirSpy book `/vmrr/airspy.csv` (SD, mirrored in the flash): every sensor ever heard (builder 2026-12-23: once seen it stays listed) with when it was last heard, battery and pressure last read. Full: a deleted entry gives way first, then the one unseen longest. |
| `AIRSPY_BOOK_SAVE_MS` | 600000 | est | A sensor that stays in range (or a lasting connection) is written to the book again this often; a new sensor, new readings, connect and disconnect are written at once (the flash at standstill). |
| `AIRSPY_BOOK_SETUP_MS` | 5000 | est | The AirSpy book (sensors heard, file writes) is kept only this long after an open Setup page reported in (`a … A` on the websocket), never during a run (builder 2026-12-23: its SD write held the main loop up to 365 ms in a run). |
| `AIRSPY_BOOK_RETRY_MS` | 60000 | est | A failed write of the AirSpy book (SD or flash) stays due and is tried again after this; logged once per streak (2026-12-23: a flash write failed and the change waited for the next one). |
| `AIRSPY_BOOK_VALUES_MS` | 3600000 | est | Setup › AirSpy (builder 2026-12-23): battery and pressure of a sensor not heard this long show "?" (the row is grey once out of range, `AIRSPY_LIST_MS`). |
| `AIRSPY_NAME_LEN` | 23 | spec | Longest sensor name kept ("AIRSPY-<serial>"). |

### 9.1 IMU pendulum (XIAO nRF52840 Sense, 2026-12-02)

A Seeed XIAO nRF52840 Sense on the hub of the wheel hanging on the bifilar pendulum streams its raw
gyro and accelerometer samples over BLE; the stand finds the swings, records the raw stream on the SD,
fits the period over the amplitude and extrapolates to zero amplitude ([09-measurement-theory](09-measurement-theory.md) §9.2). Sketch in
`pendulum/xiao/`, stand side `src/pendulum.cpp`, maths `src/calc/pendulum.h`.

| Constant | Value | Origin | Determination |
|---|---|---|---|
| `PEND_NAME` | bifilar | spec | Advertised name of the XIAO; the stand connects by it (builder 2026-12-07; VMRR-PEND before). |
| `PEND_SVC_UUID` | 6b1e0001-… | spec | Own 128-bit service (random); there is no standard BLE profile for an IMU. Battery level goes through the standard Battery Service 0x180F as well. |
| `PEND_RAW_UUID` | 6b1e0002-… | spec | Notify: raw samples, `PEND_PKT_SAMPLES` per packet. |
| `PEND_STAT_UUID` | 6b1e0003-… | spec | Notify/read: battery voltage, level, charging, packets sent; `PEND_STAT_BYTES`. |
| `PEND_STAT_BYTES` | 8 | spec | Status: battery mV (uint16), level % (uint8), flags (uint8), packets sent (uint32). |
| `PEND_FLAG_CHARGING`, `PEND_FLAG_REST`, `PEND_FLAG_IMU_OK` | bits 0, 1, 2 | spec | Status flags: charging, at rest, IMU answers. |
| `PEND_IMU_ADDR` | 0x6A | DS | LSM6DS3TR-C I2C address on the XIAO Sense. |
| `PEND_ODR_HZ` | 104 | spec | Gyro and accelerometer output rate set in the sketch; each sample is time-stamped with the XIAO's clock, not counted at this rate (the IMU's own clock is only good to a few %). About 40 samples per swing of 0.4 s or more, plenty for interpolated zero crossings. |
| `PEND_PKT_HDR` | 8 | spec | Raw packet header: micros of the first sample (uint32), sequence (uint16), sample count, reserved. |
| `PEND_SAMPLE_BYTES` | 14 | spec | Per sample: micros since the previous one (uint16), gx gy gz ax ay az (int16, raw counts). |
| `PEND_PKT_SAMPLES` | 16 | spec | Samples per packet: 8 + 16·14 = 232 bytes, within the 244 of an MTU of 247. |
| `PEND_PKT_MAX_AGE_MS` | 300 | est | A packet goes out at the latest this long after its first sample. |
| `PEND_GYRO_MDPS_LSB` | 8.75 | DS | LSM6DS3TR-C gyro sensitivity at ±250 dps (the swing peaks below 100 dps). |
| `PEND_ACC_MG_LSB` | 0.061 | DS | Accelerometer sensitivity at ±2 g; only the direction of gravity is used. |
| `PEND_HYST_RAD_S` | 0.035 | est | A zero crossing of the rate counts once it is this far past zero (about 2 °/s). |
| `PEND_STILL_RAD_S` | 0.02 | est | Rate within ± this of its mean for `PEND_STILL_MS`: at rest, the mean is the gyro offset (the offset itself can be several °/s). |
| `PEND_STILL_MS` | 2000 | est | See above. |
| `PEND_GAP_S` | 10 | est | No crossing this long: the swing is over; the next one starts afresh. |
| `PEND_VBAT_DIV` | 1510/510 | DS | Battery divider 1 MΩ / 510 kΩ on the XIAO (Seeed schematic; measured as 999 k / 508 k in the Seeed forum). |
| `PEND_ADC_FS_V` | 3.6 | DS | nRF52840 SAADC full scale with the internal 0.6 V reference and gain 1/6. |
| `PEND_BAT_FULL_V` | 4.2 | DS | End-of-charge voltage of the single Li-ion/LiPo cell (BQ25101). |
| `PEND_BAT_EMPTY_V` | 3.3 | est | Counted as 0 %; the level is linear in between, a rough figure. |
| `PEND_BAT_LOW_V` | 3.5 | est | Below this the UI asks for charging. |
| `PEND_STATUS_MS` | 1000 | est | Status notification period. |
| `PEND_SLEEP_MS` | 120000 | est | (2 min; 10 min until the builder found it too long, 2026-12-07.) Not connected and not moved this long, the XIAO switches off (System OFF, about 0.03 mA with the IMU watching [est]); motion wakes it through the IMU's wake-up interrupt on INT1 (since 2026-12-07; the reset button before). |
| `PEND_WAKE_MG` | 62.5 | est | Wake-up threshold on the slope of the acceleration, in steps of 31.25 mg (±2 g / 64); picking the wheel up or pushing the pendulum is far above it. |
| `PEND_ADV_SLOW_MS` | 1000 | est | Advertising interval after the fast phase; the stand connects within about this. |
| `PEND_ADV_FAST_S` | 30 | est | Fast advertising (20 ms) this long after start and after each disconnect. |
| `PEND_IDLE_TICK_MS` | 100 | est | Loop period while not connected; the CPU sleeps in between and the IMU idles at 12.5 Hz, accelerometer only. |
| `PEND_LED_PERIOD_MS` | 1000 | est | Not connected: one flash this often, blue, red when the battery is below `PEND_BAT_LOW_V`, until it switches off; dark = asleep (builder 2026-12-07). Waking up: one green flash. Connected: blue steady, plus the red flash when low. IMU failed: red steady. Charging shows on the XIAO's own charge LED. |
| `PEND_LED_FLASH_MS` | 30 | est | Length of a flash. |
| `PEND_SKIP_CYCLES` | 1 | est | First swings after the release are dropped (sideways wobble). |
| `PEND_FIT_PP_MIN_DEG` | 2 | est | Narrower swings (end to end) are noise. |
| `PEND_FIT_PP_MAX_DEG` | 60 | est | Wider ones are left out: T over amplitude² is no longer a line (+1.6 % in T at 60°, computed 2026-12-02 for 22 cm / 59 cm). |
| `PEND_FIT_MIN_N` | 5 | est | Fewer usable swings: no result. |
| `PEND_EXTRAP_PP_RATIO` | 2 | est | Widest / narrowest swing at least this: extrapolation to zero amplitude; otherwise the mean period, marked. |
| `PEND_MAX_CYCLES` | 300 | spec | Swings kept on the stand. |
| `PEND_RING` | 1024 | spec | Samples between the BLE task and the main loop, about 10 s; power of two. |
| `PEND_WAVE_N` | 300 | spec | Points of the live curve in the UI. |
| `PEND_WAVE_DECIM` | 4 | spec | Every 4th sample goes into the live curve: 300 points = 11.5 s. |
| `PEND_REQ_TIMEOUT_MS` | 30000 | est | The UI has not asked for the pendulum this long: pendulum mode off, the AirSpy gets the BLE back. |
| `PEND_LEN_MIN_M` | 0.1 | est | Shortest thread length accepted, m (step 1 pendulum, 2026-12-15; the stand keeps the last length). |
| `PEND_LEN_MAX_M` | 5.0 | est | Longest thread length accepted, m. |
| `PEND_SPAN_MIN_M` | 0.02 | est | Smallest thread spacing accepted, m. |
| `PEND_SPAN_MAX_M` | 1.0 | est | Largest thread spacing accepted, m. |
| `PEND_SWAY_MAX` | 0.5 | est | A swing is clean when the rms rate about horizontal axes stays below this fraction of the rms rate about the vertical (no sway); gyro offsets removed per swing. |
| `PEND_T_STEP_REL` | 0.01 | est | A clean swing's period is within this of the swing before. |
| `PEND_PP_GROW_REL` | 0.02 | est | A swing this much wider than the one before was pushed by hand (a free one only loses): left out. |
| `PEND_BAD_RESTART` | 3 | est | Unclean swings in a row while measuring: the measurement starts over; single ones are only left out (builder 2026-12-15). |
| `PEND_OK_START` | 2 | est | Clean swings in a row before the measurement starts. |
| `PEND_DONE_REL_U` | 0.001 | est | Measurement done once the standard error of T0 is this fraction of T0 (J: twice that); kept short for damped, short threads (builder 2026-12-15). |
| `PEND_ACCEPT_REL_U` | 0.003 | est | Swing died out or PEND_MEAS_MAX_CYCLES reached first: still a result up to this. |
| `PEND_NOEXTRAP_PP_DEG` | 10 | calc | Without extrapolation to zero amplitude only swings up to this (end to end) count: the period is then at most about 0.04 % long (+0.17 % at 20°, grows with the square). |
| `PEND_MEAS_MAX_CYCLES` | 200 | est | The measurement ends after this many swings, result or not. |
| `ARM_RING` | 256 | spec | Arm pendulum (2026-12-16, [09-measurement-theory](09-measurement-theory.md) §9.2a): wheel Hall edges between the ISR and the main loop; power of two. |
| `ARM_GLITCH_US` | 500 | est | A Hall level held shorter than this is a spike (lift actuator: a few µs); both edges are dropped. A real pass lasts tens of ms. |
| `ARM_AMP_MIN_REL` | 1.2 | est | Swings narrower than this many Hall half-zones are not used, the swing has died out (1.5 until 2026-12-23: a tubeless wheel with sealant lost 17 % per swing and gave only 5 usable swings). |
| `ARM_ACCEPT_REL_U` | 0.005 | est | Arm pendulum: the swing died out first, still a result up to this standard error / T0 (bifilar keeps `PEND_ACCEPT_REL_U` 0.003). J then about ±1 % (builder 2026-12-23: faster J). |
| `SEALANT_DENSITY_KG_M3` | 1050 | est | Tubeless sealant, for its share of J_wheel (entered in ml when the arm pendulum's J is used): a ring at the tread's inside, r = BSD/2 + ETRTO width − `SEALANT_CASING_M`. The pendulum does not see it (it lies as a puddle and only damps), in a run it turns with the tire (builder 2026-12-23). |
| `SEALANT_CASING_M` | 0.003 | est | Tread and casing thickness for the sealant ring's radius. |
| `SEALANT_U_REL` | 0.5 | est | Half of the sealant's J goes into J's uncertainty (amount guessed, spread unknown). |
| `ARM_EXTRAP_RATIO` | 1.5 | est | Widest / narrowest swing at least this: T extrapolated to zero amplitude. Without it no result (the amplitude is only known relative to the Hall zone). |
| `ARM_T_MIN_S` | 0.5 | est | Shortest plausible period of the arm, s. |
| `ARM_T_MAX_S` | 10 | est | Longest plausible period of the arm, s. |
| `ARM_SCALE_G_MIN` | 10 | est | Smallest scale reading under the horizontal arm accepted, g. |
| `ARM_SCALE_G_MAX` | 20000 | est | Largest scale reading accepted, g. |
| `ARM_SCALE_R_MIN_M` | 0.01 | est | Smallest distance of the scale point from the axis accepted, m. |
| `ARM_SCALE_R_MAX_M` | 1.0 | est | Largest distance accepted, m. |
| `AIRSPY_CONNECT_TIMEOUT_MS` | 5000 | est | Connection attempt only if the sensor was heard in the last 3 s — then it answers in under a second. |

**[INFERRED]** The pressure is gauge pressure (0.2 to 0.8 bar on a tube that was let bleed),
the absolute offset is open in the sister project (§3.4 there). That is why
`UNC_P_REL` stays in the budget and the gauge on the pump head remains the reference when
setting the pressure. The temperature is that of the sensor in the rim bed, i.e. the air in the tire.

## 8.1 Status LED

The RGB LED of the DevKit is an addressable **WS2812**, not a simple output; it is
driven via `neopixelWrite()`, which internally uses RMT.

| Constant | Value | Unit | Origin | Note |
|---|---|---|---|---|
| `PIN_BLEED_SERVO` | 14 | – | spec | Servo of the valve bleeder, reserved 2026-12-03, not wired yet |
| `PIN_LIFT_UP`, `PIN_LIFT_DOWN` | 42, 41 | – | spec | Relays of the wheel lift ([04-hardware](04-hardware.md) §17), 2026-12-08; swapped 2026-12-13 (the direction run with "Reverse" ticked is the normal one; the checkbox is gone) |
| `LIFT_RELAY_ACTIVE_LOW` | false | – | spec | Relay board RUNCCI-YUN 2-channel 5 V with optocoupler, trigger by jumper: **jumper on H** (a 3.3 V output cannot switch a low-trigger input fed from 5 V off for sure; low = released through reset). [04-hardware](04-hardware.md) §17. |
| `PIN_STATUS_LED` | 48 | – | **meas** | Confirmed on the installed board (2026-11-15). On DevKitC-1 v1.1 the LED would sit at GPIO 38 — this board has it at 48, as the Arduino core for the S3 also assumes (`RGB_BUILTIN`). |
| `STATUS_LED_DIV` | 6 | – | spec | Brightness divider. At full drive the LED is blinding on the desk. |
| `STATUS_BLINK_MS` | 600 | ms | spec | Half period of the blue blink while the stand looks for the home WLAN. Since 2026-11-30 the LED shows the network only: green browser connected, red network fault (home WLAN without internet, fallback access point, AP failed), blue blinking looking, blue steady WLAN up. Until 2026-11-30 1200 ms, waiting blink by network and red for raw data. |
| `STATUS_RGB_LINK`, `STATUS_RGB_FAULT`, `STATUS_RGB_WLAN` | 0/190/0, 220/0/0, 0/0/220 | – | spec | Green browser connected, red network fault, blue WLAN. Full-scale R/G/B, divided by `STATUS_LED_DIV`. |

Driving both pins one after the other does **not** work: `neopixelWrite()` initialises RMT
once for the pin of the first call and does not switch afterwards. Hence one
pin, and when in doubt switch over instead of trying both.

## 10 Storage and raw data

As of 2026-11-27. Firmware `storage.cpp`, `rawlog.cpp`; reasoning in
[10-firmware](10-firmware.md) §11, wiring in [04-hardware](04-hardware.md) §15.

| Constant | Value | Unit | Origin | Note |
|---|---|---|---|---|
| `SD_SPI_KHZ` | 10000 | kHz | spec | SPI clock of the microSD. Flying wires to the adapter; 20 MHz (IDF default) is not attempted. Halve on read errors. Set explicitly after the card init: the driver alone fell back to 400 kHz below 20 MHz (until 2026-11-26, about 45 kB/s; at 10 MHz about 1 MB/s read). |
| `STORAGE_CHECK_MS` | 2000 | ms | spec | Poll for card inserted/removed (no card-detect contact). |
| `STORAGE_STATS_MS` | 10000 | ms | spec | Recompute the usage. LittleFS walks all blocks for it, so only at standstill (§11 of 10-firmware). |
| `STORAGE_STACK` | 8192 | B | est | Storage task stack. |
| `STORAGE_PERIOD_MS` | 20 | ms | est | Cycle of the storage task. |
| `SD_FMT_PRINT_MS` | 2000 | ms | est | Formatting progress on the console this often. |
| `EVLOG_RING_BYTES` | 8192 | B | est | RAM ring of the event log (evlog.h) until it is on the SD; about 100 lines without a card. |
| `EVLOG_LINE_BYTES` | 200 | B | est | Longest event text. |
| `EVLOG_CHUNK_BYTES` | 512 | B | est | Copied out of the ring per SD write. |
| `EVLOG_FLUSH_MS` | 2000 | ms | est | Event log appended to `/vmrr/events.log` this often; at most this much lost on a power failure. |
| `EVLOG_HEAP_LOW_B` | 16384 | B | est | Event log: when the internal heap's minimum falls below this, a line says what was busy (upload, Bluetooth, link) (2026-12-23: minima of 6–9 kB in the alive lines, cause unknown). |
| `EVLOG_HEAP_STEP_B` | 2048 | B | est | ... and again each time the minimum falls this much further. |
| `EVLOG_HEARTBEAT_MS` | 600000 | ms | est | "alive" line with heap, link and RSSI; dates a crash or power loss to within this. |
| `EVLOG_MAX_BYTES` | 4 MiB | B | est | Above this `events.log` becomes `events-old.log`. |
| `SD_ALLOC_UNIT_BYTES` | 16384 | B | est | FAT cluster when mounting with format and when formatting. |
| `SD_MKFS_WORK_BYTES` | 32768 | B | est | Work buffer of FatFs `f_mkfs` (DMA-capable RAM); the FAT is written in pieces of this size (4 kB until 2026-11-26). |
| `SD_FMT_EXTRA_SECTORS` | 64 | sectors | est | Formatting progress only: reserved area and boot sectors expected besides the one FAT and the root cluster. |
| `SD_SPI_MAX_TRANSFER` | 4096 | B | est | Largest SPI DMA transfer to the SD. |
| `SD_MAX_FILES` | 4 | – | est | Files open at once on the SD. |
| `FLASH_MAX_FILES` | 6 | – | est | The same on the flash (LittleFS). |
| `RAWLOG_BUF_BYTES` | 1048576 | B | spec | Ring in PSRAM (1 of 8 MB) between main loop and storage task. At the estimated 2.5–3.5 kB/s of the CSV stream (since 2026-11-27, [10-firmware](10-firmware.md) §11.3): roughly 5 min. Only bridges pauses of the SD card; raw data goes to the SD only since 2026-11-26. |
| `RAWLOG_BUF_NOPSRAM_BYTES` | 32768 | B | est | Ring buffer without PSRAM: small in internal RAM, only enough for the SD. |
| `RAWLOG_PEND_WARN_KB` | 64 | kB | est | Web UI: more than this pending in the ring buffer is shown with the recording. |
| `RAWLOG_CHUNK_BYTES` | 4096 | B | spec | Write unit: eight SD sectors. |
| `RAWLOG_SYNC_MS` | 1000 | ms | spec | Interval of the `S` (sync) line, wall clock against `t_us`; the `C` (control) line is repeated with it. |
| `RAWLOG_FLUSH_MS` | 2000 | ms | spec | File is committed this often; at most this much is lost on power failure. |
| `RAWLOG_STOP_PCT` | 95 | % | spec | Recording stops at this usage of the medium. |
| `RAWLOG_EDGE_RING` | 256 | edges | spec | Ring between the Hall ISRs and the main loop. Power of two. At the highest edge rate (motor Hall plus drum marks, well below 1000/s) it bridges more than 0.2 s of main-loop stall. |
| `RAWLOG_EDGE_BATCH` | 32 | edges | est | Edges fetched from `RAWLOG_EDGE_RING` per call (stack buffer of the main loop); repeated until the ring is empty. |
| `RAWLOG_FLASH_IDLE_MS` | 3000 | ms | spec | Flash usage is computed and the flash formatted only after no sensor edge for this long and drive off. A flash erase or write locks cache and all non-IRAM interrupts on both cores; raw data therefore never goes to the flash. |

