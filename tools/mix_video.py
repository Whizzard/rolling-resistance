#!/usr/bin/env python3
"""Mix the camera video of a run with the rendered web UI by stage directions (builder 2026-12-08).

    python3 tools/mix_video.py script.txt --cam GX010123.MP4 GX020123.MP4 \
        --ui data/video/ui_<date-time>.mp4 [--out run.mp4] [--cam-sync 12.34]

Inputs: the camera's files in order (GoPro chapters run on seamlessly), the UI video of
tools/render_ui.py (its .mp4.json gives the time of frame 0) and that recording (.jsonl.gz next to
it, for the sync marks).

Sync: every sync mark (Setup -> Video, console k) turns the iPad white for VSYNC_FLASH_MS, then
black with the number (config.h). The camera's brightest-to-darkest jumps are taken as those, and
the offset that fits the most marks wins; it is printed with each mark's residual. --cam-sync gives
the camera time (s) of the first flash by hand instead.

The script, one cue per line, time relative to the first sync mark (m:ss or s, may be negative):

    # time  layout    [where]       [size]
    -0:05   cam
    0:10    cam+web   right         40%      camera big, web inset at the right edge
    1:00    split                            side by side, camera left
    2:30    web+cam   bottom-left   30%      web big, camera inset
    5:00    web
    end 6:00

where: top, bottom, left, right, top-left, top-right, bottom-left, bottom-right (default right);
size: width of the inset as a share of the frame (default 35 %). Sound is the camera's, throughout.
"""
import argparse
import atexit
import gzip
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "analysis"))
from fwconfig import cfg  # noqa: E402

LAYOUTS = ("cam", "web", "split", "cam+web", "web+cam")
WHERE = ("top", "bottom", "left", "right", "top-left", "top-right", "bottom-left", "bottom-right")
MARGIN = 0.02        # inset distance from the frame edge, share of the frame height
SYNC_TOL_S = 0.3     # a camera jump counts for a mark within this
DROP_MIN = 6.0       # luma drop per frame (0..255) to be a candidate at all
BG = "0x1c1c1c"      # behind letterboxed pictures


def secs(s):
    neg = s.startswith("-")
    v = 0.0
    for part in s.lstrip("-").split(":"):
        v = v * 60 + float(part)
    return -v if neg else v


def parse_script(path):
    cues, end = [], None
    for ln, line in enumerate(open(path, encoding="utf-8"), 1):
        line = line.split("#")[0].strip()
        if not line:
            continue
        w = line.split()
        if w[0] == "end":
            end = secs(w[1])
            continue
        t, lay = secs(w[0]), w[1] if len(w) > 1 else ""
        if lay not in LAYOUTS:
            sys.exit(f"{path}:{ln}: layout '{lay}', one of {', '.join(LAYOUTS)}")
        where, size = "right", 0.35
        for x in w[2:]:
            if x in WHERE:
                where = x
            elif re.fullmatch(r"\d+(\.\d+)?%", x):
                size = float(x[:-1]) / 100
            else:
                sys.exit(f"{path}:{ln}: '{x}'? where = {', '.join(WHERE)}; size = e.g. 35%")
        cues.append((t, lay, where, size))
    if not cues:
        sys.exit(f"{path}: no cue")
    cues.sort(key=lambda c: c[0])
    return cues, end


def marks_host(rec):
    """Host time (s) at which each sync mark reached the page: the first recorded state with it."""
    out, seen = [], None
    with gzip.open(rec, "rt", encoding="utf-8") as f:
        for line in f:
            x = json.loads(line)
            if x.get("p") != "/api/state" or "b" not in x or not isinstance(x["b"], dict):
                continue
            n = (x["b"].get("vsync") or [0])[0]
            if seen is not None and n != seen:
                out.append((n, x["t"] / 1000))
            seen = n
    return out


def probe(path, what):
    r = subprocess.run(["ffprobe", "-v", "error", "-show_entries", what, "-of", "csv=p=0", path],
                       capture_output=True, text=True, check=True)
    return r.stdout.strip()


def cam_drops(cam_in):
    """(time, drop) of the largest frame-to-frame darkenings of the camera, one per 0.5 s."""
    r = subprocess.run(["ffmpeg", "-v", "error", *cam_in, "-an", "-vf",
                        "scale=160:90,signalstats,metadata=print:key=lavfi.signalstats.YAVG:file=-", "-f", "null", "-"],
                       capture_output=True, text=True, check=True)
    t, ys = None, []
    for line in r.stdout.splitlines():
        m = re.search(r"pts_time:([0-9.]+)", line)
        if m:
            t = float(m.group(1))
        m = re.search(r"YAVG=([0-9.]+)", line)
        if m and t is not None:
            ys.append((t, float(m.group(1))))
    d = sorted(((ys[i][0], ys[i - 1][1] - ys[i][1]) for i in range(1, len(ys))), key=lambda e: -e[1])
    picked = []
    for t, v in d:
        if v < DROP_MIN:
            break
        if all(abs(t - p) > 0.5 for p, _ in picked):
            picked.append((t, v))
    return picked


def find_sync(drops, marks, flash_s):
    """Offset cam - host (s) fitting the most marks; ties: the stronger jumps."""
    best = None
    for c, _ in drops:
        for _, h in marks:
            off = c - flash_s - h
            hits, power, res = 0, 0.0, []
            for _, hm in marks:
                near = [(abs(cc - flash_s - hm - off), v, cc - flash_s - hm - off) for cc, v in drops]
                near = [e for e in near if e[0] < SYNC_TOL_S]
                if near:
                    e = min(near)
                    hits, power = hits + 1, power + e[1]
                    res.append(e[2])
                else:
                    res.append(None)
            key = (hits, power)
            if best is None or key > best[0]:
                best = (key, off, res)
    return best


def cam_span(files, lens, c0, dur, first, kind, label):
    """Inputs and filter for camera time c0 .. c0+dur across chapters, as [label] from 0.

    Each chapter is opened by itself with -ss: ffmpeg's concat demuxer seeks a whole GOP off (1 s
    in a test, 2026-12-08)."""
    args, parts, start = [], [], 0.0
    for f, n in zip(files, lens):
        a0, a1 = max(c0, start), min(c0 + dur, start + n)
        if a1 > a0 + 1e-3:
            args += ["-ss", f"{a0 - start:.3f}", "-t", f"{a1 - a0:.3f}", "-i", f]
            parts.append(f"[{first + len(parts)}:{kind}]{'setpts' if kind == 'v' else 'asetpts'}=PTS-STARTPTS")
        start += n
    if not parts:
        sys.exit(f"camera has nothing at {c0:.1f} s")
    if len(parts) == 1:
        return args, len(parts), f"{parts[0]}[{label}]"
    names = "".join(f"[{label}{i}]" for i in range(len(parts)))
    return args, len(parts), ";".join(f"{q}[{label}{i}]" for i, q in enumerate(parts)) + \
        f";{names}concat=n={len(parts)}:v={int(kind == 'v')}:a={int(kind == 'a')}[{label}]"


def inset_xy(where, W, H, w, h):
    m = int(MARGIN * H)
    x = {"left": m, "right": W - w - m}.get(where.split("-")[-1], (W - w) // 2)
    y = {"top": m, "bottom": H - h - m}.get(where.split("-")[0], (H - h) // 2)
    return x, y


def segment_filter(lay, where, size, W, H, cam_ar, ui_ar):
    """filter_complex from [c] camera and [w] web to [v]."""
    def fit(src, w, h, out):   # letterbox into w x h
        return f"[{src}]scale={w}:{h}:force_original_aspect_ratio=decrease,pad={w}:{h}:(ow-iw)/2:(oh-ih)/2:color={BG},setsar=1[{out}]"
    if lay == "cam":
        return fit("c", W, H, "v") + ";[w]nullsink"   # every labelled input must be used
    if lay == "web":
        return fit("w", W, H, "v") + ";[c]nullsink"
    if lay == "split":
        half = W // 2 // 2 * 2
        return f"{fit('c', half, H, 'a')};{fit('w', W - half, H, 'b')};[a][b]hstack=2[v]"
    big, small, ar = ("c", "w", ui_ar) if lay == "cam+web" else ("w", "c", cam_ar)
    w = int(W * size) // 2 * 2
    h = int(w / ar) // 2 * 2
    if h > H - 2 * int(MARGIN * H):   # a tall inset: limit by height
        h = (H - 2 * int(MARGIN * H)) // 2 * 2
        w = int(h * ar) // 2 * 2
    x, y = inset_xy(where, W, H, w, h)
    return f"{fit(big, W, H, 'bg')};[{small}]scale={w}:{h},setsar=1[in];[bg][in]overlay={x}:{y}[v]"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("script")
    ap.add_argument("--cam", nargs="+", required=True, help="camera files in order")
    ap.add_argument("--ui", required=True, help="video of tools/render_ui.py")
    ap.add_argument("--rec", help="its recording (default: the .jsonl.gz next to it)")
    ap.add_argument("--cam-sync", type=float, help="camera time (s) of the first flash, instead of finding it")
    ap.add_argument("--size", default="1920x1080")
    ap.add_argument("--fps", type=float, default=30.0)
    ap.add_argument("--out", default="run.mp4")
    a = ap.parse_args()
    W, H = (int(v) for v in a.size.split("x"))
    meta = json.load(open(a.ui + ".json"))
    rec = a.rec or os.path.join(os.path.dirname(a.ui), meta["rec"])
    ui_t0 = meta["t0"] / 1000
    ui_len = float(probe(a.ui, "format=duration"))
    flash_s = cfg("VSYNC_FLASH_MS") / 1000

    tmp = tempfile.mkdtemp(prefix="mix_")
    atexit.register(shutil.rmtree, tmp, True)
    lst = os.path.join(tmp, "cam.txt")
    with open(lst, "w") as f:
        for c in a.cam:
            f.write("file '" + os.path.abspath(c).replace("'", "'\\''") + "'\n")
    cam_in = ["-f", "concat", "-safe", "0", "-i", lst]
    lens = [float(probe(c, "format=duration")) for c in a.cam]
    cam_len = sum(lens)
    cw, ch = (int(v) for v in probe(a.cam[0], "stream=width,height").splitlines()[0].split(",")[:2])

    marks = marks_host(rec)
    if not marks:
        sys.exit(f"no sync mark in {rec}: press Setup -> Video -> Sync mark while the camera sees the iPad")
    if a.cam_sync is not None:
        off = a.cam_sync - marks[0][1]
        print(f"sync by hand: mark {marks[0][0]} at camera {a.cam_sync:.2f} s")
    else:
        print(f"finding {len(marks)} sync mark(s) in the camera ({cam_len:.0f} s) ...", flush=True)
        best = find_sync(cam_drops(cam_in), marks, flash_s)
        if best is None or best[0][0] == 0:
            sys.exit("no flash found in the camera: give --cam-sync <s> (camera time of the first flash)")
        (hits, _), off, res = best
        print(f"sync: {hits} of {len(marks)} marks")
        for (n, h), r in zip(marks, res):
            print(f"  mark {n}: camera {h + off:8.2f} s, " + ("not seen" if r is None else f"residual {r * 1000:+.0f} ms"))
    t_mark = marks[0][1]   # script time 0 on the host clock

    cues, end = parse_script(a.script)
    lo = max(ui_t0 - t_mark, -off - t_mark)   # earliest script time with both pictures
    hi = min(ui_t0 + ui_len - t_mark, cam_len - off - t_mark)
    end = hi if end is None else end
    if cues[0][0] < lo - 0.05 or end > hi + 0.05:
        sys.exit(f"script runs {cues[0][0]:.1f} .. {end:.1f} s; camera and web together cover {lo:.1f} .. {hi:.1f} s")
    parts = []
    for i, (t, lay, where, size) in enumerate(cues):
        t1 = cues[i + 1][0] if i + 1 < len(cues) else end
        if t1 <= t:
            continue
        host = t_mark + t
        p = os.path.join(tmp, f"seg{i:03d}.mp4")
        # Both inputs start at 0 after the seek; the picture is held at the end, so every segment is
        # exactly its length (otherwise the cuts would drift against the continuous sound).
        c_args, nc, c_filt = cam_span(a.cam, lens, host + off, t1 - t, 0, "v", "c")
        filt = (f"{c_filt};[{nc}:v]setpts=PTS-STARTPTS[w];"
                + segment_filter(lay, where, size, W, H, cw / ch, meta["size"][0] / meta["size"][1])
                + f";[v]fps={a.fps},tpad=stop_mode=clone:stop_duration=1,format=yuv420p[o]")
        print(f"  {t:8.2f} .. {t1:8.2f} s  {lay} {where if '+' in lay else ''}", flush=True)
        subprocess.run(["ffmpeg", "-v", "fatal", "-y", *c_args, "-ss", f"{host - ui_t0:.3f}", "-i", a.ui,
                        "-filter_complex", filt, "-t", f"{t1 - t:.3f}", "-map", "[o]", "-an",
                        "-c:v", "libx264", "-preset", "veryfast", "-crf", "20", p], check=True)
        parts.append(p)
    with open(os.path.join(tmp, "parts.txt"), "w") as f:
        f.writelines(f"file '{p}'\n" for p in parts)
    total = end - cues[0][0]
    a_args, _, a_filt = cam_span(a.cam, lens, t_mark + cues[0][0] + off, total, 1, "a", "a")
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "concat", "-safe", "0", "-i", os.path.join(tmp, "parts.txt"),
                    *a_args, "-filter_complex", a_filt, "-map", "0:v", "-map", "[a]", "-t", f"{total:.3f}",
                    "-c:v", "copy", "-c:a", "aac", "-b:a", "192k", a.out], check=True)
    print(f"done -> {a.out} ({end - cues[0][0]:.0f} s)")


if __name__ == "__main__":
    main()
