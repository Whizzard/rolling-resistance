#!/usr/bin/env python3
"""Build the firmware and send it to the stand over WLAN (firmware/src/ota.h, 2026-12-02).

    python3 tools/flash_wlan.py                 # build, send, wait for the restart, confirm
    python3 tools/flash_wlan.py --check         # only ask the stand what is running
    python3 tools/flash_wlan.py --no-build      # send the last build as it is
    python3 tools/flash_wlan.py --host 10.0.1.33

Standard library only. Port from config.h, key OTA_KEY from secrets.h (never printed, never sent:
the stand's nonce and the image hash are signed with it). The stand takes an update only in the
home WLAN, with the drive off (standing or coasting) and outside a run. After the restart this tool confirms the new firmware;
without that the stand returns to the previous one after OTA_CONFIRM_MS. The FIRST firmware with
this function has to go on over USB (pio run -t upload).
"""
import argparse
import hashlib
import hmac
import os
import re
import select
import socket
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "firmware", "src")
IMAGE = os.path.join(ROOT, "firmware", ".pio", "build", "esp32s3", "firmware.bin")
PIO = os.path.expanduser("~/.platformio/penv/bin/pio")
ELF_SHA = slice(176, 208)     # image header 24 + segment header 8 + offset 144 in esp_app_desc_t (ESP-IDF)
CONNECT_S, REPLY_S = 5, 30    # REPLY_S: covers Bluetooth going down and erasing the first block
RETRY_S = 3


class Refused(Exception):
    pass


def const(name, path, pattern):
    m = re.search(r"\b" + name + r"\s*(?:\[\])?\s*=\s*" + pattern, open(path, encoding="utf-8").read())
    return m.group(1) if m else None


def key():
    k = const("OTA_KEY", os.path.join(SRC, "secrets.h"), r'"([^"]*)"')
    n = int(const("OTA_KEY_MIN_LEN", os.path.join(SRC, "config.h"), r"(\d+)"))
    if not k or len(k) < n:
        sys.exit(f"OTA_KEY in firmware/src/secrets.h is missing or shorter than {n} characters")
    return k.encode()


class Stand:
    def __init__(self, host, port):
        self.s = socket.create_connection((host, port), CONNECT_S)
        self.s.settimeout(REPLY_S)
        self.f = self.s.makefile("rb")
        hello = self.line().split(" ")
        if len(hello) != 6 or hello[:2] != ["VMRR-OTA", "1"]:
            raise Refused("unexpected greeting")
        self.nonce, self.elf, self.commit, self.state = hello[2:]

    def line(self):
        t = self.f.readline().decode("ascii", "replace").strip()
        if not t:
            raise OSError("connection closed")
        if t.startswith("ERR "):
            raise Refused(t[4:])
        return t

    def cmd(self, k, *words):
        mac = hmac.new(k, ":".join([self.nonce, *words]).encode(), hashlib.sha256).hexdigest()
        self.s.sendall((" ".join([*words, mac]) + "\n").encode())

    def close(self):
        self.f.close()
        self.s.close()


def send(st, k, img):
    st.cmd(k, "PUT", str(len(img)), hashlib.sha256(img).hexdigest())
    st.line()                                  # GO
    t0, step = time.time(), 16384
    for i in range(0, len(img), step):
        if select.select([st.s], [], [], 0)[0]:    # the stand speaks before the end only to refuse (Cancel in the web UI)
            print()
            st.line()
        st.s.sendall(img[i:i + step])
        print(f"\r  {min(i + step, len(img)) * 100 // len(img)} %", end="", flush=True)
    st.line()                                  # OK
    print(f"\r  sent {len(img) / 1e6:.2f} MB in {time.time() - t0:.0f} s")


def confirm(host, port, k, elf, limit_s):
    """Wait for the restart, then confirm. False: the stand runs another firmware (fallen back)."""
    end, last = time.time() + limit_s, ""
    while time.time() < end:
        time.sleep(RETRY_S)
        try:
            st = Stand(host, port)
            try:
                if st.elf != elf:
                    return False
                st.cmd(k, "CONFIRM", elf)
                st.line()
                return True
            finally:
                st.close()
        except (OSError, Refused) as e:
            if str(e) != last:
                last = str(e)
                print(f"  waiting: {last}")
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    cfg = os.path.join(SRC, "config.h")
    ap.add_argument("--host", default=const("WEBUI_HOSTNAME", cfg, r'"([^"]*)"') + ".local")
    ap.add_argument("--port", type=int, default=int(const("OTA_PORT", cfg, r"(\d+)")))
    ap.add_argument("--no-build", action="store_true", help="send the last build")
    ap.add_argument("--check", action="store_true", help="only show what is running")
    a = ap.parse_args()
    try:
        if a.check:
            st = Stand(a.host, a.port)
            print(f"{a.host}: commit {st.commit}, {st.state}, elf {st.elf[:12]}")
            return st.close()
        k = key()
        if not a.no_build:
            subprocess.run([PIO, "run", "-e", "esp32s3"], cwd=os.path.join(ROOT, "firmware"), check=True)
        img = open(IMAGE, "rb").read()
        elf = img[ELF_SHA].hex()
        st = Stand(a.host, a.port)
        try:
            print(f"{a.host}: commit {st.commit}, {st.state}")
            if st.elf == elf:
                print("this firmware is already running")
                return None
            send(st, k, img)
        finally:
            st.close()
    except Refused as e:
        sys.exit(f"refused: {e}")
    except OSError as e:
        sys.exit(f"no update, the running firmware stays: {e}")
    print("  restarting")
    r = confirm(a.host, a.port, k, elf, int(const("OTA_CONFIRM_MS", cfg, r"(\d+)")) / 1000)
    if r is None:
        sys.exit("not confirmed in time: the stand returns to the previous firmware by itself")
    if not r:
        sys.exit("the stand runs another firmware: it fell back to the previous one")
    print("done, new firmware confirmed")


if __name__ == "__main__":
    main()
