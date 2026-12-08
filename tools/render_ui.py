#!/usr/bin/env python3
"""Render the web UI from a recording of tools/record_ui.py as a video (builder 2026-12-08).

    .venv/bin/python tools/render_ui.py data/video/ui_<date-time>.jsonl.gz [--fps 10] [--size 1180x820]

The real page (firmware/web/index.html) runs in headless Chrome under a fake clock: every frame the
clock moves on by 1/fps, and whatever the page fetches is answered with the latest recorded answer
at that time. The page therefore paints exactly what an operator's page painted then, sync-mark
flash included. The page sees itself as the holder of the control (operator view); commands go
nowhere.

Output <recording>.mp4 (H.264) and <recording>.mp4.json {"t0": unix ms of frame 0, "fps", "size"},
for tools/mix_video.py. Needs playwright in .venv (pip install playwright) and Chrome.
"""
import argparse
import bisect
import collections
import gzip
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAGE = os.path.join(ROOT, "firmware", "web", "index.html")
ORIGIN = "http://stand.invalid"   # never reached: every request is answered by the route below
SETTLE_MS = 15                    # real time per frame for answered requests to reach the page


def load(path):
    """{path: (times, bodies)} sorted by time; the header line."""
    rec, by = None, collections.defaultdict(list)
    with gzip.open(path, "rt", encoding="utf-8") as f:
        for line in f:
            x = json.loads(line)
            if "rec" in x:
                rec = x["rec"]
            elif "b" in x:
                by[x["p"]].append((x["t"], x["b"]))
    out = {}
    for p, v in by.items():
        v.sort(key=lambda e: e[0])
        out[p] = ([e[0] for e in v], [e[1] for e in v])
    return rec, out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("rec")
    ap.add_argument("--fps", type=float, default=10.0, help="frames per second of the page (the stand sends about 5 states/s)")
    ap.add_argument("--size", default="1180x820", help="viewport in CSS px, default an iPad in landscape")
    ap.add_argument("--scale", type=float, default=2.0, help="device pixel ratio (2 = retina, sharp text)")
    ap.add_argument("--tab", choices=("auto", "setup"), default="auto", help="page opened; auto = as the stand's page opens")
    ap.add_argument("--from", dest="t_from", type=float, default=0.0, help="start, s after the recording's first state")
    ap.add_argument("--len", dest="t_len", type=float, help="length in s (default: to the end)")
    ap.add_argument("--out")
    a = ap.parse_args()
    try:
        from playwright.sync_api import sync_playwright
    except ImportError:
        sys.exit("needs playwright: .venv/bin/pip install playwright")

    rec, data = load(a.rec)
    if "/api/state" not in data:
        sys.exit("no states in the recording")
    st_t = data["/api/state"][0]
    t0 = st_t[0] + int(a.t_from * 1000)
    t_end = st_t[-1] if a.t_len is None else min(st_t[-1], t0 + int(a.t_len * 1000))
    w, h = (int(v) for v in a.size.split("x"))
    out = a.out or (a.rec[:-len(".jsonl.gz")] if a.rec.endswith(".jsonl.gz") else a.rec) + ".mp4"
    page_html = open(PAGE, encoding="utf-8").read()
    now = [t0]

    def answer(path):
        """Latest recorded answer to path at the clock's time; status as seen by the holder."""
        if path not in data:
            return None
        ts, bs = data[path]
        i = bisect.bisect_right(ts, now[0]) - 1
        b = bs[max(i, 0)]
        if path == "/api/status" and isinstance(b, dict):
            b = dict(b, ctl="me")
            b.pop("ws", None)   # no WebSocket: the page polls, and the polls are answered here
        return b

    def route(r):
        u = r.request.url[len(ORIGIN):]
        path = u.split("?")[0].split("#")[0]
        if path in ("/", "/index.html"):
            return r.fulfill(status=200, content_type="text/html; charset=utf-8", body=page_html)
        if path == "/api/control":
            return r.fulfill(status=200, content_type="text/plain", body="replay")
        if path == "/api/cmd":
            return r.fulfill(status=200, content_type="text/plain", body="ok")
        b = answer(path)
        if b is None:
            return r.fulfill(status=404, content_type="text/plain", body="not recorded")
        if isinstance(b, str):
            return r.fulfill(status=200, content_type="text/plain; charset=utf-8", body=b)
        return r.fulfill(status=200, content_type="application/json; charset=utf-8", body=json.dumps(b))

    n = int((t_end - t0) / 1000 * a.fps) + 1
    step_ms = 1000 / a.fps
    pw_w, pw_h = int(w * a.scale) // 2 * 2, int(h * a.scale) // 2 * 2
    ff = subprocess.Popen(["ffmpeg", "-loglevel", "error", "-y", "-f", "image2pipe", "-framerate", str(a.fps), "-i", "-",
                           "-vf", f"scale={pw_w}:{pw_h}", "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "20",
                           "-preset", "veryfast", out], stdin=subprocess.PIPE)
    print(f"rendering {n} frames ({(t_end - t0) / 1000:.0f} s at {a.fps:g} fps, {w}x{h} px) -> {out}", flush=True)
    with sync_playwright() as p:
        br = p.chromium.launch(channel="chrome")
        pg = br.new_page(viewport={"width": w, "height": h}, device_scale_factor=a.scale)
        pg.route("**/*", route)
        pg.clock.install(time=t0 - 1000)
        pg.clock.pause_at(t0)   # from here on the page's time moves only by run_for
        pg.goto(ORIGIN + ("/#setup" if a.tab == "setup" else "/"))
        for k in range(n):
            target = t0 + k * step_ms
            if target > now[0]:
                pg.clock.run_for(int(round(target - now[0])))
                now[0] = target
            pg.wait_for_timeout(SETTLE_MS)   # real time: the answered requests land, the page paints
            ff.stdin.write(pg.screenshot(type="png"))
            if k % 600 == 0:
                print(f"  {k}/{n}", flush=True)
        br.close()
    ff.stdin.close()
    ff.wait()
    with open(out + ".json", "w") as f:
        json.dump({"t0": t0, "fps": a.fps, "size": [pw_w, pw_h], "rec": os.path.basename(a.rec)}, f)
    print(f"done -> {out}")


if __name__ == "__main__":
    main()
