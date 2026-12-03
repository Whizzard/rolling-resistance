#!/bin/sh
# Build (and with "upload" flash) the IMU pendulum sketch for the Seeed XIAO nRF52840 Sense
# (2026-12-02). The sketch uses the stand's config.h and calc/pendulum.h, hence the include path.
#
#   pendulum/build.sh            build
#   pendulum/build.sh upload     build and flash; port from PORT or the first /dev/cu.usbmodem*
#
# Needs arduino-cli with the board package "Seeeduino:nrf52" (Seeed nRF52 Boards), index URL
# https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json
set -eu
cd "$(dirname "$0")/.."
FQBN=Seeeduino:nrf52:xiaonRF52840Sense
INC="-I$(pwd)/firmware/src"
# The core's packaging step calls "python"; macOS only has python3.
if ! command -v python >/dev/null 2>&1; then
  SHIM=$(mktemp -d); ln -s "$(command -v python3)" "$SHIM/python"; PATH="$SHIM:$PATH"; export PATH
fi
arduino-cli compile --fqbn "$FQBN" --build-property "compiler.cpp.extra_flags=$INC" --warnings default pendulum/xiao
if [ "${1:-}" = upload ]; then
  PORT=${PORT:-$(ls /dev/cu.usbmodem* 2>/dev/null | head -1)}
  [ -n "$PORT" ] || { echo "no XIAO on USB" >&2; exit 1; }
  arduino-cli upload --fqbn "$FQBN" -p "$PORT" pendulum/xiao
fi
