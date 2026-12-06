"""Constants from firmware/src/config.h for the analysis scripts, so they carry no copies.

    from fwconfig import cfg
    cfg("RUN_DRIFT_LIMIT_N")   # -> 0.04

A constexpr written as an expression of other constants is evaluated. The same parser as
tools/fake_stand.py _cfg.
"""
import functools
import pathlib
import re

CONFIG_H = pathlib.Path(__file__).resolve().parent.parent / "firmware" / "src" / "config.h"


@functools.lru_cache(maxsize=None)
def _source():
    return CONFIG_H.read_text(encoding="utf-8")


@functools.lru_cache(maxsize=None)
def cfg(name):
    """Numeric value of the config.h constant `name`."""
    src = _source()
    m = re.search(r"constexpr[^;=]*?\b" + name + r"\s*=\s*([^;]+);", src)
    if not m:
        return float(re.search(r"\b" + name + r"\s*=\s*([0-9.]+)", src).group(1))
    expr = re.sub(r"(\d)[fFuUlL]+\b", r"\1", m.group(1))
    expr = re.sub(r"\b[A-Z_][A-Z0-9_]*\b", lambda k: repr(cfg(k.group(0))), expr)
    return float(eval(expr, {"__builtins__": {}}))
