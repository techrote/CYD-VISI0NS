#pragma once

#include <stdint.h>

namespace cyd_illusion_clock {

// Preserve the existing animation period while spreading phase changes across
// the whole second instead of advancing four phase units only every 125 ms.
static const uint32_t kPhaseStepsPerSecond = 32;

inline uint16_t phaseAt(uint32_t elapsed_ms, uint16_t period) {
  if (period == 0) return 0;
  const uint32_t cycle_ms =
      (static_cast<uint32_t>(period) * 1000U) / kPhaseStepsPerSecond;
  if (cycle_ms == 0) return 0;
  const uint32_t cycle_elapsed_ms = elapsed_ms % cycle_ms;
  return static_cast<uint16_t>(
      (static_cast<uint64_t>(cycle_elapsed_ms) * period) / cycle_ms);
}

}  // namespace cyd_illusion_clock
