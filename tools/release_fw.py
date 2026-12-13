#!/usr/bin/env python3
"""Release the firmware on vmrr.de for the stand to pull (firmware/src/ota.h, 2026-12-05).

    python3 tools/release_fw.py              # build, sign, tag, upload, push branch and tag
    python3 tools/release_fw.py --dry-run    # build, sign, show the release note; nothing tagged or sent
    python3 tools/release_fw.py --no-push    # tag only locally, push nothing to GitHub
    python3 tools/release_fw.py --ui         # the web UI alone, no restart (firmware/src/uifile.h)

--ui (2026-12-13): firmware/web/index.html, gzip as embed.py bakes it, signed with OTA_KEY over
"UI:<fw>:<version>:<size>:<sha256>" (calc/otapull.h), as /firmware/ui.json + ui-<version>.html.gz.
fw = FW_EPOCH of the firmware release in latest.json: the stand takes the UI only when it runs that
very build. Refused when firmware/ changed since that release in more than the UI itself: then the
UI may need JSON the released firmware does not send, and the firmware has to go out instead.

Only from a committed tree: the image carries its commit, and the release note is the commit
subjects that touched firmware/ since the previous release tag.

One release per day: the archive keeps the last one of every day (vmrr.de/firmware), the tag
fw-YYYY-MM-DD follows it. latest.json names the newest; the stand takes it when its version
(FW_EPOCH, the build time) is newer than its own, so a firmware sent by hand afterwards stays.
The image is signed with OTA_KEY (HMAC-SHA256 over "PULL:<version>:<size>:<sha256>",
calc/otapull.h); the key stays on this computer and the stand, the server only stores the mac.

Server: HOST (default root@machineum.com), files in /var/www/vmrr/firmware/ (nginx vhost vmrr.de,
hosts repo sites/vmrr.de, served over HTTP as well for the stand).
"""
import argparse
import hashlib
import hmac
import json
import os
import re
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from flash_wlan import IMAGE, PIO, ROOT, SRC, const, key  # noqa: E402

sys.path.insert(0, os.path.join(ROOT, "firmware", "web"))
from embed import compress  # noqa: E402

HOST = os.environ.get("HOST", "root@machineum.com")
WWW = "/var/www/vmrr/firmware"
REPO = "https://github.com/Whizzard/rolling-resistance"
LATEST = const("OTA_PULL_LATEST", os.path.join(SRC, "config.h"), r'"([^"]*)"')   # /firmware/latest.json
DIR = os.path.dirname(LATEST)                                                    # /firmware
FIRST_NOTES = 10   # without an earlier release: this many recent firmware commits
CONFIG = os.path.join(SRC, "config.h")
UI_JSON = const("UI_PULL_JSON", CONFIG, r'"([^"]*)"')        # /firmware/ui.json
UI_MAX = int(const("UI_MAX_BYTES", CONFIG, r"(\d+)"))
UI_SRC = "firmware/web/index.html"
UI_ONLY = {UI_SRC, "firmware/src/webui_html.h"}   # what a UI release may differ in from the firmware release


def git(*a, check=True):
    return subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True, check=check).stdout.strip()


def build_id():
    t = open(os.path.join(SRC, "build_id.h")).read()
    get = lambda n: re.search(r"#define " + n + r"\s+(\S+)", t).group(1).strip('"').rstrip("UL")  # noqa: E731
    return int(get("FW_EPOCH")), re.search(r'FW_BUILD "([^"]*)"', t).group(1), get("FW_COMMIT")


def notes(day):
    """Subjects of the commits that touched firmware/ since the previous release (not today's)."""
    tags = [t for t in git("tag", "-l", "fw-*", "--sort=-creatordate").split() if t != "fw-" + day]
    rng = [tags[0] + "..HEAD"] if tags else ["-n", str(FIRST_NOTES), "HEAD"]
    subj = git("log", "--no-merges", "--format=%s", *rng, "--", "firmware/").splitlines()
    return subj or [f"No firmware changes since {tags[0]}" if tags else "First release"]


def ssh(cmd, data=None):
    return subprocess.run(["ssh", HOST, cmd], input=data, capture_output=True, check=True).stdout


def page(rel, de):
    """The download area as Markdown (vmrr.de/firmware renders it like the other pages)."""
    t = (lambda e, d: d if de else e)
    out = [f"# {t('Firmware', 'Firmware')}", "",
           t("The stand fetches the newest release by itself over the home WLAN and installs it while it is idle. "
             "One release per day, newest first; the source is the git tag on GitHub.",
             "Der Prüfstand holt sich die neueste Version selbst über das Heim-WLAN und spielt sie im Leerlauf ein. "
             "Eine Version pro Tag, neueste zuerst; der Quelltext ist das Git-Tag auf GitHub."), ""]
    for r in rel:
        out += [f"## {r['date']}", "",
                f"[{os.path.basename(r['bin'])}]({r['bin']}) · {r['size'] / 1e6:.2f} MB · "
                f"{t('build', 'Build')} {r['build']} · [{r['tag']}]({REPO}/tree/{r['tag']})", ""]
        out += [f"- {n}" for n in r["notes"]] + [""]
    return "\n".join(out)


def put_atomic(path, data):
    """Last and in one step: a stand never sees the index before the file it names is complete."""
    ssh(f"cat > {WWW}/.tmp-index && mv {WWW}/.tmp-index {WWW}/{os.path.basename(path)}", data)


def release_ui(a, k):
    try:
        fw = json.loads(ssh(f"cat {WWW}/{os.path.basename(LATEST)}"))
    except (subprocess.CalledProcessError, ValueError) as e:
        sys.exit(f"no firmware release on the server to bind the UI to: {e}")
    if git("cat-file", "-t", fw["commit"], check=False) != "commit":
        sys.exit(f"the released firmware's commit {fw['commit']} is not in this repository")
    other = sorted(set(git("diff", "--name-only", fw["commit"], "HEAD", "--", "firmware/").split()) - UI_ONLY)
    if other:
        sys.exit(f"firmware/ changed since the release {fw['date']} ({fw['commit']}) in more than the UI; "
                 "release the firmware instead (without --ui):\n  " + "\n  ".join(other))
    gz = compress(open(os.path.join(ROOT, UI_SRC), "rb").read())
    if len(gz) > UI_MAX:
        sys.exit(f"UI is {len(gz)} bytes gzip, more than UI_MAX_BYTES {UI_MAX}")
    version = int(time.time())
    build = time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(version))
    sha = hashlib.sha256(gz).hexdigest()
    mac = hmac.new(k, f"UI:{fw['version']}:{version}:{len(gz)}:{sha}".encode(), hashlib.sha256).hexdigest()
    name = f"ui-{version}.html.gz"
    subj = git("log", "--no-merges", "--format=%s", f"{fw['commit']}..HEAD", "--", UI_SRC).splitlines()
    print(f"ui release {build}: {len(gz) / 1e3:.0f} KB gzip, for firmware {fw['date']} ({fw['commit']}, {fw['version']})")
    for n in subj or ["no UI commits since the firmware release"]:
        print(f"  - {n}")
    if a.dry_run:
        return
    if not a.no_push:   # builder 2026-12-06: every release pushes the branch
        git("push", "origin", "HEAD")
    with tempfile.TemporaryDirectory() as tmp:
        open(os.path.join(tmp, name), "wb").write(gz)
        subprocess.run(["rsync", "-a", "--no-owner", "--no-group", "--chmod=F644", os.path.join(tmp, name), f"{HOST}:{WWW}/"], check=True)
    meta = {"fw": fw["version"], "version": version, "build": build, "size": len(gz), "sha256": sha, "mac": mac,
            "bin": f"{DIR}/{name}"}
    put_atomic(UI_JSON, json.dumps(meta).encode())
    ssh(f"find {WWW} -maxdepth 1 -name 'ui-*.html.gz' ! -name '{name}' -delete")   # only the current one stays
    every = int(const("OTA_PULL_CHECK_MS", CONFIG, r"(\d+)")) // 1000
    print(f"published: https://vmrr.de{UI_JSON}  (the stand takes it within {every} s while idle)")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--dry-run", action="store_true", help="build, sign and show; nothing tagged or sent")
    ap.add_argument("--no-push", action="store_true", help="push neither branch nor tag to GitHub")
    ap.add_argument("--ui", action="store_true", help="the web UI alone, for the released firmware; no restart")
    a = ap.parse_args()
    if git("status", "--porcelain", "--untracked-files=no"):
        sys.exit("uncommitted changes: commit first, a release is built from a commit")
    k = key()
    if a.ui:
        return release_ui(a, k)
    subprocess.run([PIO, "run", "-e", "esp32s3"], cwd=os.path.join(ROOT, "firmware"), check=True)
    if git("status", "--porcelain", "--untracked-files=no"):   # the build re-embeds web/index.html into src/webui_html.h
        sys.exit("the build changed tracked files (src/webui_html.h): commit them, then release again")
    version, build, commit = build_id()
    if commit.endswith("-dirty") or commit != git("rev-parse", "--short=8", "HEAD"):
        sys.exit(f"image is from {commit}, not from HEAD: build again")
    img = open(IMAGE, "rb").read()
    sha = hashlib.sha256(img).hexdigest()
    mac = hmac.new(k, f"PULL:{version}:{len(img)}:{sha}".encode(), hashlib.sha256).hexdigest()
    day = time.strftime("%Y-%m-%d", time.localtime(version))
    tag = "fw-" + day
    rel = {"date": day, "version": version, "build": build, "commit": commit, "size": len(img), "sha256": sha,
           "bin": f"{DIR}/vmrr-fw-{day}.bin", "tag": tag, "notes": notes(day)}
    print(f"release {day}: commit {commit}, build {build}, {len(img) / 1e6:.2f} MB")
    for n in rel["notes"]:
        print(f"  - {n}")
    if a.dry_run:
        return
    try:
        index = json.loads(ssh(f"cat {WWW}/index.json 2>/dev/null || echo []"))
    except (subprocess.CalledProcessError, ValueError) as e:
        sys.exit(f"server index unreadable: {e}")
    index = sorted([r for r in index if r["date"] != day] + [rel], key=lambda r: r["date"], reverse=True)
    git("tag", "-f", "-a", tag, "-m", f"Firmware {day}\n\n" + "\n".join("- " + n for n in rel["notes"]))
    if not a.no_push:   # builder 2026-12-06: every release pushes the branch and its tag
        git("push", "origin", "HEAD")
        git("push", "-f", "origin", f"refs/tags/{tag}")
    latest = {k2: rel[k2] for k2 in ("version", "build", "commit", "date", "size", "sha256", "bin")} | {"mac": mac}
    with tempfile.TemporaryDirectory() as tmp:
        files = {os.path.basename(rel["bin"]): img, "index.json": json.dumps(index, indent=1).encode(),
                 "index.md": page(index, False).encode(), "index.de.md": page(index, True).encode()}
        for n, b in files.items():
            open(os.path.join(tmp, n), "wb").write(b)
        ssh(f"mkdir -p {WWW}")
        subprocess.run(["rsync", "-a", "--no-owner", "--no-group", "--chmod=D755,F644", tmp + "/", f"{HOST}:{WWW}/"], check=True)   # not the temp dir's 0700
        # latest.json last and in one step: a stand never sees it before its image is complete
        put_atomic(LATEST, json.dumps(latest).encode())
    print(f"published: https://vmrr.de{DIR}  (tag {tag}{'' if a.no_push else ', pushed'})")


if __name__ == "__main__":
    main()
