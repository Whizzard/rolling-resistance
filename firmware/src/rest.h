#pragma once
// The stand at rest (2026-12-12): drum still, no run, no bleed test, no pendulum, no lift travel.
// The slow state push to the page (webui.cpp) uses it; the AirSpy idle-off that used it
// too was dropped 2026-12-23 (the WLAN trouble came from the access point, not from Bluetooth).
namespace rest {
bool still();
}
