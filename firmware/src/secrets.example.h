#pragma once
// Template for firmware/src/secrets.h (git-ignored). Copy, enter the password,
// then regenerate the QR codes (docs/04-hardware.md §13.4):
//   cp firmware/src/secrets.example.h firmware/src/secrets.h
// WPA2 needs at least 8 characters; with fewer the access point stays OPEN, and
// anyone in range can drive the motor (webui.cpp checks sizeof > 8).
constexpr char WEBUI_PASSWORD[] = "changeme";

// Home WLAN (net.h, 2026-11-30). Empty SSID = home mode not available, the stand stays autark.
constexpr char HOME_SSID[]     = "";
constexpr char HOME_PASSWORD[] = "";
// Shared secret for the upload to vmrr.de (upload.h); the server keeps the same string in
// /etc/vmrr-api.token. Empty = no upload.
constexpr char UPLOAD_TOKEN[]  = "";
// ntfy.sh topic for push messages (notify.h, 2026-11-30); the name is the password, give it a
// random part. Empty = no messages.
constexpr char NTFY_TOPIC[]    = "";
// Key for the firmware update over WLAN (ota.h, tools/flash_wlan.py, 2026-12-02): at least 16
// random characters, e.g. from `openssl rand -hex 24`. Whoever has it can replace the firmware
// that drives the motor: its own secret, not the WLAN password. Empty = no update over WLAN.
constexpr char OTA_KEY[]       = "";
