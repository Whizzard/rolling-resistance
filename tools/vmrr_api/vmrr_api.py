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

Auth: "Authorization: Bearer <token>", the token in TOKEN_FILE equals UPLOAD_TOKEN in the
firmware's secrets.h. Python 3.9 standard library only (AlmaLinux 9). Listens on localhost,
nginx forwards /api/ (sites/vmrr.de/vmrr-de.conf in the hosts repo).
"""

import base64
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
import urllib.parse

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


def _cfg(name):
    """A constant from firmware/src/config.h (deployed along), so the server carries no copies."""
    src = (ROOT / "firmware/src/config.h").read_text()
    m = re.search(r"\b" + name + r"\s*=\s*([0-9]+)(?:UL)?(?:\s*<<\s*([0-9]+))?", src)
    return int(m.group(1)) << int(m.group(2) or 0)


MAX_BYTES = _cfg("UPLOAD_MAX_BYTES")
ID_RE = re.compile(r"^[a-z0-9-]{1,%d}$" % (_cfg("RUN_ID_LEN") - 1))
FILE_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,120}$")   # one file name, no path, no dot file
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
        if (LOGS / m.group(1)).exists() or (HIDDEN / m.group(1)).exists():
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
        d = HIDDEN / rid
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

    def do_GET(self):
        path = self.path.split("?")[0].rstrip("/")
        if path == "/admin/me":
            if self.admin_login():
                return self.send_body(b"admin\n", "text/plain; charset=utf-8")
            self.send_response(204)
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            return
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
<p>Access statistics: <a href="/admin/stats">14 days</a> · <a href="/admin/stats/all">all</a></p>
<h2>Published</h2><table>{rows(self.runs(LOGS), "hide", "Hide")}</table>
<h2>Hidden</h2><table>{rows(self.runs(HIDDEN), "show", "Show")}</table>
</body></html>"""
        body = page.encode()
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def admin_post(self, what, form):
        if not self.admin_ok():
            return
        # Same-origin only: a foreign page must not trigger hide/delete with the stored login.
        if self.headers.get("Origin", ORIGIN) != ORIGIN:
            return self.reply(403, "origin")
        rid = (urllib.parse.parse_qs(form).get("id") or [""])[0]
        if not ID_RE.match(rid):
            return self.reply(400, "id")
        src = {"hide": LOGS, "show": HIDDEN, "delete": None}.get(what, False)
        if src is False:
            return self.reply(404, "path")
        if what == "delete":
            for where in (LOGS, HIDDEN):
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
        if (LOGS / rid).exists() or (HIDDEN / rid).exists():   # published by hand or hidden meanwhile
            shutil.rmtree(d)
            return self.reply(409, "exists")
        d.rename(LOGS / rid)
        sys.stderr.write(f"published {rid}\n")
        self.reply(200, f"https://vmrr.de/logs/{rid}")

    def log_message(self, fmt, *args):
        sys.stderr.write("%s %s\n" % (self.headers.get("X-Real-IP", self.client_address[0]) if self.headers else "-", fmt % args))


def main():
    INBOX.mkdir(parents=True, exist_ok=True)
    HIDDEN.mkdir(parents=True, exist_ok=True)
    token()   # fail at start, not at the first upload
    pathlib.Path(ADMIN_FILE).read_text()
    http.server.ThreadingHTTPServer(("127.0.0.1", PORT), Handler).serve_forever()


if __name__ == "__main__":
    main()
