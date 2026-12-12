#!/usr/bin/env python3
"""Rebuild a run the stand never wrote, from its raw stream (builder 2026-12-13).

A pressure series cancelled after a pressure drop dropped its finished pressures (W27, before
fw-2026-12-12 handled the drop); a Repeat after a stop throws away the plateaus measured before it.
The raw stream still has every point: the firmware notes each one ("event point_end seq= k= v=
m_nm=", m_nm already corrected for J*dw/dt) and each invalid one (W03). This tool writes, for one
stretch of the stream, a run directory under data/reconstructed/<id>/ like the stand's:

  points.csv   the stand's header line of the series (constants, losses, load) from --template, its
               idle-loss pre-run rows, then the points of this stretch (anchor_pre, measure,
               anchor_mid, anchor_post), pressure and AirSpy temperature from the P records
  protocol.md  the template's head with this run's id, pressures, times, a "Reconstructed: " line,
               the result table with the plateau speeds only and the stand's warnings of the stretch

tools/report_pdf sees the "Reconstructed: " line and computes the result per plateau from the points
with the firmware's calc::plateauStat (revision.md); tools/sync_runs.py publishes it like any run.
Nothing in data/sd is touched.

    python3 tools/reconstruct_run.py --raw data/sd/vmrr/<series>/raw_<series>.csv \\
        --template data/sd/vmrr/<a run of the series> --stage <id> [--stage <id> ...]
    python3 tools/reconstruct_run.py --raw ... --template ... --stage <id> --before-repeat

A stage is the series' first run (id of the raw stream) or a later pressure (its id from the
"event series_next" note). --before-repeat takes the run up to its first stop (the measurement a
Repeat threw away) instead.
"""
import argparse
import datetime
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from rawlog import decode   # noqa: E402  the one parser of the raw stream

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "data" / "reconstructed"
COLS = "kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok"
STEP_WARMUP, STEP_PLATEAUS, STEP_ANCHOR = 9, 10, 11   # firmware run.h RUN_STEPS


def kv(text):
    return dict(re.findall(r"(\w+)=(\S+)", text))


def stretches(recs, first_id):
    """(id, t0_us, t1_us, bar_set) per run of the stream: the first, then one per series_next."""
    marks = [(first_id, 0, None)]
    for typ, r in recs:
        if typ == "N" and r[2].startswith("event series_next "):
            a = kv(r[2])
            marks.append((a["id"], int(r[1]), float(a["bar"])))
    end = max(int(r[1]) for _, r in recs)
    return [(rid, t0, marks[i + 1][1] if i + 1 < len(marks) else end, bar) for i, (rid, t0, bar) in enumerate(marks)]


def points(recs, t0, t1, plateaus, before_repeat):
    """Rows of points.csv for the stretch [t0, t1), and the stand's warnings in it."""
    step, seq_kind, seq_pl, maxv = None, {}, {}, 0.0
    rows, warns, p_last, t_last, first_p, warm_p = [], [], None, None, None, None
    temps = {"start": None, "warm": None, "end": None}   # AirSpy temperature at the start, after the warm-up, at the end
    for typ, r in recs:
        t = int(r[1])
        if t < t0:
            if typ == "P" and r[2]:
                first_p = float(r[2])
            continue
        if t >= t1:
            break
        if typ == "P" and r[2]:
            p_last, t_last = float(r[2]), (float(r[3]) if r[3] else None)
            first_p = first_p if first_p is not None else p_last   # the first run of a stream: its first reading
            temps["start"] = temps["start"] if temps["start"] is not None else t_last
            temps["end"] = t_last
            continue
        if typ != "N":
            continue
        text = r[2]
        if before_repeat and text.startswith("event step_stopped"):
            temps["t1"] = t
            break
        if (m := re.fullmatch(r"run (\d+)\.(\d+)", text)):
            new = int(m.group(1))
            if new == STEP_PLATEAUS and step == STEP_WARMUP:
                warm_p, temps["warm"] = p_last, t_last
            step = new
            maxv = 0.0
            continue
        if text.startswith("event plateau ") and step in (STEP_PLATEAUS, STEP_ANCHOR):
            a = kv(text)
            s, v = int(a["seq"]), float(a["target"])
            if step == STEP_ANCHOR:
                kind = "anchor_post"
            elif s == 0:
                kind = "anchor_pre"
            elif v < maxv - 1e-6:
                kind = "anchor_mid"   # back down to the reference between the plateaus
            else:
                kind = "measure"
                maxv = v
            seq_kind[(step, s)] = kind
            seq_pl[(step, s)] = s if kind == "anchor_mid" else next((i for i, x in enumerate(plateaus) if abs(x - v) < 0.5), 0)
            continue
        if text.startswith("event point_end ") and step in (STEP_PLATEAUS, STEP_ANCHOR):
            a = kv(text)
            s, k = int(a["seq"]), int(a["k"])
            kind = seq_kind.get((step, s))
            if kind is None:
                continue
            pl = seq_pl[(step, s)] if kind in ("measure", "anchor_mid") else 0
            rows.append({"kind": kind, "plateau": pl, "k": k, "t": (t - t0) / 1e6, "v": float(a["v"]), "m": float(a["m_nm"]),
                         "p": p_last, "tt": t_last, "ok": 1})
            continue
        if re.match(r"W\d\d ", text):
            warns.append(text)
            if (m := re.match(r"W03 Point ([\d.]+) km/h #(\d+) invalid", text)):
                k = int(m.group(2)) - 1
                for row in reversed(rows):
                    if row["k"] == k and abs(row["v"] - float(m.group(1))) < 0.5:
                        row["ok"] = 0
                        break
    return rows, warns, first_p, warm_p, temps


def fmt(x, d):
    return "" if x is None else f"{x:.{d}f}"


def wall(recs, t_us):
    """Wall clock at t_us from the S records (unix_s is the stand's local wall clock, not UTC)."""
    s = [(int(r[1]), int(r[2])) for typ, r in recs if typ == "S" and r[2]]
    if not s:
        return None
    tu, unix = min(s, key=lambda x: abs(x[0] - t_us))
    return datetime.datetime.fromtimestamp(unix + (t_us - tu) / 1e6, datetime.timezone.utc).replace(tzinfo=None)


def write(rid, series, k, rows, warns, bar_cold, bar_warm, temps, start, end, tmpl, before_repeat):
    out = OUT / rid
    out.mkdir(parents=True, exist_ok=True)
    pts = (tmpl / "points.csv").read_text().splitlines()
    head = pts[0].replace(re.search(r"# Measurement run (\S+)", pts[0]).group(1), rid)
    pre = [l for l in pts[2:] if l.startswith("baseline_pre,")]
    lines = [head, COLS] + pre
    for r in rows:
        lines.append(f"{r['kind']},{r['plateau']},{r['k']},{r['t']:.0f},{r['v']:.2f},,{r['m']:.4f},,,,,,,,,,{fmt(r['p'], 2)},{fmt(r['tt'], 1)},,,{r['ok']}")
    (out / "points.csv").write_text("\n".join(lines) + "\n")

    md = (tmpl / "protocol.md").read_text().splitlines()
    plateaus = plateau_speeds(md, tmpl)
    how = (f"the measurement before the Repeat of run {rid} (the Repeat threw its points away)" if before_repeat
           else f"pressure {k + 1} of series {series}, cancelled after a pressure drop at a later pressure; the stand dropped the finished pressures (W27)")
    o, sec = [], None
    for l in md:
        if l.startswith("## "):
            sec = l[3:]
            if sec.startswith(("Checks", "Calibration state", "Stand build", "Idle loss pre-run")):
                o.append(l)
            elif sec.startswith("Result per plateau"):
                o += result_table(plateaus)
            elif sec.startswith("Warnings"):
                if not any(x.startswith("## Result per plateau") for x in o):   # an aborted run's protocol has none
                    o += result_table(plateaus)
                o += [l] + [f"- {w}" for w in warns] + [""]
            elif sec.startswith("Idle loss pre/post"):
                o += [l, "Post-run not driven (the series was cancelled).", ""]
            continue
        if sec is None:
            if l.startswith("# Measurement run "):
                o += [f"# Measurement run {rid}", "", f"Reconstructed: {how}"]
                continue
            if l.startswith("Tire: "):
                l = re.sub(r"Pressure cold: [\d.]+ bar", f"Pressure cold: {bar_cold:.2f} bar", l)
                l = re.sub(r"after warm-up: [\d.]+ bar", f"after warm-up: {bar_warm:.2f} bar" if bar_warm else "after warm-up: — bar", l)
            if l.startswith("AirSpy temperature start:"):
                for key, lab in (("start", "AirSpy temperature start: "), ("end", " · end: "), ("warm", " · after warm-up: ")):
                    if temps[key] is not None:
                        l = re.sub(re.escape(lab) + r"[\d.-]+ °C", f"{lab}{temps[key]:.1f} °C", l)
            if l.startswith("AirSpy temperature start:") and start and end:
                l = re.sub(r"start \d{4}-\d\d-\d\d \d\d:\d\d", "start " + start.strftime("%Y-%m-%d %H:%M"), l)
                l = re.sub(r"end \d{4}-\d\d-\d\d \d\d:\d\d", "end " + end.strftime("%Y-%m-%d %H:%M"), l)
                l = re.sub(r"duration \d+ min", f"duration {round((end - start).total_seconds() / 60)} min", l)
            if l.startswith("Pressure series "):
                l = re.sub(r"pressure \d+ \(", f"pressure {k + 1} (", l)
            if l.startswith("Automatic series "):
                l = l.split(". This pressure:")[0] + "."
            if l.startswith("Online: "):
                l = f"Online: https://vmrr.de/logs/{rid}  "
            if l.startswith("**ABORTED"):
                continue
            o.append(l)
        elif sec.startswith(("Checks", "Calibration state", "Stand build", "Idle loss pre-run")):
            if not l.startswith("| Zero point after the run"):
                o.append(l)
    (out / "protocol.md").write_text("\n".join(o).rstrip() + "\n")
    print(out, f"{sum(r['ok'] for r in rows)}/{len(rows)} points valid")


def result_table(plateaus):
    """The result section with the plateau speeds only; tools/report_pdf fills it from the points."""
    return (["## Result per plateau", "Computed from the points by tools/report_pdf (revision).", "",
             "| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M |", "|---|---|---|---|---|---|---|---|---|---|"]
            + [f"| {v:.1f} | 0/0 | — | — | — | — | — | ± — | 0 | — % |" for v in plateaus] + [""])


def plateau_speeds(md, tmpl):
    """The run's plateaus: its result table, or (an aborted run has none) the speeds of its idle-loss pre-run."""
    sec, v = None, []
    for l in md:
        if l.startswith("## "):
            sec = l[3:]
        elif sec and sec.startswith("Result per plateau") and re.match(r"\| \d", l):
            v.append(float(l.split("|")[1]))
    if not v:
        pts = (tmpl / "points.csv").read_text().splitlines()
        for x in sorted(round(float(l.split(",")[4]), 1) for l in pts if l.startswith("baseline_pre,")):
            if not v or x - v[-1] > 0.5:
                v.append(x)
    return v


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--raw", type=pathlib.Path, required=True, help="raw_<id>.csv of the run or series")
    ap.add_argument("--template", type=pathlib.Path, required=True, help="a run directory of the same run or series (protocol.md, points.csv)")
    ap.add_argument("--stage", action="append", required=True, help="id of the run to rebuild (repeatable)")
    ap.add_argument("--before-repeat", action="store_true", help="the measurement before the first stop of the run")
    a = ap.parse_args()
    recs, _, _ = decode(a.raw)
    recs.sort(key=lambda x: int(x[1][1]))
    series = re.sub(r"^raw_", "", a.raw.stem)
    md = (a.template / "protocol.md").read_text().splitlines()
    plateaus = plateau_speeds(md, a.template)
    for k, (rid, t0, t1, bar) in enumerate(stretches(recs, series)):
        if rid not in a.stage:
            continue
        rows, warns, first_p, warm_p, temps = points(recs, t0, t1, plateaus, a.before_repeat)
        write(rid, series, k, rows, warns, bar if bar is not None else first_p, warm_p, temps, wall(recs, t0), wall(recs, temps.get("t1", t1)),
              a.template, a.before_repeat)


if __name__ == "__main__":
    main()
