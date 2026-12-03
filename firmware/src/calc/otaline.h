#pragma once
//
// Text lines of the firmware update over WLAN (ota.h), Arduino-free for the host tests.
//
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace calc {

constexpr size_t OTA_SHA_LEN = 32;                       // SHA-256, bytes
constexpr size_t OTA_HEX_LEN = 2 * OTA_SHA_LEN;          // the same as hex

inline void otaHex(const uint8_t* b, size_t n, char* out) {   // out: 2 n + 1
  static const char H[] = "0123456789abcdef";
  for (size_t i = 0; i < n; i++) { *out++ = H[b[i] >> 4]; *out++ = H[b[i] & 15]; }
  *out = '\0';
}

// Exactly OTA_HEX_LEN lower-case hex digits into OTA_SHA_LEN bytes.
inline bool otaUnhex(const char* s, uint8_t* out) {
  if (strlen(s) != OTA_HEX_LEN) return false;
  for (size_t i = 0; i < OTA_HEX_LEN; i++) {
    const char c = s[i];
    const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
    if (v < 0) return false;
    out[i / 2] = static_cast<uint8_t>(i % 2 ? out[i / 2] | v : v << 4);
  }
  return true;
}

// Comparison whose duration does not tell how many bytes match.
inline bool otaSame(const uint8_t* a, const uint8_t* b, size_t n) {
  uint8_t d = 0;
  for (size_t i = 0; i < n; i++) d |= a[i] ^ b[i];
  return d == 0;
}

struct OtaCmd { bool put = false; uint32_t size = 0; char shaHex[OTA_HEX_LEN + 1] = ""; uint8_t sha[OTA_SHA_LEN] = {}, mac[OTA_SHA_LEN] = {}; };

// "PUT <size> <sha256> <hmac>" or "CONFIRM <elf sha256> <hmac>"; nothing else.
inline bool otaParse(const char* line, OtaCmd& c) {
  char mac[OTA_HEX_LEN + 1]; unsigned long size = 0; int end = 0;
  if (sscanf(line, "PUT %8lu %64s %64s%n", &size, c.shaHex, mac, &end) == 3) c.put = true;
  else if (sscanf(line, "CONFIRM %64s %64s%n", c.shaHex, mac, &end) == 2) c.put = false;
  else return false;
  c.size = static_cast<uint32_t>(size);
  return line[end] == '\0' && (!c.put || size > 0) && otaUnhex(c.shaHex, c.sha) && otaUnhex(mac, c.mac);
}

// What the HMAC is computed over: "<nonce>:PUT:<size>:<sha256>" or "<nonce>:CONFIRM:<elf sha256>".
inline int otaSigned(char* out, size_t n, const char* nonceHex, const OtaCmd& c) {
  return c.put ? snprintf(out, n, "%s:PUT:%lu:%s", nonceHex, static_cast<unsigned long>(c.size), c.shaHex)
               : snprintf(out, n, "%s:CONFIRM:%s", nonceHex, c.shaHex);
}

}  // namespace calc
