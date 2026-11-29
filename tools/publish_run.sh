#!/bin/sh
# Publishes one run on vmrr.de/logs/<id> (2026-11-28): protocol.md, points.csv and report.pdf
# of a run directory mirrored from the SD card (data/sd/vmrr/<run>/). Without a report.pdf from
# the stand it is made with tools/report_pdf (same layout code as the firmware).
# Since 2026-11-29 also the raw stream (raw_*.csv/.json/.md) and <id>.zip with every file of
# the run, offered as download in the list on vmrr.de/logs.
#
#   tools/publish_run.sh data/sd/vmrr/<run> [<id>]
#
# <id> defaults to the directory name; runs from before 2026-11-28 had the bare time stamp as
# id, give the tire + date + time id then (calc/runid.h).
# Server: machineum.com (87.106.34.39), nginx vhost vmrr.de, files in /var/www/vmrr/logs/
# (hosts repo, sites/vmrr.de).
set -eu
DIR=${1:?run directory}
ID=${2:-$(basename "$DIR")}
HOST=${HOST:-root@machineum.com}
cd "$(dirname "$0")/.."
case "$ID" in *[!a-z0-9-]*) echo "id must be a-z, 0-9 and -: $ID" >&2; exit 1;; esac
TMP=$(mktemp -d)
cp "$DIR/protocol.md" "$DIR/points.csv" "$TMP/"
# A re-evaluation in data/reports (tools/report_pdf --j-wheel ... --revision) wins over the
# stand's report.pdf; its revision.md goes along and vmrr.de shows its values.
if [ -f "data/reports/$ID.pdf" ]; then cp "data/reports/$ID.pdf" "$TMP/report.pdf"
elif [ -f "$DIR/report.pdf" ]; then cp "$DIR/report.pdf" "$TMP/"
else
  [ -x tools/report_pdf/report_pdf ] || tools/report_pdf/build.sh
  tools/report_pdf/report_pdf "$DIR" --id "$ID" --out "$TMP/report.pdf"
fi
[ -f "data/reports/$ID-revision.md" ] && cp "data/reports/$ID-revision.md" "$TMP/revision.md"
for f in "$DIR"/raw_*; do [ -f "$f" ] && cp "$f" "$TMP/"; done
# The complete package: a folder <id>/ inside the zip, so unpacking does not scatter files.
mkdir "$TMP/z" && ln -s .. "$TMP/z/$ID"
(cd "$TMP/z" && find -L "$ID/" -maxdepth 1 -type f ! -name '*.zip' | sort | zip -qX -9 "../$ID.zip" -@)
rm -rf "$TMP/z"
ssh "$HOST" "mkdir -p /var/www/vmrr/logs/$ID"
rsync -a --delete --chmod=F644,D755 "$TMP/" "$HOST:/var/www/vmrr/logs/$ID/"
rm -rf "$TMP"
echo "https://vmrr.de/logs/$ID"
