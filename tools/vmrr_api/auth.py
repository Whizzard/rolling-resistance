"""Admin login of vmrr.de (2026-12-13, builder): a login form with a session cookie, so the browser's
password manager (iCloud Keychain with Face ID / Touch ID) fills it in, and passkeys (WebAuthn) for a
login without the password. HTTP Basic stays for curl and scripts (vmrr_api.py).

Sessions: random token in an HttpOnly, Secure, SameSite=Lax cookie; the server keeps only its SHA-256
with the expiry (SESSIONS_FILE), so a restart keeps everyone logged in.

Passkeys: registered while logged in (/admin, "Add passkey"); the browser hands over the public key
as SPKI (AuthenticatorAttestationResponse.getPublicKey(), so no CBOR is needed) and the server keeps
it with the credential id (PASSKEYS_FILE). A login verifies the assertion: client data (type,
challenge, origin), authenticator data (RP id hash, user present and verified) and the signature
over authenticatorData || SHA-256(clientDataJSON) with ES256 or RS256 (python3-cryptography).
"""

import base64
import hashlib
import hmac
import json
import os
import pathlib
import secrets
import threading
import time

SESSION_S = 30 * 24 * 3600      # a login holds this long (builder 2026-12-13: no daily prompt)
CHALLENGE_S = 300               # a passkey challenge is valid this long, once
COOKIE = "vmrr_admin"
RP_ID = "vmrr.de"
ORIGIN = "https://vmrr.de"
ALG_ES256, ALG_RS256 = -7, -257  # COSE algorithm ids the server can verify

_lock = threading.Lock()
_challenges = {}                 # challenge (b64url) -> expiry


def b64u(b):
    return base64.urlsafe_b64encode(b).rstrip(b"=").decode()


def unb64u(s):
    return base64.urlsafe_b64decode(s + "=" * (-len(s) % 4))


def _load(path):
    try:
        return json.loads(pathlib.Path(path).read_text())
    except (OSError, ValueError):
        return {}


def _save(path, data):
    p = pathlib.Path(path)
    p.parent.mkdir(parents=True, exist_ok=True)
    tmp = p.with_name(p.name + ".tmp")
    tmp.write_text(json.dumps(data, indent=1))
    tmp.chmod(0o600)
    os.replace(tmp, p)


# ---- sessions

def session_new(path):
    tok = secrets.token_urlsafe(32)
    with _lock:
        s = {k: v for k, v in _load(path).items() if v > time.time()}
        s[hashlib.sha256(tok.encode()).hexdigest()] = time.time() + SESSION_S
        _save(path, s)
    return tok


def session_ok(path, cookie_header):
    tok = cookie_value(cookie_header)
    if not tok:
        return False
    h = hashlib.sha256(tok.encode()).hexdigest()
    exp = _load(path).get(h, 0)
    return exp > time.time()


def session_end(path, cookie_header):
    tok = cookie_value(cookie_header)
    if not tok:
        return
    with _lock:
        s = _load(path)
        s.pop(hashlib.sha256(tok.encode()).hexdigest(), None)
        _save(path, s)


def cookie_value(header):
    for part in (header or "").split(";"):
        k, _, v = part.strip().partition("=")
        if k == COOKIE:
            return v
    return ""


def set_cookie(tok, max_age=SESSION_S):
    return f"{COOKIE}={tok}; Path=/; Max-Age={max_age}; Secure; HttpOnly; SameSite=Lax"


# ---- passkeys

def challenge():
    c = b64u(secrets.token_bytes(32))
    with _lock:
        now = time.time()
        for k in [k for k, v in _challenges.items() if v < now]:
            del _challenges[k]
        _challenges[c] = now + CHALLENGE_S
    return c


def _take_challenge(c):
    with _lock:
        return _challenges.pop(c, 0) > time.time()


def register_options(path):
    keys = _load(path)
    return {"challenge": challenge(), "rp": {"id": RP_ID, "name": "vmrr.de admin"},
            "user": {"id": b64u(b"admin"), "name": "admin", "displayName": "vmrr.de admin"},
            "pubKeyCredParams": [{"type": "public-key", "alg": ALG_ES256}, {"type": "public-key", "alg": ALG_RS256}],
            "authenticatorSelection": {"residentKey": "required", "userVerification": "required"},
            "attestation": "none", "timeout": CHALLENGE_S * 1000,
            "excludeCredentials": [{"type": "public-key", "id": k} for k in keys]}


def login_options():
    return {"challenge": challenge(), "rpId": RP_ID, "userVerification": "required", "timeout": CHALLENGE_S * 1000}


def _client_data(raw, typ):
    cd = json.loads(raw)
    if cd.get("type") != typ:
        return "type"
    if cd.get("origin") != ORIGIN:
        return "origin"
    if not _take_challenge(cd.get("challenge", "")):
        return "challenge"
    return ""


def _auth_data(ad):
    """'' or why not: RP id hash, user present (0x01) and verified (0x04)."""
    if len(ad) < 37 or not hmac.compare_digest(ad[:32], hashlib.sha256(RP_ID.encode()).digest()):
        return "rp id"
    if ad[32] & 0x05 != 0x05:
        return "user not verified"
    return ""


def register(path, body, name):
    """body: id, clientDataJSON, authenticatorData, publicKey (SPKI), alg — all b64url but alg."""
    from cryptography.hazmat.primitives.serialization import load_der_public_key
    why = _client_data(unb64u(body["clientDataJSON"]), "webauthn.create") or _auth_data(unb64u(body["authenticatorData"]))
    if why:
        return why
    alg = int(body.get("alg", 0))
    if alg not in (ALG_ES256, ALG_RS256):
        return "algorithm"
    load_der_public_key(unb64u(body["publicKey"]))   # readable, or it raises
    with _lock:
        keys = _load(path)
        keys[body["id"]] = {"spki": body["publicKey"], "alg": alg, "count": 0, "name": name[:60], "added": int(time.time())}
        _save(path, keys)
    return ""


def login(path, body):
    """body: id, clientDataJSON, authenticatorData, signature (b64url). '' when valid."""
    from cryptography.exceptions import InvalidSignature
    from cryptography.hazmat.primitives import hashes
    from cryptography.hazmat.primitives.asymmetric import ec, padding
    from cryptography.hazmat.primitives.serialization import load_der_public_key
    keys = _load(path)
    k = keys.get(body.get("id", ""))
    if not k:
        return "unknown passkey"
    cd_raw, ad = unb64u(body["clientDataJSON"]), unb64u(body["authenticatorData"])
    why = _client_data(cd_raw, "webauthn.get") or _auth_data(ad)
    if why:
        return why
    data = ad + hashlib.sha256(cd_raw).digest()
    pub = load_der_public_key(unb64u(k["spki"]))
    try:
        if k["alg"] == ALG_ES256:
            pub.verify(unb64u(body["signature"]), data, ec.ECDSA(hashes.SHA256()))
        else:
            pub.verify(unb64u(body["signature"]), data, padding.PKCS1v15(), hashes.SHA256())
    except InvalidSignature:
        return "signature"
    count = int.from_bytes(ad[33:37], "big")
    if count or k["count"]:   # synced passkeys (iCloud) always say 0
        if count <= k["count"]:
            return "sign count (cloned key?)"
        with _lock:
            keys = _load(path)
            keys[body["id"]]["count"] = count
            _save(path, keys)
    return ""


def passkeys(path):
    return _load(path)


def passkey_remove(path, cid):
    with _lock:
        keys = _load(path)
        keys.pop(cid, None)
        _save(path, keys)
