#!/bin/sh
# Builds the host tool from the firmware's own layout code (src/calc) and qrcodegen.
set -eu
cd "$(dirname "$0")"
FW=../../firmware
cc -O2 -c "$FW/lib/qrcodegen/src/qrcodegen.c" -o qrcodegen.o
# The commit goes into every revision.md (review 2026-11-30); "-dirty" with uncommitted changes.
TC=$(git -C .. describe --always --dirty --abbrev=8 2>/dev/null || echo unknown)
c++ -std=c++17 -O2 -Wall -DTOOL_COMMIT="\"$TC\"" -I"$FW/src" -I"$FW/lib/qrcodegen/src" report_pdf.cpp qrcodegen.o -o report_pdf
rm -f qrcodegen.o
echo "built tools/report_pdf/report_pdf"
