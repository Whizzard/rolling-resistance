#pragma once
//
// Firmware update as a PULL from vmrr.de (ota.h, 2026-12-05), Arduino-free for the host tests.
//
// tools/release_fw.py puts the newest release on the server as /firmware/latest.json:
//   {"version":1764930000,"build":"2026-12-05 10:00:00","commit":"8bb1cd88","date":"2026-12-05",
//    "size":1523456,"sha256":"<64 hex>","mac":"<64 hex>","bin":"/firmware/vmrr-fw-2026-12-05.bin"}
// version = FW_EPOCH of the image (build time, Unix seconds). The stand takes it only when it is
// newer than its own FW_EPOCH: a firmware sent by hand after the release stays.
// mac = HMAC-SHA256 with OTA_KEY over pullSigned(): the server only stores it, the key never
// leaves the builder's computer and the stand. Plain HTTP is enough for that, and needs no TLS
// (no Bluetooth pause every check, unlike the run upload).
//
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "otaline.h"

namespace calc {

struct PullInfo {
  uint32_t version = 0, size = 0;
  char shaHex[OTA_HEX_LEN + 1] = "", bin[96] = "", date[16] = "";
  uint8_t sha[OTA_SHA_LEN] = {}, mac[OTA_SHA_LEN] = {};
};

// Value of "key": in a flat JSON object: a number into *num, or a string into str (no escapes).
inline bool pullField(const char* js, const char* key, char* str, size_t n, uint32_t* num) {
  char k[24]; snprintf(k, sizeof(k), "\"%s\"", key);
  const char* p = strstr(js, k);
  if (!p) return false;
  p += strlen(k);
  while (*p == ' ' || *p == ':') p++;
  if (num) { char* e; const unsigned long v = strtoul(p, &e, 10); if (e == p) return false; *num = static_cast<uint32_t>(v); return true; }
  if (*p != '"') return false;
  const char* e = strchr(++p, '"');
  if (!e || static_cast<size_t>(e - p) >= n) return false;
  memcpy(str, p, e - p); str[e - p] = '\0';
  return true;
}

inline bool pullParse(const char* js, PullInfo& r) {
  char mac[OTA_HEX_LEN + 1];
  if (!pullField(js, "version", nullptr, 0, &r.version) || !pullField(js, "size", nullptr, 0, &r.size)) return false;
  if (!pullField(js, "sha256", r.shaHex, sizeof(r.shaHex), nullptr) || !pullField(js, "mac", mac, sizeof(mac), nullptr)) return false;
  if (!pullField(js, "bin", r.bin, sizeof(r.bin), nullptr) || r.bin[0] != '/') return false;
  pullField(js, "date", r.date, sizeof(r.date), nullptr);   // display only
  return r.version && r.size && otaUnhex(r.shaHex, r.sha) && otaUnhex(mac, r.mac);
}

// What the release's HMAC is computed over: "PULL:<version>:<size>:<sha256>".
inline int pullSigned(char* out, size_t n, const PullInfo& r) {
  return snprintf(out, n, "PULL:%lu:%lu:%s", static_cast<unsigned long>(r.version), static_cast<unsigned long>(r.size), r.shaHex);
}

// Take it? Newer than the running build and not the one that failed before.
inline bool pullWanted(const PullInfo& r, uint32_t running, uint32_t bad) {
  return r.version > running && r.version != bad;
}

// ---------------------------------------------------------------- web UI alone (2026-12-13)
// tools/release_fw.py --ui puts a newer web UI on the server as /firmware/ui.json, without a new
// firmware: {"fw":<FW_EPOCH it was released against>,"version":<release time>,"build":"2026-12-13 11:00:00",
// "size":82452,"sha256":"<64 hex>","mac":"<64 hex>","bin":"/firmware/ui-<version>.html.gz"}.
// The UI reads the JSON of exactly that firmware build, so the stand takes it only when fw is its
// own FW_EPOCH; any other firmware keeps its embedded UI. No API number to forget.
struct UiInfo {
  uint32_t fw = 0, version = 0, size = 0;
  char shaHex[OTA_HEX_LEN + 1] = "", bin[96] = "", build[24] = "";
  uint8_t sha[OTA_SHA_LEN] = {}, mac[OTA_SHA_LEN] = {};
};

inline bool uiParse(const char* js, UiInfo& r) {
  char mac[OTA_HEX_LEN + 1];
  if (!pullField(js, "fw", nullptr, 0, &r.fw) || !pullField(js, "version", nullptr, 0, &r.version) || !pullField(js, "size", nullptr, 0, &r.size)) return false;
  if (!pullField(js, "sha256", r.shaHex, sizeof(r.shaHex), nullptr) || !pullField(js, "mac", mac, sizeof(mac), nullptr)) return false;
  if (!pullField(js, "bin", r.bin, sizeof(r.bin), nullptr) || r.bin[0] != '/') return false;
  if (!pullField(js, "build", r.build, sizeof(r.build), nullptr)) r.build[0] = '\0';   // display only
  return r.fw && r.version && r.size && otaUnhex(r.shaHex, r.sha) && otaUnhex(mac, r.mac);
}

// What the UI release's HMAC is computed over: "UI:<fw>:<version>:<size>:<sha256>".
inline int uiSigned(char* out, size_t n, const UiInfo& r) {
  return snprintf(out, n, "UI:%lu:%lu:%lu:%s", static_cast<unsigned long>(r.fw), static_cast<unsigned long>(r.version),
                  static_cast<unsigned long>(r.size), r.shaHex);
}

// Take it? Released against the running firmware, newer than the UI it has, not too large.
inline bool uiWanted(const UiInfo& r, uint32_t runningFw, uint32_t haveUi, uint32_t maxBytes) {
  return r.fw == runningFw && r.version > haveUi && r.size <= maxBytes;
}

}  // namespace calc
