#!/usr/bin/env python3
"""Crr over speed for one pressure series evaluated twice: with the estimated and with a
better J_wheel (2026-12-15). Dashed = estimated J, solid = corrected J, one colour per pressure.
SVG written by hand as in tools/plot_pressure.py, PNG via ImageMagick when it is installed.

    python3 analysis/plot_j_overcomp.py data/2026-12-13-erlkoenig-j/crr.csv docs/img/2026-12-13-erlkoenig-j \
        "GrandPrix Erlkönig 28-406, 2026-12-13"
"""
import csv, shutil, subprocess, sys

COLORS = ["#1f5fa8", "#2a9d8f", "#6a994e", "#e9a03b", "#d1495b", "#7b2d8b"]
W, H = 900, 560
L, R, T, B = 80, 220, 50, 60          # plot margins px

def main(src, out, title=""):
    rows = list(csv.DictReader(l for l in open(src, encoding="utf-8") if not l.startswith("#")))
    series = {}
    for r in rows:
        series.setdefault((r["run"], r["p_tire_bar"], r["j_est_kgm2"]), []).append(r)
    j_est = sorted({k[2] for k in series})
    j_new = "/".join(sorted({r["j_kgm2"] for r in rows}))
    vs = [float(r["v_kmh"]) for r in rows]
    cs = [float(r[k]) for r in rows for k in ("crr_est", "crr_j")]
    vmin, vmax = 0.0, max(vs) + 5
    cmin, cmax = 0.0, (int(max(cs) * 1000) + 1) / 1000
    X = lambda v: L + (v - vmin) / (vmax - vmin) * (W - L - R)
    Y = lambda c: H - B - (c - cmin) / (cmax - cmin) * (H - T - B)
    s = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" font-family="Helvetica,Arial" font-size="14">',
         f'<rect width="{W}" height="{H}" fill="white"/>']
    c = cmin
    while c <= cmax + 1e-9:
        s.append(f'<line x1="{L}" x2="{W-R}" y1="{Y(c):.1f}" y2="{Y(c):.1f}" stroke="#ddd"/>'
                 f'<text x="{L-8}" y="{Y(c)+5:.1f}" text-anchor="end">{c:.3f}</text>')
        c += 0.001
    for v in sorted(set(vs)):
        s.append(f'<line x1="{X(v):.1f}" x2="{X(v):.1f}" y1="{T}" y2="{H-B}" stroke="#eee"/>'
                 f'<text x="{X(v):.1f}" y="{H-B+20}" text-anchor="middle">{v:g}</text>')
    s.append(f'<rect x="{L}" y="{T}" width="{W-L-R}" height="{H-T-B}" fill="none" stroke="#444"/>')
    s.append(f'<text x="{(L+W-R)/2}" y="{H-12}" text-anchor="middle">v (km/h)</text>')
    s.append(f'<text transform="translate(22,{(T+H-B)/2}) rotate(-90)" text-anchor="middle">Crr corr.</text>')
    s.append(f'<text x="{L}" y="30" font-size="17" font-weight="bold">{title}: J_wheel estimated vs. {j_new} kg·m²</text>')
    for i, (key, pts) in enumerate(series.items()):
        col = COLORS[i % len(COLORS)]
        pts.sort(key=lambda r: float(r["v_kmh"]))
        for k, dash in (("crr_est", ' stroke-dasharray="6 5"'), ("crr_j", "")):
            path = " ".join(f'{X(float(r["v_kmh"])):.1f},{Y(float(r[k])):.1f}' for r in pts)
            s.append(f'<polyline points="{path}" fill="none" stroke="{col}" stroke-width="2.2"{dash}/>')
            s += [f'<circle cx="{X(float(r["v_kmh"])):.1f}" cy="{Y(float(r[k])):.1f}" r="3.5" fill="{col}"/>' for r in pts]
        ly = T + 20 + i * 24
        s.append(f'<line x1="{W-R+20}" x2="{W-R+50}" y1="{ly-5}" y2="{ly-5}" stroke="{col}" stroke-width="3"/>'
                 f'<text x="{W-R+58}" y="{ly}">{float(key[1]):.2f} bar</text>')
    ly = T + 20 + len(series) * 24 + 16
    s.append(f'<line x1="{W-R+20}" x2="{W-R+50}" y1="{ly-5}" y2="{ly-5}" stroke="#444" stroke-width="2.2" stroke-dasharray="6 5"/>'
             f'<text x="{W-R+58}" y="{ly}">J est. {"/".join(j_est)}</text>'
             f'<line x1="{W-R+20}" x2="{W-R+50}" y1="{ly+19}" y2="{ly+19}" stroke="#444" stroke-width="2.2"/>'
             f'<text x="{W-R+58}" y="{ly+24}">J {j_new}</text>')
    s.append("</svg>")
    open(out + ".svg", "w", encoding="utf-8").write("\n".join(s))
    if shutil.which("magick"):
        subprocess.run(["magick", "-density", "150", out + ".svg", out + ".png"], check=True)
    print(out + ".svg")

if __name__ == "__main__":
    main(*sys.argv[1:4])
