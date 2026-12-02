#pragma once

#include <cstddef>
#include <cstdint>

namespace vl {

constexpr int kCausticsFxWidth = 320;
constexpr int kCausticsFxHeight = 240;

// Fixed-point, domain-warped liquid caustics inspired by CyberSand's
// continuous marbled materials. Tick is a nominal 30 Hz presentation clock.
// Preparation and rendering have single-owner state; calls must not overlap
// between tasks. Normal integrations can call renderCausticsFx alone: it
// prepares/caches scalar fields when tick changes, then writes native RGB565
// directly to caller-owned contiguous rows. Any valid crop or row strip
// reproduces the full frame.
void prepareCausticsFx(uint32_t tick);
// Optional caller-owned backing for the two compact scalar fields. If not set
// on ESP32, the module allocates its own fallback workspace on first use.
void setCausticsFxStorage(uint8_t* storage, size_t bytes);
void renderCausticsFx(uint16_t* dst, int x0, int y0, int width, int rows,
                      uint32_t tick);
size_t causticsFxStateBytes();

}  // namespace vl
