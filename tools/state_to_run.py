#!/usr/bin/env python3
"""Rebuild a run whose files the stand could not write, from its run state (builder 2026-12-21).

On 2026-12-21 the SD card took no files: the raw stream was never created and the report failed
("Report not written: file system"), so tools/reconstruct_run.py (which needs the raw stream) has
nothing to work with. What is left is the stand's record of the run in RAM, as /api/run serves it
until the next run or a reboot, and the stand's state right after the run (/api/state: wheel model,
tare, learned drum J). Save both into data/reconstructed/<id>/ first:

    curl -s http://<stand>/api/run   > data/reconstructed/<id>/api-run.json
    curl -s http://<stand>/api/state > data/reconstructed/<id>/api-state.json

then

    python3 tools/state_to_run.py data/reconstructed/<id> --template data/sd/vmrr/<run of the same wheel>

writes protocol.md and points.csv next to them. The result per plateau is the stand's own (the "stat"
of /api/run, firmware calc::plateauStat), so the protocol is a normal one for tools/report_pdf, not a
"Reconstructed: " one that is recomputed from the points: the run state has no point times, and the
drift normalisation needs them. The template gives the wheel line (tire, tube, rim, hub, wheel load)
and the uncertainty constants of the points.csv header; everything measured comes from the run state.
Not in the run state, left out: point times, raw and inertia-free torque of the idle-loss post-run
(only its mean per speed), ripple, motor current, bus voltage, the anchor table.
"""
import argparse
import json
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from reconstruct_run import COLS   # noqa: E402  the one column list of points.csv


def f(x, d):
    return "—" if x is None else f"{x:.{d}f}"


def csvf(x, d):
    return "" if x is None else f"{x:.{d}f}"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("dir", type=pathlib.Path, help="data/reconstructed/<id> with api-run.json and api-state.json")
    ap.add_argument("--template", type=pathlib.Path, required=True, help="a stand-written run directory of the same wheel")
    ap.add_argument("--end", required=True, help="end of the run, local time 'YYYY-MM-DD HH:MM' (events.log)")
    ap.add_argument("--rev", required=True, help="the stand revision text the stand had during the run")
    a = ap.parse_args()
    run = json.loads((a.dir / "api-run.json").read_text())
    st = json.loads((a.dir / "api-state.json").read_text())
    rid = run["id"]
    m = run["meta"]
    pl = run["plateaus"]
    load = st["load"]
    start = re.search(r"(\d{4}-\d\d-\d\d)-(\d\d)(\d\d)$", rid)
    start_s = f"{start.group(1)} {start.group(2)}:{start.group(3)}"
    dur = (int(a.end[11:13]) * 60 + int(a.end[14:16])) - (int(start.group(2)) * 60 + int(start.group(3)))

    # ---- points.csv: header constants from the state after the run, uncertainties from the template
    tmpl_head = (a.template / "points.csv").read_text().splitlines()[0]
    unc = " ".join(re.findall(r"\b(?:unc_\w+|drift_limit_N)=\S+", tmpl_head))
    head = (f"# Measurement run {rid}  U={st['drumU']:.4f} r={st['drumU'] / 3.141592653589793 / 2:.4f} L={st['arm']:.4f} "
            f"N_per_count={st['npc']:.8f} load_N={load:.1f} tire_new=— tire_thickness_mm=— tare_counts={st['tare']} "
            f"A0={run['a0']:.5f} B0={run['b0']:.7f} A1={st['a1']:.6f} B1={st['b1']:.9f} U_wheel={st['uWheelMem'] / 1000:.3f} "
            f"J_wheel={st['jWheel']:.5f} J_wheel_src=meas J_drum={st['jDrum']:.3f} J_drum_runs={st['jRuns']} {unc} source=marks")
    rows = [head, COLS]
    pidx = lambda v: next(i for i, x in enumerate(pl) if abs(x - v) < 0.5)   # noqa: E731
    k_of = {}
    for p in run["pre"]:   # [v, k, m, sd, ok, mInert, dvdt]
        i = pidx(p[0])
        rows.append(f"baseline_pre,{i},{p[1] - 1},,{p[0]:.2f},,{p[2]:.4f},{p[2] + p[5]:.4f},{p[5]:.4f},{p[3]:.4f},,{p[6]:.4f},,,,,,,,,{int(p[4])}")
    for w in run["warm"]:   # [min, P, crr, bar, M, tTire]
        rows.append(f"warmup,0,{w[0]:.1f},{w[0] * 60:.0f},{run['anchorKmh']:.2f},,{w[4]:.4f},,,,,,,,,,{w[3]:.2f},{w[5]:.1f},,,1")

    def pts(kind, lst, plateau=None):   # [v, k, m, sd, crrRaw, crrCorr, ok, mInert, dvdt, P, bar, tTire, tfet, tmot]
        for p in lst:
            i = plateau if plateau is not None else pidx(p[0])
            rows.append(f"{kind},{i},{p[1] - 1},,{p[0]:.2f},,{p[2]:.4f},{p[2] + p[7]:.4f},{p[7]:.4f},{p[3]:.4f},,{p[8]:.4f},,,"
                        f"{p[12]},{p[13]},{p[10]:.2f},{p[11]:.1f},,,{int(p[6])}")
    pts("anchor_pre", run["anchorPre"], 0)
    pts("measure", run["pts"])
    pts("anchor_mid", run["mid"], 4)   # reference between 40 and 65 km/h: sequence step 4, as on the stand
    pts("anchor_post", run["anchor"], 0)
    for p in run["post"]:   # [v, mean M, |Δ| N]: only the mean per speed
        rows.append(f"baseline_post,{pidx(p[0])},0,,{p[0]:.2f},,{p[1]:.4f},,,,,,,,,,,,,,1")
    (a.dir / "points.csv").write_text("\n".join(rows) + "\n")

    # ---- protocol.md
    tire = next(l for l in (a.template / "protocol.md").read_text().splitlines() if l.startswith("Tire: "))
    tire = re.sub(r"Pressure cold: [\d.]+ bar", f"Pressure cold: {m['b']:.2f} bar", tire)
    tire = re.sub(r"after warm-up: [\d.—]+ bar", f"after warm-up: {run['barWarm']:.2f} bar", tire)
    t_warm = run["warm"][-1][5]
    o = [f"# Measurement run {rid}", "",
         tire,
         f"AirSpy temperature start: {m['c']:.1f} °C · end: {run['tTire']:.1f} °C · after warm-up: {t_warm:.1f} °C · start {start_s} · "
         f"end {a.end} · duration {dur} min · firmware {st['build']} · controller FW {st['fw']} · speed source marks",
         f"Note: {m['n']}  " if m["n"] else "",
         f"Online: https://vmrr.de/logs/{rid}  ", "",
         "## Stand build", f"Stand revision: {a.rev}", "",
         "| Item | Value |", "|---|---|",
         f"| Firmware | commit {st['commit']}, built {st['build']} |",
         f"| Drum | circumference {st['drumU']:.4f} m, J {st['jDrum']:.3f} kg·m² (learned in {st['jRuns']} run-ups, drum and motor rotor) |",
         f"| Drum marks | {st['dMarks']} per revolution |",
         f"| Cell arm | {st['arm'] * 1000:.1f} mm |", "",
         "## Checks", "| Check | Result | Value |", "|---|---|---|"]
    o += [f"| {c[0]} | {'ok' if c[1] > 0 else 'missing' if c[1] < 0 else 'due'} | {c[2]} |" for c in run["checks"]]
    o += [f"| Zeroing, wheel lifted | ok | tare {st['tare']} counts · noise σ = {run['tareSigmaN']:.4f} N on F_roll ({run['tareSigma']:.0f} counts) |",
          f"| Zero point after the run | {'DRIFT (W14)' if abs(run['zeroEnd']) > run['zeroLim'] else 'ok'} | {run['zeroEnd']:.3f} N on F_roll |", "",
          "## Calibration state", "| Quantity | Value | Origin |", "|---|---|---|",
          f"| N_per_count | {st['npc']:.8f} N/count | {st['calWhy']} |",
          f"| A0 / B0 | {run['a0']:.5f} Nm / {run['b0']:.7f} | pre-run of this run, before {run['a0Old']:.5f} / — |",
          f"| A1 / B1 / J_wheel | {st['a1']:.5f} / {st['b1']:.8f} / {st['jWheel']:.4f} kg·m² | pre-run of this run (wheel spin-down), J measured (bifilar) |",
          f"| Wheel circumference | {st['uWheelMem'] / 1000:.4f} m | speed ratio |", "",   # the site's drum-to-flat factor needs it
          "## Idle loss pre-run", "| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |", "|---|---|---|---|---|"]
    o += [f"| {p[0]:.1f} | {p[2]:.4f} | {p[2] + p[5]:.4f} | {p[5]:.4f} | {p[3]:.4f} |" for p in run["pre"]]
    o += ["", f"## Warm-up {run['anchorKmh']:.1f} km/h", "| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |", "|---|---|---|---|---|---|"]
    o += [f"| {w[0]:.1f} | {w[4]:.4f} | {w[1]:.1f} | {w[2]:.5f} | {w[3]:.2f} | {w[5]:.1f} |" for w in run["warm"]]
    o += ["", f"Ended after {run['warm'][-1][0]:.1f} min.", "",
          "## Result per plateau",
          "The stand's own result (/api/run, calc::plateauStat); u_A/M and ν_eff are not in the run state.", "",
          "| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |",
          "|---|---|---|---|---|---|---|---|---|---|---|---|---|"]
    for s in run["stat"]:   # [v, n, all, m, sd, cRaw, cCorr, u, dof, cNorm]
        o.append(f"| {s[0]:.1f} | {s[1]}/{s[2]} | {s[3]:.4f} | {s[4]:.4f} | {s[6] * load:.3f} | {s[5]:.5f} | {s[6]:.5f} | ± {s[7]:.5f} | {s[8]} | — | "
                 f"{s[9] / s[6]:.4f} | {s[9]:.5f} | — |")
    o += ["", "## Idle loss pre/post", "Post-run: only the mean per speed is in the run state.", "",
          "| v km/h | post Nm | Δ on F_roll N |", "|---|---|---|"]
    o += [f"| {p[0]:.1f} | {p[1]:.4f} | {f(p[2], 3)} |" for p in run["post"]]
    o += ["", "## Warnings"] + [f"- {w}" for w in run["warn"]] + [""]
    (a.dir / "protocol.md").write_text("\n".join(l for l in o if l is not None) + "\n")
    print(a.dir, f"{len(rows) - 2} rows")


if __name__ == "__main__":
    main()
