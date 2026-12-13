#!/bin/sh
# Completes one run directory for vmrr.de/logs/<id> (2026-11-30): report.pdf if it is missing
# (tools/report_pdf, same layout code as the firmware) and <id>.zip with every file of the run.
# Shared by tools/publish_run.sh (by hand, from the repo) and tools/vmrr_api (upload from the
# stand), so both publish the same thing.
#
#   tools/build_run.sh <dir> <id>
#
# <dir> holds protocol.md, points.csv, raw_* and optionally report.pdf, revision.md, note.md.
set -eu
DIR=${1:?run directory}
ID=${2:?run id}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
case "$ID" in *[!a-z0-9-]*) echo "id must be a-z, 0-9 and -: $ID" >&2; exit 1;; esac
[ -f "$DIR/protocol.md" ] && [ -f "$DIR/points.csv" ] || { echo "protocol.md and points.csv needed" >&2; exit 1; }
# Aborted runs (no result table) are published without a PDF (2026-11-30).
if [ ! -f "$DIR/report.pdf" ] && grep -q "^## Result per plateau" "$DIR/protocol.md"; then
  [ -x "$ROOT/tools/report_pdf/report_pdf" ] || "$ROOT/tools/report_pdf/build.sh" >&2
  "$ROOT/tools/report_pdf/report_pdf" "$DIR" --id "$ID" --out "$DIR/report.pdf" >&2
fi
# The complete package: a folder <id>/ inside the zip, so unpacking does not scatter files.
Z=$(mktemp -d)
ln -s "$(cd "$DIR" && pwd)" "$Z/$ID"
rm -f "$DIR/$ID.zip"
(cd "$Z" && find -L "$ID/" -maxdepth 1 -type f ! -name '*.zip' | sort | zip -qX -9 "$Z/$ID.zip" -@)
# cp, not mv: a moved file keeps the SELinux label of /tmp and nginx answers 403 (2026-12-13, 31 files)
cp "$Z/$ID.zip" "$DIR/$ID.zip"
rm -rf "$Z"
