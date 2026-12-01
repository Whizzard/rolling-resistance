#!/usr/bin/env python3
"""Access statistics and a small watch for vmrr.de (2026-12-01), runs hourly on machineum.com
(vmrr-stats.timer). Python 3.9 standard library plus goaccess and msmtp (EPEL).

Sources: nginx writes vmrr.de into its own log LOG_DIR/access.log (format "vmrr" in the hosts
repo's sites/vmrr.de/vmrr-de.conf: combined + "$host"), rotated daily, RAW_DAYS kept
(/etc/logrotate.d/vmrr-nginx). Days before that log existed come from the server's shared
access.log, picked out by `backfill` (vhost not logged there, so an estimate).

Every run:
  - archive: every finished day (Europe/Berlin) not archived yet goes to ARCHIVE/<date>.log.gz
    with the IP shortened (IPv4 /24, IPv6 /48), kept ARCHIVE_DAYS. Full IPs only in the raw
    logs, RAW_DAYS.
  - reports: goaccess HTML, HTML/recent.html from the raw logs (full IPs, RAW_DAYS) and
    HTML/all.html from the archive; vmrr-api serves them at /admin/stats and /admin/stats/all.
  - daily mail to MAIL_TO after MAIL_HOUR: yesterday's numbers and the server's health.
  - alert mail once per day and problem: vmrr-api or nginx down, certificate or disk short.

  vmrr_stats.py                 the hourly run
  vmrr_stats.py backfill        once: the days before the own log, from the shared log
  vmrr_stats.py mail [<date>]   send the daily mail now (default yesterday), for testing
"""

import datetime as dt
import gzip
import ipaddress
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import urllib.request
import zoneinfo

LOG_DIR = pathlib.Path(os.environ.get("VMRR_LOG_DIR", "/var/log/nginx/vmrr"))
SHARED_LOG_DIR = pathlib.Path(os.environ.get("VMRR_SHARED_LOG_DIR", "/var/log/nginx"))
STATE = pathlib.Path(os.environ.get("VMRR_STATS_DIR", "/var/lib/vmrr-stats"))
ARCHIVE = STATE / "archive"
HTML = STATE / "html"
SENT = STATE / "sent"
GEO = STATE / "geo"
BACKFILL = STATE / "backfill.log"   # raw lines of the estimated days, pruned like the raw logs
WEBROOT = pathlib.Path(os.environ.get("VMRR_WEBROOT", "/var/www/vmrr"))
CERT = pathlib.Path("/etc/letsencrypt/live/vmrr.de/cert.pem")
MAIL_TO = os.environ.get("VMRR_MAIL_TO", "info@vmrr.de")
MSMTPRC = "/etc/msmtprc"         # written by deploy.sh
MSMTP_ACCOUNT = "vmrr"
TZ = zoneinfo.ZoneInfo("Europe/Berlin")
MAIL_HOUR = 6                    # daily mail not before this local hour
RAW_DAYS = 14                    # full IPs (equals rotate in vmrr-nginx.logrotate)
ARCHIVE_DAYS = 365               # shortened IPs
CERT_WARN_DAYS = 14              # certbot renews at 30 days left; 14 means renewal failed
DISK_WARN_PCT = 90
TOP = 8                          # rows per list in the mail
SESSION_S = 120                  # backfill: "/" counts when the same IP fetched a vmrr-only file this close
VHOST_BACKFILL = "estimated"     # $host column of backfilled lines
GEO_URL = "https://download.db-ip.com/free/dbip-country-lite-{}.mmdb.gz"   # CC BY 4.0, monthly

GOACCESS_FORMAT = ['--log-format=%h %^[%d:%t %^] "%r" %s %b "%R" "%u" "%v"',
                   "--date-format=%d/%b/%Y", "--time-format=%T"]
LINE_RE = re.compile(r'^(\S+) \S+ \S+ \[([^\]]+)\] "([^"]*)" (\d{3}) (\S+) "([^"]*)" "([^"]*)"')
VMRR_REF_RE = re.compile(r"^https?://(www\.)?vmrr\.de(/|$)")


def stamp(line):
    """Local date and UTC time of a log line, None for a line that does not parse."""
    m = LINE_RE.match(line)
    if not m:
        return None
    t = dt.datetime.strptime(m.group(2), "%d/%b/%Y:%H:%M:%S %z")
    return t.astimezone(TZ).date(), t


def read_lines(path):
    opener = gzip.open if path.suffix == ".gz" else open
    with opener(path, "rt", errors="replace") as f:
        yield from (line.rstrip("\n") for line in f)


def raw_files():
    return sorted(LOG_DIR.glob("access.log*")) + ([BACKFILL] if BACKFILL.exists() else [])


def raw_lines():
    for p in raw_files():
        yield from read_lines(p)


def shorten_ip(line):
    ip, _, rest = line.partition(" ")
    try:
        a = ipaddress.ip_address(ip)
        net = ipaddress.ip_network(f"{ip}/{24 if a.version == 4 else 48}", strict=False)
        ip = str(net.network_address)
    except ValueError:
        ip = "-"
    return f"{ip} {rest}"


def today():
    return dt.datetime.now(TZ).date()


# ---- archive and reports

def archive():
    ARCHIVE.mkdir(parents=True, exist_ok=True)
    done = {p.name[:10] for p in ARCHIVE.glob("*.log.gz")}
    days = {}
    for line in raw_lines():
        s = stamp(line)
        if s and s[0] < today() and s[0].isoformat() not in done:
            days.setdefault(s[0], []).append(line)
    for day, lines in sorted(days.items()):
        with gzip.open(ARCHIVE / f"{day.isoformat()}.log.gz", "wt") as f:
            f.writelines(shorten_ip(l) + "\n" for l in lines)
    cut = (today() - dt.timedelta(days=ARCHIVE_DAYS)).isoformat()
    for p in ARCHIVE.glob("*.log.gz"):
        if p.name[:10] < cut:
            p.unlink()


def prune_backfill():
    if not BACKFILL.exists():
        return
    cut = today() - dt.timedelta(days=RAW_DAYS)
    keep = [l for l in read_lines(BACKFILL) if (stamp(l) or (cut,))[0] >= cut]
    if keep:
        BACKFILL.write_text("".join(l + "\n" for l in keep))
    else:
        BACKFILL.unlink()


def geo_db():
    """Newest DB-IP country database; fetches this month's once. None without one."""
    GEO.mkdir(parents=True, exist_ok=True)
    month = today().strftime("%Y-%m")
    want = GEO / f"dbip-country-lite-{month}.mmdb"
    if not want.exists():
        try:
            req = urllib.request.Request(GEO_URL.format(month), headers={"User-Agent": "Mozilla/5.0"})   # 403 for urllib's
            with urllib.request.urlopen(req, timeout=60) as r, open(f"{want}.part", "wb") as f:
                f.write(gzip.decompress(r.read()))
            os.replace(f"{want}.part", want)
            for old in GEO.glob("*.mmdb"):
                if old != want:
                    old.unlink()
        except OSError as e:
            sys.stderr.write(f"geo db {month}: {e}\n")
    have = sorted(GEO.glob("*.mmdb"))
    return have[-1] if have else None


def goaccess(lines, out, title):
    tmp = f"{out}.part{out.suffix}"   # goaccess picks the format from the extension
    args = ["goaccess", "-", "-o", tmp, "--no-progress", "--html-report-title=" + title] + GOACCESS_FORMAT
    db = geo_db()
    if db:
        args.append(f"--geoip-database={db}")
    p = subprocess.run(args, input="".join(l + "\n" for l in lines), text=True, capture_output=True)
    if p.returncode:
        raise RuntimeError(f"goaccess: {p.stderr.strip()[-300:]}")
    os.replace(tmp, out)


def reports():
    HTML.mkdir(parents=True, exist_ok=True)
    cut = today() - dt.timedelta(days=RAW_DAYS)
    goaccess((l for l in raw_lines() if (stamp(l) or (cut,))[0] >= cut), HTML / "recent.html",
             f"vmrr.de, last {RAW_DAYS} days")
    archived = (l for p in sorted(ARCHIVE.glob("*.log.gz")) for l in read_lines(p))
    goaccess(archived, HTML / "all.html", "vmrr.de, all archived days (IPs shortened)")


# ---- mail

def send(subject, body):
    """False while there is no mail account yet (deploy.sh SMTP_USER/SMTP_PASS)."""
    if not pathlib.Path(MSMTPRC).exists():
        sys.stderr.write(f"no {MSMTPRC}, not sent: {subject}\n")
        return False
    msg = f"To: {MAIL_TO}\nSubject: {subject}\nContent-Type: text/plain; charset=utf-8\n\n{body}"
    subprocess.run(["msmtp", "-a", MSMTP_ACCOUNT, "-t"], input=msg.encode(), check=True)
    return True


def day_stats(day):
    """goaccess JSON of one archived day plus what goaccess does not count."""
    path = ARCHIVE / f"{day.isoformat()}.log.gz"
    lines = list(read_lines(path)) if path.exists() else []
    out = STATE / "day.json"
    goaccess(lines, out, day.isoformat())
    data = json.loads(out.read_text())
    out.unlink()
    uploads = errors = 0
    for l in lines:
        m = LINE_RE.match(l)
        if m and m.group(3).startswith("POST /api/runs/") and m.group(3).split()[1].endswith("/publish") and m.group(4) == "200":
            uploads += 1
        if m and m.group(4).startswith("5"):
            errors += 1
    return data, uploads, errors, any(VHOST_BACKFILL in l[-20:] for l in lines)


def panel(data, key):
    return (data.get(key) or {}).get("data") or []


def is_page(path):
    """A page someone looks at: no file the pages fetch by themselves (runs.js: .md, .csv, /logs-index/)."""
    last = path.split("?")[0].rstrip("/").rsplit("/", 1)[-1]
    return not path.startswith("/logs-index") and ("." not in last or last.endswith(".html"))


def rows(items, n=TOP):
    items = sorted(items, key=lambda d: -d["visitors"]["count"])[:n]
    return "".join(f"  {d['visitors']['count']:6d}  {d['data']}\n" for d in items) or "  -\n"


def health():
    """Problems as (key, text); empty when all is well."""
    out = []
    for unit in ("nginx", "vmrr-api"):
        if subprocess.run(["systemctl", "is-active", "--quiet", unit]).returncode:
            out.append((f"unit-{unit}", f"{unit} is not running"))
    try:
        end = subprocess.run(["openssl", "x509", "-enddate", "-noout", "-in", str(CERT)],
                             capture_output=True, text=True, check=True).stdout.strip().split("=", 1)[1]
        left = (dt.datetime.strptime(end, "%b %d %H:%M:%S %Y %Z") - dt.datetime.utcnow()).days
        if left < CERT_WARN_DAYS:
            out.append(("cert", f"certificate expires in {left} days"))
    except (subprocess.CalledProcessError, OSError, IndexError, ValueError) as e:
        out.append(("cert", f"certificate unreadable: {e}"))
    du = shutil.disk_usage("/")
    pct = 100 * du.used // du.total
    if pct >= DISK_WARN_PCT:
        out.append(("disk", f"disk / {pct} % full"))
    return out


def daily_mail(day):
    data, uploads, errors, estimated = day_stats(day)
    g = data.get("general", {})
    browsers = panel(data, "browsers")
    bots = sum(d["visitors"]["count"] for d in browsers if d["data"] == "Crawlers")
    humans = [d for d in browsers if d["data"] != "Crawlers"]
    countries = [c for cont in panel(data, "geolocation") for c in cont.get("items", [])]
    problems = health()
    du = shutil.disk_usage("/")
    body = (
        f"vmrr.de {day.isoformat()}" + (" (estimated from the shared log)" if estimated else "") + "\n\n"
        f"  {g.get('unique_visitors', 0):6d}  visitors ({sum(d['visitors']['count'] for d in humans)} browsers, {bots} crawlers)\n"
        f"  {g.get('total_requests', 0):6d}  requests\n"
        f"  {uploads:6d}  runs uploaded by the stand\n"
        f"  {errors:6d}  server errors (5xx)\n\n"
        f"Pages (visitors)\n{rows(d for d in panel(data, 'requests') if is_page(d['data']))}\n"
        f"Referring sites\n{rows(d for d in panel(data, 'referring_sites') if not VMRR_REF_RE.match('https://' + d['data']))}\n"
        f"Countries\n{rows(countries)}\n"
        f"Browsers\n{rows(humans)}\n"
        f"Operating systems\n{rows(panel(data, 'os'))}\n"
        f"Server: {'; '.join(t for _, t in problems) or 'all fine'}, disk {100 * du.used // du.total} %\n\n"
        f"Details: https://vmrr.de/admin/stats (14 days, full IPs), https://vmrr.de/admin/stats/all (year)\n"
        f"IP geolocation by DB-IP.com (CC BY 4.0)\n")
    return send(f"vmrr.de {day.isoformat()}: {g.get('unique_visitors', 0)} visitors", body)


def alerts():
    SENT.mkdir(parents=True, exist_ok=True)
    for key, text in health():
        mark = SENT / f"alert-{key}-{today().isoformat()}"
        if not mark.exists() and send(f"vmrr.de ALERT: {text}",
                                      f"{text}\n\nChecked {dt.datetime.now(TZ):%Y-%m-%d %H:%M} on machineum.com.\n"):
            mark.touch()


def daily():
    SENT.mkdir(parents=True, exist_ok=True)
    day = today() - dt.timedelta(days=1)
    mark = SENT / day.isoformat()
    if dt.datetime.now(TZ).hour >= MAIL_HOUR and not mark.exists() and daily_mail(day):
        mark.touch()
    cut = (today() - dt.timedelta(days=RAW_DAYS)).isoformat()
    for p in SENT.iterdir():
        if p.name.removeprefix("alert-")[-10:] < cut:
            p.unlink()


# ---- backfill

def backfill():
    """The days before LOG_DIR existed, from the shared log of all vhosts. A line counts as vmrr.de
    when its referer is vmrr.de, its path exists only under WEBROOT (or is /api, /admin,
    /logs-index), or it is "/" from an IP that fetched such a file within SESSION_S."""
    first = min((s[1] for l in raw_lines() if VHOST_BACKFILL not in l[-20:] for s in [stamp(l)] if s), default=None)
    if first is None:
        sys.exit("no line in the own log yet")
    others = {n.name for d in WEBROOT.parent.iterdir() if d.is_dir() and not d.name.startswith("vmrr")
              for n in d.iterdir()}
    own = {n.name for n in WEBROOT.iterdir()} | {"api", "admin", "logs-index"}
    own = {n.removesuffix(".html") for n in own} | own
    own -= others | {n.removesuffix(".html") for n in others} | {""}
    lines = []
    for p in sorted(SHARED_LOG_DIR.glob("access.log*")):
        for l in read_lines(p):
            m, s = LINE_RE.match(l), stamp(l)
            if m and s and s[1] < first:
                lines.append((l, m, s))
    ok = lambda st: st[0] in "23" and st not in ("301", "302") or st in ("401", "409", "422")
    seen = {}   # ip -> times of vmrr-only hits
    pick = {}   # line -> (match, stamp)
    for l, m, s in lines:
        req = m.group(3).split()
        path = req[1] if len(req) > 1 else ""
        top = path.lstrip("/").split("/")[0].split("?")[0]
        if VMRR_REF_RE.match(m.group(6)) or (top in own and ok(m.group(4))):
            seen.setdefault(m.group(1), []).append(s[1])
            pick[l] = (m, s)
    for l, m, s in lines:
        req = m.group(3).split()
        if len(req) > 1 and req[1] == "/" and ok(m.group(4)) and l not in pick and any(
                abs((t - s[1]).total_seconds()) <= SESSION_S for t in seen.get(m.group(1), ())):
            pick[l] = (m, s)
    # The shared format ends with "$http_x_forwarded_for" after the agent; the own one with "$host".
    out = sorted(pick.values(), key=lambda ms: ms[1][1])
    BACKFILL.write_text("".join(f'{m.group(0)} "{VHOST_BACKFILL}"\n' for m, _ in out))
    for day in {s[0] for _, s in out} | {first.astimezone(TZ).date()}:   # archive them anew
        (ARCHIVE / f"{day.isoformat()}.log.gz").unlink(missing_ok=True)
    print(f"{len(pick)} of {len(lines)} lines before {first:%Y-%m-%d %H:%M} taken as vmrr.de")


def main():
    STATE.mkdir(parents=True, exist_ok=True)
    cmd = sys.argv[1] if len(sys.argv) > 1 else ""
    if cmd == "backfill":
        backfill()
    elif cmd == "mail":
        archive()
        day = dt.date.fromisoformat(sys.argv[2]) if len(sys.argv) > 2 else today() - dt.timedelta(days=1)
        return daily_mail(day)
    archive()
    prune_backfill()
    reports()
    alerts()
    daily()


if __name__ == "__main__":
    main()
