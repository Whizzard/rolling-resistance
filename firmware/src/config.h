#pragma once
//
// All physical constants of the test stand — and only here.
// Mirrors docs/03-parameters.md. Always change both files.
//
// The origin of every value is given in the comment:
//   [meas]  measured        [calc] calculated
//   [DS]    datasheet       [est]  estimated
//   [spec]  specified (design decision)
//   [TBD]   still to be determined — method in docs/03-parameters.md
//

// Arduino-free since 2026-11-30: the host tests, tools/report_pdf and the calc/ cores include it
// too, so no limit or physical constant needs a copy anywhere (CLAUDE.md, DRY).
#include <cstddef>
#include <cstdint>

// ---------------------------------------------------------------- Physics and units
constexpr float PI_F        = 3.14159265358979f;   // [spec] π as float (Arduino's PI is not available here)
constexpr float GRAVITY_MS2 = 9.80665f;            // [spec] standard gravity (CGPM 1901), m/s²
constexpr float ATM_BAR     = 1.01325f;            // [spec] standard atmosphere (ISO 2533); absolute = gauge + this. Tire pressures are gauge bar like the AirSpy's
constexpr float KMH_TO_MS = 1.0f / 3.6f;
constexpr float MS_TO_KMH = 3.6f;
constexpr uint32_t MS_PER_MIN = 60000;             // unit conversion, ms per minute

// ---------------------------------------------------------------- Geometry

// [meas 2026-12-07] Drum 2.0 (plywood): 2.934 m, Ø 933.9 mm, as the builder set it on the stand
// (settings, read 2026-12-07). Drum 1.x (aluminium): 2.842 m with the tape measure 2026-11-23.
// 1 mm error = 0.034 %; all torques derived from r shift with this value. The stand's setting
// takes precedence; this default sets MAX_DRUM_RPM and STANDSTILL_RPS.
// Re-measure after every change to the surface (docs/03-parameters.md).
constexpr float DRUM_CIRCUMFERENCE_M = 2.934f;

// [calc] U / 2π
constexpr float DRUM_RADIUS_M = DRUM_CIRCUMFERENCE_M / (2.0f * PI_F);

// [meas 2026-11-29] Inertia AS THE LOAD CELL SEES IT, wheel lifted: the step in the cell torque at
// the start of every upward plateau change divided by the angular acceleration of the ramp
// (analysis/j_from_ramps.py over the raw logs of 2026-11-28: 36 ramps, median 1.823, quartiles
// 1.817 .. 1.861 kg m^2), drum 1.x. 6 % below its geometry value 1.94 (DRUM_INERTIA_KGM2, removed
// 2026-12-21: unused since 2026-12-08). Wheel turning: median 1.972, i.e. 0.15 for the wheel, as J_wheel (r/r_wheel)^2
// expects. Measured after the external review 2026-11-29.
// Since 2026-12-08 only the START VALUE until the run-ups have learned the drum's inertia
// (settings::drumJKgm2, speedctl.cpp learnedInertia): drum 2.0 with the motor rotor 1.56 to 2.06 in the
// protocols of 2026-12-08 to 2026-12-12, 1.565 after 124 run-ups. Inertia correction per point, auto
// zero, coast time and energy use the learned value.
constexpr float CELL_INERTIA_KGM2 = 1.82f;
// [meas] Relative uncertainty of CELL_INERTIA_KGM2: quartile half range 1.2 %, plus about 1 % from
// the loss curve rising over the ramp span (not taken out), rounded up. After the correction
// UNC_J_REL * J * dw/dt remains as error.
// Since 2026-12-08 the inertia is learned in the run-ups: single run-ups on drum 2.0 lifted gave 1.49
// to 1.73 (about +-7 %), the running mean of DRUM_J_LEARN_WEIGHT over several is taken; [est] 5 %
// until the scatter of the mean is known.
constexpr float UNC_J_REL = 0.05f;
// [est] Weight of a new run-up in the running mean of the learned drum inertia (settings.cpp).
constexpr float DRUM_J_LEARN_WEIGHT = 0.3f;

// [meas] Idle loss torque of the drum, determined on 2026-11-17 from the FREE SPIN-DOWN:
// 97 -> 29 km/h in 140 s, eight support points, M = I * dw/dt. Fit
//     M_loss = DRUM_LOSS_CONST_NM + DRUM_LOSS_OMEGA2_NM * w^2     (w in rad/s)
//
// The constant part is bearing and motor friction. Of this, only the MOTOR PART
// cancels out in the cradle measurement (motor bearings and cogging torque act
// between stator and rotor). The DRUM BEARINGS -- two pillow-block bearings for the
// 15-mm shaft on the stand, the motor is only flanged on -- lie OUTSIDE and are
// measured along; they sit in the A0 of the idle-loss curve and are subtracted with
// it. Their load-dependent increase under wheel load remains as residual error
// (UNC_BEARING_REL, docs/06-open-questions.md A11). The w^2 part is the
// aerodynamic drag of the drum.
//
// At 60 km/h this is 0.43 Nm. docs/09-measurement-theory.md quotes 0.27 Nm for it — the
// measured value is 1.6 times larger. Against a useful signal of 1.32 Nm (Crr 0.007
// at 417 N wheel load) that is 33 % instead of 20 %, at 100 km/h even 91 %. It can be
// subtracted because it can be measured idle at each step — but it must be
// measured, not estimated.
constexpr float DRUM_LOSS_CONST_NM  = 0.472f;
constexpr float DRUM_LOSS_OMEGA2_NM = 3.178e-4f;
// Since 2026-12-08 the two above are only the last fallback (drum 1.x): the idle loss is learned
// from every free coast-down with the wheel lifted (calc/coastfit.h): blocks of [est]
// COAST_LOSS_BLOCK_S, a fit from [est] COAST_LOSS_MIN_POINTS blocks spreading by [est]
// COAST_LOSS_SPREAD_W2 in w^2 (a coast-down 28.8 to 8 km/h spans 23 to 293 (rad/s)^2 on drum 2.0).
constexpr float COAST_LOSS_BLOCK_S    = 2.0f;
constexpr int   COAST_LOSS_MIN_POINTS = 5;
constexpr float COAST_LOSS_SPREAD_W2  = 40.0f;

// Design (docs/08-stand.md §5.2): short arm = larger force = better SNR; the limit is the
// overload reserve.
// The cell is a 5-kg cell (49.03 N). At L = 0.040 m the design case would be at
// 96 % and the case including ramp at 128 % — the cell would be overloaded in NORMAL
// OPERATION, not only in a fault. With L = 0.080 m the design works out again:
//   design case steady state 1.88 Nm → 23.5 N = 48 % of cell full scale
//   including ramp           2.51 Nm → 31.4 N = 64 %
//   ΔCrr = 0.0005                            →  1.22 N
// These are exactly the same utilisations as in the earlier 10-kg calculation at 0.040 m:
// half the cell, double the arm. The reasoning in docs/08-stand.md §5.2 therefore holds
// unchanged, only the overload limit lies elsewhere.
// Stop at 0.200 m.
// [meas 2026-11-23] 84 mm, drum axis to load cell, stated by the builder at the rig. The
// ±0.1 mm check with a caliper is still open (docs/06-open-questions.md A12). The stand itself
// works with the arm held in NVS (settings::torqueArmM): 85.0 mm in every calibration and run
// since 2026-11-27 (data/sd/vmrr/calibration.md, arm_m in the raw-log JSON).
// Since 2026-11-28 the cell is calibrated DIRECTLY (weights on the Bowden cable, arm
// lifted, calib.h): the factor is N at the cell, and every torque is that force times
// THIS arm. Its error enters every torque 1:1 (0.1 mm = 0.12 %), hence UNC_ARM_REL.
// The lever calibration over a calibration arm (CALIB_ARM_M, 330 mm) was dropped.
constexpr float TORQUE_ARM_M = 0.084f;


// [spec] DIRECT DRIVE: the drum sits on the rotor of the hub motor,
// motor and drum speed are identical. The installed hoverboard motor alone gives
// 84 km/h at the drum at about 480 rpm, so a transmission is
// not needed — and any
// transmission would lie OUTSIDE the cradle and be measured along
// (docs/09-measurement-theory.md §1.6). The constant stays in case a belt
// is added after all.
constexpr float BELT_RATIO = 1.00f;

// ------------------------------------------------------- Speed sensors

// [spec] 8 screwed-on magnets on the pitch circle of the 8 spacer blocks
// (docs/04-hardware.md §9). More marks bring no accuracy — everything that goes into
// the result is measured over whole revolutions, where the mark
// pitch cancels out exactly. They only bring latency on the
// drum-side path; the actual resolution comes from the motor Hall.
// WHAT FOR WHAT (docs/11-review.md K4): for the measurement, real revolutions
// count -- they turn "10 revolutions calculated from the controller speed" into
// ten real ones. ANY sensor on the drum provides them: the mark Hall (every 8th edge
// is one revolution, speed.cpp). Besides the revolutions they add a speed independent
// of the controller, standstill and slip checks and the angle bins. A separate index
// Hall (GPIO 5) was never fitted and was removed on 2026-12-07 (builder).
// Without any sensor: revsrc calculates (source "controller").
// Since 2026-12-08 only the START VALUE: the marks per revolution are learned from the motor at
// steady speed (state.cpp learnMarks, calc/markslearn.h) and stored per drum circumference.
constexpr uint8_t MARKS_PER_REV = 8;
constexpr uint8_t MARKS_PER_REV_MIN = 2;    // [spec] range a learned count may take (torque bins sized for the max)
constexpr uint8_t MARKS_PER_REV_MAX = 32;
constexpr float   MARKS_LEARN_REVS  = 20.0f;   // [est] motor revolutions at steady speed per count
constexpr float   MARKS_LEARN_TOL_REL = 0.02f; // [est] marks per motor revolution this close to a whole number
// INTERMEDIATE MAGNET, optional (2026-11-24, docs/04-hardware.md §8.6): a ninth magnet
// exactly in the middle of ONE 45° gap. The single mark Hall then sees per revolution
// seven intervals of 45° and two of 22.5°; the pulse between the two short ones
// is the index. This gives the fixed angular zero without a second Hall, and the count
// re-locks every revolution (speed.cpp service()). Detection is automatic; without the
// magnet it stays at "every 8th edge". Opposite it, an equally heavy NON-
// magnetic screw against the imbalance.
// 2026-11-30 (builder): the ninth magnet is removed, only the 8 marks count -- it caused
// error after error and brings nothing to the measurement (whole revolutions come from the 8).
constexpr bool    MARK_PATTERN_INDEX   = false;  // [spec] detection off (true until 2026-11-30)
constexpr float   MARK_SHORT_RATIO     = 0.7f;   // [est] an interval below this (relative to the mean) counts as a half one
constexpr float   MARK_MISSED_RATIO    = 1.6f;   // [est] above this an edge counts as missed
// [est 2026-12-07] Magnet check (calc/markcheck.h): at steady speed more than MARK_FAULT_MAX missing
// or extra marks within MARK_FAULT_REVS drum revolutions is a FAULT. A magnet the wrong way round
// misses once per revolution and trips within 3; one spark does not trip.
constexpr uint8_t MARK_FAULT_REVS = 20;
constexpr uint8_t MARK_FAULT_MAX  = 2;
constexpr uint8_t MARK_PATTERN_CONFIRM = 2;      // [est] this many times at a spacing of 9 pulses, then confirmed
constexpr uint8_t MARK_REF_N           = 9;      // [spec] reference "regular spacing" = median of this many spacings (one revolution with intermediate magnet)
constexpr float   MARK_PATTERN_MIN_KMH = 6.0f;   // [est] no classification below this: when starting, the speed changes too much within one revolution
constexpr uint32_t MARK_CLASSIFY_MAX_US = 1000000; // [est] a longer mark interval is not classified (short / missed)
// [spec] Magnets on the spokes of the test wheel, sensor at the dropout
// (docs/09-measurement-theory.md §4). Like the drum, the wheel speed is calculated over a
// window of one full revolution; more magnets would bring no
// accuracy, only a faster update. Since 2026-11-22
// ONE magnet is fitted — the value must match the wheel, otherwise speed and
// tire diameter are wrong by exactly this factor.
constexpr uint8_t WHEEL_MARKS_PER_REV = 1;
// Wheel circumference from the speed ratio (wheel.h): moving window of the
// last WHEEL_CIRC_WINDOW_REVS wheel revolutions, recalculated on every pulse.
constexpr uint8_t  WHEEL_CIRC_WINDOW_REVS = 10;   // [spec 2026-11-23]
constexpr uint32_t WHEEL_CIRC_GAP_MS      = 3000; // [est] no pulse: wheel stationary, window discarded
// Slip / wheel lifted (2026-11-26): the circumference from the LAST wheel revolution alone
// against the window mean. Lifted, the wheel coasts on by itself and the ratio drifts
// away; the window then kept showing (and could store) a wrong value until the wheel
// stood for WHEEL_CIRC_GAP_MS. Above this deviation the window is discarded.
constexpr float    WHEEL_CIRC_SLIP_REL    = 0.03f; // [est] 3 %; check on the stand that steady running stays below
// [est] The wheel counts as rolling on the drum when its surface speed is within this of the drum's
// (speedctl.cpp wheelOnDrum, 2026-12-08: a lifted wheel spinning down must not take its J off the
// learned drum inertia). Wider than WHEEL_CIRC_SLIP_REL: the wheel window lags at the end of a run-up.
constexpr float    WHEEL_ON_DRUM_TOL_REL  = 0.1f;
// Learning a drum by itself (calc/drumlearn.h, console "b", Setup "Learn drum"; builder 2026-12-08):
// DRUMLEARN_RUNS run-ups to DRUMLEARN_KMH, each held until JFit measured and DRUMLEARN_HOLD_S at
// speed (the marks are counted in that time: MARKS_LEARN_REVS motor revolutions twice, 15 s at
// 28.8 km/h on drum 2.0), relay stop between, the last coasts down freely (idle loss).
constexpr float DRUMLEARN_KMH       = 28.8f;   // [spec] the measuring speed
constexpr int   DRUMLEARN_RUNS      = 1;       // [est] one run-up; every measuring run-up refines J after (builder 2026-12-08: several are a nuisance)
constexpr float DRUMLEARN_HOLD_S    = 16.0f;   // [est] at speed per run-up
constexpr float DRUMLEARN_TIMEOUT_S = 400.0f;  // [est] per step: the free coast-down from 28.8 took about 200 s on drum 2.0
constexpr uint32_t MIN_PULSE_US = 800;   // [calc] shortest real spacing is 12.8 ms (8 marks, 103 km/h)
// [est] DOUBLE PULSE: if a mark edge arrives after less than MARK_ECHO_PCT % of the
// last mark spacing, it is an echo of the same mark and is discarded. Found
// on 2026-11-25 (staircase 100-80-60-40-20): three jumps of the mark speed by exactly
// one extra pulse, e.g. 99.4 -> 113.8 km/h = 8/7 at 100 km/h. MIN_PULSE_US alone
// does not catch this: at 100 km/h a real spacing is 21 ms, the echo came later than
// 0.8 ms. 35 % lets the intermediate magnet (half spacing, 50 %) through. Applies only from the
// second spacing after a standstill (STALL_TIMEOUT_MS), otherwise the first one after a
// long pause would see every edge as an echo.
constexpr uint32_t MARK_ECHO_PCT = 35;
// [est] The echo reference grows by at most this per spacing (calc/markspeed.h, 2026-11-29): a gap
// from missed pulses must not make the next real mark look like an echo. 150 % passes the
// intermediate magnet (half -> regular = 200 % is capped, harmless: a lower reference only
// rejects less).
constexpr uint32_t MARK_ECHO_GROWTH_PCT = 150;
// [measured 2026-12-08] CROSSTALK from the wheel Hall: in the warm-up of run
// schwalbe-pro-one-sr-28-406-2026-12-08-1219 about 85 extra drum edges in 10 min, each 2 to 3 us
// (once 38 us) before a wheel edge, about one wheel edge in 20, none with the wheel lifted. The
// same spike hits both inputs: the coupled drum edges sit at real wheel edges and at the wheel's
// phantom edges (WHEEL_ECHO_PCT) alike (4.7 nF at the sensors missing). A drum edge within this of
// any wheel edge (before or after) that also splits a mark interval (below MARK_WHEEL_COUPLE_PCT of
// the last one; seen 0.35 to 0.74) is withdrawn (speed.cpp); a real mark next to a wheel edge has a
// whole interval and stays. Raw log: echo = 2.
constexpr uint32_t MARK_WHEEL_COUPLE_US = 50;
constexpr uint32_t MARK_WHEEL_COUPLE_PCT = 85;   // [est] a real interval is 100 % within a few % of pitch error
// Hardware glitch filter for the drum and wheel Hall (builder 2026-12-10, while the lift actuator is not
// suppressed yet): the two inputs also run through a pulse counter (PCNT) each, whose filter ignores
// every low pulse shorter than HALL_PCNT_FILTER_US; switched in Setup (settings hallPcnt, console gf1 / gf0).
// The spikes of the actuator are a few us wide (raw logs 2026-12-10); a real mark keeps the line low
// for milliseconds. The PCNT filter counts APB cycles, at most HALL_PCNT_FILTER_MAX_CYC.
constexpr bool     HALL_PCNT_DEFAULT       = false;   // [spec] off until the test on the stand shows it helps
constexpr float    HALL_PCNT_FILTER_US     = 12.0f;   // [est] just below the PCNT's longest filter
constexpr uint32_t HALL_PCNT_APB_HZ        = 80000000;   // [datasheet] APB clock of the ESP32-S3, the filter's time base
constexpr uint32_t HALL_PCNT_FILTER_MAX_CYC = 1023;   // [datasheet] 10-bit filter threshold of the ESP32-S3 PCNT
static_assert(HALL_PCNT_FILTER_US * (HALL_PCNT_APB_HZ / 1000000) <= HALL_PCNT_FILTER_MAX_CYC, "PCNT filter too long");
// [est] Idle-loss pre-run at one speed (calc/loss.h idleOneSpeed, 2026-11-29): points within this
// span count as one speed; their mean is the idle loss there (A0, B0 = 0). Before, a one-plateau
// run had no idle loss subtracted at all (W12; runs on drum 0.2, 0.09-0.14 Nm missing).
constexpr float    IDLE_ONE_SPEED_TOL_KMH = 1.0f;
// [est] Drum speed: if the time over the last revolution's pulses differs from MARKS_PER_REV
// regular spacings (median) by more than this, pulses are missing; the median gives the
// revolution (calc/markspeed.h, 2026-11-29). The regular spacings scatter +-2.5 % (magnet
// positions, raw log 2026-11-29), a missed intermediate pulse makes +12.5 %.
constexpr float    MARK_SPAN_TOL_REL = 0.05f;
// [est] Longest span the speed is taken over (calc::markSpanCount, 2026-12-07): a whole revolution
// up to this, below as many mark spacings as fit (drum 2.0: whole revolution from 10.6 km/h on).
constexpr uint32_t MARK_SPAN_MAX_US = 1000000;
// [est] The same for the TEST WHEEL (one magnet per revolution): an edge after less than
// WHEEL_ECHO_PCT % of the last wheel interval is a phantom. Found on 2026-11-26 in the raw
// log of run 2026-11-26-1542: when the brake relays dropped (227.995 s, 1495.8 s) a second
// wheel pulse came 5 and 17 ms after a real one at 150 ms spacing; in the lifted-wheel
// spin-down it made the wheel model about eight times too high.
constexpr uint32_t WHEEL_ECHO_PCT = 50;
// [calc] The limiting case is not 10 km/h but the run-up: with 8 marks the
// pulse spacing at 10 km/h is only 128 ms, but at 1 km/h it is 1.28 s. 2000 ms means
// "slower than 0.64 km/h counts as standstill" — the ramp is above that after 1.3 s.
constexpr uint32_t STALL_TIMEOUT_MS = 2000;
// [est] n_motor/i versus n_drum. With direct drive there is no slip —
// this is a PLAUSIBILITY CHECK of the two sensors, not a slip criterion.
constexpr float SLIP_TOLERANCE = 0.05f;
constexpr float SLIP_MIN_RPS   = 0.2f;   // [est] below this on the drum the check is not made (too slow to tell)
// Since 2026-12-08 from the controller's tachometer (calc/tachoslip.h), the motor Hall at the ESP32
// was never wired. A window closes at SLIP_TACHO_STEPS steps (1/90 = 1.1 % quantisation, at 5 km/h
// on drum 2.0 about 2 s); slower than that within SLIP_WINDOW_MAX_MS, or a gap in the packets:
// no verdict. Only while driven and on a drum whose marks are learned (state.cpp). Replayed on the
// 20 raw logs of drum 2.0 (2026-12-07/08): drum/motor 0.987 to 1.013 (1st to 99th percentile).
constexpr uint32_t SLIP_TACHO_STEPS   = 90;     // [calc] one motor revolution: 1.1 % against SLIP_TOLERANCE 5 %
constexpr uint32_t SLIP_WINDOW_MAX_MS = 5000;   // [calc] SLIP_MIN_RPS: 0.2 rev/s * 90 steps = 18/s, 90 steps in 5 s
constexpr uint8_t  SLIP_BAD_WINDOWS   = 2;      // [meas] a missed mark makes one bad window (run 2026-12-08-1219); two in a row
constexpr float    SLIP_EXTRAP_MARKS  = 4.0f;   // [est] drum position runs on at most this far past the last mark

// [meas] Number of pole pairs, counted via the Hall sensors on 2026-11-17: over 10
// marked hand turns the controller's tachometer counter rose by exactly 900
// steps, without a single backward step. 6 steps per electrical
// revolution give 900 / 10 / 6 = 15 pole pairs, i.e. 30 poles.
//
// The scaling "6 steps per electrical revolution" was cross-checked on the same data set:
// the integral of |ERPM| over time gave 6.31 steps per
// electrical revolution, the excess is jitter.
//
// A first attempt in SENSORLESS mode gave 16.5 and was not reproducible —
// the position observer wobbles at hand speed. Only with Hall sensors is the
// tachometer counter a measurement. Until then the controller was set to si_motor_poles = 14 — that
// is the FACTORY DEFAULT of the VESC firmware, proven on the controller freshly flashed
// to 7.01 (it shows 14 again there). The firmware does NOT DETERMINE the pole count,
// it is typed in; without an entry it stays at 14, and every mechanical speed
// derived from it is wrong.
constexpr uint8_t MOTOR_POLE_PAIRS = 15;

// [est] Drum: no mark for this long = standing (2026-12-06). Until then the speed is capped at one
// mark spacing over the time since the last mark: at 2 s that is 0.66 km/h (U 2.934 m, 8 marks).
constexpr uint32_t SPEED_STOP_US = 2000000;
constexpr uint32_t SPEED_STALE_INTERVALS = 2;     // [est] the wheel stands when the last pulse is older than this many mark intervals (plus the grace below)
constexpr uint32_t SPEED_STALE_GRACE_US = 100000; // [est] if the last pulse is older than two mark spacings plus this, the drum is stationary (until 2026-11-25: two revolutions)
constexpr uint16_t VESC_TACHO_PER_REV = 6 * MOTOR_POLE_PAIRS;   // [meas] 900 tachometer steps over 10 revolutions (hardware/vesc-config-fw7.01); also counts when turned by hand

// --------------------------------------------------- Motor, electrical
// Measured on 2026-11-17 on the installed motor, controller FSESC 4.20 with firmware 5.02.
// Before that the controller held a foreign configuration: gear ratio and open-loop speed
// set by hand, R/L/flux linkage from a detection on a DIFFERENT motor.
// Pole count, wheel diameter and the speed controller gains in it, on the other hand, were only the
// factory defaults — see docs/03-parameters.md §4.1.

// [meas] Flux linkage, detected by the controller (foc_detect_apply_all with 50 W
// loss limit). Peak value of the phase flux linkage.
constexpr float MOTOR_FLUX_LINKAGE_WB = 0.017287f;

// [calc] Torque constant of a three-phase PMSM under field-oriented control:
//     kt = 3/2 * pole pairs * flux linkage = 0.389 Nm/A
// Cross-check on the run-up: 3 A gave 1.17 Nm, and the drum
// accelerated with it as DRUM_INERTIA leads one to expect.
constexpr float MOTOR_KT_NM_PER_A = 1.5f * MOTOR_POLE_PAIRS * MOTOR_FLUX_LINKAGE_WB;

// [meas] Phase resistance with DIRECT wiring: measure_res_ind gave 237.2 mOhm,
// the detection entered 238.7 mOhm. With the short-circuit relay block in the path it is
// 251.9 mOhm (mean of four runs, scatter +/- 1.5 mOhm), i.e. 14.7 mOhm
// contact resistance. This is an efficiency item and does NOT appear at the
// load cell — electrical losses are not a mechanical reaction torque.
constexpr float MOTOR_R_OHM = 0.2387f;

// [meas] No-load speed per bus volt, on the FREE motor over ten support points from
// duty cycle 0.50 to 0.95 at 40 V, strictly linear (11 384 to 11 450 ERPM per
// unit duty cycle).
//
// NOT to be confused with the "kv = 14" listed in docs/06-open-questions.md under A13:
// that is the top speed of the system WITH drum, i.e. against its
// aerodynamic drag — a system quantity, not a motor constant. The inductance is
// deliberately not listed here: measure_res_ind scattered over four runs from
// 305 to 377 uH, the detection entered 403.8 uH. That needs a different
// method before a number here may claim anything. [TBD]
constexpr float MOTOR_NO_LOAD_RPM_PER_V = 19.1f;

// ------------------------------------------------------------------ HX711

constexpr uint8_t HX711_GAIN_PULSES = 1;   // [DS] 1 = channel A / gain 128
constexpr uint16_t HX711_RATE_SPS   = 80;  // [DS] RATE pin to VCC
constexpr uint16_t TARE_SAMPLES     = 80;  // [est] 1 s at 80 SPS; 200 until 2026-11-24. The noise needs no more: 143 counts peak-to-peak are 0.001 N on F_roll, negligible when averaged over 80 values. In practice the time is set by the main loop (polled HX711, 20..40 values/s with a browser)
// [est] Abort the tare if not enough values arrive, so a silent HX711 cannot occupy the TARE
// state forever. TARE_SAMPLES (80) take 1 s at 80 SPS; with a browser polling only 20..40
// values/s arrive, i.e. up to 4 s. 5000 ms until 2026-11-24 (with 200 samples then).
constexpr uint32_t TARE_TIMEOUT_MS  = 15000;

// [est 2026-12-23] RATE WATCH (calc/ratewatch.h). The HX711 converts on its own clock and keeps
// only the latest value: one the main loop does not fetch within a conversion period is
// overwritten, so a rate below the converter's is lost data, never a slower cell. Reference is
// the rate measured at calibration (CalRecord spsMeas), never below HX711_RATE_SPS. 94 protocols
// up to 2026-12-22: 83.0 to 84.0 values/s over the run. A point below this fraction of the
// reference -> W30 with the longest loop round and section of that point; the point stays valid.
constexpr float HX711_RATE_MIN_REL = 0.95f;

// [spec] Moving average for the DISPLAY, not for the measurement. The
// HX711 delivers HX711_RATE_SPS values per second; a number jittering at 80 Hz
// is neither readable nor meaningful (docs/10-firmware.md W5, D6). 40 values are
// 0.5 s at 80 SPS. The MEASUREMENT averages independently, revolution-synchronously, over
// AVG_REVS_PER_POINT — the two averagings have nothing to do with each other.
constexpr uint8_t DISPLAY_AVG_N = 40;

// [spec 2026-11-26] Live trace of the raw values in the guided run while zeroing
// (step 4) and at the zero point after the run: the last TRACE_N values go to the UI
// as a curve, so the operator sees fine flutter. 160 values = 2 s at 80 SPS.
constexpr uint16_t TRACE_N = 160;
static_assert(TRACE_N >= TARE_SAMPLES, "run.cpp takes the tare peak-to-peak from the trace");

// [est] 5-kg cell as stated by the builder 2026-11-16, 5 · 9.80665 = 49.03 N. Until then the
// documents said 10 kg; that was wrong and, together with the 40-mm arm, would have destroyed
// the cell when starting. Still read the nameplate and set the origin to [DS].
constexpr float LOADCELL_CAPACITY_N = 49.03f;
// [spec 2026-11-26] Load cell and amplifier as fitted, for the protocol's "Stand build"
// section. Type from the builder's statement above; the board from docs/04-hardware.md §5.5.
constexpr const char* LOADCELL_TYPE = "5 kg (nameplate not read)";
constexpr const char* LOADCELL_AMP  = "HX711, SparkFun SEN-13879, RATE trace cut 2026-11-26";
// Calibration procedure (calib.h, direct at the cell since 2026-11-28): averaging time per
// reading at rest and at most this many readings; the masses offered in the UI are the
// builder's weights, hung one after the other in the stirrup on the Bowden cable
// (builder 2026-11-28; 1000 g certified, 2000, 500 and 200 g nominal until weighed).
constexpr uint32_t CAL_AVG_MS     = 5000;                      // [est]
constexpr uint8_t  CAL_MAX_POINTS = 16;                        // [est]
constexpr uint16_t CAL_MASSES_G[] = {200, 500, 1000, 2000};    // [spec]
// Calibration at the drum edge (calib.h method "drum", builder 2026-12-20/21): arm held by the
// rotor stop, the weight on a thin string from the hook at the drum edge, cell force
// m g (R + d/2) / cell arm. 1000 g is 110 % FS tared, 130 % with the arm's preload: allowed up
// to the stop's upper limit RUN_STOP_MAX_PCT, the reading may sit on the stop (docs/07-safety.md).
constexpr uint16_t CAL_DRUM_MASSES_G[] = {200, 500};           // [spec] builder 2026-12-21; 1000 g dropped 2026-12-23 (builder): it sits in the end stop's range (bent the 17:23 fit)
constexpr float    CAL_DETECT_FRAC = 0.25f;     // [est] web UI (builder 2026-12-23): a live load within this fraction of a mass (of the smallest for the zero) counts as that mass hanging
constexpr float    CAL_STRING_D_MAX_M = 0.005f;   // [est] a string diameter above this is a typo
constexpr float    CAL_ARM_SAME_M     = 0.00005f; // [est] cell arm unchanged within this (set in 0.1 mm); a drum calibration holds only for its arm
constexpr uint32_t CAL_READ_TIMEOUT_MS = 3 * CAL_AVG_MS;   // [est] web UI compare (test only): no reading within this, give up
constexpr float    CAL_SAME_KG    = 1e-4f;   // [est] two readings closer than this are the same mass (hysteresis)
constexpr double   CAL_FIT_MIN_DEN_N2 = 1e-9; // [est] least-squares fit: n*sum(F^2) - sum(F)^2 at or below this = all masses equal, no slope
// [spec] Longest stand revision text (settings::standRev), characters.
constexpr uint16_t STAND_REV_LEN = 160;
// [spec] Profiles (profiles.cpp): longest part name (longer is cut; display, run header) and the
// largest /vmrr/wheels.md that is read.
constexpr size_t   PROFILE_NAME_MAX_LEN = 40;

// [meas 2026-11-23] Default factor, N at the cell per count: certified 1-kg weight at 330 mm,
// cell arm 84 mm, i.e. 38.53 N at the cell; lever calibration via the web UI (command k,
// dropped 2026-11-28). A single weight -- linearity not checked.
// The stand works with the factor of its last calibration, held in NVS (settings::
// loadcellNPerCount; directly at the cell since 2026-11-28, docs/05-test-procedure.md A2,
// book data/sd/vmrr/calibration.md); this default applies only without one. To be replaced
// by the value of a direct calibration (docs/03-parameters.md §2).
// NO FORCES AND NO Crr WITHOUT A VALID FACTOR: settings::calibrated() is false while the active
// factor is 0, and the setter takes only 0 < k < LOADCELL_NPC_MAX. Uncalibrated, torque::
// returns NAN and only raw values are output -- an invented factor is worse than a gap.
constexpr float LOADCELL_N_PER_COUNT = 0.00002668f;

// -------------------------------------------------------------- Measurement operation

constexpr float V_MIN_KMH = 5.0f;    // [spec] builder 2026-12-04 (10 until then); the tire watch still starts at TIRE_MIN_KMH
constexpr float V_MAX_KMH = 100.0f;  // [spec] builder 2026-11-25, entry docs/07-safety.md §5; 60 until then

// [spec] Support points, DEFAULT. Since 2026-11-23 the valid list lives in
// the settings (settings::plateauKmh, NVS) and is maintained via the web UI;
// these values apply as long as nothing else is stored there, or after
// a reset. Baseline and measurement MUST use the same list,
// otherwise the evaluation cannot subtract point by point — hence it is
// ONE list for both runs.
// 28.8 km/h is included on purpose: it is the reference speed of the
// published Crr database (200 rpm on their 77-cm drum). Together with
// STANDARD_LOAD_N this point allows a plausibility comparison. 60 km/h was V_MAX_KMH until
// 2026-11-25; the default still ends there, higher steps are added via h<kmh>.
constexpr float PLATEAUS_KMH[] = {15, 28.8f, 40, 50, 60};
constexpr uint8_t PLATEAU_COUNT = sizeof(PLATEAUS_KMH) / sizeof(PLATEAUS_KMH[0]);
constexpr uint8_t PLATEAU_MAX = 16;           // room in the settings
constexpr float   PLATEAU_SAME_KMH = 0.05f;   // [spec] two speeds closer than this are the same plateau (28.8 next to 28.80001)
constexpr uint8_t SEQ_MAX = 2 * PLATEAU_MAX + 1;   // [calc] measurement drive: plateaus with reference points between them (2026-11-28)

constexpr float RAMP_KMH_PER_S = 0.5f;        // [est] 2 min from 0 to 60
constexpr uint32_t SETTLE_MS = 15000;         // [est] after a plateau change, minimum time
// [est 2026-11-24] Settling does not end by the clock, but when the actual value
// has been within SETTLE_TOL_KMH of the setpoint for SETTLE_STEADY_MS -- the control
// needs 17 to 22 s to reach the target (docs/03-parameters.md §8.2), SETTLE_MS alone
// was too short. After SETTLE_MAX_MS it continues anyway; the point is then
// judged by dv/dt.
constexpr float    SETTLE_TOL_KMH   = 0.3f;
// [est] SPINUP ends when the drum is within SPEED_TOLERANCE_KMH of the ramp; in SETTLE a drum
// more than SETTLE_RESPIN_FACTOR times that away from the ramp goes back to SPINUP.
constexpr float    SPEED_TOLERANCE_KMH  = 0.5f;
constexpr float    SETTLE_RESPIN_FACTOR = 2.0f;
// [est 2026-11-30] The inner ramp counts as arrived at the target within this. One number for
// settling (calc/settle.h), live values, tire watch and the speed control's hold preset; before,
// 0.01 and 0.05 in four places.
constexpr float    RAMP_AT_TARGET_KMH = 0.05f;
constexpr uint32_t SETTLE_STEADY_MS = 5000;
constexpr uint32_t SETTLE_MAX_MS    = 60000;
// [est 2026-11-28] absolute limit from the plateau change, for a target the drum does not reach
// (the ramp runs only SPEEDCTL_LEAD_KMH ahead of it): 0 -> 100 km/h at RAMP_KMH_PER_S is 200 s.
constexpr uint32_t SETTLE_GIVEUP_MS = 240000;
// [est 2026-11-28] a measured wheel circumference is stored only within this relative change of
// the stored one (calc::wheelCircStorable): 0.8485 instead of 1.524 m slipped in at the end of a
// spin-down. Tire pressure moves it by well under 1 %.
constexpr float    WHEEL_CIRC_MAX_CHANGE_REL = 0.05f;
// [est] Plausible wheel circumference (calc::wheelCircPlausible): settings, measurement while
// rolling, inertia of the wheel. 0 m comes from a wheel turned by hand with the drum standing.
constexpr float    WHEEL_CIRC_MIN_M = 0.5f;
constexpr float    WHEEL_CIRC_MAX_M = 3.0f;
// [est] The settings get a new wheel circumference at most every WHEEL_CIRC_STORE_MS and only on a
// change above WHEEL_CIRC_STORE_MIN_M, not on every revolution (wheel.cpp); NVS takes it at
// standstill (settings::service, since 2026-12-06).
constexpr uint32_t WHEEL_CIRC_STORE_MS    = 10000;
constexpr float    WHEEL_CIRC_STORE_MIN_M = 0.001f;
// Tire watch in the guided run (calc/tirewatch.h, docs/07-safety.md §4), 2026-11-28.
constexpr float    TIRE_DROP_BAR  = 0.5f;    // [spec] builder 2026-11-28: at least 0.5 bar below the run's first AirSpy value
constexpr float    TIRE_CIRC_REL  = 0.08f;   // [est] flat on the rim about -13 %; stored vs live differed 2.1 % in run 1854
constexpr float    TIRE_MIN_KMH   = 10.0f;   // [est] below this no circumference and no still check
constexpr uint32_t TIRE_HOLD_MS   = 2000;    // [est] a criterion must hold this long (AirSpy sends at 2 Hz)
constexpr uint32_t TIRE_STILL_MS  = 2000;    // [est] no wheel revolution this long above TIRE_MIN_KMH (one takes 0.55 s at 10 km/h)
// Automatic pressure series (calc/bleed.h, bleeder.h, run.cpp S_BLEED; builder 2026-12-03).
constexpr float    BLEED_KMH          = 15.0f;   // [spec] builder 2026-12-11: every pressure change and bleed test at 15 km/h (12 until then; 10 to 15 at first)
constexpr float    BLEED_STEP_BAR     = 1.0f;    // [spec] default pressure step, set in step 1 (builder)
constexpr float    BLEED_WIN_BAR      = 0.1f;    // [spec] default window around the target, +- (builder)
constexpr float    BLEED_MIN_END_BAR  = 1.5f;    // [est] lowest end pressure accepted
constexpr float    BLEED_MIN_DROP_BAR = 0.02f;   // [est] a smaller drop counts as none; also the smallest window
constexpr uint16_t BLEED_PROBE_TURNS  = 1;       // [spec] builder 2026-12-11: the probe dose, passes, measured before anything more (3 from 2026-12-10: 0.134 of 0.356 bar
                                                 // unmeasured, 2026-12-11 11:51, "close"; 1 before: single passes scattered by 2x, c 4.6 to 9.3e-6 m³)
constexpr float    BLEED_RAMP         = 2.0f;    // [spec] builder 2026-12-11: a dose after a measured one has at most this many times its passes (1, 2, 4, ...)
constexpr float    BLEED_GAIN_FIRST   = 0.5f;    // [spec] builder 2026-12-10: after the probe the turns for 50 % of the missing drop in one go (0.8 the same day:
                                                 // 23 passes let out 1.65 x the probe's rate, 5.74 instead of 6.15 bar, 2026-12-10 20:36) ...
constexpr float    BLEED_GAIN_SECOND  = 0.8f;    // [spec] ... then 80 % of what is left ...
constexpr float    BLEED_GAIN         = 1.0f;    // [spec] ... then the rest aimed at the target (rounded down to whole turns)
constexpr float    BLEED_NEAR_WINS    = 3.0f;    // [spec] builder 2026-12-12: within this many windows above the target (0.3 bar at ±0.1) ...
constexpr float    BLEED_GAIN_NEAR    = 0.5f;    // [spec] ... a dose aims at no more than half of what is left: smaller steps, 3 to 4 passes at 0.2 bar above were too bold
constexpr float    BLEED_UNDER_STEP   = 0.5f;    // [spec] builder 2026-12-10: below the window by at most this part of the step: taken as reached, measured
                                                 // at the AirSpy's pressure; further below (or below TIRE_DROP_BAR under the target): given up
constexpr float    BLEED_GROW         = 4.0f;    // [est] a dose is at most this many times the last one
constexpr uint16_t BLEED_TURNS_MAX    = 30;      // [est] passes in one dose, one after the other without waiting (builder 2026-12-10; 1 from 2026-12-09, 40 before); 2026-12-10: 0.05 to 0.1 bar per pass at 8 bar on a 28-406
constexpr uint8_t  BLEED_TRIES_MAX    = 30;      // [est] doses per pressure, then give up (15 until 2026-12-11; builder: go on while it drops, BLEED_NO_DROP_MAX stops it)
constexpr uint8_t  BLEED_PASS_FAILS_MAX = 3;     // [est] valve passes in a row without their wheel pulses, then give up (one failed pass gave up until 2026-12-11)
constexpr uint8_t  BLEED_NO_DROP_MAX  = 4;       // [est] doses in a row without a drop, then give up
constexpr uint32_t BLEED_WAIT_MIN_MS  = 13000;   // [meas] wait for the AirSpy after a dose: 2026-12-10 (run -1352) it sends once a second, shows the drop 1 to 5 s
                                                 // after the pass and climbs back 0.02 to 0.03 bar at +10.7 to +14.6 s (the let-out air cooled the rest); 30 s until then
constexpr uint32_t BLEED_WAIT_MAX_MS  = 103000;  // [est] no steady value by then: give up (with the default wait; a wait set in Setup moves it alike)
constexpr uint32_t BLEED_WAIT_SET_MIN_MS = 5000;  // [est] range of the wait after a dose set in Setup (builder 2026-12-09: AirSpy lag to be tested)
constexpr uint32_t BLEED_WAIT_SET_MAX_MS = 180000; // [est]
constexpr uint32_t BLEED_STABLE_MS    = 3000;    // [meas] the value stands still this long (three AirSpy values; 10 s until 2026-12-10) ...
constexpr float    BLEED_STABLE_BAR   = 0.02f;   // [est] ... within this
constexpr float    BLEED_EST_S        = 90.0f;   // [meas] one pressure change, for the remaining time only: 64 to 125 s, mean 82, in the series 2026-12-12 (SX-R 1250, Vittoria 1527; 240 until then)
// Pressure model of the dose (calc/bleed.h, 2026-12-07): p_abs falls by exp(-c/V) per turn.
constexpr float    BLEED_C_LEARN_W    = 0.5f;    // [est] weight of a dose's valve constant c in the series' c (exponential blend; c is learned per series only)
constexpr float    BLEED_C_MIN_M3     = 1e-8f;   // [est] plausible valve constant, m³ per wheel turn; outside: not learned
constexpr float    BLEED_C_MAX_M3     = 2e-4f;   // [est] (choked flow, 3 mm² open for 0.3 s at about 200 m/s)
constexpr float    BLEED_VOL_MIN_M3   = 2e-4f;   // [est] plausible air volume from the ETRTO size (18-622 about 5e-4 m³)
constexpr float    BLEED_VOL_MAX_M3   = 3e-2f;   // [est] (100-559 fat bike about 1.6e-2 m³)
// Servo. [TBD] pulse widths of the two positions: taught on the mounted slider under Setup -> Valve
// servo (or console Vz<us> / Vp<us>) and held in the settings (NVS) since 2026-12-07; these are the
// defaults (docs/04-hardware.md §16.1). While one is 0 the automatic series refuses.
constexpr uint16_t BLEED_ZERO_US      = 1620;    // [meas] default: bearing concentric, valve not touched (builder 2026-12-10, taught at the stand)
constexpr uint16_t BLEED_PRESS_US     = 1930;    // [meas] default: valve pushed once per turn (builder 2026-12-10, taught at the stand)
constexpr uint16_t BLEED_US_MIN       = 800;     // [est] range of the sliders and of V<us>
constexpr uint16_t BLEED_US_MAX       = 2200;    // [est]
constexpr uint16_t BLEED_US_STEP      = 10;      // [spec] fine step of the Setup buttons (the LEDC resolves 1.2 us)
constexpr uint16_t BLEED_US_COARSE    = 50;      // [est] coarse step of the Setup buttons (builder 2026-12-09: buttons, not sliders)
// Valve pass (builder 2026-12-09): the servo pushes while the valve passes the bearing, timed from the
// wheel magnet. Valve angle after the magnet set in Setup (NAN = not set: pushed one whole turn).
constexpr float    BLEED_PASS_HALF_DEG = 45.0f;  // [est] pushed from this far before the valve angle to this far after
constexpr float    BLEED_LEAD_MS      = 22.0f;   // [est] servo latency, default; builder: 10 to 20 deg at 10 km/h on a 406 wheel (about 1.5 m, 0.54 s a turn: 15 deg = 22 ms)
constexpr float    BLEED_LEAD_MAX_MS  = 150.0f;  // [est] range of the latency in Setup
constexpr uint32_t BLEED_SERVO_HZ     = 50;      // [spec] analog servo frame rate
constexpr uint32_t BLEED_MANUAL_MS    = 180;     // [spec] Manual Bleed, wheel standing (builder 2026-12-11): the servo opens and closes at once (turning: one timed pass); also the Bleed of the
                                                 // page "Next pressure"; 120 until 2026-12-13 (builder: 1.5 times, too little air came out)
constexpr uint32_t BLEED_SERVO_OFF_MS = 3000;    // [est] at zero the signal goes off this long after the last pass or bleed activity (1000 until 2026-12-10:
                                                 // the servo had not got back, the unpowered slider kept the valve open, 7.96 to 6.42 bar in 7 s)
constexpr uint8_t  BLEED_LEDC_CH      = 0;       // [spec] only LEDC user
constexpr uint8_t  BLEED_LEDC_BITS    = 14;      // [spec] highest resolution of the S3: 1.2 us at 50 Hz
// Remaining-time estimate of the guided run (calc/runtime.h, 2026-11-29): start values until
// three runs have been measured; [meas] mean of the console logs 2026-11-28 g, h, j
// (analysis/run_timing.py). Learned values live in the NVS and in /vmrr/timing.md.
constexpr float RUN_REF_MATCH_KMH   = 0.5f;     // [spec] a plateau this close to the reference speed counts as the reference (no extra reference point next to it)
constexpr float WHEEL_CMP_KMH       = 30.0f;    // [spec] the wheel model is compared with its previous one at this speed (loss at the wheel, Nm)
constexpr float RT_SAME_KMH         = 1.0f;     // [spec] a plateau change below this |dv| counts as "same speed" (settle only); also the floor for v in POINT / v
constexpr float RT_STOP_MIN_KMH     = 5.0f;     // [spec] braking to rest is learned only from above this speed
constexpr float RT_SETTLE_S         = 15.0f;    // [meas] plateau change without a speed change
constexpr float RT_UP_S_PER_KMH     = 0.60f;    // [meas] on top of settle, upwards, wheel lifted
constexpr float RT_UPLOAD_S_PER_KMH = 1.13f;    // [meas] on top of settle, upwards, wheel on the drum
constexpr float RT_DOWN_S_PER_KMH   = 0.71f;    // [meas] on top of settle, downwards
constexpr float RT_STOP_S_PER_KMH   = 0.41f;    // [meas] braking to standstill
constexpr float RT_POINT_KMH_S      = 99.8f;    // [meas] one point: this / v seconds
constexpr float RT_WARMUP_S         = 600.0f;   // [meas] warm-up incl. spin-up (settled after WARMUP_MIN_MS)
constexpr float RT_WIZUP_S          = 27.1f;    // [meas] wizard spin-up with the wheel resting
constexpr uint8_t AVG_REVS_PER_POINT = 10;    // [est] whole revolutions
constexpr float    POINT_TIMEOUT_FACTOR    = 3.0f;    // [est] a point taking this many times its expected time (+ margin) stops the step (state.cpp, 2026-11-30)
constexpr uint32_t POINT_TIMEOUT_MARGIN_MS = 5000;    // [est]
// [spec] As on the reference test rig (literature): 30 min warm-up before measuring.
// Crr drops markedly with tire temperature; without a defined warm-up,
// comparisons between tires are not reliable.
constexpr uint32_t WARMUP_MS = 1800000;
// [est] The warm-up ends early once it has settled (2026-11-26): at least WARMUP_MIN_MS,
// and the last WARMUP_STABLE_MIN minute values of the corrected torque M span at most
// WARMUP_STABLE_NM, and the tire temperature (AIRSPY, if present) rises by at most
// WARMUP_TTIRE_K_PER_MIN. WARMUP_MS stays the upper limit. Run 2026-11-26-1542 (SX-R,
// 5 bar): minutes 8-12 and 13-17 spanned 0.014 Nm each, minutes 1-5 0.06 Nm; 0.025 Nm
// is 0.055 N on F_roll at r = 0.452 m, Crr 0.0001 at 49.8 kg. To be checked over further runs.
constexpr uint32_t WARMUP_MIN_MS          = 600000;
constexpr uint8_t  WARMUP_STABLE_MIN      = 5;
// [spec] Pressure series (2026-11-30): after a pressure change the tire is warm and only has to settle
// again. Builder 2026-12-11: values every WARMUP_SERIES_STEP_MS instead of every minute, settled when the
// last WARMUP_SERIES_STABLE_N lie within WARMUP_STABLE_NM; that is also the minimum (2 min; 5 until then).
constexpr uint32_t WARMUP_SERIES_STEP_MS  = 30000;
constexpr uint8_t  WARMUP_SERIES_STABLE_N = 4;
constexpr uint32_t WARMUP_SERIES_MIN_MS   = WARMUP_SERIES_STABLE_N * WARMUP_SERIES_STEP_MS;
constexpr float    WARMUP_STABLE_NM       = 0.025f;   // [est]
constexpr float    WARMUP_TTIRE_K_PER_MIN = 0.2f;   // [est]
// [spec] Preferred reference speed, and the band around the warm-up speed.
// WARMUP_KMH is PLATEAUS_KMH[1] — the same support point, for the same reason. Only the selected
// speeds are driven (builder 2026-12-08): warm-up and reference points run at the selected speed
// closest to WARMUP_KMH (calc::anchorFor); a single selected speed is the reference itself.
constexpr float WARMUP_KMH = 28.8f;
constexpr float WARMUP_TOL_KMH = 1.0f;        // [est] band in which time counts
// [est] Earlier runs as a reference in the warm-up (calc/refruns.h, builder 2026-12-05): same tire,
// cold pressure within REFRUN_BAR_TOL; at most REFRUN_MAX of them, newest first. Index on the card.
constexpr float    REFRUN_BAR_TOL = 0.15f;
constexpr uint8_t  REFRUN_MAX     = 8;
constexpr const char* REFRUN_FILE = "/vmrr/refruns.csv";   // [spec] under storage::ROOT_DIR

// [spec] Window over which dv/dt is calculated. At a 5 Hz display that is
// five support points; revsrc.cpp stores eight samples in it and fits a straight line.
constexpr uint32_t DVDT_WINDOW_MS = 1000;
constexpr uint8_t  DVDT_N     = 8;   // [spec] samples in the window (revsrc.cpp)
constexpr uint8_t  DVDT_MIN_N = 3;   // [spec] fewer samples are no line
// [spec] Degeneracy guard of the dv/dt line (calc::LinFit::slope minDen, s²): the sample times
// must spread at least this, otherwise no slope. Far below the DVDT_WINDOW_MS spread.
constexpr double   DVDT_FIT_MIN_DEN = 1e-9;
// [calc] "Constant" is not a matter of judgement by eye but a limit: residual
// acceleration produces an apparent torque via M = J·dω/dt. 1 % of the signal of a
// good racing tire is 0.012 Nm, via J = 1.94 kg·m² (drum 1.x) that is 0.0062 rad/s² and thus
// 0.010 km/h/s (docs/10-firmware.md §7.1). Drum 2.0 (J 1.565 learned, r 0.467 m): 0.013 km/h/s;
// 0.010 stays, the stricter of the two.
// Since 2026-11-24 the apparent torque is SUBTRACTED per point (state.cpp), not only
// gated: what matters is the NET acceleration over the averaging window,
// as a fitted line v(t) over the point; UNC_J_REL of it remains. Until 2026-11-29 a point was
// valid up to DVDT_CONST_KMH_PER_S / UNC_J_REL (then 0.2 km/h/s); since then settling and the
// point share one limit (below). Before 2026-11-24 the gate was STEADY_DVDT_KMH_S (0.3 km/h/s
// peak value), which would have been 51 % of the signal.
constexpr float DVDT_CONST_KMH_PER_S = 0.010f;
// [calc 2026-11-29] Settling ends only when the net dv/dt over the SETTLE_STEADY_MS window (line
// fit) is below the "constant" limit, so the points no longer lean on the J*dw/dt correction
// (run 2026-11-28-2011: 0.03 km/h/s, correction up to 4.7 % of M). calc/settle.h.
constexpr float SETTLE_DVDT_KMH_S = DVDT_CONST_KMH_PER_S;
// [spec 2026-11-29] A point is valid up to this multiple of the settle limit: the same limit, with
// some room so noise in the fit does not throw points away (external review: before, the point
// allowed DVDT_CONST / UNC_J_REL = 0.2 km/h/s, twenty times the settle limit).
constexpr float POINT_DVDT_HYST = 2.0f;
constexpr float POINT_DVDT_NET_MAX_KMH_S = SETTLE_DVDT_KMH_S * POINT_DVDT_HYST;   // [calc] baseline run (wheel lifted) only since 2026-12-13
// [spec 2026-12-13, builder and Julian Kraft] A point of the measurement run is valid while the
// residual of its inertia correction, UNC_J_REL * |J*dw/dt| / |M|, stays below this fraction of M
// (calc/settle.h pointValid). Replaces the fixed dv/dt limit there: at 65 km/h the SX-R lost points
// at -0.024 km/h/s whose residual was 0.09 % (2026-12-12).
constexpr float POINT_INERT_RESID_MAX = 0.002f;
// [est 2026-11-29] Baseline run (wheel lifted): the signal is smaller (idle loss only, and the
// baseline carries the loss model A0/B0), so settle and point limits are this fraction of the
// above. Check at the stand how long settling then takes.
constexpr float BASELINE_DVDT_REL = 0.5f;
// [est] Net dv/dt of a point (state.cpp RevStats): a line needs at least POINT_DVDT_MIN_N samples
// and a time variance of POINT_DVDT_VAR_MIN_S2 (T^2/12: about 0.5 s of data); otherwise unknown.
constexpr uint8_t POINT_DVDT_MIN_N      = 10;
constexpr float   POINT_DVDT_VAR_MIN_S2 = 0.02f;

// [spec] Standard wheel load: 42.5 kg, as in the published Crr database.
// Only a suggested value for operation — the actual load is measured
// or entered via the command 'l<value>' and enters Crr LINEARLY.
constexpr float STANDARD_LOAD_N = 416.9f;
// WHEEL LOAD FROM THE LEVER BALANCE (docs/08-stand.md §5, docs/09 §5.2). The swing arm carries
// wheel and arm (empty weight, weighed at the axle) and a sliding weight hanging at b from the
// pivot; the wheel arm is a. Then
//     N = (m_empty + m_weight * b / a) * g
// The firmware calculates this from the position b that the operator enters in the run
// (tape measure on the beam, zero at the pivot axis). A measurement with the hanging scale at
// the axle may override the value and thereby checks the lever model.
// [meas 2026-11-23] 7.2 kg empty, 10.4 kg sliding weight, a = 20.2 cm, b = 84 cm -> 50.4 kg.
// [meas 2026-11-26, builder] 10.46 kg sliding weight, a = 20.5 cm, b = 84 cm, fork preload
// 1.7 kg at 84 cm (= 6.97 kg at the axle) -> 49.8 kg.
// All three can be overridden at runtime (settings.h, Setup -> Wheel load).
constexpr float LOAD_EMPTY_KG     = 6.97f;   // [meas] wheel, arm and fork at the axle, without sliding weight: 1.7 kg at 84 cm x 0.84 / 0.205 (2026-11-26; 7.2 weighed until then)
constexpr float LOAD_WEIGHT_KG    = 10.46f;  // [meas] sliding weight (2026-11-26; 10.4 until then)
constexpr float LOAD_ARM_A_M      = 0.205f;  // [meas] pivot -> wheel axle, horizontal (2026-11-26; 0.202 until then)
constexpr float LOAD_POS_DEFAULT_M = 0.84f;  // [meas] position of the sliding weight as of 2026-11-23
// [meas 2026-12-01, builder] Load at the axle WITHOUT the wheel, hanging scale, lever as set on
// 2026-11-26 (sliding weight at 84 cm): 47.72 kg. The wheel load of a run is this plus the weighed
// wheel of its profile (docs/06-open-questions.md E4). Every run until 2026-12-01 had 49.8 kg
// entered (lever model incl. one wheel); tools/sync_runs.py re-evaluates them with this value
// (report_pdf --load0). Until
// 2026-12-02 the stand itself still ran with the old 49.8 kg (value never set there); since then this
// is its default, Setup -> Load without wheel (An<kg>) overrides it.
constexpr float LOAD_NO_WHEEL_KG  = 47.72f;
// [calc] Default for settings::loadN, from the four values above: 488.7 N = 49.8 kg.
constexpr float LOAD_DEFAULT_N = (LOAD_EMPTY_KG + LOAD_WEIGHT_KG * LOAD_POS_DEFAULT_M / LOAD_ARM_A_M) * GRAVITY_MS2;

// [est] PLAUSIBILITY of entered settings (settings.cpp). Deliberately wide: they catch typos by
// powers of ten, not the design.
constexpr float DRUM_CIRC_MIN_M   = 0.30f;
constexpr float DRUM_CIRC_MAX_M   = 6.00f;
constexpr float TORQUE_ARM_MIN_M  = 0.005f;
constexpr float TORQUE_ARM_MAX_M  = 1.00f;
constexpr float LOADCELL_NPC_MAX  = 10.0f;    // N per count
constexpr float IDLE_A0_MAX_NM    = 20.0f;    // |A0|
constexpr float IDLE_B0_MAX       = 0.1f;     // |B0|, Nm/(rad/s)^2
constexpr float WHEEL_A1_MAX_NM   = 5.0f;     // |A1|
constexpr float WHEEL_B1_MAX      = 0.1f;     // |B1|, Nm/(rad/s)^2
constexpr float WHEEL_MASS_MIN_KG = 0.3f;
constexpr float WHEEL_MASS_MAX_KG = 10.0f;
constexpr float LOAD_ENTRY_TOL_KG = 0.05f;    // [spec] a load sent back unchanged by step 1 (one decimal shown) stays load without wheel + wheel
constexpr float LOAD_MASS_MAX_KG  = 100.0f;   // empty weight and sliding weight of the lever balance
constexpr float LOAD_ARM_MIN_M    = 0.02f;
constexpr float LOAD_ARM_MAX_M    = 2.0f;
constexpr float LOAD_POS_MAX_M    = 3.0f;     // position of the sliding weight
constexpr float LOAD_MAX_N        = 5000.0f;

// [spec] Design upper limit of the rolling resistance coefficient. The test stand is
// intended for fast road tires, not for MTB: the slowest tire envisaged
// is the Continental Contact Urban at 18.4 W, i.e. Crr 0.00552. 0.007 gives
// 27 % headroom above it. The earlier 0.015 was the MTB limit and made the lever arm unnecessarily long
// and thus the signal unnecessarily small.
constexpr float CRR_DESIGN_MAX = 0.007f;

// ------------------------------------------------------ Safety limits

constexpr float MAX_FORCE_N = 45.0f;          // [spec] 92 % of cell full scale (5 kg), ABSOLUTE load on the cell
// [meas+est] Static preload of the cell that the zero hides: the arm alone pulls 900 g
// (builder 2026-11-28), taken as 1.0 kg with the stirrup and a margin (builder). Since
// 2026-11-28 the force limit and the acceleration limit add it to the tared force, so they
// act on the real cell load; before, the cell could reach 45 N + 8.8 N = 110 % FS unnoticed.
constexpr float CELL_PRELOAD_N = 1.0f * GRAVITY_MS2;
// [spec 2026-11-23] 3 km/h margin above V_MAX_KMH: the top plateau lies AT
// V_MAX, and 1 km/h overshoot aborted the idle run there as "speed limit".
constexpr float OVERSPEED_MARGIN_KMH = 3.0f;
// [calc] DERIVED, not hard-coded: the limit means "V_MAX_KMH + OVERSPEED_MARGIN_KMH at the
// drum surface" and must follow the circumference. The old fixed value 333 applied to the
// planned Ø 955 drum; on the built Ø 933 drum it would already have tripped at 58.4 km/h,
// i.e. in the middle of the top measurement plateau.
// At U = 2.934 m (drum 2.0) and 100 + 3 km/h it is 585 rpm (604 at the 2.842 m of drum 1.x).
// Raise V_MAX_KMH only per docs/07-safety.md §5.
// Since 2026-12-08 the firmware checks V_MAX_KMH + OVERSPEED_MARGIN_KMH at the surface with the SET
// circumference (state.cpp); this rpm (drum 2.0) only gives VESC_ERPM_MAX, the setpoint limit of the
// hand tool tools/vesc_console.py. The controller itself has no speed cap (l_max_erpm 100000,
// hardware/vesc-config-fw7.01/mcconf.xml); the motor reaches about 763 rpm at full duty and 40 V.
constexpr float MAX_DRUM_RPM = (V_MAX_KMH + OVERSPEED_MARGIN_KMH) * KMH_TO_MS / DRUM_CIRCUMFERENCE_M * 60.0f;
constexpr uint32_t FAULT_SETTLE_MS = 500;     // [est] debouncing of the fault criteria
// SAFETY LIMIT [est 2026-12-07]. Supply lost: the bus below this while the drum turns. Builder unplugged
// the supply with the drum turning and nothing braked: the motor, generating through the controller's
// FET diodes, kept the bus at about 8 V (30 km/h) to 28 V (100 km/h, flux linkage), enough for the 5 V
// buck, the ESP32 and the held relays. Below the drive's hold voltage (SPEEDCTL_ACCEL_VIN_HOLD_V
// 33 V) and the controller's cut (32 V), above the generated voltage up to V_MAX_KMH.
// Controller silent while the drum turns counts the same (it shuts down on a low bus).
constexpr float SUPPLY_LOST_V = 28.0f;
// STANDSTILL. [spec, builder 2026-11-25] Below STANDSTILL_KMH the drum is stationary.
// ONE number for everything that needs standstill: FAULT clears, tare and acknowledgement
// allowed, relay brake pulls in again, STOP ends, start window, "driving but not
// turning", turning backwards. Until 2026-11-25 this was 0.05 1/s (0.5 km/h) here, and
// five files had their own numbers between 0.3 and 1 km/h. 1 km/h until 2026-11-29, then
// 3 km/h (builder): the drum then holds 3.3 J, little rest energy, and waiting for the last
// km/h of the coast-down goes.
constexpr float    STANDSTILL_KMH  = 3.0f;
constexpr float    STANDSTILL_RPS  = STANDSTILL_KMH * KMH_TO_MS / DRUM_CIRCUMFERENCE_M;  // [calc] 0.284 1/s at U = 2.934 m
constexpr float    STANDSTILL_RPM  = STANDSTILL_RPS * 60.0f;                       // [calc] 17.6 rpm, for controller speeds
// [est] STRICT standstill, the exception to STANDSTILL_KMH: the relay pulse test (relaytest.cpp)
// and the console file transfer (blocks the main loop) need the drum really still.
constexpr float    STILL_STRICT_KMH = 0.5f;
constexpr uint32_t FAULT_CLEAR_STILL_MS = 2000; // [est] after this long at standstill a FAULT clears by itself
// [est] Duty cycle from which "driving but not turning" is a finding and not
// noise. On 2026-11-18 the drum stood still at duty 0.045 and 2.5 A motor current
// — that is commutation, not load (docs/04-hardware.md §11). Without dedicated
// drum marks this is the only way to detect standstill despite a setpoint.
// [meas 2026-11-23] Under 494 N wheel load the drum only breaks away at duty 0.139
// with 8.3 A. 0.05 was the value without load and aborted every measurement run before
// the drive even had a chance. 0.20 lies above it with reserve; the
// commutation fault (6.6 A at 0.114, no rotation) is thus detected a few
// seconds later, but detected.
constexpr float STALL_DUTY_MIN = 0.20f;   // [est] above the measured breakaway duty 0.139
// DETECTING THE EMERGENCY STOP. The manual emergency stop disconnects the motor from the
// controller via three relays and shorts it; controller, ESP32 and operation stay powered. There
// is no feedback — the case is recognisable by the CURRENT: with the motor, a
// stationary drive at an applied duty cycle draws several amperes (6.6 A at 0.11 on
// 2026-11-23), without the motor only the measurement noise of the controller.
// [est] Check: trigger the emergency stop, v15, read Imot in the live telemetry (command j);
// it must stay below this limit.
// Duty cycle from which the emergency stop detection checks at all. NOT STALL_DUTY_MIN:
// that rose to 0.20 on 2026-11-23 (breakaway under load), and with it the
// detection was blind below about 30 km/h -- at 15 km/h the duty cycle is around 0.10,
// at 28.8 around 0.19. A motor on the controller draws more than ESTOP_IMOT_MAX_A at
// any duty cycle above 0.05 as soon as it delivers torque; the speed and
// deceleration conditions catch the idle case. [est]
constexpr float    ESTOP_DUTY_MIN   = 0.05f;
constexpr float    ESTOP_IMOT_MAX_A = 0.3f;
// Current alone is NOT enough: at a constant 28 km/h the motor drew only 0.2 A
// (2026-11-23), that is idling, not an emergency stop. In addition the speed must be clearly
// below the one that the duty cycle implies via voltage (no-load curve
// MOTOR_NO_LOAD_RPM_PER_V): a connected motor that turns slower than
// its voltage demands necessarily draws current. After the emergency stop the
// drum coasts down, the duty cycle remains, the gap grows -- from 28 km/h within
// a few seconds. [est] 0.6: below 60 % of the no-load speed for the duty cycle.
constexpr float    ESTOP_SPEED_RATIO = 0.6f;
// Second, faster path: the drum gets SLOWER without current flowing,
// and the setpoint is not currently being lowered. A connected motor immediately draws current
// when the speed drops under a constant duty cycle. Measured after the
// emergency stop from 28 km/h: about 3 km/h/s; the control oscillates with 0.1...0.2 km/h/s.
constexpr float    ESTOP_DECEL_KMH_S = 0.5f;   // [est]
// [est] "The setpoint is being lowered" for the deceleration path: the ramp lies more than this
// above the target. Below it a finished ramp-down would mask an emergency stop.
constexpr float    ESTOP_RAMPDOWN_HYST_KMH = 0.1f;

// ------------------------------------------------- Live measurement only when steady
// Loss power and Crr are ONLY displayed when the run is steady: during
// acceleration J*dw/dt is in the torque, during settling it oscillates. Steady
// means: drive running, actual value close to setpoint, acceleration small, and that
// for STEADY_HOLD_MS. Then it is averaged over LIVE_WINDOW_MS (moving, like the
// wheel circumference). [est] 2026-11-23
// Since the evening of 2026-11-24 the NET acceleration over the averaging window counts
// (fitted line, as for the measurement point), not the instantaneous value: the speed
// calculated from the controller jitters by +-0.1 km/h between two polls at 30 km/h,
// the instantaneous value constantly broke the 0.3 km/h/s gate and cleared the window --
// which is why the warm-up never showed power and Crr.
constexpr float    STEADY_DVDT_KMH_S = 0.3f;    // |dv/dt| NET over the window below this counts as steady
constexpr float    STEADY_TOL_KMH    = 1.0f;    // |actual - setpoint| below this
constexpr uint32_t STEADY_HOLD_MS    = 2000;    // must be steady this long before the window fills
constexpr uint32_t LIVE_WINDOW_MS    = 5000;    // averaging window, up to 400 cell values
constexpr uint8_t  LIVE_MIN_N        = 3;       // [est] fewer values in the window are not an average
// LOAD ARM ON ITS STOP (calc/armcheck.h, 2026-11-29): at steady speed the raw cell torque over
// ARM_WINDOW_MS against kt·I_motor. Outside [ARM_RATIO_MIN, ARM_RATIO_MAX] for ARM_BAD_WINDOWS
// windows in a row: warning W25, measuring points outside the band invalid. Below ARM_MIN_A
// not judged (cogging, no-load points). Origin: run 2026-11-29-1615 0.81 on the stop, 0.96-0.98
// freed; points.csv of all runs 2026-11-28/29 with I > 2 A: 0.98-1.12, each run within +-3 %.
constexpr uint32_t ARM_WINDOW_MS     = 20000;   // [est] window of the comparison
constexpr float    ARM_MIN_A         = 2.0f;    // [est] below this motor current no judgement
constexpr float    ARM_RATIO_MIN     = 0.90f;   // [est] between 0.81 (on the stop) and 0.98 (lowest good run)
constexpr float    ARM_RATIO_MAX     = 1.25f;   // [est] guard above 1.12 (highest good run); nothing seen above yet
constexpr uint8_t  ARM_BAD_WINDOWS   = 2;       // [est] windows in a row before W25 (40 s)
// END-STOP TEST in every spin-up, manual too (calc/armcheck.h StopTest, builder 2026-12-03).
// Replayed over the raw logs (about 200 spin-ups); every spin-up reached 82-85 % of the cell's full scale
// (SPEEDCTL_ACCEL_FORCE_N, 85 % until 2026-12-03, now 81-90 %), a stop above that never disturbs:
// MAX_FORCE_N ends the drive at 92 %.
constexpr float    STOPTEST_MIN_A     = 4.0f;    // [est] judged above this motor current; a spin-up runs at about 6 A
constexpr uint32_t STOPTEST_BLOCK_MS  = 3000;    // [est] block of the comparison
constexpr float    STOPTEST_RATIO_MIN = 0.95f;   // [est] between 0.85 (run 1615, on the stop, second block) and 0.98 (lowest good block)
constexpr uint8_t  STOPTEST_BAD_N     = 2;       // [est] blocks in a row below it; fewer blocks in all: not judged
constexpr float    STOPTEST_START_KMH = 3.0f;    // [est] a spin-up: driven and this far below the target
constexpr float    STOPTEST_END_KMH   = 1.0f;    // [est] ... until this far below it (as replayed)
constexpr float    STOPTEST_MIN_KMH   = 2.0f;    // [est] not judged while the drum stands: run 2026-11-28-1319 stood under current at 0.8
constexpr uint32_t LIVE_MIN_MS       = 1500;    // [est] this much of the window must be filled before a value appears (with a browser the main loop sees only 20..40 cell values/s, a fixed count would be random)

// ------------------------------------------------- Loss models (settings.h)
// M_idle(w) = A0 + B0 w^2 from the idle run (wheel lifted, command m0): the firmware
// fits by itself at the end of the run and stores. M_wheel(w_wheel) = A1 + B1 w_wheel^2 from
// the wheel spin-down (command u): J_wheel from the wheel mass, J = WHEEL_J_FACTOR m r^2.
// [est] 0.85 for a 622 wheel, from the literature, docs/08-stand.md §6.
constexpr float   WHEEL_J_FACTOR = 0.85f;
constexpr float   WHEEL_MASS_DEFAULT_KG = 1.5f;  // [spec 2026-11-23] default, weigh at the stand
// [est] Plausible measured J_wheel (settings, bifilar pendulum, console Y, Setup form) and
// period of one bifilar swing in the Setup form.
constexpr float   WHEEL_J_MIN_KGM2 = 0.01f;
constexpr float   WHEEL_J_MAX_KGM2 = 2.0f;
constexpr float   BIFILAR_T_MIN_S  = 0.5f;
constexpr float   BIFILAR_T_MAX_S  = 10.0f;
// [est] A stored wheel model is dropped when J (or, without a measured J, the mass) changes by more
// than this: the UI recomputes J on every save and the flash keeps 5 decimals (calc/wheelmodel.h).
constexpr float   WHEEL_MODEL_STALE_REL = 0.005f;
// Assistant spin-down + idle (state.h): drum to this speed, lift the
// wheel; the slip reveals the lifting, after that the wheel spins down freely and
// the drum drives the idle plateaus. [spec] 40 km/h: high enough for
// a long spin-down, still liftable by hand.
constexpr float   WIZ_KMH = 40.0f;
constexpr float   WIZ_SLIP_RATIO = 0.90f;        // [est] below this the wheel counts as lifted
constexpr float   WIZ_TOL_KMH = 1.0f;           // [est] this close to WIZ_KMH counts as "there"
constexpr float   WIZ_WHEEL_MIN_RPS = 0.5f;     // [est] below this the wheel is not turning along, do not form a ratio
constexpr float   WIZ_DRUM_MIN_RPS  = 0.5f;     // [est] the same for the drum while waiting for the lift
constexpr uint32_t WIZ_STEADY_MS = 3000;        // [est] this long steady at WIZ_KMH, then lifting is allowed
constexpr uint32_t WIZ_LIFT_CONFIRM_MS = 500;
// Wheel lift by actuator (lift.h, calc/lift.h, builder 2026-12-08). The actuator has no position
// output: a move counts as done after the travel time set in Setup, margin included (builder
// 2026-12-09: one time, no separate buffer; the end switches stop it before). Whether the wheel touches is told by the wheel against the drum
// (speedctl::wheelOnDrum) while the drum turns.
constexpr float    LIFT_TRAVEL_MIN_S  = 1.0f;    // [est] plausible travel time set in Setup
constexpr float    LIFT_TRAVEL_MAX_S  = 120.0f;  // [est]
constexpr uint32_t LIFT_REVERSE_MS    = 300;     // [est] both relays released before the other one pulls in
// Starting the loaded drum (breakaway, logbook 2026-11-28): the drum runs up to LIFT_LOWER_KMH with
// the wheel lifted, then the wheel is lowered, then on to the target.
constexpr float    LIFT_LOWER_KMH     = 10.0f;   // [spec] builder 2026-11-28 / 2026-12-08
constexpr float    LIFT_LOWER_TOL_KMH = 1.0f;    // [est] this close to LIFT_LOWER_KMH: lower
constexpr float    LIFT_SEE_KMH       = 3.0f;    // [est] drum at least this fast: the wheel against the drum tells contact
constexpr uint32_t LIFT_CONTACT_MS    = 5000;    // [est] lowered but not rolling at drum speed (or lifted but still rolling) this long after the move: fault
constexpr uint32_t LIFT_FREE_TIMEOUT_MS = 30000; // [est] lifted, but the wheel still not slower than the drum (WIZ_SLIP_RATIO): fault
// Before the run the AirSpy reports only once the wheel turns (2026-11-29): with the lift the
// stand turns it itself (wheel lowered onto the drum at LIFT_LOWER_KMH) until a value comes.
constexpr uint32_t LIFT_AIRSPY_TIMEOUT_MS = 90000;   // [est] rolling on the drum this long without a value: give up, pressure by hand (counts from contact since 2026-12-10)
constexpr uint8_t SPINDOWN_MIN_REVS = 30;       // [est] fewer is not a fit
constexpr uint8_t SPINDOWN_MIN_FIT_N = 4;       // [spec] points of the fit at least: three unknowns plus one
constexpr float   SPINDOWN_MIN_DT_S  = 1e-3f;   // [est] a shorter wheel interval is not a point (glitch)
constexpr float   SPINDOWN_MIN_KMH  = 5.0f;     // [est] the spin-down ends below this; standstill takes forever
constexpr float   WHEEL_MISS_TOL    = 0.15f;    // [est] a wheel interval within this fraction of k times the one before (k >= 2) spans k marks: k-1 pulses missed (lifted wheel, 2026-12-11; calc/missedmark.h)
// [est] A fit whose residual exceeds this is rejected: the clean spin-down of 2026-11-26
// (run 2026-11-26-1542, replayed with the wheel echo filter) left 0.043 rad/s, the same
// data with one phantom pulse 32.8 rad/s.
constexpr float   SPINDOWN_RESID_MAX_RADS = 0.5f;
// SLOWING DOWN = BRAKING. If the setpoint is below the actual value, the duty cycle is
// not lowered -- in FOC that is regeneration into the bus, and the
// power supply absorbs nothing: 43.8 V, fault 1 on the step 40 -> 15 km/h on
// 2026-11-23 (docs/07-safety.md §3.1). Instead brake current
// VESC_BRAKE_CURRENT_STOP until just above the setpoint, then drive again.
// BRAKING WITH THE POWER SUPPLY ON THE BUS (source code finding FW 7.01, docs/07-safety.md
// §3.2d). Every brake entry from motion passes through the regeneration zone
// 0 < |I| < I_short: with the motor enabled, the controller tracks the back EMF as
// duty cycle and therefore never jumps directly into the short circuit. The surge
// lasts milliseconds, the overvoltage fault trips after 1 to 3 PWM cycles via
// l_max_vin, and its energy grows roughly with the square of the speed.
// Measured 2026-11-23: entry at 54 km/h clean, at 56/58/59 km/h fault 1.
// Above BRAKE_MAX_KMH there is therefore NO braking; instead the controller is released until the
// drum has coasted below it; then once VESC_BRAKE_CURRENT_STOP, which lies above
// the short-circuit current and therefore ends in the short circuit (full_brake_hw).
// Duty cycle 0 is NOT a way out: PI ramp with up to 20 A regeneration.
// l_max_erpm_fbrake(_cc) only acts in the BLDC code, not in FOC.
constexpr float   BRAKE_MAX_KMH       = 45.0f;    // [est] 54 ok, 56 not; margin downwards. Raise only in 2-km/h steps while watching vin
constexpr uint32_t BRAKE_FAULT_HOLD_MS = 3000;    // [est] after a controller fault do not brake again for this long (the controller itself discards 500 ms of it)
// RELAY BRAKE (brake.h, docs/04-hardware.md §9.4): EVERY STOP (command s, FAULT,
// end of run) goes via the relays, at any speed: release the controller,
// wait RELAY_DRIVER_OFF_MS (driver off first, then relays -- N2), GPIO40 low ->
// motor shorted until the drum has stood still for RELAY_RELEASE_STILL_MS; then the
// relays pull in again. [spec, builder 2026-11-25] after the brake comparison from
// 35.9 km/h: controller at 20 A and relay short circuit decelerate the same (2.8 km/h/s),
// because 20 A lies above the short-circuit current and the controller ends in the short circuit. The
// relays can do the same without regeneration and without controller faults, at any speed.
// Until then a threshold of 40 km/h applied (RELAY_BRAKE_ABOVE_KMH), below which
// the controller braked. The controller now only brakes DESCENTS IN THE RUN (setpoint lowered), below
// BRAKE_MAX_KMH. Without RELAY_BRAKE_WIRED a stop brakes via the controller as before.
constexpr bool     RELAY_BRAKE_WIRED      = true;   // [spec] coil chain, emergency stop and Q1 wired per §9.1 on 2026-11-25
constexpr uint32_t RELAY_DRIVER_OFF_MS    = 100;    // [est] controller released -> relays drop; one UART command and one controller cycle are milliseconds, 100 is reserve
constexpr uint32_t RELAY_SETTLE_MS        = 100;    // [est] after pulling in, do not drive for this long, contacts finish bouncing
// [est] Relay pulse test (relaytest.h, console X<n>): length of the quiet window and of the
// window after the brake command. 2000 ms covers drop (RELAY_DRIVER_OFF_MS) and pull-in
// (RELAY_RELEASE_STILL_MS after standstill) of one cycle.
constexpr uint32_t RELAYTEST_WIN_MS       = 2000;
constexpr uint8_t  RELAYTEST_MAX_CYCLES   = 20;     // [est] console X<n>: n is clamped to 1 .. this
constexpr uint32_t RELAY_RELEASE_STILL_MS = 1000;   // [est] this long at standstill, then the relays pull in again
// [est] IDLE DROP (builder 2026-12-23: the pauses in Manual where nothing happens): drum standing and nothing
// driving (no run, bleed test, drive mode, drum learning or relay test) for this long -> the relays drop, saving the coils'
// 140 mA, the motor shorted meanwhile. After a stop they stay dropped. A drive pulls them in and waits
// RELAY_SETTLE_MS released before its first output (speedctl.cpp); a run holds them from step 1.
constexpr uint32_t RELAY_IDLE_DROP_MS     = 2000;
// REJECTED 2026-11-25: descents in the run via the relays, pulling in before the ramp target.
// The weighing arm rattled considerably on opening and closing, mechanically unusable
// (builder). Rule since then: braking is always FULL -- a stop via the relays down
// to standstill, a descent via the controller at 20 A below BRAKE_MAX_KMH, above that
// coasting. Nothing in between.

// GUIDED MEASUREMENT RUN (run.h, docs/11-review.md §2 and §3).
constexpr bool     RUN_SERIES_DEFAULT = true;  // [spec] builder 2026-12-12: a new run has the pressure series ticked, every Setup speed and an empty start (the tire as is) ...
constexpr float    RUN_SERIES_END_BAR = 3.0f;  // [spec] ... and this end pressure (with the valve servo set up; else empty = by hand)
constexpr uint32_t RUN_HIST_MS    = 2000;      // [spec] builder 2026-12-12: pressure and drum speed of the open run sampled this often ...
constexpr uint16_t RUN_HIST_N     = 1800;      // [spec] ... the last this many (60 min), shown as a chart in the run window when a step stops (/api/runhist)
constexpr uint16_t RUN_HIST_SEND_N = 300;      // [spec] at most this many points to the page (every k-th, the last always)
constexpr uint8_t  RUN_SERIES_MAX = 8;        // [spec] pressures per series (each a run record in the PSRAM, about 19 kB)
constexpr uint8_t  RUN_REF_ONLY_POINTS = 9;   // [spec] reference speed only: one block instead of reference + plateau + reference (3 x 3), thirds for the drift (2026-11-30)
constexpr uint8_t  RUN_POINTS_PER_PLATEAU = 3;    // [spec] R4: scatter per plateau from three points of AVG_REVS_PER_POINT each
// STOP of the load cell (docs/08-stand.md §7.5): the arm is pressed by hand against the
// stop; the peak must lie ABOVE full scale (otherwise the stop limits within the
// measuring range) and BELOW the permissible overload of the cell (150 % FS).
constexpr float    RUN_STOP_MIN_PCT  = 100.0f;    // [spec] below this the stop engages too early
constexpr uint32_t RUN_TARE_SETTLE_MS = 300;      // [est] wait this long after the tare before the zero check starts
constexpr uint32_t RUN_WARM_LIVE_MAX_MS = 60000;  // [est] an older live value does not go into the warm-up table
constexpr float    RUN_STOP_MAX_PCT  = 140.0f;    // [spec] above this it does not protect the cell (cell: 150 % permissible)
constexpr float    RUN_STOP_BAR_PCT  = 160.0f;    // [spec] scale end of the bar in the web UI
constexpr float    LOADCELL_OVERLOAD_PCT = 150.0f; // [est] permissible overload of the cell, % FS (docs/08-stand.md §7.5; nameplate not read)
// Measuring range of the torque signal (tire + idle losses) for the green band of the
// utilization scale under Manual (2026-11-26); in % via the torque arm and full scale.
constexpr float    MEAS_TORQUE_MIN_NM = 0.5f;     // [calc] docs/09-measurement-theory.md §5: signal 0.5 to 1.4 Nm
constexpr float    MEAS_TORQUE_MAX_NM = 1.4f;     // [calc] same source, upper end
// [est] Idle-loss points per speed in the pre- and post-run (2026-11-26): W08 compares
// their means. With one point each, run 2026-11-26-1542 compared single values whose
// difference lay within the noise of one point.
constexpr uint8_t  RUN_BASELINE_POINTS = 2;
constexpr float    RUN_DRIFT_LIMIT_N = 0.04f;     // [calc] docs/09-measurement-theory.md §8.8: pre-/post-run on F_roll, above this W08 (0.02 N until 2026-11-30)
constexpr float    RUN_ANCHOR_WARN_N = 0.03f;     // [est] anchor drift on F_roll (reference point before and after the plateaus), above this W04
// ZERO POINT, checked twice (docs/11-review.md K2, W6):
//  - after zeroing, turn the drum on by a quarter turn by hand and
//    read again. If the raw value differs, something held the rotor against the cogging torque
//    (wheel on the drum), and the offset contains the cogging torque at that angle.
//  - after the spin-down, wheel lifted, drum stationary: the cell must show the offset
//    again. What is missing is drift of cell, cable or preload over the run.
// Both referred to F_roll. The limit is DELIBERATELY WIDER than the drift criterion
// (0.02 N): at standstill the static friction of the pillow-block bearings holds the rotor against the
// cogging torque, and that much cogging torque (0.01 to 0.02 Nm, on F_roll 0.02 to 0.05 N)
// remains as offset depending on the angle; plus slow noise. Both cancel out
// in Crr (tare is in idle AND measurement) or average out when turning.
// The standstill checks are meant to catch gross errors: cable touching, arm at the stop,
// something pressing. The fine check is pre-run versus post-run (RUN_DRIFT_LIMIT_N).
// On 2026-11-24 the quarter turn gave +0.05 and +0.10 N: motor bearings (between
// rotor and stator) and pillow-block bearings together hold about 0.05 Nm of cogging torque, that
// is 0.1 N on F_roll -- the natural fuzziness of a standstill zero point
// on this machine. Beyond that means: something is holding the arm.
constexpr float    RUN_ZERO_LIMIT_N  = 0.25f;     // [est] above this W13 or W14
// [est] Tread thickness entered in the run header (mm, as entered): outside this range it is unknown.
constexpr float    TREAD_MIN_MM = 0.1f;
constexpr float    TREAD_MAX_MM = 20.0f;

// [spec] Online copy of a run's report (2026-11-28, builder): vmrr.de/logs/<run id>, as a line in
// protocol.md and as the QR code in report.pdf. A macro, so it joins string literals.
#define REPORT_URL_BASE "https://vmrr.de/logs/"
constexpr uint32_t RUN_ZERO_AVG_MS   = 2000;      // [est] averaging time of the zero checks
// Drum really at rest before a zero is read (calc/reststill.h, builder 2026-12-24): "Drum still" comes at
// STANDSTILL_KMH, the coast-down 2026-12-24-082551 turned 8 s longer under the shorted motor and the cell
// was off by 0.1 to 0.5 Nm for 13 s. [est] No drum mark for REST_QUIET_MS (one every 2.6 s at
// STILL_STRICT_KMH), then the cell means of consecutive REST_WIN_MS windows within REST_STEP_NM,
// REST_STEADY_N times in a row ([meas] at rest 2026-12-24 within 0.0026 Nm, settling 0.008 Nm and more).
// [est] After REST_WAIT_MAX_MS the zero is read anyway and the note says so.
constexpr uint32_t REST_QUIET_MS     = 4000;
constexpr uint32_t REST_WIN_MS       = 1000;
constexpr float    REST_STEP_NM      = 0.004f;
constexpr int      REST_STEADY_N     = 2;
constexpr uint32_t REST_WAIT_MAX_MS  = 30000;
// [est] Quarter-turn zero check, dropped from the firmware 2026-11-28; only tools/fake_stand.py
// still reads it.
constexpr float    RUN_TURN_DEG       = 90.0f;
// Console only (Z): zero by spinning the drum forwards and backwards (autozero.h), restored
// 2026-11-28 (builder) to compare it against the zero at rest. Not used by calibration or run.
// Kept (review 2026-12-06); the crawl drive it uses is gated like every drive: shutdown
// criteria and dead-man check (docs/07-safety.md §4).
// Automatic zero with the drum motor: the drum runs at AZ_SPIN_KMH, first in the
// measuring direction, then against it; the cell is averaged over AZ_SPIN_REVS whole
// revolutions each. Mean of the two = zero, half the difference = drum friction.
// [spec] speed: builder 2026-11-27. [est] the rest.
constexpr uint8_t  AZ_POSITIONS        = 2;        // [est] readings: +, - (even, alternating)
constexpr float    AZ_SPIN_KMH         = 10.0f;    // [spec]
constexpr uint8_t  AZ_SPIN_REVS        = 5;
constexpr float    AZ_SPIN_TOL_KMH     = 1.0f;
constexpr uint32_t AZ_SPIN_STEADY_MS   = 3000;
constexpr float    AZ_SPIN_DRIFT_KMH   = 0.05f;    // [est] first vs last revolution of a reading; more = read again
constexpr float    AZ_MIN_WINDOW_S     = 0.2f;     // [est] shorter between first and last revolution: no inertia correction
constexpr uint32_t AZ_POS_TIMEOUT_MS   = 60000;
constexpr uint32_t AZ_WHEEL_PULSES_MAX = 1;
// Crawl drive (speedctl::crawl). [spec] CRAWL_KMH_MAX: builder 2026-11-27.
// [est] duty limit, ramp, trim gain, overspeed factor that ends the crawl.
constexpr float    CRAWL_KMH_MAX        = 15.0f;   // [spec]
constexpr float    CRAWL_DUTY_MAX       = 0.15f;
constexpr float    CRAWL_RAMP_PER_S     = 0.02f;
constexpr float    CRAWL_TRIM_PER_KMH_S = 0.002f;
constexpr float    CRAWL_MAX_FACTOR     = 1.5f;
// Type B components of the uncertainty per point (R9), relative. Origin docs/03-parameters.md.
constexpr float    UNC_K_REL     = 0.002f;        // [est] calibration factor: weights, averaging, linearity
constexpr float    UNC_ARM_REL   = 0.0012f;       // [est] TORQUE_ARM_M: 0.1 mm on 84 mm (direct calibration since 2026-11-28)
constexpr float    UNC_N_REL     = 0.005f;        // [est] wheel load: hanging scale on the gantry, arm position
constexpr float    UNC_P_REL     = 0.010f;        // [est] tire pressure: gauge +-0.1 bar or AirSpy offset, at ~8 %/bar Crr sensitivity
constexpr float    UNC_BEARING_REL = 0.0065f;     // [calc] load-dependent drum bearing share 4.7 mNm (docs/06 A11), not corrected
constexpr float    UNC_WHEEL_REL   = 0.005f;        // [calc] J_wheel MEASURED (bifilar +-1.5 %) -> 0.52 % of M_tire (docs/09 §3.2)
constexpr float    UNC_WHEEL_EST_REL = 0.035f;      // [calc] J_wheel only from WHEEL_J_FACTOR (+-10 %): 10 % of 0.25 Nm = 3.5 % of the racing-tire signal
// Added after the review of vmrr.de (2026-11-30, docs/11-review.md §8):
constexpr float    UNC_REMOUNT_REL = 0.0115f;      // [meas] reproducibility after remounting the wheel: s of the valid repeat pair 1319/1806 (docs/03)
constexpr unsigned UNC_REMOUNT_DOF = 1;            // [meas] its degrees of freedom: one pair
constexpr float    UNC_DRIFT_FRAC  = 0.5f;         // [est] u of the drift normalisation as a fraction of |k - 1| (correction known to about half)
// Calibration range (docs/06-open-questions.md C8): direct calibration up to 2 kg = 19.6 N since
// 2026-12-02 (1 kg before), factor confirmed. The cell sees 14-23 N at about 49 kg wheel load, about
// 6-19 N on stand revision 0.4. Forces above the largest calibration load are not in the budget.
// DESCENT IN THE RUN. [spec, builder 2026-11-25] Brake fully or not at all, the
// controller never brakes (regeneration, fault 1). If the actual value is SPEEDCTL_COAST_ABOVE_KMH
// above the setpoint, the controller is released, and then:
//   1. IS IT WORTH IT? Coast-down time to the setpoint from the loss model (idle, wheel) and
//      the learned drum inertia (settings::drumJKgm2). Below DESCENT_MIN_COAST_S it only coasts.
//   2. BRAKE: let the relays drop ONCE, fully.
//   3. RELEASE: when the actual value is at setpoint + lead. Lead = measured deceleration times
//      DESCENT_RELEASE_LATENCY_S plus DESCENT_COAST_REMAIN_KMH, which are deliberately
//      coasted. Pull in the relays ONCE.
//   4. COAST down to setpoint + SPEEDCTL_COAST_UNTIL_KMH, then the controller takes over again.
// At most ONE brake application per setpoint -- every application knocks the weighing arm. On
// the afternoon of 2026-11-25 a bug made the relays switch 26 times: the
// abort condition read the speed from the controller, and with the motor shorted it sees
// 0 rpm. Therefore the speed here is taken ONLY from the drum marks
// (revsrc::angleReference()); without marks there is no braking, only coasting.
constexpr float   DESCENT_MIN_COAST_S        = 5.0f;  // [est] a shorter coast-down is not worth a brake knock
constexpr int     DESCENT_COAST_STEPS        = 8;     // [est] speed steps of the coast-down time integral (midpoint rule)
constexpr float   DESCENT_RELEASE_LATENCY_S  = 0.15f; // [est] loop 20 ms + drop-out time of the short-circuit contacts + lag of the deceleration measurement
constexpr float   DESCENT_COAST_REMAIN_KMH   = 1.5f;  // [est] this much is deliberately coasted after release (~3 s)
constexpr uint32_t DESCENT_HANDOVER_MS       = 2000;  // [est] for this long after release the marks apply for coasting and handover; measured, the controller lagged by 0.5 s
constexpr float   DESCENT_SYNC_TOL_KMH       = 1.0f;  // [est] handover only when controller and mark speed are this close
constexpr float   DESCENT_BRAKE_DECEL_KMH_S  = 2.8f;  // [meas] relay brake from 35.9 km/h, 30 -> 10 km/h (2026-11-25); as long as no own measurement exists
constexpr float   SPEEDCTL_COAST_ABOVE_KMH = 2.0f;   // [est] from this much above setpoint it coasts
constexpr float   SPEEDCTL_COAST_UNTIL_KMH = 0.5f;   // [est] down to this much above setpoint
constexpr uint32_t ESTOP_DETECT_MS  = 1000;   // [est] the finding must persist this long
// No emergency-stop feedback input: the switch has no second NC contact, and the
// feedback pin (GPIO 2) was removed on 2026-12-07 (builder). The firmware detects the
// emergency stop only from the missing motor current (ESTOP_* above, speedctl::motorOpen()).

// ---------------------------------------------------------------- Pin assignment
// Board: ESP32-S3-DevKitC-1, module WROOM-1 N16R8. Rationale docs/04-hardware.md §4.
//
// Reserved on this board — do NOT use:
//   GPIO 26…32  SPI flash
//   GPIO 33…37  octal PSRAM (the R8 in the name)
//   GPIO 19, 20 USB D−/D+
//   GPIO 0, 3, 45, 46  strapping
//   GPIO 43, 44 UART0 console
//   GPIO 38     RGB LED of the DevKit
//   GPIO 22…25  do not exist on the S3
// The old assignment came from the classic ESP32 and, with 25/26/27/32/33/34/35/22,
// lay almost entirely on reserved or non-existent pins.
// hardware/gpio_pins.py lists every GPIO from the PIN_* below (hardware/gpio-pins.md).
// The authority is hardware/schematic.py — all peripherals are wired there,
// including the parts the firmware does not touch yet.

constexpr uint8_t PIN_MARK       = 4;   // drum speed marks (interrupt), 8/rev
constexpr uint8_t PIN_WHEEL      = 6;   // speed of the test wheel (interrupt)
constexpr uint8_t PIN_HX711_DOUT = 15;  // HX711 #1 torque, DOUT
constexpr uint8_t PIN_HX711_SCK  = 16;  // HX711 #1 torque, SCK (its own clock since 2026-12-23)
// Wheel load, two cells at the axle (hardware/wheel_load_cells.py), PLANNED 2026-12-23: one HX711 per fork side, each
// with its own clock (a shared one would clock the others' words out while one is read), 80 SPS (RATE cut).
constexpr uint8_t PIN_WLOAD_L_DOUT = 17;   // [spec] HX711 #2 wheel load left (+y), DOUT, planned
constexpr uint8_t PIN_WLOAD_L_SCK  = 1;    // [spec] HX711 #2 wheel load left, SCK, planned
constexpr uint8_t PIN_WLOAD_R_DOUT = 39;   // [spec] HX711 #3 wheel load right (-y), DOUT, planned
constexpr uint8_t PIN_WLOAD_R_SCK  = 47;   // [spec] HX711 #3 wheel load right, SCK, planned
constexpr uint8_t PIN_SD_CS      = 10;  // microSD, chip select (SD contact 1), 10 kOhm pull-up
constexpr uint8_t PIN_DRIVE_TX   = 18;  // UART1 → motor controller
constexpr uint8_t PIN_DRIVE_RX   = 21;  // UART1 ← motor controller
constexpr uint8_t PIN_STATUS_LED = 48;  // [meas] status LED, addressable RGB of the DevKit (v1.0), see below

// The D-pad (GPIO 11…14, 39) was removed on 2026-11-22; since 2026-11-25
// 11…13 carry the microSD.

// microSD on SPI2 (FSPI), since 2026-11-25. These are the pins of the IO-MUX direct connection
// of SPI2 (FSPICS0/FSPID/FSPICLK/FSPIQ) — no detour via the GPIO matrix — and
// at the same time the SPI default of the DevKitC-1. Wiring via a microSD-to-SD
// adapter: docs/04-hardware.md §15, hardware/sd_plan.py.
constexpr uint8_t PIN_SD_MOSI    = 11;  // microSD, MOSI (SD contact 2, CMD/DI)
constexpr uint8_t PIN_SD_SCK     = 12;  // microSD, clock (SD contact 5)
constexpr uint8_t PIN_SD_MISO    = 13;  // microSD, MISO (SD contact 7, DAT0/DO), 10 kOhm pull-up

// Transistor (2N5551) in the coil ground of the brake relays, in series with the emergency stop
// (docs/04-hardware.md §9.1). high = relays pulled in = brake released. 10 kOhm
// base-emitter, so braked during reset.
constexpr uint8_t PIN_BRAKE_RELEASE = 40;   // relay brake: Q1 in the coil ground, high = released

// Servo of the valve bleeder (bleeder.h), reserved 2026-12-03, not wired yet. 10 kOhm to GND, so
// the line is low during reset; the servo has its own 5 V supply, GND in common.
constexpr uint8_t PIN_BLEED_SERVO = 14;   // [spec] valve bleeder servo, PWM 50 Hz

// NO PIN_MOTOR_PTC: the motor's temperature sensor is connected to the TMP input of the
// CONTROLLER, not to the ESP32. The controller limits by itself, the ESP32 reads the value via
// UART (docs/04-hardware.md §11.4). A resistive sensor tolerates only ONE pull-up,
// so there is only one point of evaluation. GPIO 1 thus stays free.
// [TBD] Which sensor type it is remains open (A5) — that only decides which
// curve is set in the VESC Tool, no longer where the wire goes.

// PIN_WLOAD_* are planned and drawn in hardware/schematic.py, but not yet used by the
// firmware. They are listed here so that the assignment is maintained in exactly one place.
//
// Wheel lift (lift.h, builder 2026-12-08): linear actuator DCHOUSE 12 V, 1500 N, 100 mm stroke,
// end switches built in, two wires; its direction by polarity. Two changeover relays form the
// bridge: one relay puts +12 V on the one wire, the other on the other; both released = both
// wires on GND (actuator brakes). Never both: lift.cpp switches one off, waits LIFT_REVERSE_MS,
// then the other.
// Roles as wired (builder 2026-12-13): the stand ran with "Reverse" ticked since 2026-12-09; that direction
// is now the normal one (GPIO 42 raises); the checkbox is gone, the direction is fixed here.
constexpr uint8_t PIN_LIFT_UP   = 42;   // [spec] wheel lift relay "raise", IN2
constexpr uint8_t PIN_LIFT_DOWN = 41;   // [spec] wheel lift relay "lower", IN1
// Relay board: RUNCCI-YUN 2-channel 5 V, optocoupler, SRD-05VDC-SL-C (10 A 30 V DC), trigger level
// by jumper (builder 2026-12-08). Jumper on HIGH: a 3.3 V output cannot switch a low-trigger input
// fed from 5 V off for sure (3.3 V leaves 1.7 V across its LED), and low = released also holds
// through reset with 10 kOhm GPIO to GND.
constexpr bool    LIFT_RELAY_ACTIVE_LOW = false;   // [spec] jumper H
//
// Free (builder 2026-12-23: no motor Hall, no emergency-stop feedback, never an LCD): GPIO 2, 5, 7, 8, 9.

// ------------------------------------------------------- Storage and raw data
// storage.cpp / rawlog.cpp, since 2026-11-25. Rationale docs/10-firmware.md §11.
//
// SPI clock of the microSD. [spec] 10 MHz: flying leads to the adapter tolerate
// less than the default 20 MHz; an estimated 2.5-3.5 kB/s of raw data are needed. On
// read errors halve this value first. Set explicitly after the card's init
// (storage.cpp sdSetClock): the driver alone knows only 20 MHz and up and fell
// back to 400 kHz until 2026-11-26.
constexpr uint32_t SD_SPI_KHZ          = 10000;
constexpr uint32_t STORAGE_CHECK_MS    = 2000;    // [spec] check SD inserted/removed
constexpr uint32_t STORAGE_STATS_MS    = 10000;   // [spec] recalculate usage (LittleFS walks through all blocks for this)
constexpr uint32_t STORAGE_STACK       = 8192;    // [est] storage task stack
constexpr uint32_t STORAGE_PERIOD_MS   = 20;      // [est] cycle of the storage task
// Event log on the SD (evlog.h, 2026-11-30): what happened while nobody watched the console.
constexpr uint32_t EVLOG_RING_BYTES    = 8192;    // [est] RAM ring until written; holds ~100 lines without a card
constexpr uint32_t EVLOG_LINE_BYTES    = 200;     // [est] longest event text
constexpr uint32_t EVLOG_CHUNK_BYTES   = 512;     // [est] copied out of the ring per write
constexpr uint32_t EVLOG_FLUSH_MS      = 2000;    // [est] append to the file this often: at most this much is lost on a power failure
constexpr uint32_t EVLOG_HEAP_LOW_B    = 16384;   // [est] internal heap minimum below this: log what was busy (2026-12-23: minima of 6-9 kB, cause unknown)
constexpr uint32_t EVLOG_HEAP_STEP_B   = 2048;    // [est] ... and again each time it falls this much further
constexpr uint32_t EVLOG_HEARTBEAT_MS  = 600000;  // [est] "alive" line with heap, link, RSSI: dates a crash to within this
constexpr uint32_t EVLOG_MAX_BYTES     = 4UL << 20; // [est] then events.log becomes events-old.log
constexpr uint32_t SD_FMT_PRINT_MS     = 2000;    // [est] formatting progress on the console this often
constexpr uint32_t SD_ALLOC_UNIT_BYTES = 16 * 1024; // [est] FAT cluster when mounting with format and when formatting
constexpr uint32_t SD_MKFS_WORK_BYTES  = 32 * 1024; // [est] f_mkfs work buffer (DMA RAM): the FAT goes out in pieces of this size
constexpr uint32_t SD_FMT_EXTRA_SECTORS = 64;     // [est] formatting progress: reserved area and boot sectors besides FAT and root cluster
constexpr int      SD_SPI_MAX_TRANSFER = 4096;    // [est] largest SPI DMA transfer, bytes
constexpr int      SD_MAX_FILES        = 4;       // [est] files open at once on the SD
constexpr uint8_t  FLASH_MAX_FILES     = 6;       // [est] the same on the flash (LittleFS)
// Ring buffer in PSRAM between main loop and writer task. [spec] 1 MB: at an estimated
// 2.5-3.5 kB/s (CSV stream since 2026-11-27) about 5 min. It only has to bridge the pauses of the SD (housekeeping of the
// card, removal and insertion), since 2026-11-26 no longer the run down to standstill.
constexpr uint32_t RAWLOG_BUF_BYTES    = 1024u * 1024u;
constexpr uint32_t RAWLOG_BUF_NOPSRAM_BYTES = 32u * 1024u;   // [est] without PSRAM: small in internal RAM, only enough for the SD
constexpr uint32_t RAWLOG_CHUNK_BYTES  = 4096;    // [spec] write unit, one flash page / eight SD sectors
constexpr uint32_t RAWLOG_SYNC_MS      = 1000;    // [spec] sync line: wall clock against t
constexpr uint32_t RAWLOG_FLUSH_MS     = 2000;    // [spec] commit the file: at most this much is lost on a power failure
constexpr uint8_t  RAWLOG_STOP_PCT     = 95;      // [spec] recording ends at this usage
constexpr uint16_t RAWLOG_EDGE_RING    = 256;     // [spec] edges between ISR and main loop, power of two
constexpr uint8_t  RAWLOG_EDGE_BATCH   = 32;      // [est] edges fetched from that ring per call (stack buffer), repeated until it is empty
// THE FLASH BLOCKS. During a flash write or erase operation, cache and all interrupts
// outside IRAM are blocked on BOTH cores — including the sensor ISRs
// (attachInterrupt without ESP_INTR_FLAG_IRAM). A sector erase takes tens of ms:
// edges would arrive late or not at all, the main loop would stall. Therefore, since
// 2026-11-26, the flash only takes settings (NVS) and, without SD, the logs at the end
// of a run; raw data go only to the SD (SPI2, blocks nothing). Calculating usage and
// formatting only after this much standstill (no sensor, drive off).
constexpr uint32_t RAWLOG_FLASH_IDLE_MS = 3000;   // [spec]

// ------------------------------------------------------------- WLAN control panel
// The test stand sets up its own access point and serves the web UI
// itself. No internet, no router. Rationale docs/04-hardware.md §13.
constexpr char     WEBUI_SSID[]    = "Pruefstand";  // [spec]
// [spec] WPA2 instead of open. Not for secrecy, but because otherwise anyone in
// range can drive the motor. It is never typed in — it is in the QR code
// (hardware/qr-wlan.png, not in the repo). At least 8 characters, otherwise the AP stays open.
// THE PASSWORD IS NOT HERE, but in firmware/src/secrets.h (git-ignored).
// Template: copy secrets.example.h and enter the password. Without secrets.h
// the firmware builds with the example password from the template.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif
constexpr uint8_t  WEBUI_CHANNEL   = 6;             // [spec]
constexpr uint8_t  WEBUI_MAX_CLIENTS = 4;           // [spec]
constexpr uint32_t WEBUI_STACK     = 12288;         // [est] web task stack; the state JSON buffer is static (webui.cpp)
constexpr uint8_t  WEBUI_CMD_QUEUE_N   = 8;         // [est] commands queued between web task and main loop
constexpr size_t   WEBUI_LIST_JSON_MAX = 24000;     // [est] a file list answer ends after this many bytes (a few hundred entries)
constexpr uint32_t WEBUI_TOUCH_BLOCKS  = 64;        // [est] a long file pass checks in as web link every this many read blocks
constexpr uint8_t  WEBUI_ZIP_MAX_FILES = 32;        // [est] files per run ZIP
constexpr uint16_t WEBUI_PORT      = 80;            // [spec] captive portal needs 80
// Status push over a WebSocket (webui.cpp, 2026-12-06): the stand sends the state to the holder of the
// control every WEBUI_POLL_MS and the status to the viewers every WEBUI_VIEW_POLL_MS, over one standing
// connection per page; HTTP polling stays as the fallback. Page, files and commands stay on HTTP.
constexpr uint16_t WEBUI_WS_PORT       = 81;        // [spec] own port next to the HTTP server; the page learns it from /api/status
constexpr uint32_t WEBUI_WS_ALIVE_MS   = 1000;      // [est] the page reports in this often (its script runs); the holder's report is the dead-man check-in
constexpr uint32_t WEBUI_WS_STALE_MS   = 2500;      // [est] page: no push for this long, back to HTTP polling and reconnect
constexpr uint32_t WEBUI_WS_RETRY_MS   = 5000;      // [est] page: pause before the next connection attempt
constexpr uint32_t WEBUI_WS_SILENT_MS  = 5000;      // [est] stand: a page silent this long, or whose push does not get out within it, is dropped (frees its socket)
constexpr uint8_t  WEBUI_WS_MAX_CLIENTS = 3;        // [est] standing connections: the operator and two viewers; more pages poll over HTTP. Each holds a socket (lwIP: 16 in all) and a frame buffer in PSRAM. Also the library's slot count (web/embed_pio.py)
constexpr uint32_t WEBUI_WS_READ_MS    = 200;       // [est] the library waits at most this for the rest of a handshake line or frame (its WEBSOCKETS_TCP_TIMEOUT, web/embed_pio.py; library: 5000)
// [spec] mDNS name → http://tire.local/. Short, because it is typed by hand.
//
// WHAT ANSWERS WHAT, so that this does not get mixed up:
//   tire.local   → mDNS (Bonjour). Apple and Windows query ".local"
//                  EXCLUSIVELY via mDNS and NEVER the network's DNS server.
//   any other    → our own DNS server, which answers everything with WEBUI_AP_IP
//   name           (webui.cpp: g_dns.start(53, "*", AP_IP)).
//   4.3.2.1      → directly, without name resolution. The way that always works.
//
// ANDROID cannot do mDNS in the browser — there "tire.local" leads nowhere. Therefore
// the QR code contains the IP and not the name (docs/04-hardware.md §13.4).
constexpr char     WEBUI_HOSTNAME[] = "tire";

// Address of the access point. NOT 192.168.4.1 — and that is not a matter of taste:
// Android's NetworkMonitor discards the connectivity check as soon as the DNS resolves a
// probe host to a PRIVATE address, and does not even send the HTTP request
// (hasPrivateIpAddress(): 10/8, 172.16/12, 192.168/16, 169.254/16 →
// CaptivePortalProbeResult.PRIVATE_IP → failed). Result: "Connected, no
// internet", no portal, no sign-in prompt. That is also why the
// arduino-esp32 example uses 8.8.4.4 and WLED 4.3.2.1.
// [spec] Occupies foreign address space — not nice, but without internet at the stand
// without consequence, and the only way to be recognised on Android at all.
constexpr uint8_t  WEBUI_AP_IP[4] = {4, 3, 2, 1};

// NO captive portal. Rationale in docs/04-hardware.md §13: the portal window is
// not a browser, it closes when swiped away, iOS then disconnects from the network, and Android
// does not even show it for private addresses. Instead the stand answers the
// connectivity check the way the operating system expects — then the network counts as
// fine, the connection stays up, and nothing pops up. The web UI is opened
// via the stuck-on QR code (hardware/qr-ui.png) or any
// address in the browser; the DNS answers everything with its own address.

// --------------------------------------------------------- Home WLAN and upload
// Two network modes (net.h, 2026-11-30): AUTARK = own access point as above; HOME = join the
// home WLAN (HOME_SSID / HOME_PASSWORD in secrets.h, git-ignored) with the access point up next to it
// (since 2026-12-11, net.h), the access point alone when the home WLAN is not there. In both the stand answers as tire.local. Online, every completed run is
// pushed to vmrr.de (upload.h) and published there at once.
constexpr uint8_t  NET_MODE_DEFAULT   = 1;        // [spec] 0 autark, 1 home WLAN with fallback to the access point (builder 2026-12-04: no switch in the page); console N0/N1
constexpr uint32_t NET_STA_CONNECT_MS = 15000;    // [est] wait this long for the home WLAN, then the access point alone
constexpr uint32_t NET_STA_LOST_MS    = 30000;    // [est] home WLAN gone: a full rejoin this often while it lasts (no access point since 2026-11-30; one reconnect only until 2026-12-23)
// Roaming (2026-12-10): two access points carry the home SSID; after a drop the stand took the far one
// (-79 dBm, the page broke off) and stayed. Idle and weak: look for a stronger one now and then.
constexpr int8_t   NET_ROAM_RSSI_DBM  = -70;      // [est] weaker than this: look for a better access point
constexpr uint8_t  NET_ROAM_GAIN_DB   = 10;       // [est] switch only to one this much stronger
constexpr uint32_t NET_ROAM_CHECK_MS  = 60000;    // [est] look this often (a scan costs the link a moment)
constexpr uint16_t NET_ROAM_SCAN_CH_MS = 120;     // [est] active scan time per channel
constexpr uint32_t NET_STA_RETRY_MS   = 300000;   // [est] from the fallback try the home WLAN again, only without an AP client and at standstill (the scan hops channels)
// [spec] Local time for the run ids once NTP answers (POSIX TZ: Central European, DST last
// Sunday of March and October). The browser's time still wins whenever one polls.
constexpr char     NET_TZ[]           = "CET-1CEST,M3.5.0,M10.5.0/3";
constexpr char     NET_NTP_SERVER[]   = "pool.ntp.org";   // [spec]
constexpr uint32_t NET_NTP_RESYNC_MS  = 3600000;  // [est] hand the NTP time to the wall clock this often

// Firmware update over WLAN (ota.h, tools/flash_wlan.py reads the port from here). OTA_KEY: secrets.h.
constexpr uint16_t OTA_PORT           = 3232;     // [spec] own TCP port, the usual one for ESP updates
constexpr size_t   OTA_KEY_MIN_LEN    = 16;       // [spec] a shorter OTA_KEY keeps the port closed
constexpr size_t   OTA_NONCE_LEN      = 16;       // [spec] random bytes per connection
constexpr size_t   OTA_CHUNK          = 4096;     // [est] receive buffer, one flash sector
constexpr uint32_t OTA_LINE_MS        = 2000;     // [est] wait for the request line
constexpr uint32_t OTA_GRANT_MS       = 2000;     // [est] wait for the main loop to grant or confirm
constexpr uint32_t OTA_STALL_MS       = 10000;    // [est] no data this long: update given up, the running firmware stays
constexpr uint32_t OTA_DENY_MS        = 1000;     // [est] pause after a wrong key, slows down guessing
constexpr uint32_t OTA_RESTART_MS     = 1500;     // [est] from the complete image to the restart
constexpr uint32_t OTA_REBOOT_MS      = 11000;    // [meas] image complete to confirmed, first update over WLAN 2026-12-02 (events.log 15:35:14 to 15:35:25); only the web UI's restart bar
constexpr uint32_t OTA_CONFIRM_MS     = 180000;   // [est] a new firmware not confirmed this long after boot: back to the previous one
// Pull update from vmrr.de (ota.h, 2026-12-05): the newest release, published by tools/release_fw.py.
// Host = UPLOAD_HOST. Plain HTTP: the image is signed with OTA_KEY (calc/otapull.h).
constexpr uint16_t OTA_PULL_PORT      = 80;       // [spec]
constexpr char     OTA_PULL_LATEST[]  = "/firmware/latest.json";   // [spec] tools/release_fw.py reads it here
constexpr uint32_t OTA_PULL_CHECK_MS  = 30000;    // [spec] builder 2026-12-06: every 30 s while idle (1-2 min until then), and right after joining the home WLAN
constexpr uint32_t OTA_PULL_TICK_MS   = 2000;     // [est] the pull task looks this often whether a check is due
constexpr uint32_t OTA_PULL_TIMEOUT_MS = 10000;   // [est] connect and answer of the server; also the stall limit of the download
constexpr size_t   OTA_PULL_JSON_MAX  = 1024;     // [est] latest.json is about 400 bytes
constexpr uint32_t OTA_PULL_STACK     = 6144;     // [est] task stack: plain HTTP, no TLS
constexpr uint8_t  OTA_PULL_TASK_PRIO = 1;        // [spec] as the web task, above the upload (idle priority)

// Web UI alone from vmrr.de (uifile.h, 2026-12-13, builder): a look-only change without a firmware
// release and restart. Signed like the firmware; taken only when released against the running build.
constexpr char     UI_PULL_JSON[]     = "/firmware/ui.json";   // [spec] tools/release_fw.py --ui writes it
constexpr char     UI_FILE[]          = "/ui.html.gz";         // [spec] in the flash (LittleFS), survives a restart
constexpr char     UI_EMBEDDED_PATH[] = "/ui0";                // [spec] always the UI built into the firmware (rescue)
constexpr uint32_t UI_MAX_BYTES       = 262144;   // [est] gzip UI was 82 KB on 2026-12-13

// Parts list from vmrr.de (profiles.h, 2026-12-13, builder): tires, tubes, rims, hubs and wheels are
// edited on vmrr.de (tools/vmrr_api /admin/parts), the stand pulls them with the release check.
constexpr char     PARTS_PATH[]       = "/firmware/parts.tsv";   // [spec] plain HTTP as the releases; tools/vmrr_api writes it
constexpr size_t   PARTS_MAX_BYTES    = 32768;    // [est] the list was 3 KB on 2026-12-13
// A run of a wheel the list does not know yet (builder 2026-12-13): only the ETRTO is entered at the
// stand, the rest on vmrr.de afterwards; vmrr_api holds such a run back until a wheel is assigned.
constexpr char     UNKNOWN_TIRE[]     = "Unknown";  // [spec] tire name of such a run, the run id starts "unknown-"
constexpr float    UNKNOWN_WHEEL_KG   = 1.4f;     // [spec] placeholder mass for wheel load and estimated J during the run; replaced on
                                                  // vmrr.de by the weighed mass (report_pdf --wheel-kg) before the run is published
constexpr char     UPLOAD_HOST[]      = "vmrr.de";        // [spec] tools/vmrr_api, behind nginx
constexpr uint16_t UPLOAD_PORT        = 443;              // [spec] HTTPS only; CA pinned in upload_ca.h
constexpr uint32_t UPLOAD_CHECK_MS    = 10000;    // [est] look for a pending run this often
constexpr uint32_t UPLOAD_RETRY_MS    = 120000;   // [est] after a failed attempt wait this long
constexpr uint32_t UPLOAD_HANDSHAKE_MS = 110000;  // [meas] TLS handshake limit: at idle priority the key exchange took 35 s on 2026-12-12 (tcpdump: server hello
                                                  // 16:03:33.49, client key exchange 16:04:08.31), the 30 s limit dropped every attempt ("Generic error").
                                                  // Below nginx's 120 s (client_header_timeout of vmrr-de.conf, which in nginx 1.20 also bounds the handshake)
constexpr uint32_t UPLOAD_TIMEOUT_MS  = 30000;    // [est] socket timeout; the server builds the report in about a second
constexpr size_t   UPLOAD_CHUNK       = 4096;     // [est] bytes per SD read; the SD lock is held for one chunk only (rawlog needs it)
constexpr uint8_t  UPLOAD_MAX_FILES   = 12;       // [est] files per run directory (protocol, points, raw csv/json/md, name clashes -b)
constexpr uint32_t UPLOAD_BLE_PAUSE_MS = 10000; // [est] wait for Bluetooth to switch off before an upload (disconnect + deinit)
constexpr uint32_t UPLOAD_STACK       = 16384;    // [est] task stack; the TLS handshake (ECDSA P-384) needs about 8 KB
constexpr uint8_t  UPLOAD_TASK_PRIO   = 0;       // [spec] = idle priority: the TLS handshake (ECDH on the bignum unit) computes for > 5 s
                                                 // without yielding; at 1 it starved IDLE0 -> task watchdog -> reboot loop (2026-11-30)
constexpr char     NTFY_HOST[]        = "ntfy.sh";        // [spec] push messages (notify.h); topic in secrets.h
constexpr uint16_t NTFY_PORT          = 80;               // [spec] plain HTTP: no RAM for TLS (notify.h)
constexpr uint32_t NOTIFY_TIMEOUT_MS  = 10000;    // [est] connect and answer
constexpr uint32_t NOTIFY_STACK       = 4096;     // [est] task stack; JSON body is static
constexpr uint8_t  NOTIFY_QUEUE_N     = 6;        // [est] messages waiting; more are dropped
constexpr size_t   NOTIFY_TITLE_LEN   = 48;       // [spec] buffer incl. zero
constexpr size_t   NOTIFY_TEXT_LEN    = 200;      // [spec] buffer incl. zero
constexpr uint32_t UPLOAD_MAX_BYTES  = 64UL << 20; // [est] largest file the server takes (tools/vmrr_api reads it here); a raw stream is 4-5 MB
// [spec] Run id buffer incl. the terminating zero (calc/runid.h): tire slug + "-YYYY-MM-DD-HHMM".
// Names /vmrr/<id>/ and vmrr.de/logs/<id>; tools/vmrr_api reads it here for its id check.
constexpr uint8_t  RUN_ID_LEN        = 64;
// [spec] 2020-01-01 00:00 in s: an earlier wall clock or NTP time counts as not set.
constexpr uint32_t WALLCLOCK_MIN_EPOCH = 1577836800UL;

// SAFETY LIMIT. Dead man's switch: while a run is in progress, the
// operator device must check in. If it stays silent for longer, the run is aborted — a
// shutdown criterion like any other, docs/07-safety.md §4.
// [spec 2026-11-23] 10 s. Before that 2000 ms -- this aborted runs although
// the phone had the page open: the web server of the Arduino library serves
// only ONE client, and an empty pre-connection from iOS holds it for up to 5 s
// (HTTP_MAX_DATA_WAIT); the page's polls wait meanwhile. 10 s lies
// above that and is still a dead man's switch for an operator at the stand.
// Does NOT apply as long as no client has ever been present: then driving is via the console.
constexpr uint32_t LINK_TIMEOUT_MS = 10000;
// Display and message times of console and web UI. Not physics, but also not
// loose numbers in the code.
constexpr uint32_t FAULT_SHOW_MS       = 30000;  // [est] controller fault stays this long in the status line; the controller clears it after 500 ms
constexpr uint32_t NOTE_SHOW_MS        = 5000;   // [est] an error message stays this long
// Video sync mark (videosync.h, 2026-12-08): the page flashes white this long, then shows the mark.
constexpr uint32_t VSYNC_FLASH_MS      = 400;    // [spec] a few camera frames at 25 to 60 fps
constexpr uint32_t VSYNC_SHOW_MS       = 3000;   // [spec] number and stand time stay this long
constexpr uint32_t HTTP_SUMMARY_MS     = 5000;   // [est] interval of the HTTP summary on the console
constexpr uint32_t CONSOLE_LIVE_PERIOD_MS = 200; // [est] interval of j<s>
constexpr float    CONSOLE_LIVE_DEFAULT_S = 5.0f;// [est] j without a number
constexpr uint32_t CONSOLE_BAUD        = 115200; // [spec] USB console (native USB CDC ignores it; tools/console.py reads it here)
constexpr size_t   CONSOLE_TX_BUF_BYTES = 8192;  // [est 2026-11-24] serial transmit buffer; with timeout 0 a missing reader never blocks the loop (main.cpp)
constexpr uint32_t BOOT_SERIAL_WAIT_MS = 200;    // [est] wait after Serial.begin at boot (setup only)
constexpr size_t   TEXT_VIEW_MAX_BYTES = 16384;  // [est] largest text file shown in one piece (web viewer, console D<name>)
// [est 2026-11-26] Console file transfer G / Gz (console.cpp; tools/console.py reads both here):
// raw bytes per plain request, and per compressed request (about 9 kB on the line).
constexpr size_t   GET_CHUNK_MAX       = 16384;
constexpr size_t   GET_ZCHUNK_MAX      = 32768;
constexpr uint32_t HX711_FRESH_MS      = 1000;   // [est] longer without a value = "not responding" (at 80 SPS that would be 80 values)
// Web UI only, sent in /api/state "ui" (2026-11-30): poll period, warnings and the spin-down
// estimate of the wheel, so the page carries no number of its own.
// Control lease and viewers (webui.cpp, 2026-12-02): one client operates, the others see the status.
constexpr uint32_t CONTROL_FREE_MS      = 30000; // [est] holder silent longer: control can be taken; above LINK_TIMEOUT_MS, so the dead-man check acts first
constexpr uint32_t CONTROL_BYE_MS       = 5000;  // [est] holder closed the page: free after this; a reload checks in before
constexpr uint32_t WEBUI_VIEW_POLL_MS   = 1000;  // [est] a viewer polls /api/status this often; the stand builds it at most this often for all viewers together
constexpr uint32_t WEBUI_SILENT_MS      = 300;   // [est] a connection without a request gives way after this if another client waits (library: 5 s)
constexpr uint32_t WEBUI_PAGE_SEND_MS   = 4000;  // [est] the page must be sent within this, otherwise the connection is dropped; below LINK_TIMEOUT_MS
constexpr uint32_t WEBUI_POLL_MS        = 250;   // [spec] 4 Hz while something moves, the display rate (docs/10-firmware.md W5; 200 until 2026-12-12)
constexpr uint32_t WEBUI_POLL_IDLE_MS   = 1000;  // [spec] builder 2026-12-12: push to the holder at standstill (no run, bleed test, pendulum, lift travel) only this often:
                                                 // core 0 and airtime for the upload (one state is about 4.3 KB)
constexpr uint32_t WEBUI_CMD_FAST_MS    = 5000;  // [est] after a command the fast rate this long, so the page answers a button at once
constexpr uint32_t WEBUI_TASK_TICK_MS   = 10;    // [spec] builder 2026-12-12: the web task looks for requests this often (1 ms until then: about 1000
                                                 // empty passes a second on core 0, where the upload runs at idle priority); a command waits at most this much longer
// Times and display filters of the page itself (2026-12-06, from the review: no number of its own in
// index.html). Sent in /api/state "ui"; reqMs also in /api/status for the viewers.
constexpr uint32_t WEBUI_REQ_TIMEOUT_MS = 3000;  // [est] page: a small request (status, fresh state) counts as lost after this
constexpr uint32_t WEBUI_SLOW_TIMEOUT_MS = 5000; // [est] page: the same for a request that reads the SD (/api/refs)
constexpr uint32_t WEBUI_STATE_TIMEOUT_MS = 900; // [est] page: a state poll counts as lost after this (below LINK_TIMEOUT_MS, several per period)
constexpr uint32_t WEBUI_RUN_POLL_MS    = 500;   // [est] page: the open run window asks /api/run this often
constexpr uint32_t WEBUI_RUN_TIMEOUT_MS = 1500;  // [est] page: a run poll counts as lost after this
constexpr uint32_t WEBUI_RUN_POLL_STUCK_MS = 5000; // [est] page: a run poll without any end is replaced after this (iOS 12 lost one, 2026-11-30)
constexpr uint32_t WEBUI_CMD_REPOLL_MS  = 300;   // [est] page: asks the run again this long after a run command
constexpr uint32_t WEBUI_BTN_BUSY_MAX_MS = 10000; // [est] page: a pressed button shows busy at most this long without the step changing
constexpr uint32_t WEBUI_CLOCK_KEEP_MS  = 30000; // [est] page: the stand's clock offset is the largest seen within this; late states do not age the command timestamp (2026-12-10)
// [calc] Three idle pushes: at standstill the stand pushes only every WEBUI_POLL_IDLE_MS, and with 1500 ms (until
// 2026-12-24) a push 0.5 s late lit STOP at standstill (builder; one /api/state took 2.07 s that morning).
constexpr uint32_t WEBUI_STOP_STALE_MS  = 3 * WEBUI_POLL_IDLE_MS;  // page: STOP is hidden only while a state younger than this says the drum stands
constexpr uint32_t WEBUI_STOP_TICK_MS   = 500;   // [est] page: STOP visibility is checked this often
constexpr float    WEBUI_KMH_SHOW_MIN   = 1.0f;  // [spec] page shows 0 below this drum speed (builder 2026-12-08: the marks jitter there)
constexpr uint32_t WEBUI_RUN_REOPEN_MS  = 4000;  // [est] page: a closed run window is not reopened by a state still in flight for this long
constexpr uint32_t WEBUI_FILES_REFRESH_MS = 4000; // [est] page: the file list reloads at most this often while recording
constexpr uint32_t WEBUI_FORMAT_START_MS = 15000; // [est] page: a format the stand does not report as running after this has no result
constexpr float    WEBUI_CS_MIN_HZ      = 0.3f;  // [est] page: weight display, 1-euro filter corner frequency at rest
constexpr float    WEBUI_CS_BETA        = 40.0f; // [est] page: weight display, rise of the corner frequency per kg/s of change, Hz·s/kg
constexpr float    WEBUI_CS_D_HZ        = 1.0f;  // [est] page: weight display, corner frequency of the smoothed rate of change
constexpr float    WEBUI_CS_HYST_KG     = 0.0005f; // [est] page: weight display, hysteresis of the shown value (half a gram)
constexpr float    WEBUI_CS_RESET_S     = 3.0f;  // [est] page: weight display, a gap longer than this restarts the filter
constexpr float    AIRSPY_BATT_LOW_PCT  = 25.0f; // [est] sensor battery below this: "replace soon"
constexpr float    MOTOR_TEMP_WARN_C    = 80.0f; // [est] the motor tile warns above this (display only; the controller limits by itself)
constexpr float    FET_TEMP_WARN_C      = 80.0f; // [est] the same for the controller's FETs
constexpr uint32_t SENSOR_ACTIVE_MS     = 1500;  // [est] wiring test: a pulse within this counts as running
constexpr uint32_t RAWLOG_PEND_WARN_KB  = 64;    // [est] recording: more than this pending in the buffer is shown
constexpr uint8_t  BIFILAR_N_DEFAULT    = 20;    // [est] oscillations suggested in the Setup form
constexpr float    SPIN_ETA_SAMPLE_S    = 0.5f;  // [est] wheel spin-down estimate in the UI: trace spacing
constexpr uint8_t  SPIN_ETA_MIN_PTS     = 6;     // [est] ... at least this many trace points
constexpr float    SPIN_ETA_MIN_S       = 10.0f; // [est] ... over at least this long
constexpr float    SPIN_ETA_HALF_S      = 2.0f;  // [est] ... local slope over +- this around each point
constexpr uint8_t  SPIN_ETA_LOCAL_N     = 4;     // [est] ... from at least this many points
constexpr uint8_t  SPIN_ETA_FIT_N       = 5;     // [est] ... and at least this many slopes for the fit

// --------------------------------------------------------- Motor controller (VESC)
// Only for the controller variant (env:esp32s3-vesc). The main firmware does not
// use it yet.

constexpr uint32_t VESC_BAUD = 115200;   // [DS] default of the VESC firmware

// [spec] Polling of the measured values. The interval IS at the same time the averaging
// window: the controller delivers currents as the mean since the last poll and
// resets the accumulator on reading. 200 ms = 5 Hz, the same rate as the
// display (docs/10-firmware.md W5).
constexpr uint32_t VESC_POLL_MS = 200;
// Slip check (calc/tachoslip.h, SLIP_* above): a longer gap between packets restarts its window.
constexpr uint32_t SLIP_PACKET_GAP_MS = 3 * VESC_POLL_MS;   // [est] a longer gap restarts the window

// [spec] Repetition of the setpoint. The controller shuts off if nothing arrives for longer than
// timeout_msec — default there 1000 ms, set to 300 ms.
// 150 ms allows two dropouts before it takes effect. CAUTION: polls of measured values
// do NOT reset the timeout, only setpoints and COMM_ALIVE do.
constexpr uint32_t VESC_ALIVE_MS = 150;

// [est] SAFETY LIMIT. No values from the controller for this long: not connected, the speed
// control drops out (speedctl.cpp), the state machine goes to FAULT in a driving phase.
constexpr uint32_t VESC_DATA_TIMEOUT_MS = 1000;
// [est] The same fault code counts as a new one (console line, fault counter) once it has been
// absent this long; while it stays it is held, not reported again (vesc.cpp).
constexpr uint32_t VESC_FAULT_NEW_AFTER_MS = 2000;

// SAFETY LIMIT. Derived, since the number of pole pairs has been measured.
//
// The controller calculates in ELECTRICAL revolutions; the mechanical speed is
// ERPM / pole pairs. With MOTOR_POLE_PAIRS = 15 (measured, see above) the
// cap follows directly from MAX_DRUM_RPM and thus automatically follows V_MAX_KMH:
//
//     585 rpm * 15 = 8776 ERPM   (U = 2.934 m, 100 + 3 km/h; 9060 at the 2.842 m of drum 1.x)
//
// The drive is NOT the limiting factor. Measured on 2026-11-17 on the free motor:
// 10 877 ERPM at duty cycle 0.95 and 40 V, linear over ten support points,
// extrapolated 11 450 ERPM = 763 rpm at full modulation. At the drum
// that would be 130 km/h; for 60 km/h duty cycle 0.46 suffices. The limit is a
// specification from docs/07-safety.md, not a property of the machine.
//
// Previously 2400 stood here, derived from the controller's si_motor_poles = 14 under
// the assumption that this was the smallest plausible value. It was 30 poles.
//
// This is NOT a replacement for MAX_DRUM_RPM, but a cap in front of it. [calc]
constexpr int32_t VESC_ERPM_MAX =
    static_cast<int32_t>(MAX_DRUM_RPM * MOTOR_POLE_PAIRS);

// DIRECTION OF ROTATION. [meas] Determined at the rig on 2026-11-17, to be confirmed.
//
// With the checked phase assignment (relay block 1:1 as with direct wiring)
// and the measured Hall table, the drum turns in the MEASUREMENT DIRECTION when the controller
// receives NEGATIVE ERPM. Every setpoint is therefore given this sign.
//
// Why not `m_invert_direction` in the controller: then the decision lives in a
// configuration that can be lost on every re-detection or every restore of the
// backup — and it would not be versioned. Here it is in the repo.
//
// CAUTION, two pitfalls, both triggered on 2026-11-17:
//   1. If two phases are swapped in the relay block, the direction reverses, and
//      the Hall table no longer fits — the motor then hums with current but without
//      torque, and reports NO fault (docs/04-hardware.md §10.6).
//   2. A change of direction while running is a BRAKE COMMAND and regenerates. Always
//      wait for standstill first (docs/07-safety.md §3.3).
// [meas 2026-11-23] +1 since the rewiring: pitfall 1 occurred exactly like that,
// the Hall table was re-detected (hardware/vesc-config-fw7.01/README.md), and with
// the old -1 the drum ran BACKWARDS. After every re-detection of the Hall table
// check the sign: command e (turn by hand) or set e1 / e-1 directly.
constexpr int32_t VESC_DIRECTION_SIGN = +1;

// Below this motor temperature the sensor is OPEN, not cold. Measured on
// 2026-11-17: open terminal reports -75.5 C, connected 19.4 C
// (docs/06-open-questions.md A5). On 2026-11-18 an unplugged
// sensor lead showed -82 C -- and because TMP and the three Hall sensors are in the
// SAME connector, that is also a suspicion on the Hall sensors.
constexpr float MOTOR_TEMP_OPEN_C = -20.0f;   // [meas]

// Maximum age of a command from the web UI.
//
// REASON, happened at the stand on 2026-11-18: commands were sent as GET, and a GET
// counts as repeatable -- iOS resends it by itself after a connection
// drop. The connection dropped while the page was loading, and an old
// "v20" arrived again seconds later and set the drive in motion. Every
// command therefore now carries the timestamp the web UI last
// saw; anything older is discarded.
//
// STOP and coasting are EXEMPT from this. A delayed STOP is
// harmless, a discarded one would not be.
constexpr uint32_t CMD_MAX_AGE_MS = 2000;   // [spec]

// Breakaway measurement (speedctl::breakaway). The breakaway torque of the drum is
// NOT measured -- DRUM_LOSS_CONST_NM is the RUNNING friction from the spin-down and
// is not suitable for this. The measurement raises the duty cycle slowly until
// the drum moves, and then aborts immediately.
constexpr float BREAKAWAY_RATE_PER_S  = 0.01f;   // [spec] rise of the duty cycle
constexpr float BREAKAWAY_DUTY_MAX    = 0.15f;   // [spec] upper limit, then abort
constexpr float BREAKAWAY_DETECT_KMH  = 0.5f;    // [spec] from here on it counts as moving
// Direction detection (speedctl::detectDirection, 2026-11-26): change at the load cell
// that counts as a clear sign. [est] Far above the cell noise at standstill (tare σ about
// 12 counts = 0.0003 N) and well below what the drum needs to break away (idle constant
// 0.472 Nm measured 2026-11-17 = 5.6 N at the 84 mm cell arm).
constexpr float DIRDETECT_MIN_N       = 1.0f;

// Learning the direction of rotation by hand (speedctl::learn).
constexpr float    SPEEDCTL_LEARN_MIN_KMH    = 2.0f;   // [spec]
constexpr uint32_t SPEEDCTL_LEARN_TIMEOUT_MS = 20000;   // [spec]

// BRAKE CURRENTS. [meas] Recorded as a curve on 2026-11-17: braked from 50 km/h at each step
// (SET_CURRENT_BRAKE), braking time to 5 km/h and recovered energy
// measured. 911 J were available.
//
//   3 A  31.4 s  +487 J     10 A  14.9 s  +223 J
//   6 A  19.6 s  +409 J     15 A  13.9 s   +36 J
//                           20 A  13.1 s  -140 J
//
// Braking power and regeneration are mutually exclusive, and the reason lies in the
// way SET_CURRENT_BRAKE works: the controller starts SHORT-CIRCUITED and only
// actively regenerates once the short-circuit current EXCEEDS the setpoint.
// Below that it has to regulate the short-circuit current down — which is only possible via
// the bus. Above it, it has to drive additional current, which COSTS bus power.
//
// This gives the most important consequence for operation: a LARGE brake current is
// power-supply-friendly, a small one is not. See docs/07-safety.md §3.2a.

// [spec 2026-11-17] The fastest possible stop is ALWAYS driven, never a
// slow one. Regeneration is therefore not a selection criterion — it occurs or not.
// Hence there is only ONE brake current.
//
// 20 A instead of 15 A, although 15 A would be energy-neutral: the difference in braking time
// is small (13.1 versus 13.9 s), but "fastest possible" is the requirement. More than
// 20 A brings nothing more, the brake is saturated there.
//
// ONLY WITH A BATTERY ON THE BUS. On the power supply the controller trips: on 2026-11-17 with 20 A from
// 40 km/h, fault code 1 (overvoltage) after 0.61 s. At high speed the
// setpoint lies below the short-circuit current, there the controller regenerates — only at
// low speed does it draw. The net balance of -140 J hides this
// initial surge, and a power supply cannot absorb it.
// docs/07-safety.md §3.2b and §3.2c.
constexpr float VESC_BRAKE_CURRENT_STOP = 20.0f;   // [meas+spec]
// Duty cycle limit of the controller, l_max_duty in hardware/vesc-config-fw7.01/mcconf.xml.
constexpr float VESC_MAX_DUTY = 0.95f;            // [DS] controller configuration; it accepts no more
// The no-load speed is calculated with the CURRENT bus voltage; below this there is no
// division -- a controller without voltage reports 0 V, not "no value".
constexpr float NOLOAD_VIN_FLOOR_V = 10.0f;       // [est]

// ------------------------------------------- Speed control of the drum
//
// The VESC's speed controller is unusably tuned for this motor, and
// s_pid_min_erpm = 900 blocks the lowest test step (881 ERPM at 10 km/h) —
// docs/06-open-questions.md A15. Driving is therefore done via the DUTY CYCLE,
// with feedforward from the no-load curve and a slow trim on top.
// Tested this way up to 99.2 km/h on 2026-11-17.

// [spec] Ramp of the inner setpoint. 2 km/h per second is 30 s from 0 to 60
// and slow enough that a mistake becomes apparent before it gets fast.
// 2026-11-28: 4.0, held back by the supply limit (SPEEDCTL_ACCEL_VIN_*) and SPEEDCTL_ACCEL_FORCE_N (builder:
// "accelerates timidly, the power supply has more"). Was 2.0. Since 2026-12-03 the upper limit of
// the planned acceleration (calc/accel.h); the arm force usually limits below it.
constexpr float SPEEDCTL_RAMP_KMH_PER_S = 4.0f;
// [spec] Builder 2026-12-04: the supply limits by its voltage, fixed limits as for a 10S battery, not
// by a fixed input current (until then SPEEDCTL_ACCEL_IIN_A 4 A). The lab supply runs in constant
// current (up to 5.1 A, soft), a 10S battery sags by its internal resistance -- both work. Below the
// soft voltage the ramp slows linearly, at the hold voltage it holds. Hold: 1 V above the
// controller's undervoltage throttle l_battery_cut_start 32 V (10S at 3.2 V per cell,
// hardware/vesc-config-fw7.01), so the drive never pulls the supply into the controller's own cut.
constexpr float SPEEDCTL_ACCEL_VIN_SOFT_V = 35.0f;   // [est] 3.5 V per cell
constexpr float SPEEDCTL_ACCEL_VIN_HOLD_V = 33.0f;   // [est] 3.3 V per cell
// [est] Arm force above which the ramp holds (90 % FS, below MAX_FORCE_N 45 N = 92 %):
// the accelerating torque J dω/dt is in the cell. From 90 % of it (81 % FS) the ramp slows.
// 2026-12-03: 44.1 (was 41.7 = 85 %), builder: "at 80-90 % when possible". The force is the larger
// of cell and kt·I (calc/accel.h), so an arm on its stop does not let the drive pull harder.
constexpr float SPEEDCTL_ACCEL_FORCE_N = 44.1f;   // absolute, includes CELL_PRELOAD_N
constexpr float SPEEDCTL_FORCE_SOFT_REL = 0.9f;   // [est] the same for SPEEDCTL_ACCEL_FORCE_N
// PLANNED SPEED CURVE (calc/accel.h Planner, builder 2026-12-03: "a generic model, only tuned to
// the inertia"). Replaces the linear flattening over the last 12 km/h and the force-trimmed lead of
// the same day (+0.7 to +1.0 km/h overshoot at 30). The reference rises with an acceleration that
// changes by at most SPEEDCTL_JERK_KMH_S2 per second and reaches zero just at the target; the
// accelerating duty comes from the model (calc/speedloop.h), the trim corrects the rest.
// All of these can be tuned on the stand without flashing (tune.h).
// [est] 2 km/h/s fade out over about 3.3 km/h and 3.3 s before the target.
constexpr float SPEEDCTL_JERK_KMH_S2 = 0.6f;
// FEED-FORWARD (calc/speedloop.h, 2026-12-07): duty = (back-EMF + R_eff * I) / Vin with
// I = (J * alpha_plan + M_load) / kt, M_load from the motor current minus what accelerates the drum.
// [meas 2026-12-07] Duty-to-current resistance of the drive as the controller reports the current,
// from run schwalbe-pro-one-sr-28-406-2026-12-07-1937: hold 0.049 above the no-load duty at 2.8 A
// (0.73 ohm), run-up 0.098 at 5.4 A (0.76). Three times MOTOR_R_OHM (the phase resistance the
// controller measured); the accelerating feed-forward used that until 2026-12-07 and got a third.
constexpr float SPEEDCTL_R_EFF_OHM = 0.73f;
// [est] Share of the measured load current in the feed-forward. Below 1, because the estimate feeds
// back on itself (more duty, more current); the I part does the rest. Tunable (lff).
constexpr float SPEEDCTL_LOAD_FF = 0.8f;
// [est] Low-pass of the load estimate; at breakaway it starts at the current as it is (no jolt).
constexpr float SPEEDCTL_LOAD_TAU_S = 1.0f;
// [est 2026-12-07] Below this the mark dv/dt (D term, load estimate) is not used: a mark every 0.5 s
// at 3 km/h, the slope jumped by 3 km/h/s on the first marks and the D term stalled the start.
constexpr float SPEEDCTL_DVDT_MIN_KMH = 8.0f;
// Inertia measured in every run-up (calc/speedloop.h JFit, 2026-12-07): the current summed from
// SPEEDCTL_DVDT_MIN_KMH on, the holding current taken as the mean over the last [est] SPEEDCTL_J_FIT_AVG_S
// of the [est] SPEEDCTL_J_FIT_HOLD_S after the plan arrived; only a run-up of [est] at least
// SPEEDCTL_J_FIT_MIN_KMH counts. [est] Bounds of the measured inertia over the assumed one
// (CELL_INERTIA_KGM2 plus wheel): drum 2.0 lifted measured 1.6 against 1.82 assumed (0.88).
constexpr float SPEEDCTL_J_FIT_HOLD_S   = 6.0f;
constexpr float SPEEDCTL_J_FIT_AVG_S    = 2.0f;
constexpr float SPEEDCTL_J_FIT_MIN_KMH  = 5.0f;
constexpr float SPEEDCTL_J_SCALE_MIN   = 0.2f;
constexpr float SPEEDCTL_J_SCALE_MAX   = 5.0f;
// [est] The acceleration limit starts from the model (force target over J) and is trimmed along the
// headroom to the force and current targets: per second by this fraction of SPEEDCTL_RAMP_KMH_PER_S
// per unit of relative headroom; it grows only while it limits, and shrinks faster.
constexpr float SPEEDCTL_ALIM_UP_PER_S   = 1.0f;
constexpr float SPEEDCTL_ALIM_DOWN_PER_S = 5.0f;
// [est 2026-11-23] The reference runs ahead of the drum by at most this much. Otherwise
// the trim integrates against a large deviation during the whole run-up
// and, on reaching the target, stands 0.04 above the steady-state duty cycle --
// that was the 2 km/h overshoot despite damping and anti-windup.
// 2026-11-28: 2.3 (was 1.5; 4.0 gave 90 % FS and +2.2 km/h overshoot); 1.5 throttled the acceleration to about 1.4 km/h/s.
// Since 2026-12-03 only a guard: the planned curve and the model keep the drum close to the reference;
// 1.0 tuned at the stand 2026-12-03 (2.3 let the I part wind up against the measurement lag, +1 km/h).
constexpr float SPEEDCTL_LEAD_KMH = 1.0f;
// [est 2026-12-03] The control runs on the controller speed (fast), the display on the drum marks
// (exact); at steady speed they differed by 0.05-0.1 km/h and the drum stood +0.1 off the target at
// 15, 40 and 60. The difference is learned at steady speed with this time constant and added to the
// controller speed, at most SPEEDCTL_MARK_OFS_MAX_KMH (bad marks must not steer the drum).
constexpr float SPEEDCTL_MARK_TAU_S = 5.0f;
constexpr float SPEEDCTL_MARK_OFS_MAX_KMH = 0.5f;
constexpr float SPEEDCTL_MARK_LEARN_DVDT = 0.05f;   // [est] learned only below this |dv/dt| (1 s window, km/h/s)
// [est 2026-12-07] Off target: the ramp has arrived, yet the drum stays further off than this for
// SPEEDCTL_OFF_TARGET_MS -- a message, once per target (the stuck 28.8 of 2026-12-07 went unnoticed).
constexpr float    SPEEDCTL_OFF_TARGET_KMH = 0.3f;
constexpr uint32_t SPEEDCTL_OFF_TARGET_MS  = 30000;
// [est] Tuned values (tune.h) may lie between the default divided and multiplied by this.
constexpr float TUNE_RANGE = 4.0f;

// Trim as PI-D (since 2026-11-23). Before that a pure integrator with 0.02 per
// (km/h · s): with 494 N wheel load the drum oscillated by +-0.8 km/h with a period of about 10 s,
// because the integrator kept winding up until the zero crossing of the
// deviation. Now: smaller I part, plus a P part on the deviation. [est] values, tuned on 2026-11-23.
// The D part on the mark acceleration (SPEEDCTL_KD 0.015, 2026-11-23 to 2026-12-07) is gone: at
// breakaway the mark dv/dt jumped, the D part cut the duty and the drum stuck again (run -2015).
constexpr float SPEEDCTL_KI  = 0.008f;   // duty cycle per (km/h · s)
// KPP 0.016 since 2026-12-06 (was 0.008): wheel up, 15 -> 40 km/h within ±0.1 in 20 instead of
// 30 s, 0 -> 10 peak 10.2 instead of 10.3; holding at 10/15/40 unchanged (sd <= 0.04 km/h).
// KI 0.012 and KD 0.03 tried the same day: no gain.
constexpr float SPEEDCTL_KPP = 0.016f;   // duty cycle per km/h deviation

// [spec] Maximum change of the duty cycle per second.
//
// CAUTION, the asymmetry is the core: turning DOWN is a BRAKE COMMAND. A
// duty cycle below what the current speed needs makes the controller
// regenerate — on the power supply this ends in overvoltage (docs/07-safety.md
// §3.3). Therefore the duty cycle may fall only a fifth as fast as it rises.
constexpr float SPEEDCTL_DUTY_UP_PER_S   = 0.30f;
constexpr float SPEEDCTL_DUTY_DOWN_PER_S = 0.06f;

// [spec] Clamp against runaway of the duty cycle. As long as the current limit
// determines the acceleration, the control deviation stays large and the trim would integrate up to
// the stop — the drum then overshoots the setpoint
// as soon as the current is freed. Happened exactly like that on 2026-11-17.
// The upper limit is the no-load curve of the SETPOINT plus a friction allowance -- or, if higher,
// the feed-forward plus that allowance (2026-12-07): the measured load is no runaway.
constexpr float SPEEDCTL_CLAMP_FACTOR = 1.08f;
// [meas 2026-11-23] 0.02 was only enough without load: with 494 N wheel load the clamp
// was at 0.139 for setpoint 15, and the drum got stuck at 11.9 km/h -- the
// voltage drop under load was missing. 0.08 allowance; whether that leads to
// overshoot at 60 km/h has not been measured yet [est].
constexpr float SPEEDCTL_CLAMP_OFFSET = 0.08f;
// [meas 2026-11-23] Start window: as long as the drum is stationary, the duty cycle may go
// up to here, independent of the ramp. Breakaway under load at 0.139 / 8.3 A;
// without the window the drum stood under current for 10 s until the ramp got that far.
// 2026-12-02: opened by the target, not by the ramp. SPEEDCTL_LEAD_KMH (2.3) holds the ramp below
// STANDSTILL_KMH (3.0) while the drum stands, so since 2026-11-28 the window never opened.
constexpr float SPEEDCTL_START_DUTY = 0.16f;
// SAFETY LIMIT [est 2026-12-02]. Driven and still below STANDSTILL_KMH after this: "drum not turning".
// The start window is reached after about 5 s (SPEEDCTL_KI, _KPP, _KD at standstill, calculated).
constexpr uint32_t START_TIMEOUT_MS = 10000;
// [spec] Backstop: still driven and standing this long, the control lets go by itself. The FAULT
// "drum not turning" (START_TIMEOUT_MS, debounced by FAULT_SETTLE_MS) comes first; this only
// acts if that did not.
constexpr uint32_t STALL_DROPOUT_MS = START_TIMEOUT_MS + 2 * FAULT_SETTLE_MS;

// [spec] Cycle time of the control loop. Faster brings nothing: the speed comes
// in with VESC_POLL_MS = 200 ms.
constexpr uint32_t SPEEDCTL_PERIOD_MS = 20;

// [spec] Step size of the control buttons.
constexpr float SPEED_STEP_KMH = 5.0f;

constexpr int32_t VESC_ERPM_STEP_SMALL = 100;   // [spec] fine adjustment
constexpr int32_t VESC_ERPM_STEP_LARGE = 1000;  // [spec] coarse approach

// --------------------------------------------------------------- Status LED
// The DevKit's RGB LED is an addressable WS2812, not a simple output —
// driven via neopixelWrite(), which uses RMT internally.
//
// It shows the network only (statusled.cpp, builder 2026-11-30).
//
// [meas] GPIO 48 confirmed on the installed board (2026-11-15, LED lights up). On
// DevKitC-1 v1.1 the LED would be on GPIO 38 — so this board is v1.0, or at least
// a build with the LED on 48. This settles the earlier TBD.
// Note in case of a board change: driving both pins one after the other does
// NOT work, neopixelWrite() initialises RMT once for the pin of the first call.
constexpr uint8_t  STATUS_LED_DIV       = 6;     // [spec] divide brightness; the
                                                 // LED is dazzling on the table otherwise
// The LED shows the network only (builder, 2026-11-30), first match wins:
//   green steady   -- a browser checks in
//   red steady     -- home WLAN without internet, fallback access point, or AP failed
//   blue blinking  -- looking for the home WLAN
//   blue steady    -- WLAN up (home WLAN or own access point)
constexpr uint32_t STATUS_BLINK_MS      = 600;   // [spec] half period of the blue blink while looking for the WLAN
// [spec] Colours (R, G, B at full scale, divided by STATUS_LED_DIV), statusled.cpp.
constexpr uint8_t  STATUS_RGB_LINK[3]   = {0, 190, 0};      // [spec] a browser checks in
constexpr uint8_t  STATUS_RGB_FAULT[3]  = {220, 0, 0};      // [spec] network fault
constexpr uint8_t  STATUS_RGB_WLAN[3]   = {0, 0, 220};      // [spec] WLAN up / looking (blinking)

// ------------------------------------------------------------- Conversions

// ------------------------------------------------- Tire pressure: SKS AIRSPY via BLE
// Protocol from the sister project ~/git/airspy, docs/20-protocol.md (measured there as
// CONFIRMED, 2026-10-13): the sensor advertises as "AIRSPY-<serial number>",
// service 0xFFF0, characteristic 0xFFF4 streams unsolicited at 2 Hz. Each
// 15-byte notification contains a float32 (little endian) at offset 8 and the
// field tag in byte 14: 0x2E pressure in kPa, in the second half 0x22
// temperature °C (offset 0) and 0x1E battery % (offset 7). There is NO pressure data in the
// advertisement; the name is in the scan response, so scan actively.
// [INFERRED] The pressure is a relative pressure (gauge pressure): 0.2 to 0.8 bar on
// a tube that was let bleed. The absolute offset is still open there (§3.4).
// At the stand: EXACTLY ONE sensor; the first one found is taken (tirepressure.cpp).
constexpr char     AIRSPY_NAME_PREFIX[] = "AIRSPY";   // [meas]
constexpr uint16_t AIRSPY_SVC_UUID16    = 0xFFF0;   // [meas]
constexpr uint16_t AIRSPY_CHR_UUID16    = 0xFFF4;   // [meas]
constexpr uint8_t  AIRSPY_TAG_PRESSURE  = 0x2E;   // [meas]
constexpr uint8_t  AIRSPY_TAG_TEMP      = 0x22;   // [meas]
constexpr uint8_t  AIRSPY_TAG_BATTERY   = 0x1E;   // [meas]
constexpr uint8_t  AIRSPY_AVG_N         = 1;      // [spec] 1 = current value, no averaging (2026-11-24: the pressure hardly varies, prefer fresh); >1 = moving average over that many values
constexpr uint32_t RUN_CHECK_REFRESH_MS = 1000;   // [spec] the system check page is rebuilt this often (live, no Again)
constexpr uint32_t RUN_CHECK_STORAGE_MS = 10000;  // [est] the system check's write test of the SD (storage::writeProbe) runs at most this often
constexpr uint32_t RUN_CHECK_ALIVE_MS   = 60000;  // [est] system check: an AirSpy value younger than this is green (Hall checks dropped 2026-11-30); turning the wheel by hand wakes the sensor (builder 2026-11-29)
constexpr uint32_t RUN_CHECK_AIRSPY_MS  = 300000; // [est] system check: AirSpy value older than this is red (turn the wheel, wait for fresh values); between RUN_CHECK_ALIVE_MS and this orange (builder 2026-11-29)
constexpr uint32_t AIRSPY_STALE_MS      = 10000;  // [est] after this the value counts as stale (sensor sleeps ~10 min after standstill)
// Connection interval in 1.25-ms units: 400..500 ms instead of 30..50, otherwise the
// coin cell is empty within a day (airspy/docs/20-protocol.md §3.3). A request, not a
// requirement -- the sensor may refuse.
constexpr uint16_t AIRSPY_CONN_ITVL_MIN = 320;   // [spec]
constexpr uint16_t AIRSPY_CONN_ITVL_MAX = 400;   // [spec]
constexpr uint32_t AIRSPY_CONNECT_TIMEOUT_MS = 5000;   // [est]
constexpr uint32_t AIRSPY_MUTE_MS       = 6 * AIRSPY_STALE_MS;  // [est] connected, but silent this long -> disconnect and search again
constexpr uint32_t AIRSPY_SEEN_MS       = 3000;   // [est] only connect if the sensor was heard this recently
constexpr uint32_t AIRSPY_RETRY_MS      = 2000;   // [est] pause after a failed connection attempt
constexpr uint8_t  AIRSPY_RESET_AFTER_FAILS = 3;  // [est] failed attempts in a row before a clean BLE restart (2026-11-30)
constexpr uint32_t AIRSPY_POLL_MS       = 500;    // [est] cycle of the BLE task in the connected state
constexpr uint32_t AIRSPY_TASK_MS       = 200;    // [est] cycle of the BLE task while searching
constexpr uint32_t AIRSPY_STACK         = 6144;   // [est] BLE task stack
constexpr float    AIRSPY_KPA_MIN       = -50.0f; // [est] plausible pressure in the sensor's unit (kPa, gauge); outside: dropped
constexpr float    AIRSPY_KPA_MAX       = 1500.0f;   // [est]
// The scan runs all the time and shares the radio with the WLAN: 30 of 100 ms broke the web page
// off half-way, with the BLE paused it came at once (builder 2026-12-10). 50 of 400 ms = 12.5 %.
constexpr uint16_t AIRSPY_SCAN_ITVL_MS  = 400;    // [est] active scan: interval and window
constexpr uint16_t AIRSPY_SCAN_WIN_MS   = 50;   // [est]
constexpr uint16_t AIRSPY_CONN_LATENCY  = 4;      // [est] connection events the sensor may skip
constexpr uint16_t AIRSPY_CONN_SUP_10MS = 600;    // [est] supervision timeout in 10-ms units (6 s)
constexpr int8_t   AIRSPY_TX_POWER_DBM  = 3;      // [est] BLE transmit power
// Several sensors in range (builder 2026-11-29): warn and let the operator choose. A sensor
// counts as "in range" while it was heard within AIRSPY_LIST_MS; the list holds AIRSPY_LIST_MAX.
constexpr uint32_t AIRSPY_LIST_MS       = 30000;  // [est] the sensor advertises about once a second while awake
constexpr uint8_t  AIRSPY_LIST_MAX      = 6;      // [spec] room in the list
// Scan in Setup (builder 2026-12-23): listen, then connect each sensor heard in turn for its battery and pressure
// (neither is in the advertisement, docs/03-parameters.md); the stand holds one connection, so the chosen
// sensor is dropped meanwhile and connects again afterwards. Never during a run.
constexpr uint32_t AIRSPY_PROBE_LISTEN_MS = 5000;  // [est] listening before the probes; awake sensors advertise about once a second
constexpr uint32_t AIRSPY_PROBE_MS        = 4000;  // [est] per sensor: wait this long for pressure and battery (2 Hz stream, alternating)
// Every sensor ever heard (airspybook.h, builder 2026-12-23: once seen it stays listed): kept on the SD and in the flash.
constexpr uint8_t  AIRSPY_BOOK_MAX       = 16;      // [spec] room in the book; full: a deleted one, then the longest unseen gives way
constexpr uint32_t AIRSPY_BOOK_SAVE_MS   = 600000;  // [est] a sensor that stays in range is written again this often (last seen)
constexpr uint32_t AIRSPY_BOOK_SETUP_MS  = 5000;    // [est] the book is kept (heard sensors, writes) only this long after an open Setup page reported in, never in a run (builder 2026-12-23)
constexpr uint32_t AIRSPY_BOOK_RETRY_MS  = 60000;   // [est] a failed write of the book is tried again after this (2026-12-23: one flash write failed, the change waited for the next)
constexpr uint32_t AIRSPY_BOOK_VALUES_MS = 3600000; // [est] Setup list: battery and pressure of a sensor unheard this long show "?" (builder 2026-12-23)
constexpr uint8_t  AIRSPY_NAME_LEN      = 23;     // [spec] "AIRSPY-<serial>" plus room

// ---- IMU pendulum (2026-12-02): Seeed XIAO nRF52840 Sense taped to the hub of the wheel on the
// bifilar pendulum (pendulum/xiao, sketch; stand side src/pendulum.cpp, maths calc/pendulum.h).
// The XIAO only streams raw samples (gyro and accelerometer, each with its time stamp) over BLE;
// the stand finds the swings, fits the period over the amplitude and extrapolates to zero
// amplitude (a bifilar swing gets slower the wider it is), and records the raw stream on the SD.
// Both devices read these constants.
constexpr char     PEND_NAME[]          = "bifilar";     // [spec] advertised name (scan response); the stand connects by it (builder 2026-12-07, VMRR-PEND before)
constexpr char     PEND_SVC_UUID[]      = "6b1e0001-7a3c-4d52-9e1f-0c2b5a8d4f10";   // [spec] own service, random
constexpr char     PEND_RAW_UUID[]      = "6b1e0002-7a3c-4d52-9e1f-0c2b5a8d4f10";   // [spec] notify: raw samples
constexpr char     PEND_STAT_UUID[]     = "6b1e0003-7a3c-4d52-9e1f-0c2b5a8d4f10";   // [spec] notify/read: status, PEND_STAT_BYTES
// Status: uint16 battery mV, uint8 level %, uint8 flags (PEND_FLAG_*), uint32 packets sent.
constexpr uint8_t  PEND_STAT_BYTES      = 8;       // [spec]
constexpr uint8_t  PEND_FLAG_CHARGING   = 1 << 0;  // [spec] status flags
constexpr uint8_t  PEND_FLAG_REST       = 1 << 1;  // [spec]
constexpr uint8_t  PEND_FLAG_IMU_OK     = 1 << 2;  // [spec]
constexpr uint8_t  PEND_IMU_ADDR        = 0x6A;    // [DS] LSM6DS3TR-C I2C address on the XIAO Sense (SA0 high)
constexpr uint16_t PEND_ODR_HZ          = 104;     // [spec] gyro and accel output rate set in the sketch (LSM6DS3TR-C ODR code 0100)
// Raw packet: uint32 micros of the first sample, uint16 sequence, uint8 count, uint8 reserved, then
// per sample uint16 micros since the previous one and gx gy gz ax ay az as int16 (raw counts).
constexpr uint8_t  PEND_PKT_HDR         = 8;       // [spec] header bytes
constexpr uint8_t  PEND_SAMPLE_BYTES    = 14;      // [spec]
constexpr uint8_t  PEND_PKT_SAMPLES     = 16;      // [spec] samples per packet: 8 + 16 * 14 = 232 bytes, fits the 244 of an MTU of 247
constexpr float    PEND_GYRO_MDPS_LSB   = 8.75f;   // [DS] LSM6DS3TR-C gyro sensitivity at +-250 dps
constexpr float    PEND_ACC_MG_LSB      = 0.061f;  // [DS] LSM6DS3TR-C accel sensitivity at +-2 g
constexpr uint32_t PEND_PKT_MAX_AGE_MS  = 300;     // [est] a packet is sent at the latest this long after its first sample
constexpr float    PEND_HYST_RAD_S      = 0.035f;  // [est] about 2 deg/s: a zero crossing counts once the rate is past this on the other side
constexpr float    PEND_STILL_RAD_S     = 0.02f;   // [est] rate within +- this of its mean for PEND_STILL_MS = at rest: the mean is the gyro offset
constexpr uint32_t PEND_STILL_MS        = 2000;    // [est]
constexpr float    PEND_GAP_S           = 10.0f;   // [est] no crossing for this long: the swing is over, the next one starts afresh
constexpr float    PEND_VBAT_DIV        = 1510.0f / 510.0f;   // [DS] battery divider 1 MOhm / 510 kOhm (Seeed schematic; measured 999k/508k in the Seeed forum)
constexpr float    PEND_ADC_FS_V        = 3.6f;    // [DS] nRF52840 SAADC full scale with the internal 0.6 V reference and gain 1/6
constexpr float    PEND_BAT_FULL_V      = 4.2f;    // [DS] Li-ion/LiPo end-of-charge voltage (BQ25101)
constexpr float    PEND_BAT_EMPTY_V     = 3.3f;    // [est] counted as 0 % (linear between, a rough level)
constexpr float    PEND_BAT_LOW_V       = 3.5f;    // [est] below this the UI asks for charging
constexpr uint32_t PEND_STATUS_MS       = 1000;    // [est] status notification period (XIAO)
constexpr uint32_t PEND_SLEEP_MS        = 120000;  // [est] (builder 2026-12-07: 10 min too long) not connected and not moved this long: the XIAO switches off (System OFF), motion wakes it (IMU wake-up on INT1)
constexpr float    PEND_WAKE_MG         = 62.5f;   // [est] wake-up threshold of the IMU (slope of the acceleration), steps of 31.25 mg (+-2 g / 64)
constexpr uint32_t PEND_ADV_SLOW_MS     = 1000;    // [est] advertising interval after the fast phase: the stand connects within about this
constexpr uint8_t  PEND_ADV_FAST_S      = 30;      // [est] fast advertising (20 ms) this long after start and after a disconnect
constexpr uint32_t PEND_IDLE_TICK_MS    = 100;     // [est] loop period while not connected: the CPU sleeps in between, the IMU idles at 12.5 Hz
constexpr uint32_t PEND_LED_PERIOD_MS   = 1000;    // [est] not connected: one LED flash this often (blue, red when the battery is low) until it sleeps (builder 2026-12-07)
constexpr uint32_t PEND_LED_FLASH_MS    = 30;      // [est] length of a flash
constexpr uint8_t  PEND_SKIP_CYCLES     = 1;       // [est] first swings after the release are dropped (the wheel still wobbles sideways)
constexpr float    PEND_FIT_PP_MIN_DEG  = 2.0f;    // [est] swings narrower than this (end to end) are noise, not used
constexpr float    PEND_FIT_PP_MAX_DEG  = 60.0f;   // [est] wider ones are not used (the T(amplitude) line bends)
constexpr uint8_t  PEND_FIT_MIN_N       = 5;       // [est] fewer usable swings: no result
constexpr float    PEND_EXTRAP_PP_RATIO = 2.0f;    // [est] widest / narrowest swing at least this: extrapolate to zero amplitude, else the mean period
constexpr uint16_t PEND_MAX_CYCLES      = 300;     // [spec] swings kept on the stand
constexpr uint16_t PEND_RING            = 1024;    // [spec] samples between the BLE task and the main loop (about 10 s), power of two
constexpr uint16_t PEND_WAVE_N          = 300;     // [spec] points of the live curve in the UI
constexpr uint8_t  PEND_WAVE_DECIM      = 4;       // [spec] every 4th sample goes into it: 300 points = 11.5 s
constexpr uint32_t PEND_REQ_TIMEOUT_MS  = 30000;   // [est] the UI has not asked this long: pendulum mode off, the AirSpy gets the BLE back
// Pendulum measurement from step 1 (builder 2026-12-15): it waits for a clean bifilar swing, measures until T0 is
// certain, then stops by itself. A swing is clean when the wheel turns about the vertical and hardly sways.
constexpr float    PEND_LEN_MIN_M       = 0.1f;    // [est] thread length accepted, m (the stand keeps the last one)
constexpr float    PEND_LEN_MAX_M       = 5.0f;    // [est]
constexpr float    PEND_SPAN_MIN_M      = 0.02f;   // [est] thread spacing accepted, m
constexpr float    PEND_SPAN_MAX_M      = 1.0f;    // [est]
constexpr float    PEND_SWAY_MAX        = 0.5f;    // [est] (0.25 before the gyro offsets came off, 2026-12-15) rms rate about horizontal axes / rms rate about the vertical over a swing: above = swaying
constexpr float    PEND_T_STEP_REL      = 0.01f;   // [est] period of a swing within this of the one before
constexpr float    PEND_PP_GROW_REL     = 0.02f;   // [est] a swing this much wider than the one before was pushed (a free one only loses)
constexpr uint8_t  PEND_BAD_RESTART     = 3;       // [est] unclean swings in a row while measuring: the measurement starts over (single ones are left out)
constexpr uint8_t  PEND_OK_START        = 2;       // [est] clean swings in a row before the measurement starts (short damped threads, builder 2026-12-15)
constexpr float    PEND_DONE_REL_U      = 0.001f;  // [est] T0 this certain (standard error / T0; J: twice that): done; kept short (builder 2026-12-15)
constexpr float    PEND_ACCEPT_REL_U    = 0.003f;  // [est] the swing died out before PEND_DONE_REL_U: still a result up to this
constexpr float    PEND_NOEXTRAP_PP_DEG = 10.0f;   // [calc] without extrapolation only swings up to this (end to end): the period
                                                   // is then at most about 0.04 % long (+0.17 % at 20 deg, grows with the square)
constexpr uint16_t PEND_MEAS_MAX_CYCLES = 200;     // [est] measurement ends after this many swings, result or not

// ARM PENDULUM (builder 2026-12-16, calc/armpend.h, armpend.h): an arm with a weight on its own bearing about the
// wheel axis, the wheel clamped to it. A magnet on the arm passes the wheel Hall (PIN_WHEEL) at rest; the input
// then takes both edges. Mid-pass to mid-pass of the same direction = period, the time at the sensor tau gives
// the amplitude (theta0 = alpha / sin(pi tau / T), alpha = half the Hall zone, from the fit). Torque from a
// scale under the arm held horizontal: M = m_scale g r. J_arm = M T0^2 / 4 pi^2 from the empty arm; the wheel
// valve down and valve up, 1/T^2 averaged (the wheel's imbalance cancels).
constexpr uint16_t ARM_RING            = 256;      // [spec] Hall edges between the ISR and the main loop, power of two
constexpr uint32_t ARM_GLITCH_US       = 500;      // [est] a level held shorter than this is a spike (lift actuator: a few us), the edge pair is dropped
constexpr float    ARM_AMP_MIN_REL     = 1.2f;     // [est] swings narrower than this many Hall half-zones are not used, the swing has died out (1.5 until 2026-12-23: a tubeless wheel with sealant gave only 5 swings)
constexpr float    ARM_ACCEPT_REL_U    = 0.005f;   // [est] arm: swing died out first, still a result up to this (bifilar PEND_ACCEPT_REL_U 0.003; builder 2026-12-23: faster J, sealant damps hard)
constexpr float    SEALANT_DENSITY_KG_M3 = 1050.0f; // [est] tubeless sealant (latex in water with fillers), for its J (calc/armpend.h sealantJ)
constexpr float    SEALANT_CASING_M    = 0.003f;   // [est] tread + casing thickness: the sealant ring lies this far inside BSD/2 + width
constexpr float    SEALANT_U_REL       = 0.5f;     // [est] the sealant's J is rough (amount guessed, spread unknown): half of it goes into J's uncertainty
constexpr float    ARM_EXTRAP_RATIO    = 1.5f;     // [est] widest / narrowest swing at least this: T extrapolated to zero amplitude (else no result: the amplitude is only relative)
constexpr float    ARM_T_MIN_S         = 0.5f;     // [est] plausible period of the arm, s
constexpr float    ARM_T_MAX_S         = 10.0f;    // [est]
constexpr float    ARM_SCALE_G_MIN     = 10.0f;    // [est] scale reading accepted, g
constexpr float    ARM_SCALE_G_MAX     = 20000.0f; // [est]
constexpr float    ARM_SCALE_R_MIN_M   = 0.01f;    // [est] scale point from the axis accepted, m
constexpr float    ARM_SCALE_R_MAX_M   = 1.0f;     // [est]


inline float omegaFromRevPerSec(float rps) { return rps * 2.0f * PI_F; }

// kmhFromRevPerSec(), revPerSecFromKmh() and isCalibrated() live in settings.h.
// They depend on the drum circumference or the calibration factor, which can be
// overridden at runtime — here they could only see the default value and thus silently
// calculate something different from the rest of the firmware.
