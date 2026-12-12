#pragma once
// The stand at rest (2026-12-12): drum still, no run, no bleed test, no pendulum, no lift travel.
// One test for everything that idles then: the AirSpy idle-off (tirepressure.cpp) and the slow
// state push to the page (webui.cpp).
namespace rest {
bool still();
}
