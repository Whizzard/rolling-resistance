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

Admin login (2026-12-13, auth.py): HTTP Basic (curl), or the session cookie of
Stand revisions (2026-12-22, builder): which revisions the chart legend ticks by default.
  GET  /api/stands              {"state": {"<revision>": "on"|"off"|"obsolete"}, "what": {"en"|"de": {"<revision>":
                                short text of what changed}}} (public; runs.js reads it for the legend)
  GET  /admin/stands            one row per revision of runs.js STAND_REVS, a choice each
  POST /admin/stands            form: s_<revision>=on|off|obsolete
  GET  /admin/login             form for the password manager; POST /admin/login sets the cookie
  GET  /admin/logout            ends the session
  GET  /admin/passkey/login     options for navigator.credentials.get; POST it with the assertion
  GET  /admin/passkey/add       (logged in) options for navigator.credentials.create; POST it with the key
  POST /admin/passkey/remove    form: id
A browser without a login is sent to /admin/login instead of the Basic prompt.

Sitemap (2026-12-26, builder): GET /sitemap.xml lists the site's pages and every published run (none while REPORTS_NOINDEX), lastmod from
the files' mtimes, German alternates as ?lang=de (site.js). Public; robots.txt (hosts repo) points to it.

Report pages (2026-12-26, SEO): GET /logs/ and /logs/<id> serve logs.html with title, description and preview
tags of that run and a short English text (class "pre") that the page script replaces; an unknown or hidden
id answers 404 with noindex (the page script still shows a hidden run to the admin).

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
import io
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import time
import threading
import urllib.parse

import auth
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
ADMIN_MENU = (("/admin", "Runs"), ("/admin/parts", "Parts"), ("/admin/stands", "Stand revisions"), ("/admin/stats", "Stats 14 days"),
              ("/admin/stats/all", "Stats all"))
# scoped to #vab, a div: the goaccess reports bring Bootstrap and a fixed left <nav> along
ADMIN_BAR_CSS = """<style>
#vab{display:flex;flex-wrap:wrap;align-items:center;gap:2px;margin:0;padding:0 12px;background:#1f2933;
 font:15px/1 system-ui,sans-serif}
#vab a{color:#cbd2d9;text-decoration:none;padding:13px 10px;border-bottom:3px solid transparent}
#vab a:hover{color:#fff;background:#323f4b}
#vab a.vab-on{color:#fff;border-bottom-color:#4c9aff}
#vab a.vab-home{color:#fff;font-weight:600;margin-right:10px}
#vab .vab-gap{flex:1}
#vab .vab-n{display:inline-block;margin-left:6px;padding:2px 6px;border-radius:9px;background:#e12d39;color:#fff;font:600 12px/1.2 system-ui,sans-serif}
</style>"""
PENDING = pathlib.Path(os.environ.get("VMRR_PENDING", "/var/www/vmrr-pending"))   # same file system: rename
PARTS_FILE = os.environ.get("VMRR_PARTS", "/var/lib/vmrr/parts.tsv")
WEBROOT = pathlib.Path(os.environ.get("VMRR_WEBROOT", "/var/www/vmrr"))
STANDS_FILE = pathlib.Path(os.environ.get("VMRR_STANDS", "/var/lib/vmrr/stands.json"))
STAND_STATES = ("on", "off", "obsolete")
STAND_REV_RE = re.compile(r'\["([^"]*)",\s*"([0-9.]+)",\s*\[([^\]]*)\]')   # runs.js STAND_REVS: [since, revision, [drums]]
CALC = ROOT / "tools/vmrr_api/calc_cli"
REPORT = ROOT / "tools/report_pdf/report_pdf"
SESSIONS_FILE = os.environ.get("VMRR_SESSIONS", "/var/lib/vmrr/sessions.json")   # auth.py
PASSKEYS_FILE = os.environ.get("VMRR_PASSKEYS", "/var/lib/vmrr/passkeys.json")
LOCK = threading.Lock()   # parts list and pending runs: one change at a time


def _cfg(name):
    """A constant from firmware/src/config.h (deployed along), so the server carries no copies."""
    src = (ROOT / "firmware/src/config.h").read_text()
    m = re.search(r"\b" + name + r"\s*=\s*([0-9]+)(?:UL)?(?:\s*<<\s*([0-9]+))?", src)
    return int(m.group(1)) << int(m.group(2) or 0)


def _cfgf(name):
    """A float constant from config.h."""
    m = re.search(r"\b" + name + r"\s*=\s*([0-9.]+)f?", (ROOT / "firmware/src/config.h").read_text())
    return float(m.group(1))


def _cfgs(name):
    """A string constant from config.h."""
    m = re.search(r"\b" + name + r'\[\]\s*=\s*"([^"]*)"', (ROOT / "firmware/src/config.h").read_text())
    return m.group(1)


MAX_BYTES = _cfg("UPLOAD_MAX_BYTES")
UNKNOWN_TIRE = _cfgs("UNKNOWN_TIRE")
PARTS_PUBLIC = WEBROOT / _cfgs("PARTS_PATH").lstrip("/")
WHEEL_KG = (_cfgf("WHEEL_MASS_MIN_KG"), _cfgf("WHEEL_MASS_MAX_KG"))   # as the stand's input (2026-12-13: 1500 typed in grams)
ID_RE = re.compile(r"^[a-z0-9-]{1,%d}$" % (_cfg("RUN_ID_LEN") - 1))
FILE_RE = re.compile(r"^(protocol\.md|points\.csv|note\.md|raw_[a-z0-9-]+\.(csv|json|md))$")
ID_TIME_RE = re.compile(r"(\d{4}-\d\d-\d\d)-(\d\d)(\d\d)(\d\d)?$")   # date and time at the end of a run id (runs.js key)


def newest_first(dirs):
    """Run directories in chronological order, the newest on top (builder 2026-12-22): by the time in the id,
    else by the directory's mtime."""
    def key(d):
        m = ID_TIME_RE.search(d.name)
        if m:
            return f"{m[1]} {m[2]}:{m[3]}:{m[4] or '00'}"
        return time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(d.stat().st_mtime))
    return sorted(dirs, key=key, reverse=True)


PATH_RE = re.compile(r"^/api/runs/([^/]+)/([^/]+)$")

# Pages for /sitemap.xml: (path, files under WEBROOT whose newest mtime is the page's lastmod). The html
# shell renders the .md in the browser (site.js mdPage), so both count.
SITE_PAGES = (("/", ("index.html", "runs.js")), ("/logs/", ("logs.html",)),
              ("/stand", ("stand.html", "stand.md", "stand.de.md")), ("/build", ("build.html", "build.md", "build.de.md")),
              ("/faq", ("faq.html", "faq.md", "faq.de.md")), ("/firmware", ("firmware.html", "firmware/index.md", "firmware/index.de.md")))
# Beta (builder 2026-12-26): until the absolute values are confirmed, the report pages (/logs/, /logs/<id>) carry
# noindex and stay out of the sitemap. False when site.js drops its beta notice.
REPORTS_NOINDEX = True
NOINDEX = '<head>\n<meta name="robots" content="noindex">'
SITE_LANGS = ("en", "de")   # site.js LANGS, the default first; ?lang=xx selects one (reports themselves stay English)


def sitemap(webroot, logs):
    """sitemap.xml with xhtml:link alternates per language; runs newest first."""
    def mtime(paths):
        ts = [p.stat().st_mtime for p in paths if p.exists()]
        return time.strftime("%Y-%m-%d", time.gmtime(max(ts))) if ts else None

    def url(loc, lm, alt=""):
        return f"<url><loc>{html.escape(loc)}</loc>" + (f"<lastmod>{lm}</lastmod>" if lm else "") + alt + "</url>"

    def page(path, files):
        """English is the default (x-default), German ?lang=de; each version listed with all alternates."""
        locs = {l: ORIGIN + path + ("" if l == SITE_LANGS[0] else f"?lang={l}") for l in SITE_LANGS}
        alt = "".join(f'<xhtml:link rel="alternate" hreflang="{l}" href="{html.escape(u)}"/>' for l, u in locs.items())
        alt += f'<xhtml:link rel="alternate" hreflang="x-default" href="{html.escape(locs[SITE_LANGS[0]])}"/>'
        lm = mtime(files)
        return "\n".join(url(u, lm, alt) for u in locs.values())

    runs = [d for d in newest_first(logs.iterdir()) if d.is_dir() and ID_RE.match(d.name)] if logs.exists() else []
    out = [page(p, [webroot / f for f in fs] + ([r / "protocol.md" for r in runs[:1]] if p in ("/", "/logs/") else []))
           for p, fs in SITE_PAGES if not (REPORTS_NOINDEX and p.startswith("/logs/"))]
    runs = [] if REPORTS_NOINDEX else runs
    out += [url(f"{ORIGIN}/logs/{r.name}", mtime([r / "protocol.md", r / "revision.md"])) for r in runs]
    return ('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9" '
            'xmlns:xhtml="http://www.w3.org/1999/xhtml">\n' + "\n".join(out) + "\n</urlset>\n")


# Browser side of the passkeys (WebAuthn), shared by the login page and /admin.
PASSKEY_JS = r"""
function b64u(buf) { var s = "", b = new Uint8Array(buf), i; for (i = 0; i < b.length; i++) s += String.fromCharCode(b[i]);
  return btoa(s).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, ""); }
function unb64u(s) { s = s.replace(/-/g, "+").replace(/_/g, "/"); while (s.length % 4) s += "=";
  var b = atob(s), a = new Uint8Array(b.length), i; for (i = 0; i < b.length; i++) a[i] = b.charCodeAt(i); return a.buffer; }
function getJson(u) { return fetch(u, {credentials: "same-origin"}).then(function (r) { if (!r.ok) throw new Error("server " + r.status); return r.json(); }); }
function post(u, o) { return fetch(u, {method: "POST", credentials: "same-origin", headers: {"Content-Type": "application/json"}, body: JSON.stringify(o)})
  .then(function (r) { return r.text().then(function (t) { if (!r.ok) throw new Error(t); return t; }); }); }
function pkLogin() {
  return getJson("/admin/passkey/login").then(function (o) {
    o.challenge = unb64u(o.challenge);
    return navigator.credentials.get({publicKey: o});
  }).then(function (c) {
    return post("/admin/passkey/login", {id: c.id, clientDataJSON: b64u(c.response.clientDataJSON),
      authenticatorData: b64u(c.response.authenticatorData), signature: b64u(c.response.signature)});
  });
}
function pkAdd(name) {
  return getJson("/admin/passkey/add").then(function (o) {
    o.challenge = unb64u(o.challenge); o.user.id = unb64u(o.user.id);
    o.excludeCredentials.forEach(function (x) { x.id = unb64u(x.id); });
    return navigator.credentials.create({publicKey: o});
  }).then(function (c) {
    var r = c.response;
    if (!r.getPublicKey) throw new Error("This browser cannot hand over the key (needs Safari 17 / Chrome 85 or newer)");
    return post("/admin/passkey/add", {id: c.id, name: name, clientDataJSON: b64u(r.clientDataJSON),
      authenticatorData: b64u(r.getAuthenticatorData()), publicKey: b64u(r.getPublicKey()), alg: r.getPublicKeyAlgorithm()});
  });
}
"""


# Key figures of every run in the /admin lists (builder 2026-12-22), filled in the browser by the site's
# own parse() (runs.js), so the values are the ones vmrr.de shows: date, tire, tube, power, speeds and
# the tire pressure per plateau (mean of its measuring points in points.csv), lists comma separated.
RUN_HEAD = ("<tr><th></th><th></th><th>Date</th><th>Tire</th><th>Tube</th><th>P W</th><th>v km/h</th><th>p bar</th></tr>")
RUN_FIGURES_JS = r"""
(function () {
  const list = (a) => a.join(", ");
  const f = (v, d) => isFinite(v) ? v.toFixed(d) : "—";   // decimal point always: the lists are comma separated
  async function fill(row) {
    const b = row.dataset.run;
    const [t, rv, csv] = await Promise.all([text(b + "protocol.md"), text(b + "revision.md"), text(b + "points.csv")]);
    if (!t) return;
    const r = parse(t, rv), set = (k, v) => { const c = row.querySelector(".k-" + k); if (c) c.textContent = v; };
    const bar = {};
    if (csv) {
      const rows = csv.split(/\r?\n/).filter((l) => l && l[0] !== "#"), h = rows.shift().split(",");
      const ki = h.indexOf("kind"), pi = h.indexOf("plateau"), bi = h.indexOf("p_bar");
      for (const l of rows) { const c = l.split(","), p = parseFloat(c[bi]);
        if (c[ki] === "measure" && isFinite(p)) (bar[c[pi]] = bar[c[pi]] || []).push(p); }
    }
    if (r.start) set("date", r.start);   // the link keeps the run id where the protocol has no start
    set("tire", r.tire);
    set("tube", r.tube + (r.tubeMat ? " (" + r.tubeMat + ")" : ""));
    set("P", list(r.pl.map((p) => f(p.P, 1))));
    set("v", list(r.pl.map((p) => f(p.v, 1))));
    set("p", list(Object.keys(bar).sort((a, b) => a - b).map((k) => f(bar[k].reduce((a, x) => a + x, 0) / bar[k].length, 2))));
  }
  document.querySelectorAll("tr[data-run]").forEach(fill);
})();
"""


def token():
    return pathlib.Path(TOKEN_FILE).read_text().strip()


def proto_head(text):
    """{key: value} of the first two lines of protocol.md ("Tire: X · ETRTO: Y · ..."), the run's header."""
    out = {}
    for part in " · ".join(text.splitlines()[2:4]).split(" · "):
        k, sep, v = part.strip().partition(": ")
        if sep and k not in out:
            out[k] = v.strip()
    return out


def page_meta(page, title, desc, url):
    """logs.html with <title>, description and the og: tags set (the shell carries all of them, hosts repo)."""
    e = lambda x: html.escape(x, quote=True)
    page = re.sub(r"<title>[^<]*</title>", lambda m: f"<title>{e(title)}</title>", page, count=1)
    for attr, key, val in (("name", "description", desc), ("property", "og:description", desc),
                           ("property", "og:title", title), ("property", "og:url", url)):
        page = re.sub(rf'<meta {attr}="{key}" content="[^"]*">', lambda m: f'<meta {attr}="{key}" content="{e(val)}">', page, count=1)
    return page


def logs_page(webroot, logs, rid, runs):
    """(status, html) of /logs/ (rid None) or /logs/<rid>. runs: [(id, tire)] newest first, for the overview."""
    page = (webroot / "logs.html").read_text()
    if REPORTS_NOINDEX:
        page = page.replace("<head>", NOINDEX, 1)
    box = '<div id="app"><p class="muted">…</p></div>'
    if rid is None:
        items = "".join(f'<li><a href="/logs/{urllib.parse.quote(i)}">{html.escape(t or i)}</a> '
                        f'<span class="muted">{html.escape((ID_TIME_RE.search(i) or [""])[0][:10])}</span></li>' for i, t in runs)
        return 200, page.replace(box, f'<div id="app"><div class="pre"><h1>Test reports</h1><ul>{items}</ul></div></div>', 1)
    d = logs / rid
    if not ID_RE.match(rid) or not (d / "protocol.md").is_file():
        return 404, page if REPORTS_NOINDEX else page.replace("<head>", NOINDEX, 1)
    proto = (d / "protocol.md").read_text(errors="replace")
    h = proto_head(proto)
    tire = h.get("Tire", rid)
    name = tire if not h.get("ETRTO") or h["ETRTO"] in tire else f"{tire} {h['ETRTO']}"   # runs.js tireName
    m = re.search(r"· start (\d{4}-\d\d-\d\d)", proto)
    facts = [f"{v} cold" if k == "Pressure cold" else f"{k.lower()} {v.split(' (')[0]}"
             for k, v in h.items() if k in ("Pressure cold", "Wheel load", "Tube", "Rim")]
    desc = (f"{name}: rolling resistance test report of the vmrr.de drum test stand"
            + (f", {m[1]}" if m else "") + ("; " + ", ".join(facts) if facts else "") + ". Power and Crr per speed, PDF and data.")
    title = f"{name} · vmrr.de"   # as logs.html sets it
    e = urllib.parse.quote(rid)
    body = (f'<div id="app"><div class="pre"><h1>{html.escape(name)}</h1><p>{html.escape(desc)}</p>'
            f'<p><a href="/logs/{e}/report.pdf">Report (PDF)</a> · <a href="/logs/{e}/protocol.md">Protocol (Markdown)</a> · '
            f'<a href="/logs/{e}/points.csv">Measuring points (CSV)</a> · <a href="/logs/">all reports</a></p></div></div>')
    return 200, page_meta(page, title, desc, f"{ORIGIN}/logs/{rid}").replace(box, body, 1)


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
        if "text/html" in self.headers.get("Accept", ""):   # a browser: the login page (password manager, passkey)
            self.redirect("/admin/login?next=" + urllib.parse.quote(self.path))
            return False
        body = b"login\n"
        self.send_response(401)
        self.send_header("WWW-Authenticate", 'Basic realm="vmrr.de admin", charset="UTF-8"')
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)
        return False

    def admin_login(self):
        if auth.session_ok(SESSIONS_FILE, self.headers.get("Cookie")):
            return True
        return self.basic_ok()

    def password_ok(self, user, pw):
        secret = pathlib.Path(ADMIN_FILE).read_text().strip()
        return user == "admin" and hmac.compare_digest(pw.encode(), secret.encode())

    def basic_ok(self):
        auth = self.headers.get("Authorization", "")
        try:
            user, _, pw = base64.b64decode(auth[6:]).decode().partition(":") if auth.startswith("Basic ") else ("", "", "")
        except ValueError:
            user, pw = "", ""
        return self.password_ok(user, pw)

    # ---- login page and passkeys (2026-12-13)

    def login_page(self, err=""):
        nxt = (urllib.parse.parse_qs(self.path.partition("?")[2]).get("next") or ["/admin"])[0]
        if not nxt.startswith("/admin") or nxt.startswith("/admin/log"):
            nxt = "/admin"
        e = html.escape
        body = f"""<h1>vmrr.de admin</h1>{f'<p class="err">{e(err)}</p>' if err else ""}
<p><button id="pk" type="button">Sign in with passkey</button></p>
<form method="post" action="/admin/login" style="max-width:320px">
<input type="hidden" name="next" value="{e(nxt)}">
<p><label>User<br><input name="username" autocomplete="username webauthn" value="admin"></label></p>
<p><label>Password<br><input name="password" type="password" autocomplete="current-password" autofocus></label></p>
<p><button>Sign in</button></p></form>
<script>{PASSKEY_JS}
document.getElementById("pk").onclick = function () {{
  pkLogin().then(function () {{ location.href = {json.dumps(nxt)}; }}).catch(function (x) {{ alert(x.message || x); }});
}};
</script>"""
        self.send_page("vmrr login", body)

    def json_body(self, form):
        try:
            return json.loads(form)
        except ValueError:
            return {}

    def login_post(self, what, form):
        if self.headers.get("Origin", ORIGIN) != ORIGIN:
            return self.reply(403, "origin")
        if what == "login":
            q = {k: v[0] for k, v in urllib.parse.parse_qs(form, keep_blank_values=True).items()}
            nxt = q.get("next", "/admin")
            if not nxt.startswith("/admin") or nxt.startswith("/admin/log"):
                nxt = "/admin"
            if not self.password_ok(q.get("username", ""), q.get("password", "")):
                time.sleep(1)   # slows guessing down
                return self.login_page("Wrong user or password")
            self.send_response(303)
            self.send_header("Set-Cookie", auth.set_cookie(auth.session_new(SESSIONS_FILE)))
            self.send_header("Location", nxt)
            self.send_header("Content-Length", "0")
            self.end_headers()
            return
        if what == "passkey/login":
            try:
                why = auth.login(PASSKEYS_FILE, self.json_body(form))
            except (KeyError, ValueError, TypeError) as ex:
                why = "bad request " + type(ex).__name__
            if why:
                time.sleep(1)
                sys.stderr.write(f"passkey login refused: {why}\n")
                return self.reply(403, why)
            body = b"ok\n"
            self.send_response(200)
            self.send_header("Set-Cookie", auth.set_cookie(auth.session_new(SESSIONS_FILE)))
            self.send_header("Content-Type", "text/plain; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        return self.reply(404, "path")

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
        for d in newest_first(where.iterdir()) if where.exists() else []:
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

    def admin_bar(self, here):
        """the menu on top of every admin page, the goaccess reports included (2026-12-21)"""
        n = sum(1 for d in PENDING.iterdir() if d.is_dir()) if PENDING.exists() else 0
        badge = f'<b class="vab-n" title="runs waiting for their wheel">{n}</b>' if n else ""
        links = "".join(f'<a href="{u}"{" class=vab-on" if u == here else ""}>{t}{badge if u == "/admin" else ""}</a>'
                        for u, t in ADMIN_MENU)
        return ADMIN_BAR_CSS + (f'<div id="vab" role="navigation"><a class="vab-home" href="/admin">vmrr.de admin</a>{links}'
                                '<span class="vab-gap"></span><a href="/">Site</a><a href="/admin/logout">Sign out</a></div>')

    def send_page(self, title, body, here=None):
        bar = self.admin_bar(here) if here else ""
        page = f"""<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><meta name="robots" content="noindex">
<title>{html.escape(title)}</title><style>
body{{font:15px system-ui,sans-serif;margin:0}} main{{margin:16px;max-width:1100px}} table{{border-collapse:collapse;width:100%}}
td,th{{padding:6px 8px;border-bottom:1px solid #ddd;vertical-align:middle;text-align:left}} td:first-child{{word-break:break-all}}
button{{font:inherit;padding:4px 10px}} .del{{color:#b00}} h2{{margin-top:28px}} input,select{{font:inherit;width:100%;box-sizing:border-box}}
table.runs{{display:block;overflow-x:auto;white-space:nowrap}} table.runs td{{word-break:normal}}
.err{{color:#b00;font-weight:600}} .sub{{color:#666;font-size:13px}} form.row{{display:contents}}
</style></head><body>{bar}<main>{body}</main></body></html>"""
        self.send_body(page.encode(), "text/html; charset=utf-8")

    # ---- parts list (2026-12-13)

    def parts_page(self, err):
        P = partslib.Parts(PARTS_FILE)
        e = html.escape
        out = ['<h1>Parts and wheels</h1><p>The stand pulls this list '
               f'(<a href="{e(_cfgs("PARTS_PATH"))}">{e(_cfgs("PARTS_PATH"))}</a>) and offers the complete wheels.</p>']
        if err:
            out.append(f'<p class="err">{e(err)}</p>')
        hdr = {"name": "Name", "abbr": "Abbr.", "etrto": "ETRTO", "maker": "Maker", "model": "Model", "material": "Material",
               "width": "Inner width mm", "bsd": "Bead seat mm", "spokes": "Spokes", "axle": "Axle", "brake": "Brake",
               "drive": "Drive wheel (1/0)", "colour": "Colour"}

        def form(fid, lst, old, op="set"):
            return (f'<form id="{fid}" method="post" action="/admin/parts"><input type="hidden" name="list" value="{lst}">'
                    f'<input type="hidden" name="old" value="{e(old)}"><input type="hidden" name="op" value="{op}"></form>')

        def inp(fid, name, val):
            return f'<input form="{fid}" name="{name}" value="{e(val)}">'

        for tag, title in partslib.LISTS.items():
            names = partslib.names_of(tag)
            out.append(f'<h2 id="{tag}">{title}</h2><table><tr>' + "".join(f"<th>{hdr[n]}</th>" for n in names) + "<th></th><th></th></tr>")
            for i, d in enumerate(P.items[tag] + [None]):
                fid, dfid = f"{tag}{i}", f"{tag}{i}d"
                cells = "".join(f"<td>{inp(fid, n, d.get(n, '') if d else '')}</td>" for n in names)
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
        self.send_page("vmrr parts", "".join(out), "/admin/parts")

    # ---- stand revisions (2026-12-22)

    @staticmethod
    def stand_revs():
        """[(since, revision, drums)] from the site's runs.js, the one list of revisions."""
        try:
            src = (WEBROOT / "runs.js").read_text()
            src = src[src.index("const STAND_REVS"):]
            src = src[:src.index(".map(")]
        except (OSError, ValueError):
            return []
        return [(t, v, d.replace('"', "").replace(" ", "").replace(",", " / ")) for t, v, d in STAND_REV_RE.findall(src)]

    @staticmethod
    def stand_changes(md="stand.md"):
        """{revision: short text} from the "What changed" column of stand.md (stand.de.md: German), the
        one place for it: every sentence without its brackets and without what follows a colon."""
        out = {}
        try:
            lines = (WEBROOT / md).read_text().splitlines()
        except OSError:
            return out
        for line in lines:
            c = [x.strip() for x in line.strip().strip("|").split("|")]
            if len(c) != 4 or not re.fullmatch(r"[0-9.]+", c[0]):
                continue
            txt = re.sub(r"\s*\([^()]*\)", "", c[3])
            sent = [x.split(": ")[0].rstrip(". ") for x in re.split(r"(?<=\.)\s+(?=[A-Z])", txt)]
            out[c[0]] = ". ".join(x for x in sent if x) + "."
        return out

    @staticmethod
    def stand_states():
        try:
            js = json.loads(STANDS_FILE.read_text())
            return {k: v for k, v in js.items() if v in STAND_STATES} if isinstance(js, dict) else {}
        except (OSError, ValueError):
            return {}

    def stands_page(self):
        e = html.escape
        cur = self.stand_states()
        what = self.stand_changes()
        rows = []
        for t, v, d in self.stand_revs():
            st = cur.get(v, "")
            opts = "".join(f'<label style="margin-right:14px;white-space:nowrap"><input type="radio" style="width:auto" name="s_{e(v)}" '
                           f'value="{s}"{" checked" if st == s else ""}> {s}</label>' for s in STAND_STATES)
            link = f' <a href="/stand#revisions" title="{e(what.get(v, ""))}">what changed</a>'
            rows.append(f"<tr><td><b>{e(v)}</b>{link}</td><td>{e(t[:10]) or '—'}</td><td>{e(d)}</td><td>{opts}</td></tr>")
        body = ('<h1>Stand revisions</h1><p>Default of the chart legend: <b>on</b> ticked, <b>off</b> unticked, '
                '<b>obsolete</b> unticked and labelled so. Runs of a revision that is not on are drawn pale. '
                'Without a choice the newest revision with runs is on, the others off. '
                f'What changed: <a href="/stand#revisions">/stand#revisions</a>.</p>'
                '<form method="post" action="/admin/stands"><table><tr><th>Revision</th><th>Since</th><th>Drum</th><th>Default</th></tr>'
                + "".join(rows) + '</table><p><button>Save</button></p></form>')
        self.send_page("vmrr stand revisions", body, "/admin/stands")

    def stands_post(self, form):
        q = {k: v[0] for k, v in urllib.parse.parse_qs(form).items()}
        known = {v for _, v, _ in self.stand_revs()}
        new = {v: q[f"s_{v}"] for v in sorted(known) if q.get(f"s_{v}") in STAND_STATES}
        with LOCK:
            STANDS_FILE.parent.mkdir(parents=True, exist_ok=True)
            tmp = STANDS_FILE.with_suffix(".tmp")
            tmp.write_text(json.dumps(new, indent=1) + "\n")
            tmp.replace(STANDS_FILE)
        sys.stderr.write(f"stands {new}\n")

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
                    if q.get("m") and not WHEEL_KG[0] <= float(q["m"]) <= WHEEL_KG[1]:
                        return f"mass {q['m']} kg outside {WHEEL_KG[0]:g} to {WHEEL_KG[1]:g} kg"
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
        m = re.search(r"^\| A1 / B1 / J_wheel \| ([0-9.]+) / ([0-9.]+) / ([0-9.]+) kg·m² \| pre-run of this run(?:[^|]*J measured \((arm pendulum))?", text, re.M)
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
            j = m.group(3) if m.group(4) else ""   # a J measured on the stand goes into the list with its model
            if w and P.set_model(w, m.group(1), m.group(2), u.group(1), self.proto_field(text, "Pressure cold:").split(" ")[0], rid, self.run_epoch(rid), j=j):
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
            if not WHEEL_KG[0] <= float(w["m"]) <= WHEEL_KG[1]:
                return f"wheel mass {w['m']} kg outside {WHEEL_KG[0]:g} to {WHEEL_KG[1]:g} kg"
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
            k = re.search(r"^Pressure series \S+: pressure (\d+)", text, re.M)   # later pressures share the first's model (learn_model)
            if model and "pre-run of this run" in text and not (k and k.group(1) != "1"):
                P.set_model(w, model[0], model[1], model[2], model[4], new, epoch, rid)
                P.save(PARTS_PUBLIC)
        sys.stderr.write(f"assigned {rid} -> {new}\n")
        return ""

    def do_HEAD(self):
        """The public pages (crawlers and validators check them with HEAD): GET into a buffer, only its headers out."""
        path = self.path.split("?")[0].rstrip("/")
        if path != "/sitemap.xml" and path != "/logs" and not path.startswith("/logs/"):
            self.send_response(405)
            self.send_header("Content-Length", "0")
            self.end_headers()
            return
        real, buf = self.wfile, io.BytesIO()
        self.wfile = buf
        try:
            self.do_GET()
        finally:
            self.wfile = real
        real.write(buf.getvalue().split(b"\r\n\r\n", 1)[0] + b"\r\n\r\n")

    def do_GET(self):
        path = self.path.split("?")[0].rstrip("/")
        if path == "/admin/me":
            if self.admin_login():
                return self.send_body(b"admin\n", "text/plain; charset=utf-8")
            self.send_response(204)
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            return
        if path == "/admin/login":
            return self.login_page()
        if path == "/admin/logout":
            auth.session_end(SESSIONS_FILE, self.headers.get("Cookie"))
            self.send_response(303)
            self.send_header("Set-Cookie", auth.set_cookie("", 0))
            self.send_header("Location", "/admin/login")
            self.send_header("Content-Length", "0")
            self.end_headers()
            return
        if path == "/admin/passkey/login":
            return self.send_body(json.dumps(auth.login_options()).encode(), "application/json")
        if path == "/admin/passkey/add":
            if not self.admin_ok():
                return
            return self.send_body(json.dumps(auth.register_options(PASSKEYS_FILE)).encode(), "application/json")
        if path == "/logs" or path.startswith("/logs/"):
            rid = urllib.parse.unquote(path[len("/logs/"):]) if path != "/logs" else None
            if rid is not None and "/" in rid:
                return self.reply(404, "path")
            code, body = logs_page(WEBROOT, LOGS, rid, self.runs(LOGS) if rid is None else [])
            body = body.encode()
            self.send_response(code)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Cache-Control", "no-cache")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        if path == "/sitemap.xml":
            return self.send_body(sitemap(WEBROOT, LOGS).encode(), "application/xml; charset=utf-8")
        if path == "/api/parts":
            P = partslib.Parts(PARTS_FILE)
            js = {partslib.LISTS[t].lower(): P.items[t] for t in partslib.FIELDS}
            js["wheels"] = [dict(w, missing=P.missing(w)) for w in P.wheels]
            return self.send_body(json.dumps(js, ensure_ascii=False).encode(), "application/json; charset=utf-8")
        if path == "/api/stands":
            js = {"state": self.stand_states(),
                  "what": {"en": self.stand_changes("stand.md"), "de": self.stand_changes("stand.de.md")}}
            return self.send_body(json.dumps(js, ensure_ascii=False).encode(), "application/json; charset=utf-8")
        if path == "/admin/stands":
            return self.stands_page() if self.admin_ok() else None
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
                return self.send_page("vmrr stats", "<h1>Statistics</h1><p>No report yet.</p>", path)
            bar = (self.admin_bar(path) + "<style>@media (min-width:992px){#vab{padding-left:76px}}</style>").encode()
            return self.send_body(body.replace(b"<body>", b"<body>" + bar, 1), "text/html; charset=utf-8")

        def rows(items, act, label, base="/logs/"):
            return RUN_HEAD + "".join(
                f'<tr data-run="{base}{html.escape(i)}/">'
                f'<td><form method="post" action="/admin/{act}"><input type="hidden" name="id" value="{html.escape(i)}">'
                f'<button>{label}</button></form></td>'
                f'<td><form method="post" action="/admin/delete" onsubmit="return confirm(\'Delete {html.escape(i)} for good?\')">'
                f'<input type="hidden" name="id" value="{html.escape(i)}"><button class="del">Delete</button></form></td>'
                f'<td><a class="k-date" href="/logs/{html.escape(i)}" title="{html.escape(i)}">{html.escape(i)}</a></td>'
                f'<td class="k-tire">{html.escape(t)}</td><td class="k-tube"></td><td class="k-P"></td><td class="k-v"></td><td class="k-p"></td></tr>'
                for i, t in items)
        err = (urllib.parse.parse_qs(self.path.partition("?")[2]).get("err") or [""])[0]
        err = f'<p class="err">{html.escape(err)}</p>' if err else ""
        self.send_page("vmrr admin", f"""<h1>Runs</h1>
{err}<h2>Waiting for the wheel</h2><p>Runs of an unknown wheel: not public until a wheel of the parts list is assigned.</p><table>{self.pending_rows()}</table>
<h2>Published</h2><table class="runs">{rows(self.runs(LOGS), "hide", "Hide")}</table>
<h2>Hidden</h2><table class="runs">{rows(self.runs(HIDDEN), "show", "Show", "/admin/hidden/")}</table>
<h2>Passkeys</h2><p>Sign in with Face ID or Touch ID instead of the password (stored in the iCloud Keychain).</p>
<table>{self.passkey_rows()}</table><p><input id="pkName" placeholder="Name, e.g. iPad" style="max-width:240px">
<button id="pkAdd" type="button">Add passkey</button></p>
<script src="/site.js"></script><script src="/runs.js"></script><script>{RUN_FIGURES_JS}</script>
<script>{PASSKEY_JS}
document.getElementById("pkAdd").onclick = function () {{
  pkAdd(document.getElementById("pkName").value).then(function () {{ location.reload(); }}).catch(function (x) {{ alert(x.message || x); }});
}};
</script>
""", "/admin")

    def pending_rows(self):
        P = partslib.Parts(PARTS_FILE)
        out = []
        for d in newest_first(PENDING.iterdir()) if PENDING.exists() else []:
            if not d.is_dir():
                continue
            try:
                text = (d / "protocol.md").read_text(errors="replace")
            except OSError:
                text = ""
            et = self.proto_field(text, "ETRTO: ")
            m = re.search(r"^Tire note: (.*?)\s*$", text, re.M)   # the stand's comment on the tire (step 1, 2026-12-15)
            note = f'<div class="sub">{html.escape(m.group(1))}</div>' if m else ""
            i = html.escape(d.name)
            opts = "".join(f'<option value="{k}">{html.escape(" · ".join(P.wheel_key(w)))}</option>'
                           for k, w in enumerate(P.wheels)
                           if not P.missing(w) and (P.find("T", w["tire"]) or {}).get("etrto") == et)
            out.append(f'<tr><td><a href="/logs/{i}">{i}</a>{note}</td><td>{html.escape(et)}</td>'
                       f'<td><form method="post" action="/admin/assign"><input type="hidden" name="id" value="{i}">'
                       f'<select name="wheel" style="width:auto">{opts}</select> <button>Publish</button></form>'
                       f'{"" if opts else "<span class=sub>no complete wheel with this ETRTO: <a href=/admin/parts>add it</a></span>"}</td>'
                       f'<td><form method="post" action="/admin/delete" onsubmit="return confirm(\'Delete {i} for good?\')">'
                       f'<input type="hidden" name="id" value="{i}"><button class="del">Delete</button></form></td></tr>')
        return "".join(out)

    def passkey_rows(self):
        out = []
        for cid, k in auth.passkeys(PASSKEYS_FILE).items():
            t = time.strftime("%Y-%m-%d", time.localtime(k.get("added", 0)))
            out.append(f'<tr><td>{html.escape(k.get("name") or "passkey")}</td><td>{t}</td>'
                       f'<td><form method="post" action="/admin/passkey/remove" onsubmit="return confirm(\'Remove this passkey?\')">'
                       f'<input type="hidden" name="id" value="{html.escape(cid)}"><button class="del">Remove</button></form></td></tr>')
        return "".join(out) or "<tr><td>none yet</td></tr>"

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
        if what == "passkey/add":
            try:
                b = self.json_body(form)
                why = auth.register(PASSKEYS_FILE, b, str(b.get("name") or "passkey"))
            except (KeyError, ValueError, TypeError) as ex:
                why = "bad request " + type(ex).__name__
            sys.stderr.write(f"passkey add: {why or 'ok'}\n")
            return self.reply(400 if why else 200, why or "ok")
        if what == "passkey/remove":
            auth.passkey_remove(PASSKEYS_FILE, (urllib.parse.parse_qs(form).get("id") or [""])[0])
            return self.redirect("/admin")
        if what == "parts":
            why = self.parts_post(form)
            lst = (urllib.parse.parse_qs(form).get("list") or [""])[0]
            return self.redirect("/admin/parts" + ("?err=" + urllib.parse.quote(why) if why else "") + "#" + urllib.parse.quote(lst))
        if what == "stands":
            self.stands_post(form)
            return self.redirect("/admin/stands")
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
            form = self.rfile.read(n).decode(errors="replace") if 0 < n < 8192 else ""
            what = self.path[7:].split("?")[0]
            if what in ("login", "passkey/login"):
                return self.login_post(what, form)
            return self.admin_post(what, form)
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
