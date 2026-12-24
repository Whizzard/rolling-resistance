# Logbook

What happened at the stand, day by day, newest first. Short entries: what was done,
what went wrong, what was learned. Details live in the documents linked from here;
measurement values only with their file under `data/` or the commit that recorded them.

Entries before 2026-11-25 were written on 2026-11-26 from the builder's notes and photos,
and from commit messages and dated passages in the documents (those name their source).
Days with only design or documentation work are left out.

## 2026-12-24

**GP5000 S TR 30-584 on drum 2.0**, automatic series 7.0 / 6.1 / 5.1 / 4.1 bar, 33 kg + wheel, 15 °C
(vmrr.de runs `continental-gp5000-s-tr-30-584-2026-12-24-0908` to `-0947`, `data/sd/vmrr/`). At 28.8 km/h
Crr 0.00438 / 0.00452 / 0.00477 / 0.00513. The same tire, wheel, load and temperature on drum 2.0 with the
10 kg weight (stand 0.4, series `-2026-12-11-1543` to `-1620`) gave 0.00391 at 5.04 bar and 0.00425 at
4.12 bar: since the springs about +0.00086 at every speed and pressure, a constant 0.29 N more drag under
load (raw and idle loss of both series in the protocols). The wheel load of stand 0.5 is still the one
measured on 2026-12-11 with the weight. BRR 30-622 at 29 km/h (comparison page, 2022): 0.00292 at 5.0 bar,
0.00322 at 4.0 bar. W14 −0.58 N: the post-run zero was read
at "Drum still" (3 km/h) while the shorted motor still braked the drum (raw recording, step 13.1).

**Drum coast-down, no tire**, 65 km/h to standstill with the drive released, raw recording
`data/sd/vmrr/2026-12-24-082551`. The load cell keeps reading during the coast: the motor's own drag
(rotor on stator, inside the cradle) is 0.06 Nm near standstill and 0.14 Nm at 62 km/h. External loss =
cell − J·dω/dt with the learned J 1.653 kg·m²: 0.046 Nm + 2.11·10⁻⁴·ω², against the driven baseline
0.0092 + 2.19·10⁻⁴·ω²; 0.03 to 0.036 Nm higher at 15 to 60 km/h (0.06 to 0.08 N at the drum surface,
Crr 0.0002 at 417 N). Cell zero before and after equal to 0.003 Nm, no hysteresis in the cradle. Not the
cause of the GP5000 gap of 2026-12-02 (0.7 N).

## 2026-12-23

**First 622 wheel, tubeless: Vittoria Corsa Pro Speed 28-622** on DT Swiss XR 331 and the drive hub, pressure
series 6.5 to 3.1 bar (vmrr.de runs `vittoria-corsa-pro-speed-28-622-2026-12-23-1840` to `-1937`). **Not clean:**
at times the stand shook hard and went into resonance, the builder damped it by hand during the run (note on
each run). The home WLAN dropped for 30 min during the series and the firmware did not rejoin (fixed in
fw-2026-12-23). Arm pendulum: with sealant the swing loses about 17 % per period; the valve-down T₀ was lost with
the page and rebuilt from the raw recording `data/sd/vmrr/2026-12-23-175611` (tools/armpend_replay):
J_wheel 0.0721 kg·m², plus about 30 ml sealant estimated, 0.0757 provisional.

**Drum calibration** without the stirrup: 1000 g lies in the end stop's range and bent the fit (linearity
0.26 %), dropped; 23.573 µN/count accepted with 200 and 500 g (`calibration.md` on the stand).

## 2026-12-21

**Pendulum arm built** ([04-hardware](04-hardware.md) §18). Scale reading with weights and finger plate, arm level:
395 g at 250 mm (scale good to 5 to 10 g, about 2 % on J), M = 0.9684 N·m, stored on the stand. Empty-arm swing
(T₀, J_arm) still to do.

**Stand revision 0.5** for the springs of 2026-12-20 (vmrr.de/stand#revisions, Setup text on the stand).

**First run on 0.5: Schwalbe SX-R 42-406** at 5 bar, 15 °C, same wheel as on 2026-12-12 (6A tube, MD25, black
hub, J 0.0345 kg·m² bifilar). Crr corrected 0.00308 / 0.00350 / 0.00369 / 0.00374 at 15 / 28.8 / 40 / 65 km/h
against 0.00301 / 0.00347 / 0.00361 / 0.00378 on 0.4 (run schwalbe-sx-r-42-406-2026-12-12-1250): −1.1 to
+2.3 %, inside u(Crr) ≈ 0.0001 (k = 1). Load cell factor unchanged since 2026-12-02. W14: zero shifted by −0.685 N after the run.

**The SD card took no new files**: neither raw stream nor protocol of this run were written ("Raw data: file not
created", "Report not written: file system" in events.log), so nothing went to vmrr.de. The /vmrr listing ends at
the runs of 2026-12-13; the runs of 2026-12-15 and 2026-12-16 are no longer found on the card (their uploads are on
vmrr.de). The result exists only as the stand's run state, saved as
`data/reconstructed/schwalbe-sx-r-42-406-2026-12-21-1409/api-run.json`.

## 2026-12-20

**Constant-force springs instead of the weight.** All Sodemann springs arrived; four replace the
10 kg weight on the arm, the rest are spare (builder). On the printed spring drums and forks
([04-hardware](04-hardware.md) §7.17); the fork cheeks get a counterbore for the T-nut M6, which
was too short. Wheel load checked with a crane scale at the axle: 33.14 kg (photo).

![Springs on their drums, strips to the chain](img/2026-12-20-springs.jpg)
![Crane scale reading the wheel load](img/2026-12-20-load-scale.jpg)

**New calibration method: weight on a string at the drum edge** (builder). The printed hook
([04-hardware](04-hardware.md) §20) plugs into a hole in the drum's end face and holds the string; a
printed stop on the torque arm catches a screw in the motor flange and holds the drum.

![Hook at the drum edge](img/2026-12-20-drum-hook.jpg)
![Stop on the torque arm](img/2026-12-20-rotor-stop.jpg)
![500 g weight in its holder on the string](img/2026-12-20-calib-weight.jpg)

## 2026-12-14

**How to get J_wheel quickly, comfortably and reliably.** After the Erlkönig of 2026-12-13 the
open question again. Three options: (1) the bifilar pendulum as so far
([08-stand](08-stand.md) §6.2), perhaps helped by an Arduino with an IMU, but still threads and
lengths to measure; (2) the wheel in the fork with an added mass of a few 100 g, swinging out,
read by the wheel Hall; (3) the wheel turning freely, driven from the drum by a round belt,
torque from the load cell. 2 and 3 are being weighed and may be tried.

## 2026-12-13

**More tires in, among them rarer pieces.** A boot full of tires and a box of wheels and rims,
among them a 622 wheel and a new rim 30 mm wide for the Michelin Radial.

![Tires in the boot](img/2026-12-13-tires-boot.jpg)
![Wheels and rims](img/2026-12-13-rims.jpg)

**More tires measured** on drum 2.0: Michelin Blue Flange 44-406, Marathon Plus 47-406,
Schwalbe One 28-406, Continental GrandPrix Erlkönig 28-406 (six pressures, 8.1 to 3.6 bar) and
Contact Urban 32-406 (runs on vmrr.de/logs, `data/reports/*-2026-12-13-*`).

**Rolling resistance that fell again at 65 km/h.** The Erlkönig series showed Crr dropping from
about 0.003 at 28.8 km/h to 0.0012–0.0025 at 65 km/h at every pressure, which cannot be. Cause:
the correction for the wheel's own loss (air, bearings) comes from the wheel spin-down and scales
with J_wheel; with an estimated J (no pendulum, wheel not weighed exactly: 0.0616–0.0638 kg·m²)
and a very good tire it overcompensates at high speed. With the Blue Flange's bifilar J on the
same rim and hub, tire swapped by mass (0.0283 kg·m²), the curves are flat
(957c79c, 7d6d585; `data/2026-12-13-erlkoenig-j/crr.csv`, `analysis/plot_j_overcomp.py`).

![Erlkönig Crr over speed, estimated vs. corrected J](img/2026-12-13-erlkoenig-j.png)

## 2026-12-12

**Contact Speed series cancelled at 3.6 bar, the first three pressures rebuilt.** The fourth
pressure of the series (`data/sd/vmrr/continental-contact-speed-28-406-2026-12-12-1937`, 7, 6, 5 and
3.6 bar) lost its air going up to 65 km/h; the cancel dropped the three finished pressures (W27).
Rebuilt from the raw stream's point notes (`tools/reconstruct_run.py`, `data/reconstructed/`), as were
the plateaus of run 1754 that its Repeat had thrown away; on vmrr.de marked "reconstructed". Since
fw-2026-12-12 a pressure drop no longer stops the run: the series goes on at a lower pressure or
ends with the post-run.

**First automatic pressure series on stand 0.4.** Schwalbe SX-R 42-406 (5, 4, 3 bar,
`data/sd/vmrr/schwalbe-sx-r-42-406-2026-12-12-1250`) and Vittoria Veloce 44-406 in six pressures
(`data/sd/vmrr/vittoria-veloce-44-406-2026-12-12-1527`, one raw log for the series) ran without a hand
on the valve. Both show the zero shift W14 of about −0.63 N after the run, the same in both: likely
an offset of the new lift geometry, still to be found. Runs with the SX-R's tube and hub corrected
(Vittoria Latex, Sturmey Archer 90) and J 0.0400 kg·m² also for the Vittoria wheel until it is swung
(`data/reports/*-2026-12-12-*`).

**Upload hung for hours ("Generic error", "Server -1").** Two faults: the TLS key exchange of the
stand took 35 s against a 30 s limit (tcpdump), and the stand read the server's answer with a 1 s
timeout, so every run went up again and again. Fixed in fw-2026-12-12 (handshake limit 110 s, read
timeout 30 s); the six pending runs went up within minutes.

**Contact Speed 28-406 lost all its air at 65 km/h** (Ginkgo Latex, first pressure of a series,
`data/sd/vmrr/continental-contact-speed-28-406-2026-12-12-1754`): 6.5 to 0 bar in about 15 s as soon as
the drum reached 65 km/h, still falling while it slowed. As the valve leak of 2026-12-11, or the
tube; to be checked.

## 2026-12-11

**Wheel load geometry changed, weight down from 50 to about 35 kg** (builder, rough): more lever for the lift,
less for the weight, the load now closer to a normal-weight rider's tire load in a velomobile. The weight is
to be replaced soon by two constant-force springs (Sodemann, sodemann-federn.de): less mass, less resonance
and less tendency to oscillate.

**Valve bleeder still fiddly; decision: 12 mm thru-axle.** Hard to adjust, and at times it lets air out
unasked, e.g. above 60 km/h: the build is too heavy, the hinge moves outwards and pushes the valve
(builder). The letting-down method was changed again (087e823: a failed pass repeated, give up only after
several). For more travel of the slide's bearing the test wheel goes to a 12 mm axle (variant AXLE=12,
bc93d1a, [04-hardware](04-hardware.md) §16.0).

**The valve lever leaks at 65 km/h.** In a series the tire lost pressure at speed with nothing triggered
(`events.log` 12:06 `FAULT: tire pressure drop`). Builder: centrifugal force bent the clamp, the lever's
bearing went outwards and the tip pushed the pin. Revised: axle over the clamp's back at the pin's height,
lever as long as before, spoke head instead of the M4 clamp, two spokes with a hinged coupler (352fd70 and the next,
[04-hardware](04-hardware.md) §16.0b). The letting-down before it reached the start pressure, but the
3-pass probe took 0.134 of 0.356 bar unmeasured (11:51); since b61f95b a 1-pass probe, then at most
doubling (fw-2026-12-11).

## 2026-12-10

**Four crashes at speed, cause found.** From 08:10 the stand rebooted four times with `reset=panic`
(`events.log`), twice in the end-stop test on the way to 40 km/h; none in the whole log before the
glitch-filter firmware a3670eb. A crash report now goes into `events.log` (core dump summary,
a562ab9): task ipc1, i.e. during a flash write. The pulse-counter interrupt runs even then, but called
Arduino's `micros()`, which lives in flash; fixed with `esp_timer_get_time` ([10-firmware](10-firmware.md) §5.2).

**Wheel lift by linear actuator in use** (DCHOUSE 12 V, two relays; firmware f165f58, Setup a1716c1,
[04-hardware](04-hardware.md) §17): the stand lifts the wheel for zero, idle loss and coast-down, runs
the drum up alone and lowers the wheel at 10 km/h. It brought back an old problem in a new form: the
actuator's DC motor, like the brake relays before (2026-11-26), couples through the wiring into the drum
and wheel Hall inputs; the false edges give wrong speeds and abort warm-up or coast-down.

**4.7 nF at the drum and wheel Hall did not cure the interference; the counter's glitch filter does.**
With the capacitors fitted (builder), tested by remote over the web API, wheel on the drum: brake
relays clicking at standstill and the motor running up to 28.8 km/h were clean; the relay brake's
motor short while turning gave one spike on both inputs; the **lift actuator** while it runs gave bursts
on both (up to 30 drum and 17 wheel edges in 2 s at standstill), many on the drum input alone, which the
crosstalk filter cannot catch. Lowering the wheel at 10 km/h ended in the fault "drum marks disagree
with motor" (raw logs `data/sd/vmrr/2026-12-10-001553`, `-001739`, `-001904`). With the new glitch filter
on the pulse counters (12 µs, commit a3670eb, switched on in Setup) the same sequence was clean: no
edge during any lift move at standstill, lowering at 10 km/h without a fault, 959 drum and 222 wheel
edges with no echo, no crosstalk withdrawal and no split interval (`data/sd/vmrr/2026-12-10-072803`,
`-072856`). The other way, suppression at the source (TVS diode, capacitors, RC filters, shielding), is
more work at once; first step planned: 100 nF and a bidirectional TVS across the actuator motor. The
filter stays on meanwhile.

## 2026-12-09

**Valve bleeder, first version, tried; second version designed.** The servo module for a pressure
series (servo on a slide at the hub, ring on a bearing round the axle, a spoke out to a cap on the
valve; `hardware/valve_bleeder_mount.py`, commits 5e755e7 to 80b0ca8, [04-hardware](04-hardware.md) §16)
worked in principle, but adjusting and setting it up was fiddly (builder: the spoke bends, the joints
shift, it sticks when it tilts). Version 2 keeps the hub end and replaces the valve end by a fixed-length
clamp and a two-armed lever that the spoke only pulls (`hardware/valve_lever.py`, commits 6448243 on,
§16.0b); to be printed and tested on 2026-12-10.

## 2026-12-08

**First measurement run on drum 2.0** (schwalbe-pro-one-sr-28-406-2026-12-08-1219): Crr 0.00385
at 28.8 km/h. The stand still wrote "Drum 0.2" (Setup now "Drum 2.0") and the rim "Schwer", which is
the Kinlin TL-21 (21 mm, renamed on the stand); both corrected in `data/reports/<id>-drum.md`, `-rim.md`.
The live power kept dropping out in the warm-up: about 85 extra drum-mark edges in 10 min, each
2 to 3 µs before a wheel-Hall edge (about one wheel edge in 20), none with the wheel lifted. The
wheel sensor couples into the drum input (GPIO 4); the extra edge made the drum speed jump to 31 to
33 km/h for one revolution and the live value wait for steady speed again (raw log of the run). The
motor Hall (GPIO 7) has never delivered an edge in any raw log.

**Drum-independent drive, empty drum 2.0, live.** Nothing fixed about the drum but its
circumference: inertia, idle loss and marks per revolution are learned and stored per drum
(commits 7b2f936 to the day's last). The inertia comes from the load cell in every run-up: 1.80
to 1.85 kg·m² on drum 2.0 with the motor, where the calculated kt·I gave 1.56 to 1.64 (the cell
reads 7.5 % more torque than kt·I over the same ramps; ramp method 1.77). Speed loop simplified
(no I hold, one error): at most 0.1 km/h over at 10, 15, 28.8 and 40 km/h. STOPs that did not
get through: the SD file list held the web task 3 to 7 s (fixed, 6f787f9). Speed limit now at the
surface with the set circumference. Raw logs `data/sd/vmrr/2026-12-08-*` once pulled.

## 2026-12-07

**New drum finished and mounted (drum 2.0).** Clamps off, outer edge milled true (a lever on a pivot pin turns the drum past the cutter),
running surface smoothed a little with an orbital sander; mounted in the stand and balanced with
55.25 g of washers and screws (builder, photos on vmrr.de/build).

**Speed control on the empty drum, live** (wheel lifted, builder's go). Drum 2.0 with the motor:
J about 1.6 kg m² from the run-up current and the coast-down (raw_2026-12-07-232834 and the
following logs on the SD; the loop measures it in every run-up since def8443, 1.5 to 1.7). Coast-down
0.11 km/h/s at 3 km/h, 0.23 at 28.8; breakaway 2.4 Nm. Every run-up from standstill went 0.5 to
0.6 km/h over 28.8 and took 15 s to settle: the learned offset between drum marks and controller
speed ran to its limit while the marks still read 0 at the start. Fixed, and the I part holds while
the plan accelerates: 0.1 km/h over, settled in about 3 s. The speed below 10 km/h is taken over the
last second of marks instead of a whole revolution: braking, the display jumped 3.8/2.9/3.4/2.2 (builder).

**Drum 2.0 in.** Circumference 2.934 m (Ø 933.9 mm) as set on the stand, now also the default in
`config.h`. Drum 14.4 kg without its axle; axle 15 × 330 mm chromoly (builder). Its moment of
inertia is not yet measured: `CELL_INERTIA_KGM2` and the idle-loss constants are still those of
drum 1.x. First two runs (schwalbe-pro-one-sr-28-406-2026-12-07-1929, -1937, on the SD) held
28.56 and 27.66 instead of 28.8 km/h in the warm-up: two speed-controller faults that a drum
needing more than the model's duty brought out, fixed in `speedctl.cpp`; then the loop rebuilt
around a load-carrying feed-forward and released as fw-2026-12-07 (8e72dec).

**One drum magnet the wrong way round** (builder): the Hall skipped that mark, the control jerked,
found only by the sensor LED. The firmware now checks the marks at steady speed and stops with a
FAULT on missing or extra marks ([07-safety](07-safety.md) §4, `calc/markcheck.h`). In the
following warm-up the live values kept dropping out: extra edges splitting a mark interval
(also three times in 45 s in run -1937) made the drum speed jump by up to 1.6 km/h.

**Drum revisions renamed** (builder). The old aluminium drum is 1.x: 1.0 the first runs (called 0.1
until now), 1.1 after the refit with more screws on 2026-11-29 (called 0.2), 1.2 after the re-cover
of 2026-12-06. The new plywood drum is 2.0. Protocols under `data/` keep what the stand wrote;
vmrr.de maps the old names (hosts repo, sites/vmrr.de/runs.js `DRUM_ALIAS`).

## 2026-12-06

**Old drum re-covered (drum 1.2).** Aluminium plate off, lateral runout straightened, separating
strips glued in, the holes in the plate drilled out for less tension, plate fitted again (builder).

**New drum: halves milled and glued together.** The cured halves milled true on the inside and
roughly pre-milled on the outside, then glued together with epoxy and the lateral runout pressed
out as far as it would go (builder; photos on vmrr.de/build).

## 2026-12-05

**New drum: outer wall glued.** Strips for the outer wall cut to length, sanded and test-screwed
onto the discs, then glued with epoxy thickened with cotton flock. A temporary lever on a pivot
pin built at the milling machine, to turn the drum past the cutter while milling the inner and
outer edge true (builder).

**vmrr.de chart: W axis turned over.** 0 W at the top, so good is up and the curves rise instead of
falling, which reads more positively, although resistance is by nature a loss (builder).
Hosts repo, sites/vmrr.de/runs.js.

**First firmware release on vmrr.de.** fw-2026-12-05 (commit 0eb5eab), vmrr.de/firmware. From the
next flash on the stand fetches releases by itself while idle ([10-firmware](10-firmware.md) §14.1).

## 2026-12-04

**Building the new drum.** 15 mm film-faced plywood. Today calculated, marked out and rough-cut.
Next: sanding, gluing the segments of the running surface onto the discs, milling the inside
true, gluing the halves together, then milling the running surface true (builder). Cutting plan:
[06-open-questions](06-open-questions.md) E2.

**Drum 0.2 taken apart.** Chequer plate removed again, the two large discs loosened at the spacers
to get the lateral runout out. Perhaps glued together afterwards for more stiffness (builder).

## 2026-12-03

**Speed control rebuilt on a drive model.** Jerk-limited planned acceleration along 90 % of the load
cell and the input current, feed-forward from drum and wheel inertia, control values tunable without
flashing; tuned at the stand to 15, 40 and 60 km/h within about +0.1 km/h (builder). Model and
tunables: [10-firmware](10-firmware.md), parameters: [03-parameters](03-parameters.md).

**Wheel alignment (track) tested.** Minimal changes of the wheel axle make the tire scrub audibly and
the wheel move sideways on the drum; presumably the measured values rise with it (builder, not yet
measured separately). A way to adjust the alignment correctly and to validate it is in work.

**New drum begun.** Resonances of the old drum lead to noticeably higher measured values (builder).
Cutting plan: [06-open-questions](06-open-questions.md) E2.

## 2026-12-02

**First series with the GP5000 completed.** Continental GP5000 S TR 30-584 (builder). In the
repository so far: run continental-gp5000-s-tr-30-584-2026-12-02-1134 (data/reports/); the later
runs follow with the next sync.

**Load cell recalibrated, now up to 2 kg.** 17:27, directly at the cell: 23.695 µN/count, before
23.696; linearity 0.022 % of the load (data/sd/vmrr/calibration.md). The factor is confirmed up to
2 kg, the results stay as they are.

**Wheel load on the stand corrected.** The 47.72 kg without the wheel, measured on 2026-12-01, had
not been entered on the stand; the GP5000 runs of today still have 49.8 kg in their protocols
instead of 48.80 kg. The revision of the 11:34 run corrects it
(data/reports/continental-gp5000-s-tr-30-584-2026-12-02-1134-revision.md); the later runs get theirs
with the next sync.

**Hubs for 19 mm axles fit.** The stand can now take wheels with hubs for 19 mm axles (builder).

**Firmware updates over WLAN.** The stand takes its firmware over the home WLAN, signed with a key
of its own, and goes back to the previous one if nobody confirms the new one (the fallback is not
tested yet); the USB cable is no longer needed for it ([10-firmware](10-firmware.md) §14,
[07-safety](07-safety.md) §4.z).

## 2026-12-01

**Pro One rim identified: Kinlin TL-21.** The unknown 36-hole rim entered as "Schwer" is a
Kinlin TL-21, 21 mm inner width (builder; the stand had 28 mm). The four completed Pro One runs
corrected in their revisions (data/reports/*-rim.md, `tools/report_pdf --rim`).

**Tire photos.** One photo per tire as tested in data/photos/ (`tools/add_photo.py`), on page 3
of every report PDF and on vmrr.de/logs.

**Wheel load measured: 47.72 kg without the wheel.** Hanging scale at the axle, wheel removed
(builder). Until now every run had 49.8 kg entered; the real load with the wheel was 49.0 to
49.6 kg. All runs re-evaluated with it as revision R4: Crr 0.5 to 1.7 % higher, the power at
the tire unchanged ([03-parameters](03-parameters.md) `LOAD_NO_WHEEL_KG`, data/reports/*-revision.md).

**Butyl against latex on the SX-R.** Pressure series 4 / 5 / 6 bar with a Schwalbe 6A butyl tube
(runs schwalbe-sx-r-42-406-2026-12-01-1517, -1442, -1504) against the latex runs of 2026-11-29/30:
the butyl tube costs 3.3 / 2.5 / 2.0 W at 28.8 km/h, about 19 to 13 %.

## 2026-11-30

**Michelin Radial on too narrow a rim.** The builder was told that the Radial's tread looks
round on the MD25 (25 mm inner width) instead of flat; the tire is designed for a wider rim and
rolls clearly better on one. The Radial runs so far (2026-11-29-1157, -1615, -1724) are not
representative of the tire; further tests only on a fitting rim (builder).

**The stand runs on its own.** Since today it joins the home WLAN and stays there during runs,
uploads each finished run with raw data to vmrr.de by itself, and sends a push message to the
builder's iPhone when it needs a hand. Apart from changing the wheel, lifting and lowering it and
changing the pressure, a run needs nobody at the stand. First run published this way:
michelin-blue-flange-44-406-2026-11-30-1237 (commits b04d5fb, 4345a8a, 9dcf160, 0832631;
[10-firmware](10-firmware.md) §11.8).

**Stand unreachable, reboot loop on upload, a run hung; drift criterion raised.** The stand
fell off the home WLAN and stayed on its access point while a run window was open; then it
answered nobody although "connected": internal RAM down to 6 kB free, no buffers for replies.
Large buffers moved to the PSRAM (94 kB free since). The first upload after a run rebooted the
stand four times (TLS handshake starved the idle task, task watchdog). One spike on the unwired
index-Hall pin switched revolution counting to the index for good and the next run hung in its
first point. Run 2026-11-30-1101 (SX-R 42-406) was discarded by W08 with 0.030 N: of 13 runs
with a pre/post comparison 4 lay above 0.02 N, always post-run lower (bearings warm). Criterion
raised to 0.04 N ([09-measurement-theory](09-measurement-theory.md) §8.8); runs 2026-11-29-1157,
2026-11-29-1724 and 2026-11-30-1101 count as valid on vmrr.de with a note, 2026-11-28-2034
(0.042 N) stays invalid. Since then the stand keeps an event log on the SD
(`data/sd/vmrr/events.log`).

**Review of vmrr.de; all runs evaluated the same way (R3) and published.** A review of the
published data like a scientific peer review found: invalid runs (W08) drawn and averaged in the
chart and used in this logbook and the FAQ, an uncertainty budget without remounting and drift,
runs evaluated in different ways, "-dirty" firmware and unpushed data, one entered wheel load for
every wheel, the AirSpy temperature called tire temperature, aborted runs unpublished
([11-review](11-review.md) §8). Since then every run is evaluated with `tools/report_pdf --uniform`
(measured drum inertia, idle loss at one speed, drift normalisation, full budget, ν_eff); u(Crr)
is about 2 % (k = 1). All 21 runs are on vmrr.de, aborted and invalid ones marked and left out of
the chart. Drum 0.1 against 0.2 with valid runs only, Crr norm. at 28.8 km/h:

| Tire | Drum 0.1 | Drum 0.2 | Change |
|---|---|---|---|
| Michelin Blue Flange, 4 bar | 0.00459 (2026-11-28-2011) | 0.00385 (2026-11-29-1830) | −16 % |
| Schwalbe Pro One, 6 bar | 0.00549 (2026-11-28-2119) | 0.00486 (2026-11-29-1803) | −11 % |
| Schwalbe SX-R, 5 bar | 0.00487 (2026-11-28-1806, 5.07 bar) | 0.00415 (2026-11-29-1911, 4.95 bar) | −15 % |
| Michelin Radial, 7 bar | — (1157 invalid) | 0.00419 (2026-11-29-1615) | — |

Sources: `data/reports/*-revision.md` (R3).

**Hub of the MD25 wheel: 32 spokes** (builder). The stand's parts list had the one hub entry
changed to 36 spokes on 2026-11-28 21:11; every run on the MD25 wheel from then on carries 36 in
its protocol. Corrected in the revisions; the entry on the stand is still to be fixed in Setup.

**AirSpy temperature is the air's** (builder). The sensor sits on the valve outside the tire;
protocol, PDF and vmrr.de call it air temperature since.

## 2026-11-29

**Drum revision 0.2** (builder). After the run at noon (1157) and before 1615 the chequer plate
was screwed again with more screws; the surface is smoother. Runs from 1615 on count as drum
0.2, the ones before as 0.1; the stand writes it into every protocol since ("Stand revision:
Drum 0.2 …", set in the evening), vmrr.de filters by it. The circumference was not measured
again after the rebuild (`DRUM_CIRCUMFERENCE_M`, [03-parameters](03-parameters.md) §1).

**Drum 0.2: much quieter, less vibration, lower power** (builder, evening). The stand runs
audibly quieter and with far less vibration since the plate was screwed densely. Same tires,
same pressure, 28.8 km/h, Crr corrected (drum 0.2 re-evaluated, see the next entry):

| Tire | Drum 0.1 | Drum 0.2 | Change |
|---|---|---|---|
| Michelin Blue Flange, 4 bar | 0.00460 (2026-11-28-2011) | 0.00385 (1830) | −16 % |
| Schwalbe Pro One, 6 bar | 0.00554 (2026-11-28-2119) | 0.00486 (1803) | −12 % |
| Schwalbe SX-R, 5 bar | 0.00468 (2026-11-28-1806) | 0.00415 (1911) | −11 % |
| Michelin Radial, 7 bar | 0.00528 (1157, tire not seated cleanly) | 0.00418 (1724) | −21 % |

*Corrected 2026-11-30: 1157 and 1724 are invalid (W08), and the SX-R value of 1806 is the one with the estimated J_wheel; see 2026-11-30.*

The order of the tires stays. Sources: `data/reports/*-2026-11-29-*-revision.md`, protocols under
`data/sd/vmrr/`.

**W12 on every drum-0.2 run: no idle loss subtracted.** All runs since the rebuild had only the
28.8 km/h plateau (builder's choice: quicker, and less noise on a Sunday), so the pre-run had one speed, the A0/B0 fit failed (W12) and the evaluation
subtracted no idle loss at all (0.09–0.14 Nm, Crr 0.0004–0.0006 too high). Firmware now takes the
pre-run mean as the idle loss at that speed (`IDLE_ONE_SPEED_TOL_KMH`, calc/loss.h); runs 1615,
1724, 1803, 1830, 1911 re-evaluated on the host (`tools/report_pdf --idle-one-speed`, revision R2),
the stand's files unchanged.

**Drum Hall misses marks; 9th magnet removed** (run `schwalbe-sx-r-42-406-2026-11-29-1857`,
Once per revolution the Hall missed the intermediate magnet and the mark before it; the
drum read 16.5 instead of 28.8 km/h (motor ERPM constant), the wheel watch tripped "circumference
jump" four times. Since run 1911 the stand counts 8 pulses per revolution (intermediate magnet off); firmware made robust against
missed pulses (`MARK_ECHO_GROWTH_PCT`, `MARK_SPAN_TOL_REL`). Run 1911 with 8 magnets still had 7
missed marks: the Hall gap is to be checked.

**Load arm on its stop in the warm-up** (run `michelin-radial-40-406-2026-11-29-1615`, builder).
The arm sat on the stop for the first ~4.5 min of the warm-up; the builder corrected the stop
during the warm-up. Raw log, 20 s windows: cell torque / (kt · motor current) 0.81 on the stop,
0.96–0.98 after; cell scatter σ 0.15–0.17 Nm on the stop, 0.085 Nm after. In the protocol the
warm-up M jumps from 0.65 to 0.80 Nm at minute 6. The measuring points came after the
correction. Detection planned from both signs
(`data/sd/vmrr/michelin-radial-40-406-2026-11-29-1615/`). Checked 2026-11-30: the run is valid.
All 9 measuring points have cell / (kt · current) 0.975–0.980 without drift, and the net torque
(loaded minus idle) is 0.988 Nm against 0.989 Nm in run 1724 with the same tire and pressure;
the 0.04 Nm by which 1724 reads higher sits in its idle points too, a zero offset, not the arm
(`data/sd/vmrr/*/points.csv`, `data/reports/michelin-radial-40-406-2026-11-29-1615-note.md`).

**Drum plate waves, the wheel does not run cleanly** (finding of 2026-11-28 and today, builder).
The aluminium chequer plate shows slight waves. Short term: plate off and screwed again with two
to three times as many screws; long term: a new drum, stiffer and more massive
([06-open-questions](06-open-questions.md) E2).

**Idea: calibrate at the drum circumference.** A weight at the circumference with the motor
blocked: calibrated where the load acts, no lever in between. For later
([06-open-questions](06-open-questions.md) C7).

**Michelin Radial 40-406, first run.** Latex tube, Alexrims MD25 (same wheel as the SX-R),
7.02 bar cold, 49.8 kg, tire 12 °C: Crr norm. 0.00514 at 28.8 km/h (0.00439 / 0.00551 / 0.00580
at 15 / 40 / 60 km/h), all plateaus 3/3 valid; W08 idle-loss drift 0.032 N. **The tire did not
sit cleanly on the rim: about 1 mm radial runout, estimated by the builder** — the result is to
be read with that. First run with the measured J, one dv/dt limit and the hold preset; 25 min
instead of 21 to 22. Run `michelin-radial-40-406-2026-11-29-1157` under `data/sd/vmrr/`.

**External review of the plateau measurement.** A plot of the 28.8 km/h plateau of run
michelin-blue-flange-44-406-2026-11-28-2011 showed the drum still accelerating in the
measuring window (28.63 → 28.96 km/h), so the result leaned on the J·dω/dt correction. Over
all eight runs it was 0.7–1.6 % of M (median), at most 4.7 % (`data/sd/vmrr/*/points.csv`).
Settling now also waits for net dv/dt < 0.010 km/h/s (`SETTLE_DVDT_KMH_S`,
[03-parameters](03-parameters.md)); not yet run on the stand.

**Drum inertia measured from the ramps.** The step of the cell torque at the start of 36 upward
plateau changes (wheel lifted) gives J = 1.82 kg·m² as the cell sees it, 6 % below the
calculated 1.94 (`analysis/j_from_ramps.py`, raw logs of 2026-11-28); the inertia correction
now uses it (`CELL_INERTIA_KGM2`). Same review, second round: point and settle limit now one
constant, a stricter limit for the baseline, and a hold preset in the speed control against the
creeping approach ([03-parameters](03-parameters.md)); not yet run on the stand.

## 2026-11-28

**Three tires compared, evening.** At 28.8 km/h, 49.8 kg, tire 11–13 °C, drum values: SX-R 42-406
4.07 bar 0.00524, 6.07 bar 0.00469; Michelin Blue Flange 44-406 3.98 bar 0.00460, 5.05 bar 0.00426;
Schwalbe Pro One SR 28-406 6.02 bar 0.00554 (own wheel, rim "Schwer", hub with higher idle
friction A1). Ranking and pressure effect (about −6 % per bar) the same at all plateaus. Review
afterwards: the anchor is lower after the plateaus in all 8 runs (−0.4 to −2.1 % in Crr), the tire
is still warming while the plateaus climb; calibration so far only up to 9.8 N while the cell sees
14–23 N. Sources: protocols under `data/sd/vmrr/` (runs 1854, 1925, 2011, 2034, 2119),
https://vmrr.de/logs/.

**Tire watch in the guided run.** Asked before the first 6 bar run: pressure drop over 0.5 bar,
wheel circumference jump over 8 % or a still wheel now stop the run with the brake.
Source: [07-safety](07-safety.md) §4.

**Axle load cells arrived.** The load cells for measuring the wheel load at the axle are here;
the builder is building the mechanics of a new axle mount with load measurement (until now the
wheel load comes from the lever balance and is entered). Source: builder, 2026-11-28.

**Pressure series SX-R begun; report format, PDF and vmrr.de/logs.** Report format refined, test
report PDF built (made on the PC since the stand overflowed its stack writing it), runs synced to
https://vmrr.de/logs/ and retrievable there. Corrected with the measured J_wheel, at 28.8 km/h:
5.14 bar 0.00499 and 5.07 bar 0.00492 (repeat after remounting the wheel, −1.4 %, mostly a
different wheel-loss model), 4.12 bar 0.00534 (+8 %). Settling fixed: points at 60 and
100 km/h had been taken during the acceleration. Sources:
[../data/reports/schwalbe-sx-r-42-406-2026-11-28-1806-revision](../data/reports/schwalbe-sx-r-42-406-2026-11-28-1806-revision.md) (revision
files of runs 1319, 1709, 1806), [10-firmware](10-firmware.md) §12.

**J_wheel measured, bifilar pendulum.** SX-R wheel 1.435 kg: J_wheel 0.0400 kg·m² instead of the
estimate 0.0693 (−42 %); the wheel-loss model scaled with it. Runs 1319 and 1709 still carry the
estimated J, so their Crr is low by about 2 % at 15 km/h up to 15 % at 60 km/h.
Source: [../data/2026-11-28-bifilar/README](../data/2026-11-28-bifilar/README.md).

**First test report online.** Run of the Schwalbe SX-R 42-406 (Vittoria latex, 5.14 bar,
49.8 kg): power at the tire 18.8 ± 0.7 W and Crr 0.00479 ± 0.00018 (k = 1) at 28.8 km/h,
Crr 0.00447 to 0.00490 over 15 to 60 km/h; the loaded drum did not break away and was
started by hand. From now on report.pdf on the card and a page per run on
https://vmrr.de/logs/schwalbe-sx-r-42-406-2026-11-28-1319; run ids carry tire, date and time.
Source: [../data/sd/vmrr/2026-11-28-1319/protocol.md](../data/sd/vmrr/2026-11-28-1319/protocol.md),
[../data/reports](../data/reports/schwalbe-sx-r-42-406-2026-11-28-1319.pdf), [10-firmware](10-firmware.md) §12.

**Spin zero tried and judged bad; acceleration raised.** Zero by spinning the drum at 10 km/h
forwards and backwards (test build, console `Z`): the crawl swung 9.2–13.3 km/h, the cell
reading was dominated by the drum's inertia (counts 108k–413k at "constant" speed), the
reversal failed (drum springs back after braking); revolution spread 0.06 Nm. Speed control:
the duty may now fall fast down to the no-load duty, the ramp lead is 2.3 km/h; 1 → 27.3 km/h
in 14.6 s instead of 19.4 s, peak 73 % FS at the cell, overshoot still +1.0 km/h at 28.8.
Source: [../data/2026-11-28-speedctl/README](../data/2026-11-28-speedctl/README.md) (uncommitted).

**Calibration moved to the cell itself** (builder's decision), done in the morning: measured
directly at the load cell, the arm lifted off the Bowden cable, a stirrup on the cable with
200, 500 and 1000 g (a 2 kg weight is ordered); F = m g, a straight line over all readings,
linearity in % of load with a graphic. Calibrated 13:18: 23.696 µN/count, linearity 0.014 % of
load, cell arm 85.0 mm. Since the rotor and its bearings are no longer in the calibration
path, the cogging of the motor no longer enters it. The check weight left the run, the lever
calibration over the 330 mm mark and the automatic zero by the motor of the day before were
dropped. The price: the geometry gets more critical, the dimensions have to be right to a
tenth of a millimetre (builder, 2026-11-29). Sources: [../data/sd/vmrr/calibration.md](../data/sd/vmrr/calibration.md),
[09-measurement-theory](09-measurement-theory.md) §5.1.

## 2026-11-27

**Motor flange made new** (workshop day, builder's report). The shaft bore was no longer
drilled on the mill: only pre-drilled roughly, then bored out on the lathe with the motor
housing chucked and the flange mounted, for better concentricity. On the way a fault of the
mill was found: centring on the bearing and drilling always ended with a marked offset despite
a precise dial gauge. Cause: the head was not trammed square, so every travel in Z shifted
the tool in X, the more the higher chuck, gauge or cutter stood. Trammed since.

## 2026-11-26

**SD card swapped, SD clock found at 400 kHz.** File transfers over USB ran at about
45 kB/s; the SPI clock register showed 400 kHz instead of the configured 10 MHz (the
driver raises the clock only in steps from 20 MHz upward). Set explicitly since then:
about 1 MB/s read (`SD_SPI_KHZ`, [03-parameters](03-parameters.md)). The old card's files
were backed up off the repo before the swap; the new card (64 GB) was formatted FAT32 on
the stand. Load-cell calibration became its own guided procedure with a calibration book
on the SD; the check weight in a run no longer replaces the factor.

**Second complete run with full raw logging** (SX-R 42-406, Vittoria latex, 4.99 bar,
49.8 kg, run `2026-11-26-1542` on the stand's SD). Check weight 0.55 % off the calibration,
the old +24 % riddle gone with L_cal 340 mm on the 85 mm arm. Findings from the raw log:
the wheel model from the lifted-wheel spin-down was about eight times too high (a single
spurious wheel pulse at the lift, and the model form A + B·ω²), which drove the corrected
Crr negative; re-evaluated from the pulses, about 0.005 at 28.8 km/h. The HX711 ran at
10.5 SPS: the RATE jumper on the SparkFun board is closed from the factory; cut by the
builder, since then 83.8 values/s with the same averaged noise
([04-hardware](04-hardware.md) §5.5). Wheel load newly measured: 10.46 kg at 84 cm, arm
20.5 cm, fork 1.7 kg at 84 cm, 49.8 kg.

**Short run with the fixes** (run `2026-11-26-1651`, SX-R, 15 and 28.8 km/h, 80 SPS): Crr
corrected 0.00447 / 0.00480, wheel model from the spin-down clean (A1 0.021 Nm, residual
0.068 rad/s). The check weight read 2.0 % off the calibration and was adopted as the new
factor (W18); the day before it was 0.55 % at 10 SPS. Warm-up flat from minute 7 in the
minute means of the raw log. Relay pulse test at standstill (console `X5`): no edge on
any input, load cell unaffected; the phantom wheel and mark pulses come only when the
relays short the motor while the drum turns (18 and 27 ms after the drop in this run),
and the echo filters caught them.

Work on the desk, not at the stand:

- **Web UI and run sequence** revised: tabs Manual · Measure · Setup, trend arrow next
  to the actual speed, Coast left of the speeds, uniform button labels (Next →,
  ← Back), warning sign at "hands off", live raw-value curve while zeroing, dial for
  the quarter turn, the quarter-turn reading started by a button instead of by itself.
- **Methodology:** step 5 reordered — check weight first, then the end stop with the
  weight on, then the weight read again (W22) and the zero read again (W21), to catch a
  bias from the overload. Linearity check over the measuring range (about 16 to 38 % of
  full scale) still open. [11-review](11-review.md)
- **Raw-data logging prepared:** microSD on the ESP32-S3, binary `.rrl` with µs time
  stamps, CSV zip on download; raw data on the SD only, the flash keeps settings (each
  with its last-changed time). Requirement F8a in [01-requirements](01-requirements.md);
  [10-firmware](10-firmware.md) §11. Built and host-tested, not yet flashed, no card fitted.
- **Wheel profiles:** lists of tires, tubes, rims and hubs in the flash, dropdowns in
  step 1, editing under Setup; each combination keeps its own wheel model, mass and J.
  The field "wheel" became rim + hub.
- **Storage on the SD card in use:** one directory per run or manual recording under
  `/vmrr/<date-time>/` (raw log, protocol, points), file browser in the web UI with a
  raw-file viewer, recording by hand from Manual. Two bugs found at the stand on the way:
  *.zip* downloads answered "not found", and formatting a readable card did nothing.
  [10-firmware](10-firmware.md) §11.
- Repository fully in English: German identifiers and file names removed from firmware, web UI,
  tools (`tools/console.py`) and `hardware/` (generators, exports and FreeCAD object names
  regenerated). Beam rider for the check weight redesigned with snap claws, the M6 screws
  only clamp ([04-hardware](04-hardware.md) §7.11); not printed yet.
- At the stand: drum marks and wheel count about 1200 edges/s at standstill, the same rate
  on both inputs; index and motor Hall quiet. Cause open.
- Firmware of commit f6ccf63 flashed. SD card at the stand: FAT, 3814 MB, "ready";
  write test with the console (`L1`, 5 s, `L0`): `/raw/up23.rrl`, 118562 B, 0 B dropped.
- Requirement F8a ([01-requirements](01-requirements.md)) extended: raw logging of the
  whole run, preparation, tare and check-weight calibration included, for checking
  suspected errors in the procedure later and as a reference.
- Commit c1131e7 pushed; the old history is on GitHub as branch
  `history-until-2026-11-24` (contains the stand's local WLAN password, judged
  uncritical by the builder).
- vmrr logo chosen: mark E3 "Rolling" (wheel with a time sector, speed lines, road).
  Files under `logo/`; favicon, touch icon and top-left logo in the web UI; favicon and
  the mark large above the name on vmrr.de (hosts repo `sites/vmrr.de/`, deployed),
  coming-soon stamp moved up; vmrr.de set in Comfortaa (self-hosted, rounded like the mark).
- Tubes get maker, model and material; rims maker, model, inner width and bead seat
  diameter, checked against the tire's ETRTO.
- Run header: tire state (unknown / new / ridden) and the optional measured tire thickness (mm),
  in the report and the CSV header (`tire_new`, `tire_thickness_mm`).
- Setup: "Reset" (all settings to config.h defaults, without confirmation) and the
  calibration-factor note removed; wheel mass and J_wheel fields removed (in the profile).
- **Drive direction detected instead of chosen:** slow start, the load cell must count
  positive, otherwise the sign is reversed (`DIRDETECT_MIN_N`). Found on the way: STOP
  did not end the slow start (breakaway measurement); fixed, [07-safety](07-safety.md).
- **Wheel profiles in Setup** with mass, bifilar readings and hub details (spokes, axle,
  brake, drive wheel, colour); step 1 only chooses a complete profile.
- Setup: load-cell raw display removed (shown in the run and on the Manual page);
  "learn direction" and "measure breakaway torque" replaced by a direction choice A/B
  and a "Test slowly" button (the same slow start that stops when the drum moves).
- Naming: "check weight" in step 5, "calibration weight" for the calibration; "test
  weight" corrected in [10-firmware](10-firmware.md), the balancing weight in
  [07-safety](07-safety.md) is a "trial weight".
- **Wheel model part of every run:** measured in step 6 with the idle loss; "without
  model" removed. The model now stores the inputs of its run (tire, tube, wheel, ETRTO,
  pressure, run id); a stored one may be taken only for the same wheel (pressure series).
  Fixed: a stored model counted as "from this run" when the spin-down failed.
- **Cup for the check weight** designed: Ø 50 × 50 inside, 1.5 mm wall, one M6 button
  head in a counterbore in the floor. `hardware/weight_cup.py`,
  [04-hardware](04-hardware.md) §7.13. Not yet printed.
- **SD wiring drawing** redrawn: one straight wire per contact to its ESP32 pin,
  pull-ups and decoupling capacitors drawn as parts. `hardware/sd-plan.pdf`,
  [04-hardware](04-hardware.md) §15.
- Run hint starts with the yellow warning sign and "Keep clear." whenever the drum
  turns under power (not in step 4, where it is turned by hand).
- Check weight shown live while it hangs and is read: deviation from the stored
  calibration (reread: from the first reading) as tiles, bar with the mark and a fine
  curve; without a calibration the raw counts with their scale.
- Separate noise measurement in the system check dropped; the noise is now taken from
  the tare values (σ and peak-to-peak).
- Raw log of a run gets step marks and the standstill results (noise, tare, check
  weight) as text; the protocol now lists the tare raw value, the check-weight counts,
  the factor they give and the date of the calibration in use.
- Repository fully in English; GitHub carries the full history again (passwords removed).

## 2026-11-25

**First complete test run** through all 14 steps of the guided run, with only a short
warm-up.

- First value for the **Schwalbe SX-R** — a test value, not a result: warm-up cut short
  and the problems below still open. No run file under `data/` yet; the value goes in
  here once the protocol is copied from the stand.
- **Problems:**
  - The drum sheet still runs in **waves** (out-of-round surface).
  - **Imbalance** of the drum.
  - Slight **runout at the motor flange**.

Also that day (sources: [07-safety](07-safety.md) §3 and §5, [04-hardware](04-hardware.md) §9.4,
`MARK_ECHO_PCT` in `config.h`; the run-down test from the working notes of that session):

- **Relay brake** wired into the e-stop chain and put under firmware control
  (`RELAY_BRAKE_WIRED` = true). Brake comparison from 35.9 km/h: relay short circuit and
  controller at 20 A brake the same, 2.8 km/h/s.
- **Drum Hall sensor mounted**, the 8 marks count; the 9th (index) magnet is still
  missing. Sporadic double pulses at high speed, now rejected by an echo filter.
- Run-down tested 100 → 80 → 60 → 40 → 20 → 0 km/h with 30 s plateaus.
  `V_MAX_KMH` = 100 km/h on the builder's instruction; balance and runout still TBD.

## 2026-11-24

**Stand day with the guided run** (source: [11-review](11-review.md) §0 and §5, commit
`ff57bdc`). Driven from "create run" through zeroing, end stop, check weight, pre-run
baseline and warm-up into the plateaus. Aborted twice and hung once, each time for a
software reason, fixed the same day (N1 to N3). First measurement points recorded, not
evaluated. **The check weight read +23.8 %** (1 kg at 330 mm: 4.007 Nm) — still open (N5).

Domain vmrr.de registered.

## 2026-11-23

**Drum bearing blocks replaced** (about this day, builder, 2026-11-29) by self-aligning
pillow-block bearings UCP202 for the 15 mm shaft
(https://www.ebay.de/itm/235351348912?var=535395754682): the rigid blocks were strained, the
frame too flexible for them.

**Hall sensors and load cell put into operation**, first calibration, first torques
measured. Details (commits `f5ce3df`, `31cabb4`, `9801500`; [07-safety](07-safety.md) §10):

- Motor drew current but did not turn (ERPM 0 at up to 6.4 A) after rewiring: Hall table of
  the controller re-detected.
- **Drum circumference measured with a tape: 2842 mm.** Load cell **calibrated** with the
  certified 1 kg at 330 mm on the 84 mm cell arm: 0.00002668 N/count.
- Calibration on the arm with 1000, 500 and 200 g: zeroing and calibrating scattered more than
  they should, from the cogging of the motor and the bearing friction in that path; many tries
  to get rid of it failed (builder, 2026-11-29). Led to the calibration at the cell on 2026-11-28.
- Running down by duty cycle fed back into the supply: 43.8 V, fault 1 at 40 → 15 km/h.
  Changed to braking; speed control tuned (0.8 / 1.0 km/h overshoot at 15 / 40 km/h, then
  ±0.2 km/h).

## 2026-11-21

Stand moved to the basement. Aluminium sheet on the
drum re-tensioned to smooth it (washers, tension band).

## 2026-11-18

**First test run, wired on the fly:** ESP32 and VESC at the drum, with the test wheel, and
the first web UI on the iPad. Load cell (HX711) and controller both answer the ESP32; at
8.2 V on the bus the controller answers but cannot drive — "answers" is not "can drive"
(commit `ee99cab`).

- **Problem:** drum bearings strained — they tilt and creak; the frame is too flexible for rigid bearing blocks. Pillow-block bearings ordered.

## 2026-11-17

**First commissioning of motor and drum on the controller** (commits `1dbed67`,
`2953df5`, `7d6a8a3`, `4ecd041`).

- Measured instead of assumed: 15 pole pairs (900 tachometer steps on 10 turns by hand),
  kt = 0.389 Nm/A, idle loss of the drum from the free spin-down 0.472 Nm + 3.178e-4·ω².
  Air drag at 60 km/h about a third of the useful signal (chequer plate).
- Braking on the power supply ended in overvoltage every time (fault 1, also with 20 A
  from 40 km/h). With a power supply there is no controller brake.
- Relay brake triggered from 101 km/h: the controller lost its supply and vanished from
  USB — this controller is powered only from its power input.
- Controller flashed from firmware 5.02 to 7.01; configuration written back as XML.

## 2026-11-16

Fork for the test wheel mounted.

## 2026-11-15

Commits `08658f4`, `8133c56`. **First flash** of the ESP32-S3 over the CH343 port; the
console comes up as intended. Status LED confirmed on GPIO 48.

## 2026-11-11

Torque balance begun. Drum planked with chequer plate, the last step of the drum build.

## 2026-11-01

**400 rpm, about 70 km/h, with the raw drum.** 120 km/h was reached later (date not
noted). First measurements on the built drum (commit `a4707c0`):

- Drum Ø 900 mm bare, Ø 903 mm with the 1.5 mm chequer plate (circumference then
  estimated at 2.837 m; measured on 2026-11-23: 2.842 m).
- Motor over 400 rpm at 40 V, not at its limit.
- Short-circuit braking stops the drum in about 25 s, a factor 8 to 14 faster than the
  free run-down; mean braking torque 3.25 Nm.

## 2026-10-31

First spin tests with the motor and a manual controller.

## 2026-10-30

First aluminium profiles cut, stand frame assembled. The drum turns in the stand and its
bearing blocks. VESC arrived. Motor flange made.

## 2026-10-29

First raw drum turns on trestles. The cheap board (blockboard) discarded for another
multiplex board; the drum narrowed from 20 to 10 cm. Aluminium saw blade arrived. First drum
bearing blocks made. Source: builder, 2026-11-29.

## 2026-10-28

Motor arrived. Raw build of the first drum: a second disc of multiplex added to the first.
Source: builder, 2026-11-29.

## 2026-10-23

First drum disc cut; the drum was first thought of as a single disc. Source: builder,
2026-11-29, photos of the day (vmrr.de build log).
