#!/usr/bin/env python3
"""Record what the web UI of the stand gets, for a video of a run (builder 2026-12-08).

    python3 tools/record_ui.py                       # stand at 10.0.1.33, until Ctrl-C
    python3 tools/record_ui.py --host tire.local --out data/video/run.jsonl.gz

A camera films the stand; this records every answer the UI would fetch, with the time of this
computer. Later the real page (firmware/web/index.html) is rendered from the recording at video
frame rate and mixed with the camera (tools/render_ui.py, tools/mix_video.py). The sync mark
(Setup -> Video -> Sync mark, console k, videosync.h) makes every open page flash; its frame in the
camera video and "vsync" in the recorded state tie both clocks together.

Read only and without the control token: the stand serves every GET to a client without one
(webui.cpp foreignUi), the operator's lease is not touched. The periods are the UI's own
(ui.pollMs, ui.runPollMs from /api/state); profiles, refs and pending uploads change rarely.

Output: gzip'd JSON lines {"t": unix ms of this computer, mid of the request, "dt": request ms,
"p": path, "b": body (parsed JSON, or text)}; the first line {"rec": ...} names host and start.
"""
import argparse
import datetime
import gzip
import json
import os
import signal
import sys
import time
import urllib.error
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RARE_S = 30.0   # profiles, refs, pending uploads: their content changes with a run at most


def get(host, path, timeout):
    t0 = time.time()
    try:
        with urllib.request.urlopen(f"http://{host}{path}", timeout=timeout) as r:
            raw = r.read().decode("utf-8", "replace")
    except (urllib.error.URLError, OSError) as e:
        return t0, time.time(), None, str(e)
    try:
        return t0, time.time(), json.loads(raw), None
    except ValueError:
        return t0, time.time(), raw, None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--host", default="10.0.1.33")
    ap.add_argument("--out", help="default data/video/ui_<date-time>.jsonl.gz")
    a = ap.parse_args()
    out = a.out or os.path.join(ROOT, "data", "video", "ui_" + datetime.datetime.now().strftime("%Y-%m-%d-%H%M%S") + ".jsonl.gz")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    signal.signal(signal.SIGTERM, signal.default_int_handler)   # kill ends it cleanly too (gzip closed)

    _, _, st, err = get(a.host, "/api/state", 10)
    if not isinstance(st, dict):
        sys.exit(f"no state from {a.host}: {err or st}")
    ui = st.get("ui", {})
    _, _, stat, _ = get(a.host, "/api/status", 10)
    view_s = (stat or {}).get("pollMs", 1000) / 1000 if isinstance(stat, dict) else 1.0   # the viewer's period
    timeout = ui.get("reqMs", 3000) / 1000
    period = {"/api/state": ui.get("pollMs", 200) / 1000, "/api/run": ui.get("runPollMs", 500) / 1000,
              "/api/status": view_s, "/api/profiles": RARE_S, "/api/refs": RARE_S, "/api/pend": RARE_S}
    due = {p: time.time() for p in period}
    n = {p: 0 for p in period}
    fails, vs = 0, (st.get("vsync") or [0])[0]
    print(f"recording {a.host} -> {out}  (state every {period['/api/state']:.2f} s; Ctrl-C ends)", flush=True)
    with gzip.open(out, "wt", encoding="utf-8") as f:
        f.write(json.dumps({"rec": {"host": a.host, "start": int(time.time() * 1000), "build": st.get("build"), "period": period}}) + "\n")
        try:
            while True:
                now = time.time()
                p = min(due, key=due.get)
                if due[p] > now:
                    time.sleep(min(due[p] - now, 0.05))
                    continue
                due[p] = max(due[p] + period[p], now)
                t0, t1, body, err = get(a.host, p, timeout)
                if err:
                    fails += 1
                    f.write(json.dumps({"t": int(t0 * 1000), "p": p, "err": err}) + "\n")
                    continue
                n[p] += 1
                f.write(json.dumps({"t": int((t0 + t1) * 500), "dt": int((t1 - t0) * 1000), "p": p, "b": body}, separators=(",", ":")) + "\n")
                if p == "/api/state" and isinstance(body, dict):
                    v = (body.get("vsync") or [0])[0]
                    if v != vs:
                        vs = v
                        print(f"  sync mark {v} at stand {body['vsync'][1] / 1000:.3f} s", flush=True)
                    if n[p] % 300 == 0:
                        print(f"  {n[p]} states, {body.get('kmh')} km/h, {body.get('phase')}, {fails} failed", flush=True)
        except KeyboardInterrupt:
            pass
    print(f"done: {n['/api/state']} states, {n['/api/run']} run, {fails} failed -> {out}")


if __name__ == "__main__":
    main()
