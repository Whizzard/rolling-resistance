#!/usr/bin/env python3
"""Add the builder's photo(s) of a tire as tested to data/photos/ (2026-12-02).

    python3 tools/add_photo.py <tire key or run id> <image>... [--replace]

The key is the run id without date and time (calc/runid.h), e.g. schwalbe-sx-r-42-406:
one photo set per tire, whatever tube, rim or hub it ran on (builder, 2026-12-02).
Each image is turned upright (EXIF orientation), scaled to PHOTO_MAX_PX on the long side,
stored as baseline JPEG without metadata (no GPS, no camera data) as <key>.jpg, <key>-2.jpg, ...
HEIC goes through sips first. tools/sync_runs.py puts them on page 3 of the report PDF and
publishes them with the run (wheel-1.jpg, ...), vmrr.de/logs shows them.
"""
import os
import re
import subprocess
import sys
import tempfile

from PIL import Image, ImageOps

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PHOTOS = os.path.join(ROOT, "data", "photos")
PHOTO_MAX_PX = 2000      # long side; enough to read the tire's sidewall print
PHOTO_QUALITY = 85


def key_of(s):
    return re.sub(r"-\d{4}-\d{2}-\d{2}-\d{4,6}$", "", os.path.basename(s.rstrip("/")))


def existing(key):
    return sorted(f for f in os.listdir(PHOTOS) if re.fullmatch(re.escape(key) + r"(-\d+)?\.jpg", f))


def main():
    args = [a for a in sys.argv[1:] if a != "--replace"]
    if len(args) < 2:
        print(__doc__); return 2
    key = key_of(args[0])
    if not re.fullmatch(r"[a-z0-9-]+", key):
        print("key must be a-z, 0-9 and -:", key); return 1
    os.makedirs(PHOTOS, exist_ok=True)
    if "--replace" in sys.argv:
        for f in existing(key):
            os.remove(os.path.join(PHOTOS, f))
    n = len(existing(key))
    for src in args[1:]:
        tmp = None
        if src.lower().endswith((".heic", ".heif")):
            tmp = tempfile.NamedTemporaryFile(suffix=".jpg", delete=False).name
            subprocess.run(["sips", "-s", "format", "jpeg", src, "--out", tmp], check=True, capture_output=True)
        im = ImageOps.exif_transpose(Image.open(tmp or src)).convert("RGB")
        im.thumbnail((PHOTO_MAX_PX, PHOTO_MAX_PX))
        n += 1
        out = os.path.join(PHOTOS, key + (f"-{n}" if n > 1 else "") + ".jpg")
        im.save(out, "JPEG", quality=PHOTO_QUALITY, progressive=False, optimize=True)
        if tmp:
            os.remove(tmp)
        print(f"{out} ({im.width} x {im.height})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
