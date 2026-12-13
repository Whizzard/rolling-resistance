#!/usr/bin/env python3
"""Upload API of vmrr.de (2026-11-30): the stand pushes every completed run, the server builds
report.pdf and the zip and publishes it at once under /logs/<id> (no approval step, builder
2026-11-30). Chart and list on vmrr.de read the run directories by themselves (runs.js).

  PUT  /api/runs/<id>/<file>    one file of the run into the inbox (protocol.md, points.csv, raw_*)
  POST /api/runs/<id>/publish   tools/build_run.sh on the inbox, then move to /logs/<id>

Both answer 409 when /logs/<id> (or a hidden one, see /admin) already exists: a run published by
hand (tools/publish_run.sh, possibly re-evaluated) is never overwritten, a hidden run never comes
back by itself, and the stand counts the run as done.

  GET  /admin                   list of published and hidden runs (HTTP Basic, user "admin",
                                password in ADMIN_FILE; the builder's keychain holds it)
  GET  /admin/stats[/all]       access statistics, goaccess HTML of tools/vmrr_monitor (14 days
                                with full IPs, or every archived day with shortened IPs)
  POST /admin/<hide|show|delete>  form field id: hide moves the run to HIDDEN (not served, gone
                                from list and chart), show moves it back, delete removes it;
                                optional field back=/logs/<id> returns to the report instead of /admin
  GET  /admin/me                200 with a valid login, else 204 -- never asks for one (2026-12-03:
                                the report page shows its hide/show button only to the admin)
  GET  /admin/hidden/<id>[/<file>]  a hidden run's files for the report page, the bare id lists them
                                as nginx's autoindex JSON does

Parts list (2026-12-13, builder): vmrr.de owns tires, tubes, rims, hubs and wheels (parts.py); the
stand pulls them as PARTS_PATH over plain HTTP (profiles.h) and offers only complete wheels, or
"Unknown" with the ETRTO alone.

  GET  /api/parts               the list as JSON (public: it is public as PARTS_PATH anyway)
  GET  /admin/parts             the list as forms
  POST /admin/parts             form: op=set|del, list=T|U|R|H|P, old=<name> (P: tire, tube, rim, hub
                                TAB separated; empty = new entry) and the fields of parts.py
  POST /admin/assign            form: id=<pending run>, wheel=<index of the wheel>: the run of an
                                unknown wheel gets that wheel, is evaluated with its mass and J
                                (report_pdf --wheel-kg, --j-wheel), renamed to the id the stand would
                                have given it and published
A run whose tire is UNKNOWN_TIRE goes to PENDING on upload instead of /logs: not served, listed in
/admin until a wheel is assigned. A published run that measured its wheel model (spin-down in the
run) gives it to its wheel in the list.

Auth: "Authorization: Bearer <token>", the token in TOKEN_FILE equals UPLOAD_TOKEN in the
firmware's secrets.h. Python 3.9 standard library only (AlmaLinux 9). Listens on localhost,
nginx forwards /api/ (sites/vmrr.de/vmrr-de.conf in the hosts repo).
"""

import base64
import calendar
import hmac
import html
import json
import mimetypes
import http.server
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import urllib.parse

import parts as partslib

ROOT = pathlib.Path(__file__).resolve().parent.parent.parent   # repo layout under /opt/vmrr
LOGS = pathlib.Path(os.environ.get("VMRR_LOGS", "/var/www/vmrr/logs"))
INBOX = pathlib.Path(os.environ.get("VMRR_INBOX", "/var/www/vmrr-inbox"))   # same file system as LOGS: rename
TOKEN_FILE = os.environ.get("VMRR_TOKEN_FILE", "/etc/vmrr-api.token")
ADMIN_FILE = os.environ.get("VMRR_ADMIN_FILE", "/etc/vmrr-admin.secret")
HIDDEN = pathlib.Path(os.environ.get("VMRR_HIDDEN", "/var/www/vmrr-hidden"))   # same file system: rename
ORIGIN = "https://vmrr.de"
STATS = pathlib.Path(os.environ.get("VMRR_STATS_HTML", "/var/lib/vmrr-stats/html"))   # tools/vmrr_monitor
PORT = int(os.environ.get("VMRR_API_PORT", "8091"))
CHUNK = 1 << 16   # read/write block, not a limit
PENDING = pathlib.Path(os.environ.get("VMRR_PENDING", "/var/www/vmrr-pending"))   # same file system: rename
PARTS_FILE = os.environ.get("VMRR_PARTS", "/var/lib/vmrr/parts.tsv")
WEBROOT = pathlib.Path(os.environ.get("VMRR_WEBROOT", "/var/www/vmrr"))
CALC = ROOT / "tools/vmrr_api/calc_cli"
REPORT = ROOT / "tools/report_pdf/report_pdf"
LOCK = threading.Lock()   # parts list and pending runs: one change at a time


def _cfg(name):
    """A constant from firmware/src/config.h (deployed along), so the server carries no copies."""
    src = (ROOT / "firmware/src/config.h").read_text()
    m = re.search(r"\b" + name + r"\s*=\s*([0-9]+)(?:UL)?(?:\s*<<\s*([0-9]+))?", src)
    return int(m.group(1)) << int(m.group(2) or 0)


def _cfgs(name):
    """A string constant from config.h."""
    m = re.search(r"\b" + name + r'\[\]\s*=\s*"([^"]*)"', (ROOT / "firmware/src/config.h").read_text())
    return m.group(1)


MAX_BYTES = _cfg("UPLOAD_MAX_BYTES")
UNKNOWN_TIRE = _cfgs("UNKNOWN_TIRE")
PARTS_PUBLIC = WEBROOT / _cfgs("PARTS_PATH").lstrip("/")
ID_RE = re.compile(r"^[a-z0-9-]{1,%d}$" % (_cfg("RUN_ID_LEN") - 1))
FILE_RE = re.compile(r"^(protocol\.md|points\.csv|note\.md|raw_[a-z0-9-]+\.(csv|json|md))$")
PATH_RE = re.compile(r"^/api/runs/([^/]+)/([^/]+)$")


def token():
    return pathlib.Path(TOKEN_FILE).read_text().strip()


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"   # keep-alive: the stand sends all files over one TLS connection
    server_version = "vmrr-api"

    def reply(self, code, text):
        body = (text + "\n").encode()
        self.send_response(code)
        self.send_header("Content-Type", "text/plain; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def drain(self, n):
        while n > 0:
            got = self.rfile.read(min(CHUNK, n))
            if not got:
                break
            n -= len(got)

    def route(self):
        """(id, name) or None after replying. Reads nothing of the body."""
        auth = self.headers.get("Authorization", "")
        if not auth.startswith("Bearer ") or not hmac.compare_digest(auth[7:].strip().encode(), token().encode()):
            return self.reply(401, "token")
        m = PATH_RE.match(self.path)
        if not m or not ID_RE.match(m.group(1)):
            return self.reply(404, "path")
        if any((w / m.group(1)).exists() for w in (LOGS, HIDDEN, PENDING)):
            return self.reply(409, "exists")
        return m.group(1), m.group(2)

    def do_PUT(self):
        n = int(self.headers.get("Content-Length") or -1)
        r = self.route()
        if not r:
            self.drain(max(n, 0))
            return
        rid, name = r
        if not FILE_RE.match(name):
            self.drain(max(n, 0))
            return self.reply(400, "file name")
        if not 0 <= n <= MAX_BYTES:
            self.close_connection = True
            return self.reply(413, "size")
        d = INBOX / rid
        d.mkdir(parents=True, exist_ok=True)
        part = d / (name + ".part")
        left = n
        with open(part, "wb") as f:
            while left:
                got = self.rfile.read(min(CHUNK, left))
                if not got:
                    break
                f.write(got)
                left -= len(got)
        if left:
            part.unlink()
            self.close_connection = True
            return self.reply(400, "short body")
        part.replace(d / name)
        self.reply(200, "ok")

    # ---- /admin (2026-11-30): hide, show or delete runs by hand

    def admin_ok(self):
        if self.admin_login():
            return True
        body = b"login\n"
        self.send_response(401)
        self.send_header("WWW-Authenticate", 'Basic realm="vmrr.de admin", charset="UTF-8"')
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)
        return False

    def admin_login(self):
        auth = self.headers.get("Authorization", "")
        try:
            user, _, pw = base64.b64decode(auth[6:]).decode().partition(":") if auth.startswith("Basic ") else ("", "", "")
        except ValueError:
            user, pw = "", ""
        secret = pathlib.Path(ADMIN_FILE).read_text().strip()
        return user == "admin" and hmac.compare_digest(pw.encode(), secret.encode())

    def send_body(self, body, ctype):
        self.send_response(200)
        self.send_header("Content-Type", ctype)
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def hidden_get(self, rest):
        rid, _, name = rest.partition("/")
        d = HIDDEN / rid if (HIDDEN / rid).is_dir() else PENDING / rid   # a pending run is looked at the same way
        if not ID_RE.match(rid) or not d.is_dir():
            return self.reply(404, "id")
        if not name:
            items = [{"name": p.name, "type": "directory" if p.is_dir() else "file"} for p in sorted(d.iterdir())]
            return self.send_body(json.dumps(items).encode(), "application/json")
        if not FILE_RE.match(name) or not (d / name).is_file():
            return self.reply(404, "file")
        ctype = mimetypes.guess_type(name)[0] or "application/octet-stream"
        if ctype.startswith("text/"):
            ctype += "; charset=utf-8"
        self.send_body((d / name).read_bytes(), ctype)

    def runs(self, where):
        out = []
        for d in sorted(where.iterdir()) if where.exists() else []:
            if not d.is_dir():
                continue
            tire = ""
            try:
                for line in (d / "protocol.md").read_text(errors="replace").splitlines():
                    if line.startswith("Tire: "):
                        tire = line.split(" · ")[0][6:]
                        break
            except OSError:
                pass
            out.append((d.name, tire))
        return out

    def send_page(self, title, body):
        page = f"""<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><meta name="robots" content="noindex">
<title>{html.escape(title)}</title><style>
body{{font:15px system-ui,sans-serif;margin:16px;max-width:1100px}} table{{border-collapse:collapse;width:100%}}
td,th{{padding:6px 8px;border-bottom:1px solid #ddd;vertical-align:middle;text-align:left}} td:first-child{{word-break:break-all}}
button{{font:inherit;padding:4px 10px}} .del{{color:#b00}} h2{{margin-top:28px}} input,select{{font:inherit;width:100%;box-sizing:border-box}}
.err{{color:#b00;font-weight:600}} .sub{{color:#666;font-size:13px}} form.row{{display:contents}}
</style></head><body>{body}</body></html>"""
        self.send_body(page.encode(), "text/html; charset=utf-8")

    # ---- parts list (2026-12-13)

    def parts_page(self, err):
        P = partslib.Parts(PARTS_FILE)
        e = html.escape
        out = ['<h1>vmrr.de parts</h1><p><a href="/admin">Runs</a> · the stand pulls this list '
               f'(<a href="{e(_cfgs("PARTS_PATH"))}">{e(_cfgs("PARTS_PATH"))}</a>) and offers the complete wheels.</p>']
        if err:
            out.append(f'<p class="err">{e(err)}</p>')
        hdr = {"name": "Name", "etrto": "ETRTO", "maker": "Maker", "model": "Model", "material": "Material",
               "width": "Inner width mm", "bsd": "Bead seat mm", "spokes": "Spokes", "axle": "Axle", "brake": "Brake",
               "drive": "Drive wheel (1/0)", "colour": "Colour"}

        def form(fid, lst, old, op="set"):
            return (f'<form id="{fid}" method="post" action="/admin/parts"><input type="hidden" name="list" value="{lst}">'
                    f'<input type="hidden" name="old" value="{e(old)}"><input type="hidden" name="op" value="{op}"></form>')

        def inp(fid, name, val):
            return f'<input form="{fid}" name="{name}" value="{e(val)}">'

        for tag, title in partslib.LISTS.items():
            names = partslib.FIELDS[tag]
            out.append(f'<h2 id="{tag}">{title}</h2><table><tr>' + "".join(f"<th>{hdr[n]}</th>" for n in names) + "<th></th><th></th></tr>")
            for i, d in enumerate(P.items[tag] + [None]):
                fid, dfid = f"{tag}{i}", f"{tag}{i}d"
                cells = "".join(f"<td>{inp(fid, n, d[n] if d else '')}</td>" for n in names)
                btn = f'<button form="{fid}">{"Save" if d else "Add"}</button>'
                dl = (f'<button form="{dfid}" class="del">Delete</button>' if d else "")
                out.append(f"<tr>{cells}<td>{btn}</td><td>{dl}</td></tr>")
                out.append(form(fid, tag, d["name"] if d else "") + (form(dfid, tag, d["name"], "del") if d else ""))
            out.append("</table>")
        out.append('<h2 id="P">Wheels</h2><p class="sub">J_wheel from the bifilar pendulum readings (calc/bifilar.h). '
                   "The wheel model (A1, B1, circumference) comes from the runs.</p><table><tr><th>Tire</th><th>Tube</th><th>Rim</th>"
                   "<th>Hub</th><th>Mass kg</th><th>Bifilar spacing mm</th><th>length mm</th><th>n</th><th>time s</th><th>J kg·m²</th>"
                   "<th>Model</th><th></th><th></th></tr>")
        for i, w in enumerate(P.wheels + [None]):
            fid, dfid = f"P{i}", f"P{i}d"
            key = "\t".join(P.wheel_key(w)) if w else ""

            def sel(k, tag):
                cur = w[k] if w else ""
                opts = "".join(f'<option{" selected" if partslib.same(d["name"], cur) else ""}>{e(d["name"])}</option>' for d in P.items[tag])
                return f'<select form="{fid}" name="{k}"><option></option>{opts}</select>'
            cells = "".join(f"<td>{sel(k, t)}</td>" for k, t in zip(partslib.P_KEY, "TURH"))
            cells += "".join(f"<td>{inp(fid, k, w[k] if w else '')}</td>" for k in ("m", "bif_d", "bif_l", "bif_n", "bif_t"))
            miss = P.missing(w) if w else []
            model = (f'{e(w["a1"])} / {e(w["b1"])}, U {e(w["u"])} m<br><span class="sub">{e(w["run"])}</span>' if w and w["a1"] else "—")
            if miss:
                model += f'<br><span class="err">missing: {e(", ".join(miss))}</span>'
            out.append(f'<tr>{cells}<td>{e(w["j"]) if w and w["j"] else "estimated"}</td><td>{model}</td>'
                       f'<td><button form="{fid}">{"Save" if w else "Add"}</button></td>'
                       f'<td>{f"<button form={chr(34)}{dfid}{chr(34)} class={chr(34)}del{chr(34)}>Delete</button>" if w else ""}</td></tr>')
            out.append(form(fid, "P", key) + (form(dfid, "P", key, "del") if w else ""))
        out.append("</table>")
        self.send_page("vmrr parts", "".join(out))

    def bifilar(self, w):
        vals = [w.get(k, "") for k in ("m", "bif_d", "bif_l", "bif_n", "bif_t")]
        if not all(vals):
            return ""
        try:
            return subprocess.run([str(CALC), "bifilar"] + vals, capture_output=True, text=True, check=True).stdout.strip()
        except (OSError, subprocess.CalledProcessError):
            return ""

    @staticmethod
    def stale(w, new):
        a = [w.get("j") or "nan", new.get("j") or "nan", w.get("m") or "nan", new.get("m") or "nan"]
        try:
            return subprocess.run([str(CALC), "stale"] + a, capture_output=True, text=True, check=True).stdout.strip() == "1"
        except (OSError, subprocess.CalledProcessError):
            return True   # in doubt the model goes: the next run measures it

    def parts_post(self, form):
        q = {k: v[0] for k, v in urllib.parse.parse_qs(form, keep_blank_values=True).items()}
        op, lst, old = q.get("op", ""), q.get("list", ""), q.get("old", "")
        with LOCK:
            P = partslib.Parts(PARTS_FILE)
            if lst == "P":
                key = tuple(old.split("\t")) if old else None
                if key is not None and len(key) != 4:
                    return "bad wheel"
                if op == "del":
                    why = P.remove_wheel(key)
                else:
                    for k in ("m", "bif_d", "bif_l", "bif_n", "bif_t"):
                        v = q.get(k, "").replace(",", ".").strip()
                        try:
                            if v and float(v) <= 0:
                                return k + " must be positive"
                        except ValueError:
                            return k + " is no number"
                        q[k] = v
                    q["j"] = self.bifilar(q)
                    if all(q.get(k) for k in ("bif_d", "bif_l", "bif_n", "bif_t")) and not q["j"]:
                        return "bifilar readings give no plausible J"
                    why = P.set_wheel(key, q, self.stale)
            elif lst in partslib.FIELDS:
                why = P.remove_item(lst, old) if op == "del" else P.set_item(lst, old, q)
            else:
                return "list"
            if why:
                return why
            P.save(PARTS_PUBLIC)
        sys.stderr.write(f"parts {op} {lst} {old!r}\n")
        return ""

    # ---- runs of an unknown wheel (2026-12-13)

    @staticmethod
    def proto_field(text, key):
        for line in text.splitlines():
            if line.startswith("Tire: "):
                for part in line.split(" · "):
                    if part.startswith(key):
                        return part[len(key):].strip()
        return ""

    @staticmethod
    def run_epoch(rid):
        m = re.search(r"-(\d{4})-(\d\d)-(\d\d)-(\d\d)(\d\d)$", rid)
        return calendar.timegm(tuple(int(x) for x in m.groups()) + (0, 0, 0, 0)) if m else 0

    @staticmethod
    def parts_line(P, w):
        """The parts as the stand writes them at the head of protocol.md (run_report.cpp writeMd)."""
        t, u, r, h = (P.find(k, w[n]) for k, n in zip("TURH", partslib.P_KEY))
        drive = {"1": ", drive wheel", "0": ", no drive"}.get(h["drive"], "")
        s = (f'Tire: {w["tire"]} · ETRTO: {t["etrto"]} · Tube: {w["tube"]} · Rim: {w["rim"]} · Hub: {w["hub"]} '
             f'({h["spokes"]} spokes, {h["axle"]}, brake {h["brake"]}{drive}{", " + h["colour"] if h["colour"] else ""})')
        if u["material"]:
            s += f' · tube material {u["material"]}'
        return s + f' · rim inner width {r["width"]} mm, BSD {r["bsd"]} mm'

    def learn_model(self, d, rid):
        """A run that measured its wheel model hands it to its wheel in the parts list."""
        text = (d / "protocol.md").read_text(errors="replace")
        m = re.search(r"^\| A1 / B1 / J_wheel \| ([0-9.]+) / ([0-9.]+) / [0-9.]+ kg·m² \| pre-run of this run", text, re.M)
        u = re.search(r"^\| Wheel circumference \| ([0-9.]+) m", text, re.M)
        if not m or not u:
            return
        k = re.search(r"^Pressure series \S+: pressure (\d+)", text, re.M)
        if k and k.group(1) != "1":   # later pressures share the first one's model; their circumference is the lower pressure's
            return
        names = [self.proto_field(text, k) for k in ("Tire: ", "Tube: ", "Rim: ", "Hub: ")]
        names[3] = names[3].split(" (")[0]
        with LOCK:
            P = partslib.Parts(PARTS_FILE)
            w = P.find_wheel(*names)
            if w and P.set_model(w, m.group(1), m.group(2), u.group(1), self.proto_field(text, "Pressure cold:").split(" ")[0], rid, self.run_epoch(rid)):
                P.save(PARTS_PUBLIC)
                sys.stderr.write(f"model of {rid} into the parts list\n")

    def assign(self, rid, idx):
        """Give a pending run its wheel, evaluate, rename and publish it. "" or why not."""
        src = PENDING / rid
        if not src.is_dir():
            return "no such pending run"
        with LOCK:
            P = partslib.Parts(PARTS_FILE)
            if not 0 <= idx < len(P.wheels):
                return "no such wheel"
            w = P.wheels[idx]
            miss = P.missing(w)
            if miss:
                return "wheel incomplete: " + ", ".join(miss)
            text = (src / "protocol.md").read_text()
            etrto = P.find("T", w["tire"])["etrto"]
            if self.proto_field(text, "ETRTO: ") != etrto:
                return f"ETRTO differs: run {self.proto_field(text, 'ETRTO: ')}, wheel {etrto}"
            epoch = self.run_epoch(rid)
            new = subprocess.run([str(CALC), "runid", w["tire"], etrto, str(epoch)], capture_output=True, text=True, check=True).stdout.strip()
            if not ID_RE.match(new) or any((x / new).exists() for x in (LOGS, HIDDEN, PENDING, INBOX)):
                return "id taken: " + new
            work = INBOX / new
            shutil.copytree(src, work)
            for f in work.iterdir():
                if f.name in ("report.pdf", "revision.md") or f.suffix == ".zip":
                    f.unlink()
            lines = []
            for line in text.splitlines():
                if line.startswith("# Measurement run "):
                    line = "# Measurement run " + new
                elif line.startswith("Tire: "):
                    line = self.parts_line(P, w) + line[line.index(" · Wheel mass"):]
                elif line.startswith("Online: "):
                    line = line.replace(rid, new)
                lines.append(line)
            lines.insert(3, f"Parts entered on vmrr.de after the run (run {rid} of an unknown wheel).  ")
            (work / "protocol.md").write_text("\n".join(lines) + "\n")
            model = None
            try:
                if "## Result per plateau" in text:
                    with tempfile.NamedTemporaryFile("r", suffix=".txt") as mo:
                        args = [str(REPORT), str(work), "--id", new, "--wheel-kg", w["m"], "--revision", str(work / "revision.md"),
                                "--model-out", mo.name, "--out", str(work / "report.pdf")]
                        if w["j"]:
                            args += ["--j-wheel", w["j"], "--j-src", "measured: entered on vmrr.de"]
                        subprocess.run(args, capture_output=True, text=True, check=True)
                        model = mo.read().split()
                subprocess.run([str(ROOT / "tools/build_run.sh"), str(work), new], capture_output=True, text=True, check=True)
            except subprocess.CalledProcessError as ex:
                shutil.rmtree(work)
                return "evaluation failed: " + ((ex.stderr or "").strip().splitlines() or ["?"])[-1][:120]
            for f in work.iterdir():
                f.chmod(0o644)
            work.chmod(0o755)
            work.rename(LOGS / new)
            shutil.rmtree(src)
            if model and "pre-run of this run" in text:
                P.set_model(w, model[0], model[1], model[2], model[4], new, epoch, rid)
                P.save(PARTS_PUBLIC)
        sys.stderr.write(f"assigned {rid} -> {new}\n")
        return ""

    def do_GET(self):
        path = self.path.split("?")[0].rstrip("/")
        if path == "/admin/me":
            if self.admin_login():
                return self.send_body(b"admin\n", "text/plain; charset=utf-8")
            self.send_response(204)
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            return
        if path == "/api/parts":
            P = partslib.Parts(PARTS_FILE)
            js = {partslib.LISTS[t].lower(): P.items[t] for t in partslib.FIELDS}
            js["wheels"] = [dict(w, missing=P.missing(w)) for w in P.wheels]
            return self.send_body(json.dumps(js, ensure_ascii=False).encode(), "application/json; charset=utf-8")
        if path == "/admin/parts":
            err = (urllib.parse.parse_qs(self.path.partition("?")[2]).get("err") or [""])[0]
            return self.parts_page(err) if self.admin_ok() else None
        if path.startswith("/admin/hidden/"):
            return self.hidden_get(path[len("/admin/hidden/"):]) if self.admin_ok() else None
        stats = {"/admin/stats": "recent.html", "/admin/stats/all": "all.html"}.get(path)
        if path != "/admin" and not stats:
            return self.reply(404, "path")
        if not self.admin_ok():
            return
        if stats:
            try:
                body = (STATS / stats).read_bytes()
            except OSError:
                return self.reply(404, "no report yet")
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            return self.wfile.write(body)

        def rows(items, act, label):
            return "".join(
                f'<tr><td><a href="/logs/{html.escape(i)}">{html.escape(i)}</a></td><td>{html.escape(t)}</td>'
                f'<td><form method="post" action="/admin/{act}"><input type="hidden" name="id" value="{html.escape(i)}">'
                f'<button>{label}</button></form></td>'
                f'<td><form method="post" action="/admin/delete" onsubmit="return confirm(\'Delete {html.escape(i)} for good?\')">'
                f'<input type="hidden" name="id" value="{html.escape(i)}"><button class="del">Delete</button></form></td></tr>'
                for i, t in items)
        page = f"""<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><meta name="robots" content="noindex">
<title>vmrr admin</title><style>
body{{font:15px system-ui,sans-serif;margin:16px;max-width:900px}} table{{border-collapse:collapse;width:100%}}
td{{padding:6px 8px;border-bottom:1px solid #ddd;vertical-align:middle}} td:first-child{{word-break:break-all}}
button{{font:inherit;padding:4px 10px}} .del{{color:#b00}} h2{{margin-top:28px}}
</style></head><body><h1>vmrr.de runs</h1>
<p><a href="/admin/parts">Parts and wheels</a> · access statistics: <a href="/admin/stats">14 days</a> · <a href="/admin/stats/all">all</a></p>
{{err}}<h2>Waiting for the wheel</h2><p>Runs of an unknown wheel: not public until a wheel of the parts list is assigned.</p><table>{self.pending_rows()}</table>
<h2>Published</h2><table>{rows(self.runs(LOGS), "hide", "Hide")}</table>
<h2>Hidden</h2><table>{rows(self.runs(HIDDEN), "show", "Show")}</table>
</body></html>"""
        err = (urllib.parse.parse_qs(self.path.partition("?")[2]).get("err") or [""])[0]
        page = page.replace("{err}", f'<p class="err">{html.escape(err)}</p>' if err else "")
        body = page.encode()
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def pending_rows(self):
        P = partslib.Parts(PARTS_FILE)
        out = []
        for d in sorted(PENDING.iterdir()) if PENDING.exists() else []:
            if not d.is_dir():
                continue
            try:
                et = self.proto_field((d / "protocol.md").read_text(errors="replace"), "ETRTO: ")
            except OSError:
                et = ""
            i = html.escape(d.name)
            opts = "".join(f'<option value="{k}">{html.escape(" · ".join(P.wheel_key(w)))}</option>'
                           for k, w in enumerate(P.wheels)
                           if not P.missing(w) and (P.find("T", w["tire"]) or {}).get("etrto") == et)
            out.append(f'<tr><td><a href="/logs/{i}">{i}</a></td><td>{html.escape(et)}</td>'
                       f'<td><form method="post" action="/admin/assign"><input type="hidden" name="id" value="{i}">'
                       f'<select name="wheel">{opts}</select> <button>Publish</button></form>'
                       f'{"" if opts else "<span class=sub>no complete wheel with this ETRTO: <a href=/admin/parts>add it</a></span>"}</td>'
                       f'<td><form method="post" action="/admin/delete" onsubmit="return confirm(\'Delete {i} for good?\')">'
                       f'<input type="hidden" name="id" value="{i}"><button class="del">Delete</button></form></td></tr>')
        return "".join(out)

    def redirect(self, where):
        self.send_response(303)
        self.send_header("Location", where)
        self.send_header("Content-Length", "0")
        self.end_headers()

    def admin_post(self, what, form):
        if not self.admin_ok():
            return
        # Same-origin only: a foreign page must not trigger hide/delete with the stored login.
        if self.headers.get("Origin", ORIGIN) != ORIGIN:
            return self.reply(403, "origin")
        if what == "parts":
            why = self.parts_post(form)
            lst = (urllib.parse.parse_qs(form).get("list") or [""])[0]
            return self.redirect("/admin/parts" + ("?err=" + urllib.parse.quote(why) if why else "") + "#" + urllib.parse.quote(lst))
        if what == "assign":
            q = urllib.parse.parse_qs(form)
            rid = (q.get("id") or [""])[0]
            try:
                idx = int((q.get("wheel") or [""])[0])
            except ValueError:
                idx = -1
            why = self.assign(rid, idx) if ID_RE.match(rid) else "id"
            return self.redirect("/admin" + ("?err=" + urllib.parse.quote(why) if why else ""))
        rid = (urllib.parse.parse_qs(form).get("id") or [""])[0]
        if not ID_RE.match(rid):
            return self.reply(400, "id")
        src = {"hide": LOGS, "show": HIDDEN, "delete": None}.get(what, False)
        if src is False:
            return self.reply(404, "path")
        if what == "delete":
            for where in (LOGS, HIDDEN, PENDING):
                if (where / rid).is_dir():
                    shutil.rmtree(where / rid)
        elif (src / rid).is_dir():
            dst = HIDDEN if what == "hide" else LOGS
            dst.mkdir(parents=True, exist_ok=True)
            (src / rid).rename(dst / rid)
        sys.stderr.write(f"admin {what} {rid}\n")
        back = (urllib.parse.parse_qs(form).get("back") or [""])[0]
        self.send_response(303)
        self.send_header("Location", back if back == "/logs/" + rid else "/admin")
        self.send_header("Content-Length", "0")
        self.end_headers()

    def do_POST(self):
        n = int(self.headers.get("Content-Length") or 0)
        if self.path.startswith("/admin/"):
            form = self.rfile.read(n).decode(errors="replace") if 0 < n < 4096 else ""
            return self.admin_post(self.path[7:], form)
        self.drain(n)
        r = self.route()
        if not r:
            return
        rid, what = r
        if what != "publish":
            return self.reply(404, "path")
        d = INBOX / rid
        p = subprocess.run([str(ROOT / "tools/build_run.sh"), str(d), rid], capture_output=True, text=True)
        if p.returncode:
            sys.stderr.write(f"build {rid}: {p.stderr}\n")
            return self.reply(422, (p.stderr.strip().splitlines() or ["build failed"])[-1][:60])
        for f in d.iterdir():
            f.chmod(0o644)
        d.chmod(0o755)
        if any((w / rid).exists() for w in (LOGS, HIDDEN, PENDING)):   # published by hand or hidden meanwhile
            shutil.rmtree(d)
            return self.reply(409, "exists")
        tire = self.proto_field((d / "protocol.md").read_text(errors="replace"), "Tire: ")
        if partslib.same(tire, UNKNOWN_TIRE):   # waits for its wheel (/admin), counts as done for the stand
            PENDING.mkdir(parents=True, exist_ok=True)
            d.rename(PENDING / rid)
            sys.stderr.write(f"pending {rid}\n")
            return self.reply(200, f"https://vmrr.de/logs/{rid} (waiting for the wheel)")
        d.rename(LOGS / rid)
        sys.stderr.write(f"published {rid}\n")
        try:
            self.learn_model(LOGS / rid, rid)
        except (OSError, ValueError) as ex:
            sys.stderr.write(f"model of {rid}: {ex}\n")
        self.reply(200, f"https://vmrr.de/logs/{rid}")

    def log_message(self, fmt, *args):
        sys.stderr.write("%s %s\n" % (self.headers.get("X-Real-IP", self.client_address[0]) if self.headers else "-", fmt % args))


def main():
    INBOX.mkdir(parents=True, exist_ok=True)
    HIDDEN.mkdir(parents=True, exist_ok=True)
    PENDING.mkdir(parents=True, exist_ok=True)
    if not PARTS_PUBLIC.exists() and pathlib.Path(PARTS_FILE).exists():
        partslib.Parts(PARTS_FILE).save(PARTS_PUBLIC)
    token()   # fail at start, not at the first upload
    pathlib.Path(ADMIN_FILE).read_text()
    http.server.ThreadingHTTPServer(("127.0.0.1", PORT), Handler).serve_forever()


if __name__ == "__main__":
    main()
