#!/usr/bin/env python3
"""Decode the crash lines of the stand's events.log (evlog.cpp crashSummary, 2026-12-10).

    tools/crash_decode.py <firmware.elf> "<crash line(s) from events.log>"

The ELF must be the one of the fw= commit in the boot line before the crash (a release build:
git checkout <commit> && pio run -e esp32s3, then firmware/.pio/build/esp32s3/firmware.elf).
Prints function, file and line for the PC and every backtrace address."""
import glob, os, re, subprocess, sys

elf, text = sys.argv[1], " ".join(sys.argv[2:])
tool = (glob.glob(os.path.expanduser("~/.platformio/packages/toolchain-xtensa-esp32s3/bin/*addr2line")) or ["xtensa-esp32s3-elf-addr2line"])[0]
addrs = re.findall(r"0x[0-9a-fA-F]{8}", text)
pc = re.search(r"pc=(0x[0-9a-fA-F]{8})", text)
cause = re.search(r"cause=(\d+)", text)
if cause: print("exception cause", cause.group(1), "(28/29: load/store from a bad address, 0: illegal instruction, 6: divide by zero)")
for a in addrs:
    if a.lower().startswith("0x00"): continue   # vaddr 0 or an empty slot
    out = subprocess.run([tool, "-pfiaC", "-e", elf, a], capture_output=True, text=True).stdout.strip()
    print(out)
