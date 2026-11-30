#pragma once
//
// Large static buffers in the PSRAM instead of the internal RAM (2026-11-30). With Wi-Fi,
// Bluetooth (AirSpy) and the web server the internal heap had shrunk to about 6 kB free and
// 3 kB in one piece: the stand still received packets but could not answer any (no ping, no
// page). The prebuilt Arduino core cannot place .bss in the PSRAM (no
// CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY), so the buffers are allocated there once:
//
//   static auto& buf = psram<char[12288]>();   // sizeof(buf) stays 12288
//   Record& g_r = psram<Record>();             // global: the PSRAM is up before constructors
//
// Zeroed like .bss. Falls back to the internal heap without PSRAM. Not for buffers that an
// ISR touches or that go to a DMA peripheral directly.
//
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <new>
#include <type_traits>

template <typename T> T& psram() {
  void* p = heap_caps_calloc(1, sizeof(T), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!p) p = calloc(1, sizeof(T));
  if constexpr (std::is_array<T>::value) return *static_cast<T*>(p);
  else return *new (p) T();
}
