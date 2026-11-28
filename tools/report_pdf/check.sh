#!/bin/sh
# Renders the test report of every run mirrored from the card (data/sd/vmrr/<run>/) with the
# host tool and fails if a PDF contains "nan"/"inf" or does not have two pages (2026-11-28:
# a plateau without a valid point broke page 1 with NaN in the chart path, and an empty
# drum circumference printed "nan" in the header). The PDFs go to a temp directory only.
#
#   tools/report_pdf/check.sh
set -eu
cd "$(dirname "$0")/../.."
tools/report_pdf/build.sh >/dev/null
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
n=0; bad=0
for dir in data/sd/vmrr/*/; do
  [ -f "$dir/protocol.md" ] && [ -f "$dir/points.csv" ] || continue
  id=$(basename "$dir"); out="$TMP/$id.pdf"; n=$((n + 1))
  if ! tools/report_pdf/report_pdf "$dir" --id "$id" --out "$out" >/dev/null; then echo "FAIL $id: tool failed"; bad=$((bad + 1)); continue; fi
  if LC_ALL=C grep -a -q -e nan -e inf "$out"; then echo "FAIL $id: nan/inf in the PDF"; bad=$((bad + 1)); continue; fi
  if ! LC_ALL=C grep -a -q "/Count 2" "$out"; then echo "FAIL $id: not two pages"; bad=$((bad + 1)); continue; fi
  echo "ok   $id"
done
echo "$n runs, $bad failed"
[ "$bad" -eq 0 ] && [ "$n" -gt 0 ]
