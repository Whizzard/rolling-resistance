#!/usr/bin/env python3
"""Sync the stand's runs: SD card -> data/sd -> report PDFs -> vmrr.de/logs (2026-11-28).

    ~/.platformio/penv/bin/python tools/sync_runs.py            # pull, PDFs, publish
    ~/.platformio/penv/bin/python tools/sync_runs.py --no-pull  # only PDFs and publish
    ~/.platformio/penv/bin/python tools/sync_runs.py --dry-run  # say what would happen

1. Pull (tools/console.py over USB, the port must be free, i.e. no logger running): the
   top-level files of /vmrr (wheels.md, calibration.md) always, every run directory whose
   files are missing locally or differ in size. data/sd/vmrr is a mirror of the card
   (raw streams included, versioned since 2026-11-29).
2. PDF: data/reports/<id>.pdf and <id>-revision.md for every completed run (protocol.md with
   a result table), made by tools/report_pdf --uniform (R3 since 2026-11-30, R4 since 2026-12-01
   with the measured wheel load LOAD_NO_WHEEL_KG + the run's wheel: every run evaluated
   the same way with the constants of config.h as they are now; the stand's files stay
   untouched). Remade when the protocol or the tool is newer than the PDF.
   Run evaluated with the ESTIMATED J_wheel and the same wheel (tire, tube, rim, hub) now has a
   measured J in the Wheels section of wheels.md: --j-wheel as well (calc/wheelmodel.h). Not swung yet:
   data/reports/<id>-j.md ("<kgm2> <source>", the J of a like wheel; "<kgm2> measured: <where>" this wheel's own J
   when the run used another wheel's profile) goes in with --j-wheel and --j-src (2026-12-12).
   A wrong hub entry on the stand: data/reports/<id>-hub.md (one line, the hub as the protocol
   writes it) goes in with --hub; a wrong tube: <id>-tube.md ("<tube> (<material>)") with --tube (2026-12-12).
   A missing air temperature (AirSpy off): data/reports/<id>-temp.md (one line, "<°C> (<origin>)") goes
   in with --temp. A stand revision naming the wrong drum: data/reports/<id>-drum.md (one line, the
   revision, e.g. 2.0) goes in with --drum (2026-12-08).
   The uniform evaluation (R4) only covers the aluminium drum 1.x (its constants in config.h); a run
   on another drum keeps the stand's own evaluation, the corrections still go in (2026-12-08). Never edit a revision.md by hand, it is written anew with every PDF.
   The builder's photos of the tire (data/photos/, tools/add_photo.py) go in as page 3.
   Aborted runs (no result) get no PDF but are published too (builder 2026-11-30), vmrr.de
   marks them.
   A builder's note after the run (data/reports/<id>-note.md, one line, e.g. a tire not seated
   cleanly) goes in as the first warning (N1) and to vmrr.de as note.md.
3. Publish: tools/publish_run.sh for every run whose PDF, revision, protocol or raw files changed since
   the last publish (state in data/reports/published.json).

Run id: the directory name; runs from before 2026-11-28 are named by time only and get
tire + ETRTO + time as calc/runid.h builds it.
"""
import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
import unicodedata

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PHOTOS = os.path.join(ROOT, "data", "photos")


def cfg(name):
    """A constant from firmware/src/config.h (no copies of its numbers here)."""
    src = open(os.path.join(ROOT, "firmware", "src", "config.h"), encoding="utf-8").read()
    return float(re.search(r"\b" + name + r"\s*=\s*([0-9.]+)", src).group(1))
SD = os.path.join(ROOT, "data", "sd")
RUNS = os.path.join(SD, "vmrr")
# Runs the stand never wrote, rebuilt from the raw stream by tools/reconstruct_run.py (2026-12-13); a
# directory here wins over the stand's one of the same id (an aborted run whose plateaus a Repeat dropped).
RECON = os.path.join(ROOT, "data", "reconstructed")


def run_dirs():
    """Run directory names of the SD mirror and the reconstructed runs. Runs of an unknown wheel
    ("unknown-...", UNKNOWN_TIRE) are left to vmrr.de: it holds them back, puts the wheel in and
    renames them (tools/vmrr_api /admin, 2026-12-13)."""
    names = set(os.listdir(RUNS)) | (set(os.listdir(RECON)) if os.path.isdir(RECON) else set())
    return sorted(n for n in names if not n.startswith("unknown-"))


def run_dir(d):
    r = os.path.join(RECON, d)
    return r if os.path.isdir(r) else os.path.join(RUNS, d)
REPORTS = os.path.join(ROOT, "data", "reports")
STATE = os.path.join(REPORTS, "published.json")
PY = sys.executable
CONSOLE = os.path.join(ROOT, "tools", "console.py")
TOOL = os.path.join(ROOT, "tools", "report_pdf", "report_pdf")


def sh(args, dry=False, capture=False):
    print("  $ " + " ".join(args))
    if dry:
        return ""
    r = subprocess.run(args, cwd=ROOT, text=True, capture_output=capture)
    if r.returncode != 0:
        sys.exit(f"failed ({r.returncode}): {' '.join(args)}\n{r.stdout if capture else ''}{r.stderr if capture else ''}")
    return r.stdout if capture else ""


# ---------------------------------------------------------------- 1 pull
def card_listing():
    """{dir: {file: size}} from the stand's D command."""
    out = subprocess.run([PY, CONSOLE, "--tail", "3", "D"], cwd=ROOT, text=True, capture_output=True).stdout
    runs, cur = {}, None
    for line in out.splitlines():
        m = re.match(r"\s*[\d.]+\s+#   (\S+)/$", line)
        if m:
            cur = m.group(1); runs[cur] = {}; continue
        m = re.match(r"\s*[\d.]+\s+#     (\S+)\s+(\d+) B$", line)
        if m and cur:
            runs[cur][m.group(1)] = int(m.group(2))
    if not runs and "SD" not in out:
        sys.exit("no listing from the stand (port busy? logger running?)\n" + out[-500:])
    return runs


def pull(dry):
    print("pull")
    sh([PY, CONSOLE, "--get", "vmrr", "--out", SD], dry)
    for d, files in sorted(card_listing().items()):
        local = os.path.join(RUNS, d)
        stale = [f for f, n in files.items()
                 if not os.path.exists(os.path.join(local, f)) or os.path.getsize(os.path.join(local, f)) != n]
        if stale:
            print(f"  {d}: {len(stale)} file(s) new or changed")
            sh([PY, CONSOLE, "--get", "vmrr/" + d, "--out", RUNS], dry)


# ---------------------------------------------------------------- 2 PDFs
def slug(s):
    s = unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode().lower()
    return re.sub(r"[^a-z0-9]+", "-", s).strip("-")


def run_id(d, proto):
    """Directory name, or tire + ETRTO + time for the old time-only names (calc/runid.h)."""
    m = re.fullmatch(r"(\d{4}-\d\d-\d\d-\d{4})(\d\d)?", d)
    if not m:
        return d
    tire = re.search(r"^Tire: ([^·\n]+)", proto, re.M)
    etrto = re.search(r"ETRTO: ([0-9-]+)", proto)
    name = slug(tire.group(1)) if tire else ""
    if etrto and etrto.group(1) not in name:
        name = (name + "-" + etrto.group(1)).strip("-")
    return (name + "-" if name else "") + m.group(1)


def completed(proto):
    return bool(re.search(r"^## Result per plateau", proto, re.M)) and bool(re.search(r"^\| \d", proto.split("## Result per plateau", 1)[1], re.M))


def wheel_parts(proto):
    get = lambda k: (re.search(k + r": ([^·(\n]+)", proto) or [None, ""])[1].strip()
    return (get("Tire"), get("Tube"), get("Rim"), get("Hub"))


def measured_j():
    """{(tire, tube, rim, hub): J} from the Wheels section of wheels.md."""
    p = os.path.join(RUNS, "wheels.md")
    out = {}
    if not os.path.exists(p):
        return out
    sec = False
    for line in open(p, encoding="utf-8"):
        if line.startswith("## "):
            sec = line.strip() == "## Wheels"; continue
        if sec and line.startswith("| ") and not line.startswith("| Tire"):
            c = [x.strip() for x in line.strip().strip("|").split("|")]
            try:
                out[tuple(c[:4])] = float(c[6])
            except (ValueError, IndexError):
                pass
    return out


DRUM_ALIAS = {"0.1": "1.0", "0.2": "1.1"}   # the stand's old names (renamed 2026-12-07, vmrr.de runs.js)
STAND_DRUM = {"0.1": "1.0", "0.2": "1.1", "0.3": "2.0", "0.4": "2.0", "0.5": "2.0"}   # "Stand 0.5: ..." since 2026-12-21 (vmrr.de runs.js STAND_REVS)


def drum_of(rid, proto):
    """Drum revision of a run: data/reports/<id>-drum.md, else the stand revision; None if neither."""
    f = os.path.join(REPORTS, rid + "-drum.md")
    if os.path.exists(f):
        return open(f).read().strip()
    m = re.search(r"^Stand revision: stand\s*([\d.]+)", proto, re.M | re.I)
    if m and m.group(1) in STAND_DRUM:
        return STAND_DRUM[m.group(1)]
    m = re.search(r"^Stand revision: .*?\bdrum\s*([\d.]+)", proto, re.M | re.I)
    return DRUM_ALIAS.get(m.group(1), m.group(1)) if m else None


def pdfs(dry, only=None):
    print("PDFs")
    if not os.path.exists(TOOL):
        sh([os.path.join(ROOT, "tools", "report_pdf", "build.sh")], dry)
    js = measured_j()
    done = []
    for d in run_dirs():
        p = os.path.join(run_dir(d), "protocol.md")
        if not os.path.exists(p):
            continue
        proto = open(p, encoding="utf-8").read()
        rid = run_id(d, proto)
        if only and only not in rid:
            continue
        if not completed(proto):
            print(f"  {rid}: no result (aborted), published without PDF")
            done.append((d, rid))
            continue
        pdf = os.path.join(REPORTS, rid + ".pdf")
        rev = os.path.join(REPORTS, rid + "-revision.md")
        drum = drum_of(rid, proto)
        uniform = drum is None or drum.startswith("1.")
        args = [TOOL, run_dir(d)] + (["--uniform"] if uniform else []) + ["--id", rid, "--out", pdf, "--revision", rev,
                "--load0", f"{cfg('LOAD_NO_WHEEL_KG'):g}"]   # measured wheel load (R4, 2026-12-01)
        estimated = "J ESTIMATED" in proto or "J_wheel estimated" in proto
        j = js.get(wheel_parts(proto))
        if estimated and j:
            args += ["--j-wheel", f"{j:.4f}"]
        jf = os.path.join(REPORTS, rid + "-j.md")   # J of another wheel until this one is swung: "<kgm2> <source>" (2026-12-12)
        if os.path.exists(jf) and not (estimated and j):
            v, src = open(jf, encoding="utf-8").read().strip().split(" ", 1)
            # a borrowed J only for an estimated one; "measured: ..." (this wheel's own bifilar J) also over another wheel's
            if estimated or src.startswith("measured: "):
                args += ["--j-wheel", v, "--j-src", src]
        hub = os.path.join(REPORTS, rid + "-hub.md")   # corrected hub entry, one line
        if os.path.exists(hub):
            args += ["--hub", open(hub).read().strip()]
        rim = os.path.join(REPORTS, rid + "-rim.md")   # corrected rim entry, one line (2026-12-02)
        if os.path.exists(rim):
            args += ["--rim", open(rim).read().strip()]
        tube = os.path.join(REPORTS, rid + "-tube.md")   # corrected tube entry, one line, "<tube> (<material>)" (2026-12-12)
        if os.path.exists(tube):
            args += ["--tube", open(tube).read().strip()]
        temp = os.path.join(REPORTS, rid + "-temp.md")   # air temperature of a run without the AirSpy, one line (2026-12-03)
        if os.path.exists(temp):
            args += ["--temp", open(temp, encoding="utf-8").read().strip()]
        drumf = os.path.join(REPORTS, rid + "-drum.md")   # the drum, when the stand revision named another (2026-12-08)
        if os.path.exists(drumf):
            args += ["--drum", open(drumf).read().strip()]
        ph = photos(rid)
        for f in ph:
            args += ["--photo", f]
        if ph:
            tire = re.search(r"Tire: ([^·\n]+?) · ETRTO: ([^ ·\n]+)", proto)
            if tire:
                args += ["--photo-caption", f"{tire.group(1).strip()} {tire.group(2)} · photo of the tire; this run's tube, rim and hub: page 1"]
        note = os.path.join(REPORTS, rid + "-note.md")   # builder's note after the run, one line
        if os.path.exists(note):
            args += ["--note", open(note).read().strip()]
        newest = max(os.path.getmtime(p), os.path.getmtime(os.path.join(RUNS, "wheels.md")) if estimated and j else 0,
                     os.path.getmtime(TOOL) if os.path.exists(TOOL) else 0,
                     os.path.getmtime(note) if os.path.exists(note) else 0,
                     os.path.getmtime(hub) if os.path.exists(hub) else 0,
                     os.path.getmtime(rim) if os.path.exists(rim) else 0,
                     os.path.getmtime(tube) if os.path.exists(tube) else 0,
                     os.path.getmtime(jf) if os.path.exists(jf) else 0,
                     os.path.getmtime(temp) if os.path.exists(temp) else 0,
                     os.path.getmtime(drumf) if os.path.exists(drumf) else 0,
                     *[os.path.getmtime(f) for f in ph])
        if not os.path.exists(pdf) or os.path.getmtime(pdf) < newest:
            print(f"  {rid}: " + ("R4" if uniform else f"drum {drum}, stand's evaluation") + (f", J_wheel {j:.4f} measured" if estimated and j else ""))
            sh(args, dry, capture=True)
        done.append((d, rid))
    return done


def photos(rid):
    """The builder's photos of the tire (data/photos/<run id without date and time>[-n].jpg,
    tools/add_photo.py, 2026-12-02): one set per tire, whatever tube, rim or hub."""
    key = re.sub(r"-\d{4}-\d{2}-\d{2}-\d{4,6}$", "", rid)
    if not os.path.isdir(PHOTOS):
        return []
    fs = [f for f in os.listdir(PHOTOS) if re.fullmatch(re.escape(key) + r"(-\d+)?\.jpg", f)]
    return [os.path.join(PHOTOS, f) for f in sorted(fs, key=lambda f: int((re.findall(r"-(\d+)\.jpg$", f) or ["1"])[0]))]


# ---------------------------------------------------------------- 3 publish
def digest(paths):
    h = hashlib.sha256()
    for p in paths:
        if os.path.exists(p):
            h.update(open(p, "rb").read())
    return h.hexdigest()[:16]


def raw_dir(d):
    """Directory with the raw stream of run d. Usually its own; a recording started by hand before
    the run lies in a directory of its own (no protocol.md there), named in the protocol's "Raw data:"
    line (2026-12-02). The later pressures of a series point to the first run's stream, which is
    published there: they stay without."""
    own = run_dir(d)
    sd = os.path.join(RUNS, d)
    for x in (own, sd):
        if os.path.isdir(x) and any(f.startswith("raw_") for f in os.listdir(x)):
            return x
    m = re.search(r"^Raw data: /vmrr/([^/\s]+)/", open(os.path.join(own, "protocol.md"), encoding="utf-8").read(), re.M)
    ref = os.path.join(RUNS, m.group(1)) if m else own
    return ref if os.path.isdir(ref) and not os.path.exists(os.path.join(ref, "protocol.md")) else own


def publish(runs, dry):
    print("publish")
    state = json.load(open(STATE)) if os.path.exists(STATE) else {}
    for d, rid in runs:
        raw = raw_dir(d)
        files = [os.path.join(run_dir(d), f) for f in ("protocol.md", "points.csv")] + \
                [os.path.join(REPORTS, rid + s) for s in (".pdf", "-revision.md", "-note.md", "-hub.md", "-rim.md", "-tube.md", "-j.md", "-temp.md", "-drum.md")] + photos(rid) + \
                sorted(os.path.join(raw, f) for f in os.listdir(raw) if f.startswith("raw_"))
        h = digest(files)
        if state.get(rid) == h:
            continue
        os.environ["RAW_DIR"] = raw   # read by publish_run.sh
        sh([os.path.join(ROOT, "tools", "publish_run.sh"), run_dir(d), rid] + photos(rid), dry)
        state[rid] = h
    if not dry:
        with open(STATE, "w") as f:
            json.dump(state, f, indent=1, sort_keys=True)
            f.write("\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--no-pull", action="store_true", help="do not read the card (stand off or port busy)")
    ap.add_argument("--no-publish", action="store_true", help="do not upload to vmrr.de")
    ap.add_argument("--dry-run", action="store_true", help="only print what would be done")
    ap.add_argument("--only", help="only the runs whose id contains this text (PDFs and publish)")
    a = ap.parse_args()
    os.makedirs(REPORTS, exist_ok=True)
    if not a.no_pull:
        pull(a.dry_run)
    runs = pdfs(a.dry_run, a.only)
    if not a.no_publish:
        publish(runs, a.dry_run)
    print(f"{len(runs)} completed run(s)")


if __name__ == "__main__":
    main()
