"""Parts list of vmrr.de (2026-12-13): tires, tubes, rims, hubs and the wheels made of them.

vmrr.de owns the list since 2026-12-13 (builder): it is edited in the admin area (/admin/parts,
vmrr_api.py) and the stand pulls it (firmware/src/profiles.h, PARTS_PATH). The file format is the
one the stand keeps in its flash (profiles.h), so the stand takes it as it is:

  RRP2
  T <name> <etrto> <epoch> <abbr>
  U <name> <maker> <model> <material> <epoch>
  R <name> <maker> <model> <inner_width_mm> <bsd_mm> <epoch>
  H <name> <spokes> <axle> <brake> <drive> <colour> <epoch>
  P <tire> <tube> <rim> <hub> <a1> <b1> <u_wheel> <m_wheel> <j_wheel> <bar> <run> <epoch> <bif_d> <bif_l> <bif_n> <bif_t>

TAB separated, empty = unknown, epoch = local wall-clock seconds (as the stand counts them). In a P
line the epoch is the time of the wheel model (a1, b1, u_wheel, bar, run): the stand keeps its own
model of a wheel when it is newer than the one here (it measured it in a run not published yet).

TAIL fields stand after the epoch: vmrr.de only, the stand reads up to the epoch and ignores the rest
(tire abbreviation, builder 2026-12-14: no spaces, ends with the tire width, "SX-R42").
"""

import calendar
import datetime
import os
import pathlib

try:
    from zoneinfo import ZoneInfo
    TZ = ZoneInfo("Europe/Berlin")
except Exception:   # pragma: no cover
    TZ = None

FIELDS = {
    "T": ["name", "etrto"],
    "U": ["name", "maker", "model", "material"],
    "R": ["name", "maker", "model", "width", "bsd"],
    "H": ["name", "spokes", "axle", "brake", "drive", "colour"],
}
TAIL = {"T": ["abbr"]}   # after the epoch, vmrr.de only


def names_of(tag):
    return FIELDS[tag] + TAIL.get(tag, [])


P_FIELDS = ["tire", "tube", "rim", "hub", "a1", "b1", "u", "m", "j", "bar", "run", "epoch", "bif_d", "bif_l", "bif_n", "bif_t"]
LISTS = {"T": "Tires", "U": "Tubes", "R": "Rims", "H": "Hubs"}
P_KEY = ["tire", "tube", "rim", "hub"]


def now_epoch():
    """Local wall-clock seconds, as the stand's clock (wallclock.h) counts them."""
    t = datetime.datetime.now(TZ) if TZ else datetime.datetime.now()
    return calendar.timegm(t.replace(tzinfo=None).timetuple())


def same(a, b):
    return a.strip().lower() == b.strip().lower()


def clean(s):
    return " ".join(str(s).replace("\t", " ").replace("\n", " ").split())


class Parts:
    def __init__(self, path):
        self.path = pathlib.Path(path)
        self.items = {k: [] for k in FIELDS}   # dicts with the FIELDS + "epoch"
        self.wheels = []                       # dicts with P_FIELDS
        if self.path.exists():
            self.parse(self.path.read_text())

    def parse(self, text):
        lines = text.splitlines()
        if not lines or lines[0].strip() not in ("RRP1", "RRP2"):
            raise ValueError("not a parts list")
        for line in lines[1:]:
            f = line.split("\t")
            tag = f[0]
            if tag == "P":
                f += [""] * (1 + len(P_FIELDS) - len(f))
                self.wheels.append(dict(zip(P_FIELDS, f[1:1 + len(P_FIELDS)])))
            elif tag in FIELDS:
                names = FIELDS[tag]
                f += [""] * (2 + len(names) - len(f))
                d = dict(zip(names, f[1:1 + len(names)]))
                d["epoch"] = f[1 + len(names)] or "0"
                tail = TAIL.get(tag, [])
                f += [""] * (2 + len(names) + len(tail) - len(f))
                d.update(zip(tail, f[2 + len(names):2 + len(names) + len(tail)]))
                self.items[tag].append(d)

    def text(self):
        out = ["RRP2"]
        for tag, names in FIELDS.items():
            for d in self.items[tag]:
                out.append("\t".join([tag] + [d.get(n, "") for n in names] + [d.get("epoch", "0")]
                                     + [d.get(n, "") for n in TAIL.get(tag, [])]).rstrip("\t"))
        for w in self.wheels:
            out.append("\t".join(["P"] + [w.get(n, "") for n in P_FIELDS]))
        return "\n".join(out) + "\n"

    def save(self, public=None):
        """Atomically, and the copy the stand pulls (public, under the web root)."""
        for p in [self.path] + ([pathlib.Path(public)] if public else []):
            p.parent.mkdir(parents=True, exist_ok=True)
            tmp = p.with_name(p.name + ".tmp")
            tmp.write_text(self.text())
            tmp.chmod(0o644)
            os.replace(tmp, p)

    # ---- lookups

    def find(self, tag, name):
        for d in self.items[tag]:
            if same(d["name"], name):
                return d
        return None

    def wheel_key(self, w):
        return tuple(w[k] for k in P_KEY)

    def find_wheel(self, tire, tube, rim, hub):
        for w in self.wheels:
            if same(w["tire"], tire) and same(w["tube"], tube) and same(w["rim"], rim) and same(w["hub"], hub):
                return w
        return None

    def missing(self, w):
        """What a wheel still lacks before the stand offers it (as profiles::missing on the stand)."""
        m = []
        t, u, r, h = (self.find(k, w[n]) if w[n] else None for k, n in zip("TURH", P_KEY))
        if not t or not t["etrto"]:
            m.append("tire ETRTO")
        if not u or not u["material"]:
            m.append("tube material")
        if not r or not r["width"] or not r["bsd"]:
            m.append("rim width and BSD")
        elif t and t["etrto"] and t["etrto"].partition("-")[2] != r["bsd"]:
            m.append("rim BSD does not match the tire ETRTO")
        if not h or not h["spokes"] or not h["axle"] or not h["brake"] or h["drive"] == "":
            m.append("hub details")
        if not w["m"]:
            m.append("mass")
        return m

    # ---- edits (False + reason on refusal)

    def set_item(self, tag, old, values):
        new = {n: clean(values.get(n, "")) for n in names_of(tag)}
        if not new["name"]:
            return "name missing"
        d = self.find(tag, old) if old else None
        other = self.find(tag, new["name"])
        if other is not None and other is not d:
            return "name exists"
        if tag == "T" and new["abbr"]:
            w = new["etrto"].partition("-")[0]
            if " " in new["abbr"]:
                return "abbreviation without spaces"
            if not w or not new["abbr"].endswith(w):
                return f"abbreviation must end with the width {w or '(ETRTO missing)'}"
        if new.get("abbr") and any(x is not d and same(x.get("abbr", ""), new["abbr"]) for x in self.items[tag]):
            return "abbreviation exists"
        if d is None:
            d = {}
            self.items[tag].append(d)
        if old and not same(old, new["name"]):   # renamed: the wheels follow
            key = P_KEY["TURH".index(tag)]
            for w in self.wheels:
                if same(w[key], old):
                    w[key] = new["name"]
        d.update(new)
        d["epoch"] = str(now_epoch())
        return ""

    def remove_item(self, tag, name):
        key = P_KEY["TURH".index(tag)]
        if any(same(w[key], name) for w in self.wheels):
            return "used by a wheel"
        d = self.find(tag, name)
        if d is None:
            return "not found"
        self.items[tag].remove(d)
        return ""

    def set_wheel(self, old, values, stale=lambda w, new: False):
        """old = (tire, tube, rim, hub) of the entry to change, None for a new one. stale(w, values) tells
        whether the wheel model no longer fits the new J and mass (calc/wheelmodel.h)."""
        new = {k: clean(values.get(k, "")) for k in P_KEY}
        for tag, k in zip("TURH", P_KEY):
            if not new[k]:
                return k + " missing"
            if not self.find(tag, new[k]):
                return k + " not in the list"
        w = self.find_wheel(*old) if old else None
        other = self.find_wheel(*[new[k] for k in P_KEY])
        if other is not None and other is not w:
            return "wheel exists"
        if w is None:
            w = {k: "" for k in P_FIELDS}
            w["epoch"] = "0"
            self.wheels.append(w)
        elif self.wheel_key(w) != tuple(new[k] for k in P_KEY):
            # Another combination: its model belonged to the old one (as profiles::save on the stand).
            for k in ("a1", "b1", "u", "bar", "run"):
                w[k] = ""
            w["epoch"] = "0"
        elif w.get("a1") and stale(w, values):
            # The spin-down fit gives A1/J and B1/J: fitted with another J it is wrong now (as on the stand).
            for k in ("a1", "b1", "bar", "run"):
                w[k] = ""
            w["epoch"] = "0"
        w.update(new)
        for k in ("m", "bif_d", "bif_l", "bif_n", "bif_t", "j"):
            if k in values:
                w[k] = clean(values[k])
        return ""

    def remove_wheel(self, key):
        w = self.find_wheel(*key)
        if w is None:
            return "not found"
        self.wheels.remove(w)
        return ""

    def set_model(self, w, a1, b1, u, bar, run, epoch, was="", j=""):
        """The wheel model a published run measured, unless the entry has a newer one of another run
        (was: the run's id before it was renamed)."""
        if w.get("a1") and w.get("run") not in (run, was) and int(w.get("epoch") or 0) > epoch:
            return False
        w.update(a1=a1, b1=b1, u=u, bar=bar, run=run, epoch=str(epoch))
        if j:   # J measured on the stand (arm pendulum, 2026-12-21): the model was fitted with it, the entry takes both
            w.update(j=j, bif_d="", bif_l="", bif_n="", bif_t="")
        return True
