#!/usr/bin/env python3
"""Fake test stand for UI work: serves firmware/web/index.html and simulates the firmware.

No ESP32 needed. Endpoints as on the stand: /api/state, /api/cmd, /api/run, /api/refs, /api/profiles, /api/files, /fs,
and the status push over a WebSocket (webui.cpp) on the next port (--port + 1).
The guided measurement run (14 steps) runs on a shortened clock, so a whole run takes
a few minutes. Physics is a rough stand-in -- good enough to see every screen, not for
judging numbers.

    python3 tools/fake_stand.py                      # http://localhost:8080/
    python3 tools/fake_stand.py --sd unreadable      # SD state: ready|absent|readonly|unreadable
    python3 tools/fake_stand.py --fast 4             # run clock 4x faster still

STOP ("s") ends the current step of a run as on the stand since 2026-11-29 (Repeat, Back,
Cancel); "!f" through /api/cmd simulates a FAULT the same way (tire pressure drop).
"!p" simulates an upload to vmrr.de. "!u" simulates a firmware update over WLAN: transfer, restart (no answer), confirmation.

The page is re-read on every request: edit index.html, reload the browser.
"""
import argparse
import base64
import functools
import hashlib
import json
import math
import pathlib
import random
import re
import socket
import socketserver
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

ROOT = pathlib.Path(__file__).resolve().parent.parent
PAGE = ROOT / "firmware" / "web" / "index.html"
STATEJSON = ROOT / "firmware" / "src" / "statejson.cpp"

SD_STATES = {"absent": 0, "ready": 1, "readonly": 2, "unreadable": 3}


@functools.lru_cache(maxsize=None)
def _cfg(name):
    """A constant from firmware/src/config.h, so the fake does not carry its own numbers.
    A constexpr written as an expression of other constants (LOAD_DEFAULT_N) is evaluated."""
    src = (pathlib.Path(__file__).resolve().parent.parent / "firmware" / "src" / "config.h").read_text()
    m = re.search(r"constexpr[^;=]*?\b" + name + r"\s*=\s*([^;]+);", src)
    if not m:
        return float(re.search(r"\b" + name + r"\s*=\s*([0-9.]+)", src).group(1))
    expr = re.sub(r"(\d)[fFuUlL]+\b", r"\1", m.group(1))
    expr = re.sub(r"\b[A-Z_][A-Z0-9_]*\b", lambda k: repr(_cfg(k.group(0))), expr)
    return float(eval(expr, {"__builtins__": {}}))


def _cfg_bool(name):
    """A bool from config.h (constexpr bool NAME = true;)."""
    src = (pathlib.Path(__file__).resolve().parent.parent / "firmware" / "src" / "config.h").read_text()
    return re.search(r"\b" + name + r"\s*=\s*(true|false)", src).group(1) == "true"


def _cfg_text(name):
    """A string or brace list from config.h, as written there (WEBUI_HOSTNAME, WEBUI_AP_IP)."""
    src = (pathlib.Path(__file__).resolve().parent.parent / "firmware" / "src" / "config.h").read_text()
    return re.search(r"\b" + name + r"\s*(?:\[\w*\])?\s*=\s*(\"[^\"]*\"|\{[^}]*\})", src).group(1)[1:-1]


def _cfg_list(name):
    """A brace list of numbers from config.h (PLATEAUS_KMH, CAL_MASSES_G)."""
    return [float(x) for x in re.findall(r"[0-9.]+", _cfg_text(name))]


STANDSTILL_KMH = _cfg("STANDSTILL_KMH")
WIZ_KMH = _cfg("WIZ_KMH")


def _run_steps():
    """Steps of the guided run, name -> number, from RUN_STEPS in firmware/src/run.h (the only list)."""
    src = (pathlib.Path(__file__).resolve().parent.parent / "firmware" / "src" / "run.h").read_text()
    return {k: int(n) for k, n in re.findall(r"X\((\w+), (\d+)\)", src)}


STEPS = _run_steps()
ST = type("ST", (), STEPS)
# /api/state "ui": the constants the web UI takes from the stand (statejson.cpp)
UI = {"linkMs": _cfg("LINK_TIMEOUT_MS"), "pollMs": _cfg("WEBUI_POLL_MS"), "battLow": _cfg("AIRSPY_BATT_LOW_PCT"), "airOldMs": _cfg("AIRSPY_BOOK_VALUES_MS"),
      "tmotWarn": _cfg("MOTOR_TEMP_WARN_C"), "tfetWarn": _cfg("FET_TEMP_WARN_C"), "sensMs": _cfg("SENSOR_ACTIVE_MS"),
      "pendKB": _cfg("RAWLOG_PEND_WARN_KB"), "bifN": _cfg("BIFILAR_N_DEFAULT"), "otaRestartMs": _cfg("OTA_RESTART_MS"), "otaRebootMs": _cfg("OTA_REBOOT_MS"),
      "otaConfirmMs": _cfg("OTA_CONFIRM_MS"), "calMasses": [int(m) for m in _cfg_list("CAL_MASSES_G")],
      "calDrum": [int(m) for m in _cfg_list("CAL_DRUM_MASSES_G")], "calDet": _cfg("CAL_DETECT_FRAC"),
      "calMax": _cfg("CAL_MAX_POINTS"), "calWaitMs": _cfg("CAL_READ_TIMEOUT_MS"), "uncK": _cfg("UNC_K_REL"),
      "spin": {"dt": _cfg("SPIN_ETA_SAMPLE_S"), "n": _cfg("SPIN_ETA_MIN_PTS"), "s": _cfg("SPIN_ETA_MIN_S"),
               "half": _cfg("SPIN_ETA_HALF_S"), "loc": _cfg("SPIN_ETA_LOCAL_N"), "fit": _cfg("SPIN_ETA_FIT_N")},
      "steps": STEPS, "reqMs": _cfg("WEBUI_REQ_TIMEOUT_MS"), "slowMs": _cfg("WEBUI_SLOW_TIMEOUT_MS"), "stateMs": _cfg("WEBUI_STATE_TIMEOUT_MS"),
      "runPollMs": _cfg("WEBUI_RUN_POLL_MS"), "runMs": _cfg("WEBUI_RUN_TIMEOUT_MS"), "runStuckMs": _cfg("WEBUI_RUN_POLL_STUCK_MS"),
      "cmdRepollMs": _cfg("WEBUI_CMD_REPOLL_MS"), "busyMs": _cfg("WEBUI_BTN_BUSY_MAX_MS"), "clockKeepMs": _cfg("WEBUI_CLOCK_KEEP_MS"), "stopStaleMs": _cfg("WEBUI_STOP_STALE_MS"),
      "stopTickMs": _cfg("WEBUI_STOP_TICK_MS"), "reopenMs": _cfg("WEBUI_RUN_REOPEN_MS"), "filesMs": _cfg("WEBUI_FILES_REFRESH_MS"),
      "fmtMs": _cfg("WEBUI_FORMAT_START_MS"), "noteMs": _cfg("NOTE_SHOW_MS"), "vsyncFlashMs": _cfg("VSYNC_FLASH_MS"), "vsyncShowMs": _cfg("VSYNC_SHOW_MS"), "atTgt": _cfg("RAMP_AT_TARGET_KMH"),
      "settleTol": _cfg("SETTLE_TOL_KMH"), "kmhMin": _cfg("WEBUI_KMH_SHOW_MIN"), "minEpoch": _cfg("WALLCLOCK_MIN_EPOCH")}
UI["cs"] = {"min": _cfg("WEBUI_CS_MIN_HZ"), "beta": _cfg("WEBUI_CS_BETA"), "d": _cfg("WEBUI_CS_D_HZ"),
            "hyst": _cfg("WEBUI_CS_HYST_KG"), "reset": _cfg("WEBUI_CS_RESET_S")}
CHECK_ALIVE_S = _cfg("RUN_CHECK_ALIVE_MS") / 1000
CHECK_AIRSPY_S = _cfg("RUN_CHECK_AIRSPY_MS") / 1000
PLATEAUS = _cfg_list("PLATEAUS_KMH")
LOAD_N = _cfg("LOAD_DEFAULT_N")
G = _cfg("GRAVITY_MS2")
DRUM_U = _cfg("DRUM_CIRCUMFERENCE_M")
R_DRUM = DRUM_U / (2 * math.pi)
ARM_M = _cfg("TORQUE_ARM_M")
FS_N = _cfg("LOADCELL_CAPACITY_N")
WARMUP_KMH = _cfg("WARMUP_KMH")


def anchor_kmh(plat):
    """calc::anchorFor: the run's speed closest to WARMUP_KMH; warm-up and reference run there."""
    return min(plat, key=lambda v: abs(v - WARMUP_KMH)) if plat else WARMUP_KMH
LOCK = threading.Lock()


def crr_true(v):
    return 0.0045 * (1 + 0.004 * (v - 28.8))


def m_idle(v):
    return 0.05 + 0.0008 * v + 0.000004 * v * v


class AirBook:
    """airspybook.h: every AirSpy ever heard, [name, s since last heard, battery %, bar]."""
    def __init__(self):
        now = time.time()
        self.e = {"AIRSPY-14203": [now, 88, 6.5], "AIRSPY-09911": [now - 3 * 3600, 64, 4.1],
                  "AIRSPY-07702": [now - 9 * 86400, 18, None]}
        self.ver = 1

    def seen(self, n, batt=None, bar=None):
        """Heard now (airspybook.cpp trackHeard): new ones and new readings bump the version."""
        old = self.e.get(n)
        news = old is None or (batt is not None and batt != old[1]) or (bar is not None and bar != old[2])
        self.e[n] = [time.time(), batt if batt is not None else (old[1] if old else None),
                     bar if bar is not None else (old[2] if old else None)]
        if news:
            self.ver += 1

    def forget(self, n):
        if n not in self.e:
            return False
        del self.e[n]
        self.ver += 1
        return True

    def out(self):
        now = time.time()
        return [[n, int(now - v[0]), v[1], v[2]] for n, v in sorted(self.e.items(), key=lambda kv: -kv[1][0])]


AIRBOOK = AirBook()


class Stand:
    def __init__(self, sd, fast):
        self.fast = fast
        self.t0 = time.time()
        self.wall = 0
        self.target = 0.0
        self.kmh = 0.0
        self.turned_at = time.time() - 120   # Hall/AirSpy quiet at start: system check red until turned
        self.loaded = False          # wheel on the drum
        self.sd = SD_STATES[sd]
        self.sd_fmt_until = 0
        self.sd_fmt_res = ""
        self.sd_fmt_n = 0
        self.fl = 1
        self.rec = False
        self.rec_man = False
        self.net_mode = int(_cfg("NET_MODE_DEFAULT"))   # net.h: 0 autark, 1 home
        self.net_ssid = "FAKE-Home"
        self.rec_kb = 0.0
        self.note = ""
        self.err = ""
        self.set = {"drum_u": DRUM_U, "arm": ARM_M, "npc": _cfg("LOADCELL_N_PER_COUNT"), "load_n": LOAD_N,
                    "m_wheel": 0.95, "j_wheel": None, "a0": 0.05, "b0": 1.1e-5,
                    "a1": 0.004, "b1": 2.0e-6, "plateaus": list(PLATEAUS), "tare": 81234}
        day = 86400
        now = int(time.time())
        # last-changed stamps as the firmware sends them (local time in s; 0 = unknown)
        self.chg = {"drum_u": now - 9 * day, "arm": now - 3 * day, "n_per_count": now - 3 * day,
                    "load_n": now - 2 * day, "plateaus": now - 5 * day,
                    "tare": now - 3600, "a0": now - 2 * day, "a1": now - 2 * day, "m_wheel": now - 6 * day}
        # valve servo (bleeder.h, Setup sliders): taught positions (0 = not taught)
        self.sv_zero, self.sv_press, self.sv_us = int(_cfg("BLEED_ZERO_US")), int(_cfg("BLEED_PRESS_US")), 0
        self.run = Run(self)
        self.cal = None          # calibration procedure (calib.h), None = off
        self.trace = []          # raw values at 80 SPS, last TRACE_N
        self.trace_t = time.time()

    def up_ms(self):
        return int((time.time() - self.t0) * 1000)

    def stamp(self, k):
        self.chg[k] = self.wall or int(time.time())

    def tick(self, dt):
        rate = (6.0 if self.target > 0 or getattr(self, "braking", False) else 1.5) * dt   # coasting rolls out slower
        self.kmh += max(-rate, min(rate, self.target - self.kmh))
        if self.kmh > 0.5:
            self.turned_at = time.time()
        if self.target == 0 and self.kmh < 0.3:
            self.kmh = 0.0
        if self.sd_fmt_until and time.time() > self.sd_fmt_until:
            self.sd_fmt_until, self.sd, self.sd_fmt_res = 0, 1, "ok"; self.sd_fmt_n += 1
        if self.rec:
            self.rec_kb += 2.1 * dt
        # HX711 at standstill: white noise plus a slow wobble (air, cable)
        now = time.time()
        while self.trace_t < now:
            self.trace_t += 1 / _cfg("HX711_RATE_SPS")
            wob = 25 * math.sin(2 * math.pi * 0.6 * self.trace_t)
            self.trace.append(int(81234 + wob + random.gauss(0, 12) + (300 * math.sin(self.trace_t * 9) if self.kmh > 0.5 else 0)
                                  + self.run.load_counts()))
        del self.trace[:-int(_cfg("TRACE_N"))]
        if getattr(self, "fault_until", 0) and time.time() > self.fault_until and self.kmh < STANDSTILL_KMH:
            self.fault_until, self.err = 0, ""
        self.run.tick()

    def force(self):
        v = self.kmh
        if v <= 0.1:
            return random.gauss(0, 0.01)
        f = (m_idle(v) / R_DRUM) + (crr_true(v) * LOAD_N if self.loaded else 0)
        return f + random.gauss(0, 0.03)

    def spin_json(self):
        """Wheel spin-down (fake): dv/dt = -(a + b v^2) from 40 km/h, ends below SPINDOWN_MIN_KMH."""
        t0 = getattr(self, "spin_t0", 0)
        if not t0:
            return {"spindown": False, "spindownN": 0, "nWheel": 1}
        a, b, v0, t = 0.012, 0.0009, WIZ_KMH / 3.6, time.time() - t0
        q, k = (b / a) ** 0.5, (a * b) ** 0.5
        ph = math.atan(v0 * q) - k * t
        v = math.tan(ph) / q if ph > 0 else 0.0
        on = v * 3.6 >= _cfg("SPINDOWN_MIN_KMH")
        if not on:
            self.spin_t0 = 0
        return {"spindown": on, "spindownN": int(t * 3), "nWheel": round(v / 2.105 * 60, 1)}

    def motion(self):
        """mot and trend as statejson.cpp motion()."""
        v, brk, drv = self.kmh, getattr(self, "braking", False), self.target > 0
        mot = "drive" if drv else "stop" if (brk or self.err) else "coast"
        trend = ""
        if v >= STANDSTILL_KMH:
            trend = ("brk" if brk else "down" if not drv else "eq" if abs(self.target - v) < _cfg("SETTLE_TOL_KMH")
                     else "up" if self.target > v else "down")
        return mot, trend

    def state(self, keys):
        v = self.kmh
        mot, trend = self.motion()
        f = self.force()
        nm = f * R_DRUM
        pw = f * v / 3.6
        crr = (crr_true(v) + random.gauss(0, 0.00003)) if (self.loaded and v > _cfg("V_MIN_KMH")) else None
        steady = abs(self.target - v) < _cfg("SETTLE_TOL_KMH") and v > _cfg("V_MIN_KMH")
        erpm = v / 3.6 / DRUM_U * 60 * _cfg("MOTOR_POLE_PAIRS")
        sd_pct = {1: 37, 2: 81}.get(self.sd)
        d = {k: 0 for k in keys}
        d.update({
            "link": True, "fault": 0, "faultTxt": "", "status": "", "age": 40, "fw": "6.05", "note": self.note,
            "noteBad": False, "braking": getattr(self, "braking", False) and v >= STANDSTILL_KMH, "kmh": round(v, 2), "mot": mot, "trend": trend,
            "target": self.target, "ramp": 0, "duty": round(v / 100, 3), "driving": self.target > 0, "erpm": round(erpm), "rpm": round(v / 3.6 / DRUM_U * 60, 1),
            "vin": 36.4, "imot": round(0.4 + pw / 36, 2), "iin": round(pw / 36 * 0.6, 2), "watt": round(pw * 1.6, 1),
            "tfet": 31.2, "tmot": 27.5, "tmotOpen": False, "counts": round(f / self.set["npc"] * R_DRUM / self.set["arm"]),
            "raw": 81234 + round(f / self.set["npc"]), "rawNow": True, "tare": self.set["tare"], "ripple": 0.04,
            "n": round(f, 3), "pct": round(abs(nm / self.set["arm"]) / FS_N * 100, 1), "kg": round(nm / self.set["arm"] / G, 3),
            "nm": round(nm, 4), "roll": round(f, 3) if self.loaded else None, "pw": round(pw, 2),
            "crr": crr, "corr": crr, "corrW": crr, "steady": steady, "a0": self.set["a0"], "b0": self.set["b0"],
            "a1": self.set["a1"], "b1": self.set["b1"], "mWheel": self.set["m_wheel"], "jWheel": 0.098,
            "jMeas": self.set["j_wheel"], **self.spin_json(), "tTire": 21.5, "pSrc": "ble",
            "pBatt": 88, "pAge": 2, "revSrc": "drum", **self.air_list(),
            "spin": [2, 1.04, 84] if v > 0.5 else [0, None, None],   # end-stop test (live.h SpinState)
            "lift": getattr(self, "lift", [1, 1, 20.0, 0, -1, 0, 0.0]), "vsync": getattr(self, "vsync", [0, 0]), "relayBrake": False, "wiz": 0, "wizKmh": WIZ_KMH, "taring": False, "descending": False, "uWheelMem": 2105,
            "err": self.err or ("Several AirSpy: choose one" if self.air_list()["pMulti"] else ""), "cal": True, "saturated": False, "cellOk": True, "dir": getattr(self, "dir", 1), "learning": False,
            "brk": time.time() < getattr(self, "jog_until", 0), "brkDuty": (0.042 if getattr(self, "jog_until", 0) and time.time() >= self.jog_until else 0),
            "brkAmps": 0, **self.dir_json(), "up": self.up_ms(),
            "sensors": [[1200 + int(v * 40), 12, False]] * 2, "mSrc": "hall", "mPpr": 90, "mRes": 0.1, "mMiss": 0,
            "mGl": 0, "hallF": [getattr(self, "hallF", 1 if _cfg_bool("HALL_PCNT_DEFAULT") else 0), _cfg("HALL_PCNT_FILTER_US")], "ldEmpty": 2.1, "ldWeight": 25.0, "ldArm": 0.42, "ld0": getattr(self, "ld0", _cfg("LOAD_NO_WHEEL_KG")), "nDrum": 8, "uWheel": 2105,
            "uWheelN": 10, "uWheelMin": 10, "plateaus": self.set["plateaus"], "phase": "SETTLE" if v > 0.5 and not steady else ("POINT" if steady else "IDLE"),
            "run": 0, "plateau": 0, "seq": [0, 0, len(self.set.get("plateaus", [])), 0.0], "bleed": getattr(self, "bleed", [0, None, None]), "sfault": "", "load": self.set["load_n"], "motorOpen": False,
            "drumU": self.set["drum_u"], "arm": self.set["arm"], "npc": self.set["npc"],
            "vmax": _cfg("V_MAX_KMH"), "vmin": _cfg("V_MIN_KMH"), "still": STANDSTILL_KMH, "step": _cfg("SPEED_STEP_KMH"), "fsN": FS_N, "preN": _cfg("CELL_PRELOAD_N"), "g": G, "jMin": _cfg("WHEEL_J_MIN_KGM2"), "jMax": _cfg("WHEEL_J_MAX_KGM2"),
            "bifTMin": _cfg("BIFILAR_T_MIN_S"), "bifTMax": _cfg("BIFILAR_T_MAX_S"), "uncWEst": _cfg("UNC_WHEEL_EST_REL"), "tared": True, "maxN": _cfg("MAX_FORCE_N"), "mMin": _cfg("MEAS_TORQUE_MIN_NM"), "mMax": _cfg("MEAS_TORQUE_MAX_NM"),
            "stopMin": _cfg("RUN_STOP_MIN_PCT"), "stopMax": _cfg("RUN_STOP_MAX_PCT"), "stopBar": _cfg("RUN_STOP_BAR_PCT"), "ui": UI,
            "rs": self.run.step if self.run.step else 0, "build": "FAKE build", "commit": "FAKE", "mRad": self.set["m_wheel"],
            "sto": {"sd": self.sd, "sdPct": sd_pct, "sdMB": 30436, "sdFmt": bool(self.sd_fmt_until), "sdFmtRes": "" if self.sd_fmt_until else self.sd_fmt_res, "sdFmtN": self.sd_fmt_n, "sdFs": "FAT32" if self.sd in (1, 2) else "", "flFs": "LittleFS", "fl": self.fl,
                    "flPct": 2, "flMB": 3, "flFmt": False, "rec": self.rec, "recMan": self.rec_man,
                    "recOn": "sd", "recKB": int(self.rec_kb), "recPend": 3, "recDrop": 0},
            "net": {"mode": self.net_mode, "link": "home" if self.net_mode else "ap",
                    "ip": "192.168.178.40" if self.net_mode else _cfg_text("WEBUI_AP_IP").replace(" ", "").replace(",", "."),
                    "home": True, "ssid": self.net_ssid, "fail": False,
                    "rssi": -61 if self.net_mode else 0, "host": _cfg_text("WEBUI_HOSTNAME"),
                    "up": {"on": True, **self.upload(), "last": "schwalbe-sx-r-42-406-2026-11-29-1911", "err": ""}},
            "chg": self.chg, "ota": self.ota(),
            "valve": {"usMin": _cfg("BLEED_US_MIN"), "usMax": _cfg("BLEED_US_MAX"), "usStep": _cfg("BLEED_US_STEP"),
                      "usCoarse": _cfg("BLEED_US_COARSE"), "at": self.sv_us, "bt": [0, 0, None, _cfg("BLEED_STEP_BAR"), _cfg("BLEED_KMH"), _cfg("BLEED_WIN_BAR"), None, 0, 0],
                      "bc": [_cfg("BLEED_WAIT_MIN_MS") / 1000, 0, _cfg("BLEED_WAIT_SET_MIN_MS") / 1000, _cfg("BLEED_WAIT_SET_MAX_MS") / 1000], "zero": self.sv_zero, "press": self.sv_press, "sh": 0,
                      "pa": [getattr(self, "bl_off", None), getattr(self, "bl_lead", _cfg("BLEED_LEAD_MS")), _cfg("BLEED_LEAD_MAX_MS"), _cfg("BLEED_PASS_HALF_DEG"), None, None, None],
                      "bs": [None, 0, None, 0]},
            "calV": 1, "calWhy": f"{self.set['npc'] * 1e6:.3f} \u00b5N/count \u00b7 direct (FAKE)",
        })
        c = self.cal_json()
        if c:
            d["calib"] = c
            if self.cal.get("drum"):
                d["raw"] = round(self.cal_counts(self.cal_hang()))   # the live beam follows the fake weight
        return d

    # ---- calibration procedure as calib.cpp: direct at the cell (F = m g) or at the drum edge
    # (C0d<string mm>, F = m g (R + d/2) / arm)
    def cal_force(self, kg):
        k = self.cal
        return kg * G * k["lever"] / k["arm"] if k and k.get("drum") else kg * G

    def cal_counts(self, kg):
        """Fake cell: slight nonlinearity (-0.02 % of load per kg) plus noise. At the drum the
        arm's preload sits on the cell, bearing friction holds back a random 0.002-0.012 Nm
        (FAKE shunt), and above 120 % FS absolute the arm rests on the end stop (FAKE)."""
        k = 0.00002690
        f = self.cal_force(kg)
        if self.cal.get("drum"):
            pre = _cfg("CELL_PRELOAD_N")
            t = max(0.0, f * self.cal["arm"] - (random.uniform(0.002, 0.012) if kg > 0 else 0))
            f = min(t / self.cal["arm"], 1.2 * FS_N - pre)
            return 81234 + f / k * (1 - 0.0002 * kg) + random.gauss(0, 30)
        return 81234 + f / k * (1 - 0.0002 * kg) * (1 + random.gauss(0, 0.0001)) + random.gauss(0, 1.5)

    def cal_hang(self):
        """FAKE: what hangs at the drum edge, cycling every 10 s (zero, 200 g, 500 g, 1000 g, 350 g = between)."""
        return [0.0, 0.2, 0.5, 1.0, 0.35][int(time.time() / 10) % 5]

    def cal_json(self):
        k = self.cal
        if not k:
            return None
        if k["st"] == 1 and time.time() - k["t0"] >= 5 / self.fast:
            k["pts"].append([k["reading"], round(self.cal_counts(k["reading"]), 1), 12.0, None, None, 400])
            k["st"], k["reading"] = 2, None
        drum = k.get("drum", False)
        kf = self.cal_force(1.0)
        fmax = FS_N * _cfg("RUN_STOP_MAX_PCT") / 100 - _cfg("CELL_PRELOAD_N") if drum else FS_N
        d = {"st": k["st"], "ms": int((time.time() - k["t0"]) * 1000 * self.fast) if k["st"] == 1 else 0, "avgMs": _cfg("CAL_AVG_MS"),
             "pts": k["pts"], "reading": k["reading"], "drum": 1 if drum else 0, "kF": kf, "pre": _cfg("CELL_PRELOAD_N") if drum else 0,
             "maxKg": fmax / kf, "lever": k.get("lever"), "str": k.get("str"), "g": G, "fs": FS_N,
             "masses": [int(m) for m in _cfg_list("CAL_DRUM_MASSES_G" if drum else "CAL_MASSES_G")]}
        if k["st"] == 3:
            d.update(k["res"])
        return d

    def cal_eval(self):
        k = self.cal; P = k["pts"]; n = len(P)
        xs = [self.cal_force(p[0]) for p in P]; ys = [p[1] for p in P]
        sx, sy = sum(xs), sum(ys); sxx = sum(x * x for x in xs); sxy = sum(x * y for x, y in zip(xs, ys))
        b = (n * sxy - sx * sy) / (n * sxx - sx * sx); a = (sy - b * sx) / n
        fs = abs(b) * FS_N; lin = linl = 0
        for p, x in zip(P, xs):
            r = p[1] - (a + b * x)
            p[3] = round(r / fs * 100, 3)
            p[4] = round(r / (abs(b) * x) * 100, 3) if p[0] > 0 else None
            if p[0] > 0:
                lin, linl = max(lin, abs(p[3])), max(linl, abs(p[4]))
        zs = [p[1] for p in P if p[0] == 0]
        k["res"] = {"npc": 1 / abs(b), "old": self.set["npc"], "a": a, "b": b, "lin": lin, "linLoad": linl, "hyst": None,
                    "zero": round((zs[-1] - zs[0]) / fs * 100, 3) if len(zs) > 1 else None}
        k["st"] = 3

    def cal_cmd(self, t):
        k = self.cal
        if t == "x":
            self.cal = None
        elif t[:1] == "0":
            self.cal = {"st": 1, "pts": [], "reading": 0.0, "t0": time.time()}
            if t[1:2] == "d":   # C0d<string mm>: at the drum edge
                d = float(t[2:] or 0) / 1000
                if not 0 < d <= _cfg("CAL_STRING_D_MAX_M"):
                    self.cal = None
                    return 409, "string diameter implausible"
                self.cal.update(drum=True, str=d, arm=self.set["arm"], lever=DRUM_U / (2 * math.pi) + d / 2)
        elif k and t[:1] in "mz" and k["st"] in (2, 3):
            for p in k["pts"]:
                p[3] = p[4] = None
            k.update(st=1, reading=0.0 if t == "z" else float(t[1:]), t0=time.time())
        elif k and t == "e" and k["st"] in (2, 3):
            self.cal_eval()
        elif k and t == "a" and k["st"] == 3:
            self.set["npc"] = k["res"]["npc"]; self.stamp("n_per_count"); self.cal = None
        return 200, "ok"

    def dir_json(self):
        """Direction detection as speedctl: 3 s slow start, then positive (fake)."""
        u = getattr(self, "dir_until", 0)
        if u and time.time() >= u and getattr(self, "dir_res", -2) == -2:
            self.dir_res = 1
        run = bool(u) and time.time() < u
        return {"dirDet": run, "dirRes": getattr(self, "dir_res", -2), "dirDN": 2.4 if not run and u else (0.8 * (3 - (u - time.time())) if run else 0)}

    def air_list(self):
        """Sensors in range as tirepressure::listJson; with two and no choice pMulti (2026-11-29)."""
        pick, two = getattr(self, "p_pick", ""), getattr(self, "p_two", False)
        # connected: the chosen one, in automatic mode the first one; released ("-"): none
        con = "" if pick == "-" else (pick or getattr(self, "p_con", "AIRSPY-14203"))
        names = ["AIRSPY-14203"] + (["AIRSPY-20871"] if two else [])
        # [name, dBm, age s, connected, bar, battery %]: live for the connected one, else from the last scan
        probed = getattr(self, "p_probed", False)
        lst = [[n, -58 if n.endswith("203") else -71, 1, 1 if n == con else 0,
                (self.tire_bar if n.endswith("203") else 6.1) if n == con or probed else None,
                (88 if n.endswith("203") else 21) if n == con or probed else None] for n in names]
        for x in lst:
            AIRBOOK.seen(x[0], x[5], x[4])
        t0 = getattr(self, "p_scan_t", 0)   # scan (Qs): 5 s listening, then 4 s per sensor not connected
        el = time.time() - t0 if t0 else None
        n_pr = len([n for n in names if n != con])
        scan = None
        if el is not None and el < _cfg("AIRSPY_PROBE_LISTEN_MS") / 1000 + n_pr * _cfg("AIRSPY_PROBE_MS") / 1000:
            scan = [0 if el < _cfg("AIRSPY_PROBE_LISTEN_MS") / 1000 else 1 + int((el - _cfg("AIRSPY_PROBE_LISTEN_MS") / 1000) // (_cfg("AIRSPY_PROBE_MS") / 1000)), n_pr]
        elif el is not None:
            self.p_scan_t, self.p_probed, self.p_two = 0, True, True
        return {"pList": lst, "pPick": pick, "pMulti": two and not pick and not con, "pScan": scan, "pBook": AIRBOOK.ver,
                "pName": con, "pConn": bool(con), "pFresh": bool(con), "bar": (self.tire_bar if con.endswith("203") else 6.1) if con else None}

    OTA_SEND_S, OTA_SILENT_S, OTA_BOOT_S = 10, 6, 4   # fake: transfer, restart without an answer, unconfirmed

    def upload(self):
        """Simulated upload to vmrr.de ("!p"): 20 s, two runs pending."""
        t = time.time() - getattr(self, "up_at", 0)
        return {"pend": 2, "busy": True, "all": False, "p": int(100 * t / 20)} if t < 20 else {"pend": 0, "busy": False, "all": True, "p": 0}

    def ota(self):
        """ "ota" of /api/state (ota::json); "silent" while the stand restarts."""
        t = time.time() - getattr(self, "ota_t0", 0)
        boot = t - self.OTA_SEND_S - _cfg("OTA_RESTART_MS") / 1000
        if t < self.OTA_SEND_S or boot < 0:
            return {"p": min(100, int(100 * t / self.OTA_SEND_S)), "boot": False}
        if boot < self.OTA_SILENT_S:
            return "silent"
        return {"p": 0, "boot": True} if boot < self.OTA_SILENT_S + self.OTA_BOOT_S else None

    def cmd(self, c):
        self.note = ""
        if c == "!p":
            self.up_at = time.time()
            return 200, "ok"
        if c == "!u":
            self.ota_t0 = time.time()
            return 200, "ok"
        arg = None
        m = re.match(r"^([A-Za-z]+?)(-?[0-9.,]+)?$", c)
        if c.startswith("R"):
            return self.run.cmd(c)
        if c.startswith("C") and len(c) > 1:
            return self.cal_cmd(c[1:])
        if c in ("N0", "N1"):   # network mode (net.h)
            self.net_mode = int(c[1])
            return 200, "ok"
        if c == "Nu":
            return 200, "ok"
        if c.startswith("An"):   # load without wheel, measured (settings.h loadNoWheelKg); An0 clears
            try: v = float(c[2:].replace(",", "."))
            except ValueError: return 400, "bad"
            self.ld0 = v if v > 0 else _cfg("LOAD_NO_WHEEL_KG")
            return 200, "ok"
        if c.startswith("Va"):
            self.bl_off = float(c[2:]) % 360 if len(c) > 2 else None; return 200, "ok"
        if c.startswith("Vl"):
            self.bl_lead = float(c[2:]); return 200, "ok"
        if c.startswith("Vb") or c.startswith("Vw") or c in ("Vx", "Vo"):   # bleed test (bleedtest.h), Manual Bleed: accepted, not simulated
            return 200, "ok"
        if c in ("gf1", "gf0"):   # Hall glitch filter (console.cpp)
            self.hallF = int(c[2]); return 200, "ok"
        if c.startswith("H"):   # wheel lift (console.cpp): Hs<on>,<travel> Setup, H+/H-/H0
            self.lift = getattr(self, "lift", [1, 1, 20.0, 0, -1, 0, 0.0])
            m2 = re.match(r"^Hs([01]),([0-9.]+)$", c)
            if m2:
                self.lift[0], self.lift[2] = int(m2.group(1)), float(m2.group(2))
                return 200, "ok"
            return 200, "ok"
        if c.startswith("V"):   # valve servo (calc/bleed.h bleedServoParse): V<us> move, Vz/Vp<us> store
            m2 = re.match(r"^V([zp]?)([0-9]+)$", c)
            us = int(m2.group(2)) if m2 else -1
            if not m2 or (us and not _cfg("BLEED_US_MIN") <= us <= _cfg("BLEED_US_MAX")):
                return 400, "Servo pulse out of range"
            if m2.group(1) == "z":
                self.sv_zero = us; self.stamp("bl_zero")
            elif m2.group(1) == "p":
                self.sv_press = us; self.stamp("bl_press")
            if us:
                self.sv_us = us
            return 200, "ok"
        if c.startswith("Q"):   # AirSpy choice (tirepressure.h); "Q" alone = automatic, Qx release, Qs scan, Qd<name> delete
            if c == "Qs":
                self.p_scan_t = time.time()
                return 200, "ok"
            if c.startswith("Qd"):
                return (200, "ok") if AIRBOOK.forget(c[2:]) else (409, "Not in the list")
            self.p_pick = "-" if c == "Qx" else c[1:]
            if self.p_pick not in ("", "-"):
                self.p_con = self.p_pick
            return 200, "ok"
        if m and m.group(2):
            arg = float(m.group(2).replace(",", "."))
        k = c[:1]
        if c == "ed":
            self.dir_until, self.dir_res = time.time() + 3, -2
        elif k == "e" and arg in (1.0, -1.0):
            self.dir = int(arg)
        elif k == "x":
            self.jog_until, self.note = time.time() + 3, "Slow test, keep clear"
        elif k == "v" and arg is not None:
            self.target = max(0.0, min(_cfg("V_MAX_KMH"), arg))
            self.braking = False
        elif k == "k":   # video sync mark (videosync.h)
            self.vsync = [self.vsync[0] + 1, self.up_ms()] if hasattr(self, "vsync") else [1, self.up_ms()]
        elif k == "s":
            self.target, self.note, self.braking = 0.0, "STOP", True
            self.run.stop_step("STOP pressed")
        elif c == "!a":   # a second AirSpy in range (fake only), again: back to one
            self.p_two = not getattr(self, "p_two", False)
        elif c == "!w":   # jump straight into the warm-up of a run (fake only, UI tests)
            self.run.reset(); self.run.id = "fake-warmup"; self.run.warm = []; self.run.go(ST.WARMUP)
        elif c == "!d":   # wheel spin-down from 40 km/h (fake only)
            self.spin_t0 = time.time()
            self.run.reset(); self.run.id = "fake-spindown"; self.run.go(ST.BASE); self.run.sub = 3
        elif c == "!s":   # load arm on its stop (fake only), again: freed
            self.arm_stop = not getattr(self, "arm_stop", False)
        elif c == "!t":   # drum and wheel turned by hand (fake only)
            self.turned_at = time.time()
        elif c == "!f":   # simulated FAULT (fake only)
            self.target, self.err, self.braking = 0.0, "FAULT: tire pressure drop", True
            self.fault_until = time.time() + 6
            self.run.stop_step("FAULT: tire pressure drop")
        elif k == "c":
            self.target, self.braking = 0.0, False
        elif k == "t":
            self.stamp("tare")
        elif k == "F":
            which = c[1:2]
            if which == "s" and self.sd in (1, 2, 3):   # firmware: SD also when readable
                self.sd_fmt_until = time.time() + 4
            elif which == "f":
                self.note = "Flash is readable"
        elif c == "L1":
            if self.sd != 1:
                self.note = "No SD"
                return 409, "No SD"
            self.rec, self.rec_man, self.rec_kb = True, True, 0
        elif c == "L0":
            self.rec = False
        elif k == "h" and arg is not None:
            p = self.set["plateaus"]
            if arg < 0 and -arg in p:
                p.remove(-arg)
            elif arg > 0 and arg not in p:
                p.append(arg)
                p.sort()
            self.stamp("plateaus")
        else:
            key = {"d": ("drum_u", "drum_u"), "a": ("arm", "arm"),
                   "l": ("load_n", "load_n"), "y": ("m_wheel", "m_wheel"),
                   "Y": ("j_wheel", "j_wheel")}.get(k)
            if key and arg is not None:
                self.set[key[0]] = arg
                self.stamp(key[1])
            elif k == "z":
                self.chg = {}
        return 200, "ok"


# ------------------------------------------------------------------- guided run
TITLES = {1: "Create run", 2: "Visual check, E-stop", 3: "System check", 4: "Zero, wheel lifted",
          5: "Load cell end stop", 6: "Idle + wheel spin-down", 7: "Wheel model", 8: "Wheel down, load",
          9: "Warm-up", 10: "Reference + plateaus", 11: "Reference after", 12: "Stop", 13: "Zero, post-run",
          14: "Protocol", 99: "Aborted"}


class Run:
    def __init__(self, stand):
        self.s = stand
        self.reset()

    def reset(self):
        self.step, self.sub, self.t_sub = ST.OFF, 0, time.time()
        self.id = ""
        self.meta = {"q": -1, "u": -1, "k": None, "t": "", "w": "", "h": "", "n": "", "r": "", "s": "", "b": None, "c": None, "l": None, "lc": None, "p": 0,
                     "tn": "", "mw": None, "me": 0, "jw": None}
        self.checks, self.pre, self.post, self.warm = [], [], [], []
        self.anchor_pre, self.pts, self.anchor, self.stat, self.warns = [], [], [], [], []
        self.mid, self.seq_done = [], 0
        self.stopped = ""
        self.tare_sigma = self.tare_chk = self.zero_end = None
        self.stop_live = self.stop_peak = None
        self.stop_zero = None
        self.a0 = self.b0 = None
        self.anchor_dn = None
        self.k = 0
        self.prog = None
        self.prog_txt = ""
        # automatic pressure series (run.cpp S_BLEED): entries, nominal pressure, pressures done
        self.ser = {"z": int(_cfg_bool("RUN_SERIES_DEFAULT")), "a": None, "f": _cfg("RUN_SERIES_END_BAR"), "g": _cfg("BLEED_STEP_BAR"), "j": _cfg("BLEED_WIN_BAR")}
        self.ser_k, self.nom, self.bl_try, self.bl_turns = 0, None, 0, 0
        self.s.tire_bar = 5.0

    def ser_auto(self):
        return self.ser["z"] and self.ser["f"] is not None

    def ser_next(self):   # calc/bleed.h bleedNext
        n = self.nom - self.ser["g"]
        return self.ser["f"] if n <= self.ser["f"] + 2 * self.ser["j"] else n

    def el(self):
        return (time.time() - self.t_sub) * self.s.fast

    def live_crr(self):
        """Crr of the warming tire at this moment of the warm-up (same curve as the minute points)."""
        return crr_true(anchor_kmh(self.s.set["plateaus"])) * (1 + 0.06 * math.exp(-getattr(self, "sub_ms", 0) / 60000 / 8))

    def go(self, step, sub=0):
        self.step, self.sub, self.t_sub, self.k = step, sub, time.time(), 0
        self.prog = None

    def next_sub(self):
        self.sub += 1
        self.t_sub, self.k = time.time(), 0
        self.prog = None

    def point(self, v, k, anchor=False):
        m = (m_idle(v) + crr_true(v) * LOAD_N * R_DRUM) * (1 + random.gauss(0, 0.002))
        cr = (m - m_idle(v)) / R_DRUM / LOAD_N
        return [v, k + 1, round(m, 4), round(abs(random.gauss(0.004, 0.001)), 4), round(cr * 1.01, 5), round(cr, 5),
                True, round(random.gauss(0, 0.002), 4), round(random.gauss(0, 0.001), 4)]

    # automatic progress, called every tick
    def tick(self):
        st, sub, e = self.step, self.sub, self.el()
        S = self.s
        if self.stopped:
            S.target, S.loaded = 0, S.loaded
            return
        if False:
            pass
        elif st == ST.TARE and sub == 2:
            # hand turn: 0..90 degrees in 3 s, then still after 4.5 s -> Measure button
            self.turn_deg = min(97.0, e * 25)
            self.turn_ready = e > 4.5
            self.prog = min(1, self.turn_deg / _cfg("RUN_TURN_DEG"))
            self.prog_txt = (f"{self.turn_deg:.0f} degrees, still" if self.turn_ready else
                             f"{self.turn_deg:.0f} degrees, still moving" if self.turn_deg >= _cfg("RUN_TURN_DEG") else
                             f"{self.turn_deg:.0f} of {_cfg('RUN_TURN_DEG'):.0f} degrees turned")
        elif st == ST.TARE and sub in (ST.META, 3):
            self.prog, self.prog_txt = min(1, e / 4), "Taring" if sub == 1 else "Rotor turned, reading"
            if e >= 4:
                if sub == 1:
                    self.tare_sigma = 0.012
                    S.stamp("tare")
                    self.go(ST.BASE)   # no quarter-turn check since 2026-11-28 (run.cpp)
                else:
                    self.tare_chk = round(random.gauss(0.04, 0.03), 3)
                    S.stamp("tare")
                self.next_sub()
        elif st == ST.CTRL and sub == 0:
            # the press rises to about 125 % FS, then back
            x = (e % 6) / 6
            self.stop_live = 125 * math.sin(math.pi * x) if e < 6 else 0
            self.stop_peak = max(self.stop_peak or 0, self.stop_live)
        elif st == ST.CTRL and sub == 4:
            self.prog, self.prog_txt = min(1, e / 4), "Reading zero point"
            if e >= 4:
                self.stop_zero = round(random.gauss(0.02, 0.02), 3)
                self.sub = 5
                self.t_sub, self.prog = time.time(), None
        elif st == ST.BASE and sub == 2:
            # as the firmware wizard: spin-up with the wheel resting, lift, then idle pre-run
            plat = S.set["plateaus"]
            if e < 5:
                self.wiz = 1
                S.target, S.loaded = WIZ_KMH, True
                self.prog, self.prog_txt = None, f"Drum running up to {WIZ_KMH:.0f} km/h with wheel"
                return
            if e < 8:
                self.wiz = 2
                S.loaded = False
                self.prog, self.prog_txt = None, f"Lift wheel now ({WIZ_KMH:.0f} km/h)"
                return
            self.wiz = 3
            e -= 8
            i = int(e // 4)
            if i < len(plat):
                S.target = plat[i]
                self.prog, self.prog_txt = i / len(plat), f"Idle at {plat[i]:.1f} km/h"
                if e % 4 > 3 and len(self.pre) == i:
                    v = plat[i]
                    self.pre.append([v, i + 1, round(m_idle(v), 4), 0.003, True, round(random.gauss(0, 0.002), 4), 0.0])
            else:
                S.target = 0
                self.a0, self.b0 = 0.0512, 1.08e-5
                S.set["a0"], S.set["b0"] = self.a0, self.b0
                S.stamp("a0")
                self.next_sub()
        elif st == ST.BASE and sub == 3:
            self.prog = None
            if S.kmh < STANDSTILL_KMH and e > 3:   # drum still and the wheel coasted out
                self.next_sub()
        elif st == ST.WARMUP:
            warm_ms = _cfg("WARMUP_MS")
            S.target = anchor_kmh(S.set["plateaus"])
            S.loaded = True
            # fast: one warm-up minute per 6 s of real time
            self.sub_ms = min(warm_ms, e * 1000 * 10)
            minute = int(self.sub_ms / 60000)
            while len(self.warm) < minute:
                n = len(self.warm) + 1
                c = crr_true(anchor_kmh(S.set["plateaus"])) * (1 + 0.06 * math.exp(-n / 8)) * random.uniform(0.995, 1.005)
                self.warm.append([n, round(c * LOAD_N * 8, 1), round(c, 5), 5.0, round(c * LOAD_N * R_DRUM, 4), round(13.0 + 0.5 * (1 - math.exp(-n / 4)), 1)])   # min, W, Crr, bar, M, tire degC
            nst = int(_cfg("WARMUP_STABLE_MIN"))
            if self.sub_ms >= warm_ms or (minute >= _cfg("WARMUP_MIN_MS") / 60000 and len(self.warm) >= nst
                                          and max(w[1] for w in self.warm[-nst:]) - min(w[1] for w in self.warm[-nst:]) < _cfg("WARMUP_STABLE_NM") * 8):
                self.go(ST.PLATEAUS)
        elif st == ST.PLATEAUS:
            S.loaded = True
            # as run.cpp buildSeq (2026-11-28): reference, plateaus with the reference between two
            # of them, not next to the plateau at the reference speed; role -1 = reference
            plat, ref = S.set["plateaus"], anchor_kmh(S.set["plateaus"])
            seq = [(ref, -1)]
            for j, v in enumerate(plat):
                seq.append((v, j))
                if j + 1 < len(plat) and abs(v - ref) > _cfg("RUN_REF_MATCH_KMH") and abs(plat[j + 1] - ref) > _cfg("RUN_REF_MATCH_KMH"):
                    seq.append((ref, -1))
            i = int(e // 3)
            if i < len(seq):
                v, role = seq[i]
                S.target = v
                self.prog = i / len(seq)
                self.prog_txt = f"{'Reference' if role < 0 else 'Plateau'} · step {i + 1} of {len(seq)} · {v:.1f} km/h"
                # thermal drift: the tire warms, the reference falls by about 1.5 % over the drive
                if e % 3 > 2.5 and self.seq_done == i:
                    self.seq_done += 1
                    q = self.point(v, 0 if role < 0 else role)
                    q[2] = round(q[2] * (1 - 0.015 * i / len(seq)), 4)
                    (self.anchor_pre if i == 0 else self.mid if role < 0 else self.pts).append(q)
            else:
                self.go(ST.ANCHOR)
        elif st == ST.ANCHOR:
            S.target = anchor_kmh(S.set["plateaus"])
            self.prog, self.prog_txt = min(1, e / 4), "Reference after"
            if e >= 4 and not self.anchor:
                self.anchor.append(self.point(anchor_kmh(S.set["plateaus"]), 0))
                self.anchor_dn = round(self.anchor[0][2] / R_DRUM - self.anchor_pre[0][2] / R_DRUM, 3)
                if self.ser_auto() and self.nom > self.ser["f"] + self.ser["j"]:
                    self.bl_try = self.bl_turns = 0
                    self.go(ST.BLEED)
                else:
                    self.go(ST.STOP)
        elif st == ST.BLEED:   # doses 1, 4, then most of the rest; the wait is shortened
            S.target, tgt = _cfg("BLEED_KMH"), self.ser_next()
            self.prog, self.prog_txt = None, f"Slowing down to {S.target:.0f} km/h"
            if sub == 0 and abs(S.kmh - S.target) < _cfg("SPEED_TOLERANCE_KMH"):
                self.next_sub()
            elif sub == 1:
                self.prog, self.prog_txt = min(1, e / 4), "Waiting for the AirSpy"
                if e >= 4:
                    if S.tire_bar <= tgt + self.ser["j"]:
                        self.nom, self.ser_k = tgt, self.ser_k + 1
                        self.warm, self.anchor_pre, self.pts, self.mid, self.anchor, self.seq_done = [], [], [], [], [], 0
                        self.go(ST.WARMUP)
                    else:
                        self.bl_turns = min(int(_cfg("BLEED_TURNS_MAX")), max(1, int(self.bl_turns * _cfg("BLEED_RAMP"))))
                        self.next_sub()
            elif sub == 2:
                self.prog, self.prog_txt = min(1, e / 2), f"Letting air out: {self.bl_turns} wheel turns"
                if e >= 2:
                    S.tire_bar -= min(0.03 * self.bl_turns, S.tire_bar - tgt)
                    self.bl_try += 1
                    self.go(ST.BLEED, 1)
        elif st == ST.STOP:
            S.target = 0
            self.prog, self.prog_txt = 1 - S.kmh / 30, "Braking"
            if S.kmh < STANDSTILL_KMH:
                S.loaded = False
                self.go(ST.POST)
        elif st == ST.POST and sub == 1:
            self.prog, self.prog_txt = min(1, e / 4), "Zero after run"
            if e >= 4:
                self.zero_end = round(random.gauss(0.05, 0.03), 3)
                self.next_sub()
        elif st == ST.POST and sub == 2:
            plat = S.set["plateaus"]
            i = int(e // 3)
            if i < len(plat):
                S.target = plat[i]
                self.prog, self.prog_txt = i / len(plat), f"Idle after at {plat[i]:.1f} km/h"
                if e % 3 > 2 and len(self.post) == i:
                    self.post.append([plat[i], round(m_idle(plat[i]) * 1.01, 4), round(random.gauss(0.01, 0.01), 3)])
            else:
                S.target = 0
                self.next_sub()
        elif st == ST.POST and sub == 3:
            S.target = 0
            self.prog = None
            if S.kmh < STANDSTILL_KMH:   # as run.cpp: the report follows by itself once the drum stands
                self.finish()
                self.go(ST.REPORT)

    def make_checks(self):
        S = self.s
        sd = S.sd
        # as run.cpp runChecks (2026-11-29): vital only, live; Hall and AirSpy need a report
        # within 60 s (S.turned_at: drum or wheel turned; "!t" through /api/cmd = by hand)
        age = time.time() - S.turned_at
        hard = [
            ["Controller", 1, "36.4 V · no fault"],
            ["Motor at controller", 1, "Connected"],
            ["Load cell", 1, "responding · 0.3 % of full scale"],
            ["Calibration", 1, f"{S.set['npc'] * 1e6:.3f} µN/count · 2026-11-28 10:42, direct"],
        ]
        self.checks = [c + [0] for c in hard] + [c + [1] for c in [   # 4th: may be acknowledged
            ["Drum Hall", 1, f"pulse {age:.0f} s ago"] if age < CHECK_ALIVE_S else ["Drum Hall", -1, f"no pulse for over {CHECK_ALIVE_S:.0f} s: turn the drum briefly"],
            ["Wheel Hall", 1, f"pulse {age:.0f} s ago"] if age < CHECK_ALIVE_S else ["Wheel Hall", -1, f"no pulse for over {CHECK_ALIVE_S:.0f} s: turn the wheel briefly"],
            ["AirSpy", 1, "AirSpy 4C1A · 5.00 bar · 21.5 °C · battery 88 %"] if age < CHECK_ALIVE_S
            else ["AirSpy", 0, f"5.00 bar · {age:.0f} s old"] if age < CHECK_AIRSPY_S
            else ["AirSpy", -1, "no current value: turn the wheel, wait for fresh values"],
        ]]
        if sd != 1:
            self.checks.append(["Storage", 0, f"SD {['absent', 'ready', 'read-only', 'unreadable'][sd]}: report to flash, no raw data", 0])

    def finish(self):
        self.stat = []
        for p in self.pts:
            self.stat.append([p[0], 3, 3, p[2], p[3], p[4], p[5], 0.00008, 8, round(p[5] * random.uniform(1.0, 1.015), 5)])
        if self.anchor_dn is not None and abs(self.anchor_dn) > _cfg("RUN_ANCHOR_WARN_N"):
            self.warns.append(f"W04 Reference drift {self.anchor_dn:+.3f} N")
        if self.s.rec:
            self.s.rec = False

    def cmd(self, c):
        S = self.s
        st, sub = self.step, self.sub
        if c == "R":
            if st == ST.OFF:
                self.reset()
                self.id = time.strftime("%Y-%m-%d-%H%M%S")
                self.go(ST.META)
            return 200, "ok"
        if c == "Rw":   # Wake the AirSpy (run.cpp startAirTurn): accepted, not simulated
            return 200, "ok"
        if c.startswith("Rm"):
            k, _, v = c[2:].partition("=")
            if k in self.ser:   # pressure series, as run.cpp setMeta
                try:
                    self.ser[k] = float(v.replace(",", "."))
                except ValueError:
                    self.ser[k] = None
                return 200, "ok"
            if k in ("b", "c", "l", "lc", "p", "k", "u"):   # numbers in the firmware JSON (run.cpp json())
                try:
                    v = float(v.replace(",", "."))
                    v = int(v) if k in ("p", "u") else v
                except ValueError:
                    v = 0 if k == "p" else (-1 if k == "u" else None)
            if k in ("o", "m", "i"):   # step 1 (2026-12-15): tire note, wheel mass kg, J from the pendulum
                try:
                    f = float(v.replace(",", "."))
                except ValueError:
                    f = None
                if k == "o":
                    self.meta["tn"] = v
                elif k == "m" and f is not None and _cfg("WHEEL_MASS_MIN_KG") <= f <= _cfg("WHEEL_MASS_MAX_KG"):
                    self.meta.update({"mw": f, "me": 1})
                elif k == "i":
                    self.meta["jw"] = f if f is not None and _cfg("WHEEL_J_MIN_KGM2") < f < _cfg("WHEEL_J_MAX_KGM2") else None
                return 200, "ok"
            if k == "q":
                if v == "-2":   # unknown wheel (run.cpp, profiles::UNKNOWN): ETRTO came with "r"
                    self.meta.update({"q": -2, "t": _cfg_text("UNKNOWN_TIRE"), "s": "", "w": "", "h": "", "mw": _cfg("UNKNOWN_WHEEL_KG"), "me": 0, "jw": None})
                    return 200, "ok"
                try:
                    i = int(v); p = PROFILES.d["prof"][i]
                    self.meta.update({"q": i, "t": p["t"], "s": p["s"], "w": p["r"], "h": p["h"], "mw": p.get("m"), "me": 0, "jw": None, "tn": ""})
                except (ValueError, IndexError):
                    self.meta["q"] = -1
                return 200, "ok"
            self.meta[k] = v
            return 200, "ok"
        if c == "Rx":
            if st not in (ST.OFF, ST.REPORT, ST.ABORT):
                S.target = 0
                self.warns.append(f"W06 Run aborted in step {st}: cancelled")
                self.finish()
                self.go(ST.OFF)   # as run.cpp abortRun since 2026-11-29: no "Aborted" page
                self.stopped = ""
            return 200, "ok"
        if c == "Rb":   # as run.cpp canBack/onBack
            if self.stopped:
                if not (S.kmh < STANDSTILL_KMH and not S.err and ST.CHECKS <= st <= ST.PLATEAUS):   # nothing measured is thrown away
                    return 200, "ok"
                self.stopped = ""
                if st >= ST.WARMUP:
                    self.go(ST.READY)
                    return 200, "ok"
            if st == ST.CHECKS:
                self.go(ST.META)
            elif st == ST.TARE:
                self.make_checks()
                self.go(ST.CHECKS, 1)
            elif st == ST.BASE:
                self.go(ST.BASE, 0) if sub == 1 else self.go(ST.TARE)
            elif st in (ST.WHEEL, ST.READY):
                self.go(ST.BASE)
            return 200, "ok"
        if c == "Rn":
            if self.stopped:
                if S.kmh > 0 or S.err:
                    return 200, "ok"
                self.stopped = ""
                if st == ST.BASE:
                    self.pre = []
                    self.go(ST.BASE, 1)
                elif st == ST.WARMUP:
                    self.warm = []
                    self.go(ST.WARMUP)
                elif st == ST.PLATEAUS:
                    self.anchor_pre, self.pts, self.mid, self.seq_done = [], [], [], 0
                    self.go(ST.PLATEAUS)
                elif st == ST.ANCHOR:
                    self.anchor = []
                    self.go(ST.ANCHOR)
                elif st == ST.POST:
                    self.post = []
                    self.go(ST.POST)
                else:
                    self.go(st, sub)
                return 200, "ok"
            if st == ST.CHECKS:
                self.make_checks()
            elif st == ST.TARE:
                self.go(ST.TARE)
            elif st == ST.CTRL and sub == 0:
                self.go(ST.CTRL, 0)
                self.stop_peak = None
            elif st == ST.CTRL and sub == 5:
                self.go(ST.TARE)
            return 200, "ok"
        if c == "Rs":
            if st == ST.CHECKS and sub == 1:   # as run.cpp onAlt S_CHECKS
                self.make_checks()
                if any(x[1] < 0 and not x[3] for x in self.checks):
                    S.note = "Red: fix it first"
                elif any(x[1] < 0 for x in self.checks):
                    self.warns.append("W24 System check acknowledged with red: " + ", ".join(x[0] for x in self.checks if x[1] < 0))
                    self.go(ST.TARE)
                else:
                    self.go(ST.TARE)
            elif st == ST.CTRL and sub == 0:
                self.warns.append("W17 End-stop check skipped")
                self.go(ST.BASE)
            elif st == ST.BASE and sub == 0:
                self.go(ST.READY)
            elif st == ST.WHEEL:
                self.go(ST.READY)
            elif st == ST.POST and sub == 0:
                self.finish()
                self.go(ST.REPORT)
            elif st == ST.BLEED:
                self.warns.append("W28 Automatic pressure change given up: stopped by the operator")
                self.ser["f"] = None
                self.go(ST.STOP)
            elif st == ST.WARMUP:
                self.sub_ms = 60000
                self.go(ST.PLATEAUS)
            return 200, "ok"
        if c != "Rk" or self.stopped:
            return 200, "ok"
        # Rk: the main button
        if st == ST.META:
            q = self.meta.get("q", -1)
            if q == -2:   # as run.cpp wheelMissing(): an unknown wheel needs a readable ETRTO
                if not re.match(r"^[0-9]+-[0-9]+$", self.meta.get("r") or ""):
                    return 200, "ok"
            elif q is None or q < 0 or PROFILES.miss(PROFILES.d["prof"][q]):
                return 200, "ok"
            load = S.set.get("load_n") or 0   # as run.cpp: g_r.loadN (profile or lever), not meta "l" (hanging scale)
            if load <= 0 or self.meta.get("b") is None:   # as run.cpp: load and pressure needed
                S.note = "Wheel load missing" if load <= 0 else "Tire pressure missing"
                return 200, "ok"
            # as run.cpp: an automatic series counts from the start pressure (the let-down to it is not simulated)
            self.nom = self.ser["a"] if self.ser_auto() and self.ser["a"] is not None else self.meta["b"]
            self.make_checks()
            self.go(ST.CHECKS, 1)   # visual check dropped 2026-11-29 (run.cpp)
            if S.sd == 1:
                S.rec, S.rec_man, S.rec_kb = True, False, 0
        elif st == ST.VISUAL:
            self.make_checks()
            self.go(ST.CHECKS, 1)
        elif st == ST.CHECKS and sub == 1:
            self.make_checks()
            if any(c[1] < 0 for c in self.checks):
                return 200, "ok"
            self.go(ST.TARE)
        elif st == ST.TARE and sub == 0:
            self.next_sub()
        elif st == ST.TARE and sub == 4:
            self.go(ST.BASE)   # end-stop step dropped 2026-11-28 (run.cpp)
        elif st == ST.CTRL and sub == 0:
            self.go(ST.CTRL, 4)
        elif st == ST.CTRL and sub == 5:
            self.go(ST.BASE)
        elif st == ST.BASE and sub == 0:
            self.next_sub()
        elif st == ST.BASE and sub == 1:
            self.pre = []
            self.next_sub()
        elif st == ST.BASE and sub == 4:
            self.go(ST.READY)      # wheel-model page only without a model (2026-11-29)
        elif st == ST.WHEEL:
            self.go(ST.READY)
        elif st == ST.READY:
            self.go(ST.WARMUP)
        elif st == ST.POST and sub == 0:
            self.next_sub()
        elif st == ST.POST and sub == 3:
            self.finish()
            self.go(ST.REPORT)
        elif st in (ST.REPORT, ST.ABORT):
            self.reset()
        return 200, "ok"

    def buttons(self):
        st, sub = self.step, self.sub
        ok = alt = redo = None
        back = st in (ST.CHECKS, ST.TARE, ST.READY) or (st == ST.BASE and sub in (0, 1, 4))   # as run.cpp canBack
        txt = ""
        if st == ST.META:
            ok, txt = "Next", ""
        elif st == ST.VISUAL:
            ok, txt = "Checked", "Drum and weighing part free; Wheel secured; E-stop within reach"
        elif st == ST.CHECKS:
            self.make_checks()   # live, as run.cpp
            red = any(c[1] < 0 for c in self.checks)
            hard = any(c[1] < 0 and not c[3] for c in self.checks)
            ok, txt = "Next", ("Fix what is marked red." if hard else "Fix what is marked red, or acknowledge." if red else "")
        elif st == ST.TARE:
            ready = getattr(self, "turn_ready", False)
            turned = getattr(self, "turn_deg", 0) >= _cfg("RUN_TURN_DEG")
            txt = {0: "Lift the wheel off the drum, rotor free.", 1: "Hands off.",
                   2: "Quarter turn reached, drum still. Hands off, then measure." if ready
                   else "Quarter turn reached. Wait until the drum is still." if turned
                   else "Turn the drum further by hand until the bar is full, then let go.",
                   3: "Hands off.", 4: ""}[sub]
            if sub == 0:
                ok = "Wheel free, drum still"
            if sub == 2 and ready:
                ok = "Measure"
            if sub == 4:
                ok, redo = "Next", "Again"
        elif st == ST.CTRL:
            if sub == 0:
                txt, ok, alt, redo = "Wheel lifted. Push the arm slowly against the end stop, then let go and wait until the arm is still.", "Released, still", "Skip", "Again"
            elif sub == 4:
                txt = "Hands off, measuring."
            else:
                txt, ok = "Zero unchanged: the overload left no bias.", "Next"
        elif st == ST.BASE:
            if sub == 0:
                txt, ok, alt = (f"Spin up with the wheel resting, lift at {WIZ_KMH:.0f} km/h: idle loss and wheel model in one. Same wheel as the stored model "
                                "(Schwalbe SX-R \u00b7 Vittoria Latex \u00b7 test wheel, 4.50 bar, run 2026-11-25-183012): stored allowed in a pressure series.",
                                "Measure new", "Use stored")
            elif sub == 1:
                txt, ok = f"Wheel rests on the drum, sliding weight in position. The drum runs up to {WIZ_KMH:.0f} km/h, then the wheel is lifted.", "Spin up"
            elif sub == 2:
                w = getattr(self, "wiz", 1)
                txt = (f"The wheel stays down until the drum has run steadily at {WIZ_KMH:.0f} km/h for {_cfg('WIZ_STEADY_MS') / 1000:g} s." if w == 1 else
                       "Lift with the eccentric. Detected from the wheel/drum speed ratio." if w == 2 else
                       "Wheel coasts freely (wheel model), drum runs the plateaus (idle-loss model). Do not touch the wheel.")
            elif sub == 3:
                txt = f"Wheel still coasting, do not touch -- the fit only ends below {_cfg('SPINDOWN_MIN_KMH'):.0f} km/h at the wheel."
            else:
                txt, ok = "Drum still, wheel still. Wheel onto the drum.", "Wheel lowered"
        elif st == ST.WHEEL:
            txt, ok, alt = "From this run. J_wheel measured. At 30 km/h 0.0121 Nm, previous model of this wheel 0.0118 Nm (+3 %).", "Next", None
        elif st == ST.READY:
            txt, ok = "Sliding weight in position, beam level, wheel centred.", "Start measurement"
        elif st == ST.WARMUP:
            alt = "Skip rest"
        elif st == ST.BLEED:
            alt = "By hand"
        elif st == ST.POST:
            if sub == 0:
                txt, ok, alt = "Lift the wheel off the drum.", "Wheel lifted", "Skip"
        elif st in (ST.REPORT, ST.ABORT):
            ok = "Close"
        return ok, alt, redo, back, txt

    # STOP or FAULT ends only the current step (run.cpp stepStop, 2026-11-29)
    def stop_step(self, why):
        if self.step in (ST.OFF, ST.META, ST.REPORT, ST.ABORT) or self.stopped:
            return
        self.stopped = why
        self.warns.append(f"W23 Step {self.step} stopped: {why}")
        self.s.target = 0

    # Remaining machine time, scaled to look like the stand (the fake clock is much faster).
    def eta(self):
        st, sub, e = self.step, self.sub, self.el()
        if st in (ST.OFF, ST.REPORT, ST.BLEED, ST.ABORT):
            return None
        n_pl = len(self.s.set["plateaus"])
        n_seq = 2 * n_pl
        full = {4: 4, 6: 4 * n_pl + 6, 9: 15, 10: 3 * n_seq, 11: 4, 12: 5, 13: 4 + 3 * n_pl + 5}
        order = [4, 6, 9, 10, 11, 12, 13]
        cur = 0 if self.stopped else min(e, full.get(st, 0))
        first = next((i for i, k in enumerate(order) if k >= st), len(order))
        rest = sum(full[k] for k in order[first:])
        if first < len(order) and order[first] == st:
            rest -= cur
        return round(rest * 25)

    # Sub-step titles as run.cpp; the step name itself stands in the page head (title "").
    def subtitle(self):
        st, sub = self.step, self.sub
        if self.stopped:
            return ""
        w = getattr(self, "wiz", 1)
        return {(ST.BASE, 1): "Wheel resting?", (ST.BASE, 2): ["Spin-up with wheel", "Spin-up with wheel", "Lift wheel now", "Idle-loss pre-run"][w],
                (ST.BASE, 3): "Stopping", (ST.BASE, 4): "Lower wheel",
                (ST.POST, 1): "Zero point", (ST.POST, 3): "Stopping"}.get((st, sub), "Reference point" if st == ST.PLATEAUS and self.seq_role() < 0 else "")

    def seq_role(self):
        plat, ref = self.s.set["plateaus"], anchor_kmh(self.s.set["plateaus"])
        roles = [-1]
        for j, v in enumerate(plat):
            roles.append(j)
            if j + 1 < len(plat) and abs(v - ref) > _cfg("RUN_REF_MATCH_KMH") and abs(plat[j + 1] - ref) > _cfg("RUN_REF_MATCH_KMH"):
                roles.append(-1)
        i = int(self.el() // 3)
        return roles[i] if i < len(roles) else 0

    # wheel up/down cue as run.cpp (2026-11-28): "up" lift, "down" lower or resting
    def wheel_cue(self):
        st, sub = self.step, self.sub
        w = getattr(self, "wiz", 0)
        if (st == ST.TARE and sub == 0) or (st == ST.BASE and sub == 2 and w == 2) or (st == ST.POST and sub == 0):
            return "up"
        if (st == ST.BASE and sub in (1, 4)) or st == ST.READY:
            return "down"
        return ""

    def act(self):
        return ""   # the wheel cue says it (builder 2026-11-29: was shown twice)

    def json(self):
        S = self.s
        ok, alt, redo, back, txt = self.buttons()
        act = self.act()
        cue = self.wheel_cue()
        if self.stopped:
            idle = S.kmh < STANDSTILL_KMH and not S.err
            txt = f"Stopped: {self.stopped}. " + ("Repeat runs the whole step again." if idle else
                                                  "Wait until the drum stands and the fault clears." if S.err else "Wait until the drum stands.")
            ok, alt, redo, back = None, None, "Repeat" if idle else None, idle and self.step <= ST.PLATEAUS
            act = "" if idle else "Keep clear"
            cue = "down" if idle and self.step in (ST.WARMUP, ST.PLATEAUS, ST.ANCHOR, ST.BLEED) else ""
        live = self.step == ST.WARMUP and abs(S.kmh - anchor_kmh(S.set["plateaus"])) < _cfg("WARMUP_TOL_KMH")
        md = f"/fs/sd/vmrr/{self.id}/protocol.md" if self.step in (ST.REPORT, ST.ABORT) else None
        if md:
            FILES.write_run(self.id)
        return {
            "step": self.step, "sub": self.sub, "id": self.id, "title": self.subtitle(), "txt": txt,
            "ok": ok, "alt": alt, "redo": redo, "back": back, "subMs": getattr(self, "sub_ms", 0), "warmMs": _cfg("WARMUP_MS"),
            "wMinMs": _cfg("WARMUP_MIN_MS"), "wStMin": _cfg("WARMUP_STABLE_MIN"), "wStepS": _cfg("MS_PER_MIN") / 1000, "wStNm": _cfg("WARMUP_STABLE_NM"), "wTtK": _cfg("WARMUP_TTIRE_K_PER_MIN"), "spEndKmh": _cfg("SPINDOWN_MIN_KMH"),
            "arm": [0.81, 0.16, True] if getattr(S, "arm_stop", False) else [0.97, 0.085, False],
            "lvP": round(self.live_crr() * LOAD_N * 8 * random.uniform(0.98, 1.02), 1) if live else None,
            "lvCrr": round(self.live_crr(), 5) if live else None, "lvM": round(self.live_crr() * LOAD_N * R_DRUM, 4) if live else None, "lvCorr": [live, live],
            "prog": self.prog, "progTxt": self.prog_txt, "tareSigma": self.tare_sigma,
            "tareSigmaN": self.tare_sigma, "tareChk": self.tare_chk, "zeroEnd": self.zero_end, "zeroLim": _cfg("RUN_ZERO_LIMIT_N"),
            "stopZero": getattr(self, "stop_zero", None),
            "turnDeg": getattr(self, "turn_deg", None) if (self.step == ST.TARE and self.sub == 2) else None,
            "tareAgeS": (time.time() - S.chg["tare"]) if S.chg.get("tare") else None,
            "calEpoch": S.chg.get("n_per_count", 0), "nowEpoch": S.wall or int(time.time()),
            "stopLive": self.stop_live, "stopPeak": self.stop_peak, "stopMin": _cfg("RUN_STOP_MIN_PCT"), "stopMax": _cfg("RUN_STOP_MAX_PCT"), "stopBar": _cfg("RUN_STOP_BAR_PCT"),
            "bar": S.tire_bar, "barWarm": S.tire_bar,
            "ser": bool(self.ser["z"]), "serK": self.ser_k, "serN": self.ser_k, "serOk": True,
            "serEnd": self.ser["f"], "serStep": self.ser["g"], "serWin": self.ser["j"],
            "serStart": self.ser["a"], "serPre": False,
            "blTgt": self.ser_next() if self.step in (ST.PRESSURE, ST.BLEED) else None, "blTry": self.bl_try, "blTurns": self.bl_turns, "tTire": 21.5, "meta": self.meta, "checks": self.checks,
            "pre": self.pre, "a0": self.a0, "b0": self.b0, "a0Old": 0.05, "post": self.post, "warm": self.warm,
            "anchorPre": self.anchor_pre, "mid": self.mid, "pts": self.pts, "wheel": cue, "act": act,
            "stopped": bool(self.stopped), "eta": self.eta(), "anchor": self.anchor, "stat": self.stat,
            "anchorKmh": anchor_kmh(S.set["plateaus"]), "anchorDN": self.anchor_dn, "warn": self.warns, "md": md,
            "csv": f"/fs/sd/vmrr/{self.id}/points.csv" if md else None, "dir": f"/fs/sd/vmrr/{self.id}" if md else None,
            "plateaus": S.set["plateaus"], "plAll": S.set["plateaus"],
            **self.trace_json(),
        }

    def load_counts(self):
        """Counts the end-stop press adds to the fake cell (step 5, sub 0)."""
        S = self.s
        if self.step != ST.CTRL or self.sub != 0 or not S.set.get("npc") or self.stop_live is None:
            return 0
        return self.stop_live / 100 * 49.03 / S.set["npc"]

    def trace_json(self):
        S = self.s
        if not (self.step == ST.TARE or (self.step == ST.POST and self.sub == 1)
                or (self.step == ST.CTRL and self.sub >= 4)) or not S.trace:
            return {}
        mean = round(sum(S.trace) / len(S.trace))
        npc_froll = S.set["npc"] * S.set["arm"] / R_DRUM
        return {"trMean": mean, "trNow": S.trace[-1], "trNpc": npc_froll, "trTare": S.set["tare"],
                "trace": [v - mean for v in S.trace]}


# ------------------------------------------------------------------- HTTP
def status_json(ctl):
    """/api/status as statejson.cpp status() + webui.cpp statusOut(); ctl "me" for the holder."""
    s, r = STAND.state(KEYS), STAND.run.json()
    return {
        "ctl": ctl or ("free" if LEASE.free() else "taken"), "by": LEASE.by,
        "pollMs": _cfg("WEBUI_VIEW_POLL_MS"), "linkMs": _cfg("LINK_TIMEOUT_MS"), "reqMs": UI["reqMs"], "steps": STEPS, "cs": UI["cs"], "ws": WS_CFG, "ms": STAND.up_ms(),
        "otaRestartMs": _cfg("OTA_RESTART_MS"), "otaRebootMs": _cfg("OTA_REBOOT_MS"), "otaConfirmMs": _cfg("OTA_CONFIRM_MS"), "tTire": s.get("tTire"),
        **{k: s.get(k) for k in ("build", "commit", "kmh", "target", "driving", "mot", "trend", "phase", "bar", "pSrc", "pName", "pBatt", "pAge", "pFresh", "nDrum", "nWheel", "uWheel", "uWheelMem", "lift", "bleed", "spin", "seq", "still", "err", "ota")},
        "tWarn": [_cfg("MOTOR_TEMP_WARN_C"), _cfg("FET_TEMP_WARN_C")],
        "rec": [1 if s["sto"].get("rec") else 0, s["sto"].get("recKB", 0), 1 if s["sto"].get("recMan") else 0],
        **{k: s.get(k) for k in ("cal", "taring", "pct", "kg", "ripple", "counts", "npc", "arm", "fsN", "maxN", "preN", "g", "mMin", "mMax",
                                 "stopMin", "stopMax", "stopBar", "link", "imot", "iin", "watt", "vin", "tmot", "tfet")},   # statejson liveFields
        "up": s["net"]["up"], "vsync": s.get("vsync"), "vsyncMs": [_cfg("VSYNC_FLASH_MS"), _cfg("VSYNC_SHOW_MS")],
        "run": {**{k: r.get(k) for k in ("step", "id", "eta", "prog", "progTxt", "subMs", "warmMs")},
                "tire": (r.get("meta") or {}).get("t", ""), "stopped": STAND.run.stopped or ""}}


class Lease:
    """Control lease as firmware/src/calc/lease.h + webui.cpp: one token operates, the others watch."""
    token, last, by = "", 0.0, ""

    def free(self):
        return not self.token or time.time() - self.last > _cfg("CONTROL_FREE_MS") / 1000

    def owns(self, h):
        k = parse_qs(urlparse(h.path).query).get("k", [""])[0]
        ok = bool(self.token) and self.token in (h.headers.get("X-Ctl"), k)
        if ok:
            self.last = time.time()
        return ok


LEASE = Lease()


class H(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def out(self, code, body, ctype="application/json"):
        b = body.encode() if isinstance(body, str) else body
        self.send_response(code)
        self.send_header("Content-Type", ctype + "; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(b)))
        self.end_headers()
        self.wfile.write(b)

    def do_GET(self):
        u = urlparse(self.path)
        q = parse_qs(u.query)
        with LOCK:
            if u.path in ("/", "/index.html"):
                return self.out(200, PAGE.read_text(), "text/html")
            if u.path == "/api/status":
                if STAND.ota() == "silent":
                    self.close_connection = True
                    return None
                return self.out(200, json.dumps(status_json("me" if LEASE.owns(self) else None)))
            if (u.path.startswith("/api/") or u.path.startswith("/fs/")) and not LEASE.owns(self) and (self.headers.get("X-Ctl") or "k" in q):
                return self.out(403, json.dumps({"err": "No control", "build": STAND.state(KEYS)["build"]}))
            if u.path == "/api/state":
                if "now" in q:
                    STAND.wall = int(float(q["now"][0]))
                if STAND.ota() == "silent":
                    self.close_connection = True   # no answer at all, as the real one
                    return None
                return self.out(200, json.dumps(STAND.state(KEYS)))
            if u.path == "/api/run":
                return self.out(200, json.dumps(STAND.run.json()))
            if u.path == "/api/refs":   # earlier runs (refruns.h); two real SX-R runs of data/sd as the example
                return self.out(200, json.dumps({"r": [["2026-12-01 15:04", "Drum 0.2", 5.99, 17.3],
                                                       ["2026-11-28 19:25", "", 6.07, 18.2]] if STAND.run.id else []}))
            if u.path == "/api/runhist":   # run.cpp histJson: a made-up pressure drop at speed, to see the chart
                d = [[t, round(6.5 - (max(0, t - 1050) * 0.4 if t < 1066 else 6.5), 2), 65.0 if t > 1040 else 28.8, 10 if t > 860 else 9]
                     for t in range(0, 1080, 6)]
                return self.out(200, json.dumps({"ms": _cfg("RUN_HIST_MS") * 6, "d": d if STAND.run.id else []}))
            if u.path == "/api/profiles":
                return self.out(200, json.dumps(PROFILES.out()))
            if u.path == "/api/airspy":   # airspybook::json: every sensor ever connected
                return self.out(200, json.dumps(AIRBOOK.out()))
            if u.path == "/api/wheelj":
                return self.out(*PROFILES.wheelj(q.get("op", [""])[0], q))
            if u.path == "/api/pend":
                return self.out(200, json.dumps(fake_pend(q.get("op", [""])[0], q)))
            if u.path == "/api/parm":
                a = fake_parm(q.get("op", [""])[0], q)
                return self.out(*a) if isinstance(a, tuple) else self.out(200, json.dumps(a))
            if u.path == "/api/files":
                return self.out(200, json.dumps(FILES.listing(q.get("m", ["sd"])[0], q.get("p", ["/vmrr"])[0])))
            if u.path.startswith("/fs/"):
                code, body, ctype = FILES.get(u.path, [a.split("=")[0] for a in u.query.split("&")])
                return self.out(code, body, ctype)
        self.out(404, "not found", "text/plain")

    def do_POST(self):
        u = urlparse(self.path)
        mine, cmd = LEASE.owns(self), parse_qs(u.query).get("c", [""])[0]
        if u.path == "/api/control":
            if "op=bye" in u.query:
                if mine and STAND.kmh < STANDSTILL_KMH:
                    LEASE.last = time.time() - (_cfg("CONTROL_FREE_MS") - _cfg("CONTROL_BYE_MS")) / 1000
                return self.out(200, "ok", "text/plain")
            if "op=release" in u.query:
                if not mine:
                    return self.out(403, "No control", "text/plain")
                if STAND.kmh >= STANDSTILL_KMH:
                    return self.out(409, "Drum is driven", "text/plain")
                LEASE.token = ""
                return self.out(200, "ok", "text/plain")
            if mine:
                return self.out(200, LEASE.token, "text/plain")
            if not LEASE.free() and "op=override" not in u.query:
                return self.out(409, "Control taken", "text/plain")
            LEASE.token, LEASE.last = f"{random.getrandbits(128):032x}", time.time()
            LEASE.by = f"{'curl' if 'curl' in (self.headers.get('User-Agent') or '') else 'browser'} {self.client_address[0]}"
            return self.out(200, LEASE.token, "text/plain")
        api = not self.headers.get("X-Ctl") and (u.path != "/api/cmd" or cmd[:1] in "CPYAWQBhdalpnwytgi?" or cmd in ("e1", "e-1"))
        if not mine and not api and cmd != "s" and not cmd.startswith("!"):   # "!": simulation commands of this tool
            return self.out(403, "No control", "text/plain")
        if u.path == "/api/ota-cancel":
            STAND.ota_t0 = 0
            return self.out(200, "ok", "text/plain")
        if u.path == "/api/cmd":
            c = parse_qs(u.query).get("c", [""])[0]
            with LOCK:
                code, msg = STAND.cmd(c)
            print("cmd", c, code)
            return self.out(code, msg, "text/plain")
        self.out(404, "not found", "text/plain")


PEND = {"on": 0, "t0": 0.0, "meas": 0, "m": None, "L": None, "D": None}


def fake_pend(op, q):
    """IMU pendulum (/api/pend, pendulum.cpp): invented swings, 2.1 s at zero amplitude. With "meas"
    (step 1, 2026-12-15) the first two swings sway, then they are clean and it ends after a dozen."""
    num = lambda k: float(q[k][0]) if q.get(k) and q[k][0] not in ("", "NaN") else None
    if op in ("on", "off"):
        PEND["on"] = int(op == "on")
    if op == "geo":
        L, D = num("l"), num("d")
        if L and D and _cfg("PEND_LEN_MIN_M") <= L / 1000 <= _cfg("PEND_LEN_MAX_M") and _cfg("PEND_SPAN_MIN_M") <= D / 1000 <= _cfg("PEND_SPAN_MAX_M"):
            PEND.update({"L": L, "D": D})
        PEND["m"] = num("m")
    if op == "meas":
        PEND.update({"on": 1, "meas": 1, "m": num("m")})
    if op == "stop" or op == "off":
        PEND["meas"] = 0
    if op in ("on", "clear", "meas"):
        PEND["t0"] = time.time()
    el, hz = time.time() - PEND["t0"], _cfg("PEND_ODR_HZ") / _cfg("PEND_WAVE_DECIM")
    pp = [50 * math.exp(-i / 10) for i in range(int(el / 2.1))] if PEND["on"] else []
    need = int(_cfg("PEND_OK_START"))
    cyc = [[round(2.1 * (1 + 0.057 * math.radians(a / 2) ** 2), 4), round(a, 1), 0.6 if i < 2 else 0.05, 1 if i < 2 and PEND["meas"] else 0]
           for i, a in enumerate(pp)]
    ok = len(cyc) > _cfg("PEND_FIT_MIN_N")
    ph, a = 0, {"aT0": None}
    if PEND["meas"]:
        k = len(cyc) - 2   # clean swings so far
        ph = 1 if k < need else 2 if k < need + 10 else 3
        if ph >= 2:
            a = {"aT0": 2.1, "aU": 0.0004 if ph == 2 else 0.0009, "aN": k - 1, "aExt": 1}
    J = None
    if a["aT0"] and PEND["m"] and PEND["L"] and PEND["D"]:
        J = PEND["m"] * _cfg("GRAVITY_MS2") * (PEND["D"] / 2000) ** 2 * a["aT0"] ** 2 / (4 * math.pi ** 2 * PEND["L"] / 1000)
    return {"on": PEND["on"], "conn": PEND["on"], "mv": 3900, "pct": 67, "low": 0, "chg": 0, "imu": 1, "rest": 0, "bias": 1,
            "smp": int(el * _cfg("PEND_ODR_HZ")), "lost": 0, "raw": 1, "n": len(cyc), "fitN": max(0, len(cyc) - 1), "extrap": 1,
            "T0": 2.1 if ok else None, "u": 0.0002, "ppMin": min(pp or [0]), "ppMax": max(pp or [0]),
            "ph": ph, "rdy": int(ph == 3 or (ph == 2 and len(cyc) - 2 >= need + 5)), "first": 2, "okN": min(max(0, len(cyc) - 2), need), "okNeed": need, "why": cyc[-1][3] if cyc and PEND["meas"] else -1,
            "sway": cyc[-1][2] if cyc else None, "L": PEND["L"], "D": PEND["D"], "mkg": PEND["m"], **a,
            "J": round(J, 5) if J else None, "uJ": round(2 * J * a["aU"] / a["aT0"], 5) if J else None,
            "cyc": cyc, "waveHz": hz,
            "wave": [round(math.sin(2 * math.pi * (el + i / hz) / 2.1), 2) for i in range(int(_cfg("PEND_WAVE_N")))] if PEND["on"] else []}


ARM = {"on": 0, "t0": 0.0, "slot": -1, "g": None, "r": None, "T0arm": None, "uArm": None, "res": [None, None, None]}
ARM_T0 = [1.20, 1.95, 1.97]   # invented periods: empty arm, wheel valve down, valve up


def fake_parm(op, q):
    """Arm pendulum (/api/parm, armpend.cpp): invented swings, one per ARM_T0 of the slot, the amplitude
    decaying from 12 deg; clean from the start, done after a dozen. Hall zone 2.3 deg."""
    num = lambda k: float(q[k][0]) if q.get(k) and q[k][0] not in ("", "NaN") else None
    if op in ("on", "off"):
        ARM["on"] = int(op == "on")
    if op == "clear":
        ARM.update({"on": 1, "res": [ARM["res"][0], None, None], "slot": -1})
    if op == "scale":
        g, rr = num("g"), num("r")
        if not (g and rr and _cfg("ARM_SCALE_G_MIN") <= g <= _cfg("ARM_SCALE_G_MAX") and _cfg("ARM_SCALE_R_MIN_M") <= rr / 1000 <= _cfg("ARM_SCALE_R_MAX_M")):
            return 400, "Out of range", "text/plain"
        ARM.update({"g": g, "r": rr})
    if op == "meas":
        s = int(num("s") or 0)
        ARM.update({"on": 1, "slot": s, "t0": time.time()})
        ARM["res"][s] = None
    if op == "use":
        if not ARM["res"][0]:
            return 409, "No result", "text/plain"
        ARM["T0arm"], ARM["uArm"] = ARM["res"][0]
    s, el = ARM["slot"], time.time() - ARM["t0"]
    T0 = ARM_T0[s] if s >= 0 else 1.0
    alpha, need = 2.3, int(_cfg("PEND_OK_START"))
    amps = [12 * math.exp(-i / 15) for i in range(int(el / T0))] if s >= 0 and ARM["on"] else []
    cyc = [[round(T0 * (1 + math.radians(a) ** 2 / 16), 4), round(2 * a / alpha, 2), 0] for a in amps]
    k = len(cyc)
    ph = 0 if s < 0 else 1 if k < need else 2 if k < need + 10 else 3
    fit = {"aT0": T0, "aU": 0.0004 if ph == 2 else 0.0008, "aN": k - need, "aExt": 1} if ph >= 2 else {"aT0": None}
    if ph >= 2 and k >= need + 5:
        ARM["res"][s] = [T0, fit["aU"]]
    M = ARM["g"] / 1000 * _cfg("GRAVITY_MS2") * ARM["r"] / 1000 if ARM["g"] and ARM["r"] else None
    jof = lambda T: M * T * T / (4 * math.pi ** 2) if M and T else None
    J = uJ = None
    if M and ARM["T0arm"] and ARM["res"][1] and ARM["res"][2]:
        ta, tb = ARM["res"][1][0], ARM["res"][2][0]
        J = round(M / (4 * math.pi ** 2) * (2 / (ta ** -2 + tb ** -2) - ARM["T0arm"] ** 2), 5)
        uJ = round(J * 0.004, 5)
    return {"on": ARM["on"], "cap": ARM["on"], "at": int(ARM["on"] and int(el * 4) % 3 == 0), "lost": 0, "raw": 1, "n": k,
            "cur": s, "ph": ph, "rdy": int(ph == 3 or (ph == 2 and k >= need + 5)), "first": 0, "okN": min(k, need), "okNeed": need, "why": 0 if k else -1,
            **fit, "alpha": alpha if ph >= 2 else None, "amp": round(amps[-1], 1) if amps and ph >= 2 else None,
            "g": ARM["g"], "r": ARM["r"], "M": round(M, 4) if M else None,
            "T0arm": ARM["T0arm"], "uArm": ARM["uArm"], "Jarm": round(jof(ARM["T0arm"]), 5) if jof(ARM["T0arm"]) else None,
            "res": ARM["res"], "Jnew": round(jof(ARM["res"][0][0]), 5) if ARM["res"][0] and M else None,
            "J": J, "uJ": uJ, "cyc": cyc}


class Files:
    """The SD card and flash as the file browser sees them (webui.cpp /api/files, /fs).
    Demo content in memory, clearly marked as fake; a finished fake run adds its files."""

    def __init__(self):
        now = int(time.time())
        demo = ("# Measurement run 2026-11-25-183012 (FAKE)\n\nDemo content of tools/fake_stand.py, "
                "not a measurement.\n\n## Wheel\n\n| Part | Name |\n|---|---|\n| Tire | Tire A, 28-622 |\n"
                "| Tube | Latex tube (latex) |\n\n## Points\n\n| km/h | Crr |\n|---|---|\n| 28.8 | 0.00451 |\n\n"
                "- tare raw value `81234`\n- **check weight** +0.31 %\n")
        self.fs = {"sd": {"/vmrr": None, "/vmrr/2026-11-25-183012": None,
                          "/vmrr/2026-11-25-183012/protocol.md": (demo, now - 86400),
                          "/vmrr/2026-11-25-183012/points.csv": ("kind,plateau,v_kmh,crr\nmeasure,1,28.80,0.00451\n", now - 86400),
                          "/vmrr/2026-11-26-101500": None,
                          "/raw": None},
                   "flash": {"/vmrr": None, "/profiles.tsv": ("RRP2\n", now - 7200)}}

        self.add_raw("2026-11-25-183012", 1200000, now - 86400, "Recorded by the guided run `2026-11-25-183012`.")
        # the real calibration book from the SD mirror (data/sd), so Setup -> Calibration -> History has rows
        book = ROOT / "data" / "sd" / "vmrr" / "calibration.md"
        if book.exists():
            self.fs["sd"]["/vmrr/calibration.md"] = (book.read_text(), int(book.stat().st_mtime))
        self.add_raw("2026-11-26-101500", 118562, now - 600, "Started by hand (console `L1` or Manual), not by a run.")

    @staticmethod
    def fake_meta(name, unix):
        """raw_<s>.json in the shape of calc/rawlog.h header(); FAKE values, dimensions and
        calibration unknown."""
        return json.dumps({"file": name + ".csv", "legend": name + ".md", "format": "vmrr-raw", "version": 3,
                           "firmware": "FAKE", "commit": "FAKE", "stand_rev": "FAKE stand (tools/fake_stand.py)",
                           "start_local": "FAKE", "unix_start_local": unix, "run_id": None,
                           "setup": {"marks_per_rev": int(_cfg("MARKS_PER_REV")), "wheel_marks_per_rev": int(_cfg("WHEEL_MARKS_PER_REV")), "motor_pole_pairs": int(_cfg("MOTOR_POLE_PAIRS")),
                                     "drum_circumference_m": None, "torque_arm_m": None, "hx711_rate_sps": int(_cfg("HX711_RATE_SPS")),
                                     "wheel_circumference_m": None},
                           "calibration": {"loadcell_n_per_count": None, "tare_offset_counts": 0, "validity": -1,
                                           "validity_text": "not calibrated (FAKE)", "record": None}}, indent=2)

    def add_raw(self, sess, size, t, origin):
        d, name = self.fs["sd"], f"raw_{sess}"
        d[f"/vmrr/{sess}/{name}.csv"] = ("x" * size, t)
        d[f"/vmrr/{sess}/{name}.json"] = (self.fake_meta(name, t - 300), t)
        d[f"/vmrr/{sess}/{name}.md"] = (f"# Raw log {name} (FAKE)\n\n{origin}\n\nDemo content of tools/fake_stand.py.\n", t)

    def write_run(self, rid):
        d = self.fs["sd"]
        if f"/vmrr/{rid}/protocol.md" in d:
            return
        now = int(time.time())
        d[f"/vmrr/{rid}"] = None
        d[f"/vmrr/{rid}/protocol.md"] = (f"# Measurement run {rid} (FAKE)\n\nFake run of tools/fake_stand.py.\n", now)
        d[f"/vmrr/{rid}/points.csv"] = ("kind,plateau,v_kmh\nmeasure,1,28.80\n", now)
        self.add_raw(rid, 900000, now, f"Recorded by the guided run `{rid}`.")

    def listing(self, m, p):
        d = self.fs.get(m, {})
        p = p.rstrip("/") or "/"
        ok = p == "/" or (p in d and d[p] is None)
        out = []
        for k, v in d.items():
            parent = k.rsplit("/", 1)[0] or "/"
            if parent == p and k != p:
                out.append({"n": k.rsplit("/", 1)[1], "dir": 1 if v is None else 0,
                            "s": 0 if v is None else len(v[0]), "t": 0 if v is None else v[1]})
        return {"m": m, "p": p, "state": 1, "fs": "FAT32" if m == "sd" else "LittleFS", "pct": 37 if m == "sd" else 2,
                "mb": 3814 if m == "sd" else 3, "rec": "", "d": out, "ok": ok}

    def get(self, path, q):
        m, _, rest = path[4:].partition("/")
        p = "/" + rest.rstrip("/")
        d = self.fs.get(m, {})
        if p not in d:
            return 404, "not found", "text/plain"
        if "info" in q and p.rsplit("/", 1)[-1].startswith("raw_") and p.endswith(".csv"):   # FAKE, shape as webui.cpp sendRawInfo
            n = len(d[p][0])
            meta = d.get(p[:-4] + ".json")
            hdr = meta[0] if meta else ""
            return 200, json.dumps({"size": n, "hdrLen": 0, "ok": True, "unix": int(d[p][1]) - 300,
                "hdr": hdr, "t0": 0, "t1": 300_000_000, "end": "clean", "bad": 0, "gap": 0,
                "types": [{"t": "S", "n": 300, "b": 10500}, {"t": "D", "n": 18012, "b": 270180},
                          {"t": "W", "n": 3000, "b": 45000}, {"t": "T", "n": 24000, "b": 456000},
                          {"t": "M", "n": 1500, "b": 93000}, {"t": "C", "n": 600, "b": 18600},
                          {"t": "P", "n": 60, "b": 1320}, {"t": "N", "n": 3, "b": 110}],
                "edges": [[18000, 12], [0, 0], [3000, 0], [0, 0]], "textN": 3,
                "text": [[0, "raw log started by hand"], [120000000, "note FAKE"], [300000000, "raw log stopped"]]}), "application/json"
        if "zip" in q or "csv" in q:
            return 200, b"PK\x05\x06" + b"\0" * 18, "application/zip"
        if d[p] is None:
            return 404, "not found", "text/plain"
        return 200, d[p][0], "text/plain" if "view" in q else "application/octet-stream"


FILES = Files()


class Profiles:
    """Wheel profiles as firmware/src/profiles.cpp keeps them; demo entries, not real wheels."""
    L = {"t": "tire", "s": "tube", "r": "rim", "h": "hub"}

    def __init__(self):
        self.d = {"tire": [{"n": "Tire A", "e": "28-622"}, {"n": "Tire B", "e": "32-622"}],
                  "tube": [{"n": "Latex tube", "a": ["Maker A", "Latex", "latex"]}, {"n": "Butyl tube", "a": ["Maker B", "Butyl", "butyl"]}],
                  "rim": [{"n": "Rim 1", "a": ["Maker C", "Rim 1", "19", "622"]}],
                  "hub": [{"n": "Hub 1", "sp": 32, "ax": "quick release", "br": "none", "dr": 0, "co": "silver"}],
                  "prof": [{"t": "Tire A", "s": "Latex tube", "r": "Rim 1", "h": "Hub 1", "a1": 0.011, "b1": 2.1e-6,
                            "u": 2.105, "m": 1.42, "j": None, "bar": 4.5, "run": "2026-11-25-183012", "ep": 1795631412,
                            "bd": None, "bl": None, "bn": None, "bt": None},
                           # second profile, model measured later: listed first in step 1 (newest first)
                           {"t": "Tire B", "s": "Butyl tube", "r": "Rim 1", "h": "Hub 1", "a1": 0.012, "b1": 2.3e-6,
                            "u": 2.130, "m": 1.51, "j": 0.098, "bar": 5.0, "run": "2026-11-28-191500", "ep": 1795892100,
                            "bd": None, "bl": None, "bn": None, "bt": None}]}

    def miss(self, p):
        m = []
        t = next((i for i in self.d["tire"] if i["n"].lower() == p["t"].lower()), None)
        if not p["t"]: m.append("tire")
        elif not (t and t.get("e")): m.append("ETRTO")
        for k, w in (("s", "tube"), ("r", "rim"), ("h", "hub")):
            if not p[k]: m.append(w)
        h = next((i for i in self.d["hub"] if i["n"].lower() == p["h"].lower()), {}) if p["h"] else None
        if h is not None:
            if not h.get("sp"): m.append("spokes")
            if not h.get("ax"): m.append("axle")
            if not h.get("br"): m.append("brake")
            if h.get("dr", -1) not in (0, 1): m.append("drive wheel")
        u = next((i for i in self.d["tube"] if i["n"].lower() == p["s"].lower()), None) if p["s"] else None
        if p["s"] and not (u and len(u.get("a", [])) > 2 and u["a"][2]): m.append("tube material")
        r = next((i for i in self.d["rim"] if i["n"].lower() == p["r"].lower()), None) if p["r"] else None
        if p["r"]:
            a = (r or {}).get("a", ["", "", "", ""])
            if not a[2]: m.append("rim inner width")
            if not a[3]: m.append("rim diameter")
            elif t and "-" in t.get("e", "") and t["e"].split("-")[1] != a[3]: m.append("rim diameter does not match the tire ETRTO")
        if p.get("m") is None: m.append("mass")
        return ", ".join(m)

    def out(self):
        o = json.loads(json.dumps(self.d))
        for k in ("tire", "tube", "rim", "hub"):
            for it in o[k]:
                it["use"] = sum(1 for p in self.d["prof"] if p[k[0] if k != "tube" else "s"].lower() == it["n"].lower())
                it.setdefault("e", ""); it["ep"] = 0
        for i, p in enumerate(o["prof"]):
            p["miss"] = self.miss(self.d["prof"][i])
            # J history (profiles.cpp, calc/wheelj.h): the chosen record, else the newest, else the list's
            h, sel = self.jh.get(self.key(p), []), self.js.get(self.key(p), 0)
            pick = None if sel == 1 or not h else next((x for x in h if x[0] == sel), max(h))
            p.update(jl=p["j"], js=sel, jh=sorted(h, reverse=True), jep=pick[0] if pick else 0, jm=pick[3] if pick else "")
            if pick: p["j"] = pick[1]
        o["pend"] = False
        return o

    jh, js = {}, {}
    @staticmethod
    def key(p):
        return tuple(str(p[k]).lower() for k in ("t", "s", "r", "h"))

    def wheelj(self, op, q):
        """/api/wheelj (webui.cpp handleWheelJ): save the arm pendulum's J, or choose one."""
        k = tuple(q.get(x, [""])[0].lower() for x in ("t", "s", "r", "h"))
        if not any(self.key(p) == k for p in self.d["prof"]):
            return 404, "No such wheel", "text/plain"
        if op == "save":
            a = fake_parm("", {})
            if a["J"] is None:
                return 409, "No result", "text/plain"
            if any(abs(x[1] - a["J"]) < 5e-7 and abs(x[2] - a["uJ"]) < 5e-7 for x in self.jh.get(k, [])):
                return 409, "Saved already", "text/plain"
            jof = lambda T: round(a["M"] * T * T / (4 * math.pi ** 2) - a["Jarm"], 5)
            self.jh.setdefault(k, []).append([int(time.time()), a["J"], a["uJ"], "a", jof(a["res"][1][0]), jof(a["res"][2][0])])
            self.js[k] = 0
        elif op == "sel":
            self.js[k] = int(q.get("sel", ["0"])[0])
        return 200, json.dumps(self.out()), "application/json"

    def touch(self, m):
        if not m.get("t"):
            return
        for key, lst in (("t", "tire"), ("s", "tube"), ("w", "rim"), ("h", "hub")):
            v = (m.get(key) or "").strip()
            if v and not any(i["n"].lower() == v.lower() for i in self.d[lst]):
                self.d[lst].append({"n": v, "e": m.get("r", "")} if lst == "tire" else {"n": v})
        k = [(m.get(x) or "").strip().lower() for x in ("t", "s", "w", "h")]
        if not any([p["t"].lower(), p["s"].lower(), p["r"].lower(), p["h"].lower()] == k for p in self.d["prof"]):
            self.d["prof"].append({"t": m["t"], "s": m.get("s", ""), "r": m.get("w", ""), "h": m.get("h", ""), "a1": None, "b1": None,
                                   "u": None, "m": None, "j": None, "bar": None, "run": "", "ep": 0,
                                   "bd": None, "bl": None, "bn": None, "bt": None})

    def op(self, q):
        g = lambda k: q.get(k, [""])[0]
        op, lst = g("op"), self.L.get(g("l"), "tire")
        fk = {"tire": "t", "tube": "s", "rim": "r", "hub": "h"}[lst]
        items = self.d[lst]
        find = lambda n: next((i for i in items if i["n"].lower() == n.strip().lower()), None)
        if op == "ren":
            it = find(g("o"))
            if not it: return {"err": "Not found"}
            if find(g("n")) and find(g("n")) is not it: return {"err": "Name exists"}
            for p in self.d["prof"]:
                if p[fk].lower() == it["n"].lower(): p[fk] = g("n").strip()
            it["n"] = g("n").strip()
        elif op == "del":
            it = find(g("n"))
            if not it: return {"err": "Not found"}
            if any(p[fk].lower() == it["n"].lower() for p in self.d["prof"]): return {"err": "Used by a profile"}
            items.remove(it)
        elif op == "etrto":
            it = next((i for i in self.d["tire"] if i["n"] == g("n")), None)
            if not it: return {"err": "Not found"}
            it["e"] = g("e")
        elif op == "attr":
            n = g("n").strip(); lst2 = "tube" if g("l") == "s" else "rim"
            it = next((i for i in self.d[lst2] if i["n"].lower() == n.lower()), None)
            if not it:
                it = {"n": n}; self.d[lst2].append(it)
            it["a"] = [g("a%d" % k) for k in range(3 if lst2 == "tube" else 4)]
        elif op == "hub":
            n = g("n").strip()
            it = next((i for i in self.d["hub"] if i["n"].lower() == n.lower()), None)
            if not it:
                it = {"n": n}; self.d["hub"].append(it)
            it.update({"sp": int(g("sp") or 0), "ax": g("ax"), "br": g("br"), "dr": int(g("dr")) if g("dr") else -1, "co": g("co")})
        elif op == "pset":
            i = int(g("i") or -1)
            num = lambda k: float(g(k)) if g(k) else None
            t, sv, r, h = (g(k).strip() for k in ("t", "s", "r", "h"))
            if not t: return {"err": "Tire empty"}
            key = [t.lower(), sv.lower(), r.lower(), h.lower()]
            for j, p in enumerate(self.d["prof"]):
                if j != i and [p["t"].lower(), p["s"].lower(), p["r"].lower(), p["h"].lower()] == key: return {"err": "Profile exists"}
            self.touch({"t": t, "s": sv, "w": r, "h": h, "r": g("e")})
            tire = next(x for x in self.d["tire"] if x["n"].lower() == t.lower()); tire["e"] = g("e") or tire.get("e", "")
            if i < 0:
                p = self.d["prof"][-1] if [self.d["prof"][-1][k].lower() for k in ("t", "s", "r", "h")] == key else None
                if p is None: return {"err": "fake: touch failed"}
            else:
                p = self.d["prof"][i]
                if [p[k].lower() for k in ("t", "s", "r", "h")] != key:
                    p.update({"a1": None, "b1": None, "bar": None, "u": None, "run": "", "ep": 0})
                p.update({"t": t, "s": sv, "r": r, "h": h})
            p.update({"m": num("m"), "bd": num("bd"), "bl": num("bl"), "bn": num("bn"), "bt": num("bt"), "j": num("j")})
        elif op in ("pdel", "pclr"):
            i = int(g("i") or -1)
            if not 0 <= i < len(self.d["prof"]): return {"err": "Not found"}
            if op == "pdel": del self.d["prof"][i]
            else: self.d["prof"][i].update({"a1": None, "b1": None, "bar": None, "run": "", "ep": 0})
        else:
            return {"err": "Unknown operation"}
        return self.out()


PROFILES = Profiles()

# ------------------------------------------------------------------- WebSocket
WS_GUID = b"258EAFA5-E914-47DA-95CA-C5AB0DC85B11"   # RFC 6455
WS_CFG = {}   # "ws" of /api/status; the port is set in main


def ws_frame(b):
    """One frame from the client off the front of b: ((opcode, payload) or None, rest)."""
    if len(b) < 2:
        return None, b
    n, i = b[1] & 127, 2
    if n >= 126:
        k = 2 if n == 126 else 8
        if len(b) < 2 + k:
            return None, b
        n, i = int.from_bytes(b[2:2 + k], "big"), 2 + k
    m = b[i:i + 4] if b[1] & 128 else b"\0\0\0\0"
    i += 4 if b[1] & 128 else 0
    if len(b) < i + n:
        return None, b
    return (b[0] & 15, bytes(x ^ m[k % 4] for k, x in enumerate(b[i:i + n]))), b[i + n:]


def ws_text(t):
    p = t.encode()
    n = len(p)
    return bytes([0x81]) + (bytes([n]) if n < 126 else bytes([126]) + n.to_bytes(2, "big")) + p


WS_OPEN = [0]   # live connections, as the library's slots (WEBUI_WS_MAX_CLIENTS)


class WsPage(socketserver.BaseRequestHandler):
    """One page as webui.cpp wsEvent/wsService: "k <token>", "a <now>" in; "S"/"V" + JSON out.
    Refused when all slots are taken; closed while the simulated update restarts the stand."""
    def handle(self):
        with LOCK:
            if WS_OPEN[0] >= _cfg("WEBUI_WS_MAX_CLIENTS"):
                return
            WS_OPEN[0] += 1
        try:
            self.page()
        finally:
            with LOCK:
                WS_OPEN[0] -= 1

    def page(self):
        sock, req = self.request, b""
        while b"\r\n\r\n" not in req:
            d = sock.recv(1024)
            if not d:
                return
            req += d
        key = re.search(rb"Sec-WebSocket-Key:\s*(\S+)", req, re.I)
        if not key:
            return
        acc = base64.b64encode(hashlib.sha1(key.group(1) + WS_GUID).digest())
        sock.sendall(b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                     b"Sec-WebSocket-Accept: " + acc + b"\r\n\r\n")
        sock.settimeout(0.02)
        tok, buf, st_at, vw_at, heard = "", b"", 0.0, 0.0, time.time()
        while True:
            try:
                d = sock.recv(4096)
                if not d:
                    return
                buf += d
            except socket.timeout:
                pass
            while True:
                f, buf = ws_frame(buf)
                if not f:
                    break
                op, p = f
                if op == 8:
                    return
                if op != 1 or not p:
                    continue
                heard, t = time.time(), p.decode(errors="replace")
                if t[0] == "k":
                    tok, st_at, vw_at = t[2:], 0.0, 0.0
                elif t[0] == "a" and LEASE.token and tok == LEASE.token:
                    LEASE.last = time.time()
                    if t[2:]:
                        STAND.wall = int(float(t[2:]))
            now = time.time()
            if now - heard > _cfg("WEBUI_WS_SILENT_MS") / 1000:
                return
            mine = bool(LEASE.token) and tok == LEASE.token
            with LOCK:
                if STAND.ota() == "silent":
                    return
                if mine and now - st_at >= _cfg("WEBUI_POLL_MS") / 1000:
                    st_at, out = now, "S" + json.dumps(STAND.state(KEYS))
                elif not mine and now - vw_at >= _cfg("WEBUI_VIEW_POLL_MS") / 1000:
                    vw_at, out = now, "V" + json.dumps(status_json(None))
                else:
                    continue
            sock.sendall(ws_text(out))


class WsServer(socketserver.ThreadingTCPServer):
    daemon_threads = True
    allow_reuse_address = True


def ticker():
    last = time.time()
    while True:
        time.sleep(0.05)
        now = time.time()
        with LOCK:
            STAND.tick((now - last) * STAND.fast)
        last = now


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", type=int, default=8080)
    ap.add_argument("--sd", choices=list(SD_STATES), default="ready")
    ap.add_argument("--fast", type=float, default=1.0, help="speed-up of the run clock")
    a = ap.parse_args()
    KEYS = sorted(set(re.findall(r'\\"(\w+)\\":', STATEJSON.read_text())))
    STAND = Stand(a.sd, a.fast)
    threading.Thread(target=ticker, daemon=True).start()
    WS_CFG.update(port=a.port + 1, aliveMs=_cfg("WEBUI_WS_ALIVE_MS"), staleMs=_cfg("WEBUI_WS_STALE_MS"), retryMs=_cfg("WEBUI_WS_RETRY_MS"))
    threading.Thread(target=WsServer(("", a.port + 1), WsPage).serve_forever, daemon=True).start()
    print(f"fake stand on http://localhost:{a.port}/  (SD {a.sd})")
    ThreadingHTTPServer(("", a.port), H).serve_forever()
