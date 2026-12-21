#!/usr/bin/env python3
"""Inertia J from the speed changes in the raw logs (2026-11-29, external review point 3).

The points of a plateau differ in dv/dt by a few hundredths of a km/h/s, too little against
the thermal drift of the torque to tell J from them (tried 2026-11-29: contradictory values). A plateau CHANGE accelerates the drum at up to 4 km/h/s: then J*dw/dt is the largest
share of the cell torque and the speed has hardly moved. Around every target change (control
record C) this fits, over a short window,

    M(t) = a + b * v(t) + J * dw/dt(t)

(a, b absorb the loss curve, which is smooth over a few km/h) and reports J per window,
separately for "wheel turning" (W edges in the window; then J contains the wheel's share
J_wheel * (r/r_wheel)^2) and "wheel lifted". Result 2026-11-29: CELL_INERTIA_KGM2 in config.h
(1.82, wheel lifted) against the calculated drum 1.x value 1.94 (DRUM_INERTIA_KGM2, removed 2026-12-21).

Reads data/sd/vmrr/*/raw_*.csv and the .json next to it, writes nothing.
    python3 analysis/j_from_ramps.py [run dir ...]
"""
import bisect, glob, json, math, os, statistics, sys

ROOT = os.path.join(os.path.dirname(__file__), "..", "data", "sd", "vmrr")
BIN_S = 0.1           # torque and speed averaged into bins of this length
PRE_S, POST_S = 3.0, 8.0   # window around the target change
MIN_DTARGET = 5.0     # km/h: only real plateau changes
RAMP_FROM_S, RAMP_TO_S = 1.0, 4.0   # the ramp span used, after the target change
MIN_ALPHA = 0.3       # rad/s^2: only real ramps


def load(raw):
    meta = json.load(open(raw[:-4] + ".json"))
    st, cal = meta["setup"], meta["calibration"]
    npc, arm, tare = cal["loadcell_n_per_count"], st["torque_arm_m"], cal["tare_offset_counts"]
    U, mpr = st["drum_circumference_m"], st["marks_per_rev"]
    T, D, W, C = [], [], [], []
    with open(raw) as f:
        for l in f:
            c = l[0]
            if c not in "TDWC":
                continue
            p = l.rstrip("\n").split(",")
            try:
                t = int(p[1]) / 1e6
                if c == "T": T.append((t, (int(p[2]) - tare) * npc * arm))
                elif c == "D" and p[2] == "0": D.append(t)
                elif c == "W" and p[2] == "0": W.append(t)
                elif c == "C": C.append((t, float(p[2])))
            except (ValueError, IndexError):
                pass
    T.sort(); D.sort(); W.sort(); C.sort()
    # With the intermediate magnet (config.h MARK_PATTERN_INDEX) a revolution has mpr + 1 edges,
    # two of them half spaced; the .json only states mpr. About 2 of 9 intervals short -> +1.
    iv = sorted(b - a for a, b in zip(D, D[1:]) if b > a)
    if iv:
        med = iv[len(iv) // 2]
        if sum(1 for x in iv if x < 0.7 * med) / len(iv) > 0.15:
            mpr += 1
    return T, D, W, C, (U, mpr), U / (2 * math.pi)


def series(T, D, step, t0, t1):
    """Binned M, v (m/s) and dw/dt on a grid t0..t1."""
    n = int((t1 - t0) / BIN_S)
    if n < 10:
        return None
    ts = [t0 + (i + 0.5) * BIN_S for i in range(n)]
    M = []
    for i in range(n):
        a, b = bisect.bisect_left(T, (t0 + i * BIN_S,)), bisect.bisect_left(T, (t0 + (i + 1) * BIN_S,))
        M.append(statistics.fmean(x[1] for x in T[a:b]) if b > a else float("nan"))
    # speed per revolution, then interpolated onto the grid
    i0, i1 = bisect.bisect_left(D, t0 - 2), bisect.bisect_right(D, t1 + 2)
    e = D[i0:i1]
    if len(e) < 3 * step[1]:
        return None
    # the marks are not evenly spaced (pattern for the index, raw logs have no I edges):
    # speed over one whole revolution, mpr mark edges, centred
    U, mpr = step
    vt = [((e[k] + e[k + mpr]) / 2, U / (e[k + mpr] - e[k])) for k in range(len(e) - mpr) if e[k + mpr] > e[k]]
    vx = [x[0] for x in vt]
    def v_at(t):
        k = bisect.bisect_left(vx, t)
        if k <= 0 or k >= len(vt): return float("nan")
        (ta, va), (tb, vb) = vt[k - 1], vt[k]
        return va + (vb - va) * (t - ta) / (tb - ta)
    V = [v_at(t) for t in ts]
    return ts, M, V


def lstsq3(rows):
    """Least squares y = a + b x1 + c x2; returns c and its standard error."""
    import itertools
    n = len(rows)
    X = [[1.0, r[1], r[2]] for r in rows]; y = [r[0] for r in rows]
    A = [[sum(X[k][i] * X[k][j] for k in range(n)) for j in range(3)] for i in range(3)]
    bvec = [sum(X[k][i] * y[k] for k in range(n)) for i in range(3)]
    # invert 3x3
    m = A
    det = (m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
           + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]))
    if abs(det) < 1e-12:
        return float("nan"), float("nan")
    inv = [[(m[(j + 1) % 3][(i + 1) % 3] * m[(j + 2) % 3][(i + 2) % 3] - m[(j + 1) % 3][(i + 2) % 3] * m[(j + 2) % 3][(i + 1) % 3]) / det
            for j in range(3)] for i in range(3)]
    beta = [sum(inv[i][j] * bvec[j] for j in range(3)) for i in range(3)]
    res = [y[k] - sum(beta[i] * X[k][i] for i in range(3)) for k in range(n)]
    s2 = sum(r * r for r in res) / max(1, n - 3)
    return beta[2], math.sqrt(s2 * inv[2][2])


def windows(raw):
    """Step estimate per upward plateau change: torque before the change (drum steady) against
    torque during the ramp, divided by the ramp's angular acceleration (line fit of v over the
    same span). The loss curve rises a little with v over the span; that share is taken out with
    the slope of M over v before the change being unknown, so it is bounded instead: the ramp
    span covers only a few km/h (reported)."""
    T, D, W, C, step, r = load(raw)
    out = []
    last = None
    for t, tg in C:
        if last is not None and tg - last >= MIN_DTARGET and last > 1.0:
            s = series(T, D, step, t - PRE_S, t + POST_S)
            if s:
                ts, M, V = s
                pre = [(m, v) for x, m, v in zip(ts, M, V) if t - PRE_S <= x < t - 0.3 and not (math.isnan(m) or math.isnan(v))]
                ramp = [(x, m, v) for x, m, v in zip(ts, M, V) if t + RAMP_FROM_S <= x < t + RAMP_TO_S and not (math.isnan(m) or math.isnan(v))]
                if len(pre) > 10 and len(ramp) > 10:
                    xm = statistics.fmean(x for x, _, _ in ramp)
                    vm = statistics.fmean(v for _, _, v in ramp)
                    sxx = sum((x - xm) ** 2 for x, _, _ in ramp)
                    a_ms2 = sum((x - xm) * (v - vm) for x, _, v in ramp) / sxx
                    alpha = a_ms2 / r
                    dM = statistics.fmean(m for _, m, _ in ramp) - statistics.fmean(m for m, _ in pre)
                    dv = (vm - statistics.fmean(v for _, v in pre)) * 3.6
                    if alpha > MIN_ALPHA:
                        wheel = bisect.bisect_right(W, t + POST_S) - bisect.bisect_left(W, t - PRE_S) > 3
                        out.append((t, last, tg, dM / alpha, alpha, dv, wheel))
        last = tg
    return out


def main():
    dirs = sys.argv[1:] or sorted(glob.glob(os.path.join(ROOT, "*")))
    allw = {True: [], False: []}
    for d in dirs:
        for raw in glob.glob(os.path.join(d, "raw_*.csv")):
            for t, a, b, J, al, dv, wheel in windows(raw):
                allw[wheel].append(J)
                print(f"{os.path.basename(d)[-30:]:30s} t={t:7.1f} s  {a:5.1f} -> {b:5.1f} km/h  alpha {al:4.2f} rad/s^2  "
                      f"dv {dv:4.1f} km/h  J = {J:6.3f}  {'wheel turning' if wheel else 'wheel lifted'}")
    for wheel, v in allw.items():
        if v:
            q = statistics.quantiles(v, n=4) if len(v) > 3 else [min(v), statistics.median(v), max(v)]
            print(f"{'wheel turning' if wheel else 'wheel lifted'}: n={len(v)}  median {statistics.median(v):.3f}  "
                  f"quartiles {q[0]:.3f} .. {q[-1]:.3f} kg m^2")


if __name__ == "__main__":
    main()
