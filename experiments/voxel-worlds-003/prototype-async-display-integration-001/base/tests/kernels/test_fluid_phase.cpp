#include "visions/population/fluid.h"
#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
void require(bool valid, const char* message) {
  if (!valid) throw std::runtime_error(message);
}
}

int main() {
  using visions::population::fluidAdvanceThirdClock;
  try {
    constexpr uint32_t period = 3u * 65536u;
    uint32_t maximum = 0;
    for (uint32_t clock = 0; clock < period; ++clock) {
      const uint32_t next = fluidAdvanceThirdClock(clock);
      const uint64_t unbounded = uint64_t(clock) + 193;
      require(next == unbounded % period, "Advance differs from independent modulo oracle");
      require(next / 3 == (unbounded / 3) % 65536, "Visible quotient differs across period boundary");
      const uint32_t delta = (next / 3 - clock / 3) & 65535u;
      require(delta == 64 || delta == 65, "One-third phase made a discontinuous step");
      if (unbounded > maximum) maximum = uint32_t(unbounded);
    }
    std::vector<uint8_t> seen(period, 0);
    uint32_t clock = 0;
    for (uint32_t i = 0; i < period; ++i) {
      require(!seen[clock], "Clock repeated before visiting its complete finite period");
      seen[clock] = 1;
      clock = fluidAdvanceThirdClock(clock);
    }
    require(clock == 0, "Clock did not return after its complete period");
    constexpr std::array<uint32_t, 9> seeds = {
      0, 1, 2, 196607, 196608, 0x464c5549u, 0x89abcdefu, 0xffffff00u, 0xffffffffu};
    unsigned comparisons = 0;
    for (uint32_t seed : seeds) {
      require((seed % period) / 3 == (uint64_t(seed) / 3) % 65536,
              "Seed initialization changed its visible phase");
      const uint64_t old_wrap = (uint64_t(1) << 32) - seed;
      const std::array<uint64_t, 6> starts = {
        0, 1, old_wrap / 193 > 3 ? old_wrap / 193 - 3 : 0,
        (uint64_t(1) << 32) - 8, uint64_t(1) << 32, (uint64_t(1) << 32) + 8};
      for (uint64_t start : starts) {
        uint32_t residue = uint32_t((uint64_t(seed) + start * 193) % period);
        for (unsigned offset = 0; offset < 64; ++offset) {
          const uint64_t numerator = uint64_t(seed) + (start + offset) * 193;
          require(residue / 3 == (numerator / 3) % 65536,
                  "Seed or steps-counter rollover differs from unbounded arithmetic");
          residue = fluidAdvanceThirdClock(residue);
          ++comparisons;
        }
      }
    }
    std::cout << "{\"scope\":\"actual-fluid-helper-independent-integer-oracle\","
      << "\"all_residue_states\":" << period << ",\"complete_cycle_states\":" << period
      << ",\"maximum_intermediate\":" << maximum << ",\"seeds\":" << seeds.size()
      << ",\"seed_and_counter_boundary_comparisons\":" << comparisons
      << ",\"physical\":\"NOT-RUN\",\"pass\":true}\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
