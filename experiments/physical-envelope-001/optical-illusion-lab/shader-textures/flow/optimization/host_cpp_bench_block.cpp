#include "shader_flow_block_cache.h"
#include "../shader_flow.h"

#include <chrono>
#include <cstdio>
#include <cstring>

namespace {

const int kRounds = 11;
const int kFramesPerRound = 6;
uint16_t baseline[cyd_shader_flow::kPixels];
uint16_t candidate[cyd_shader_flow_block_cache::kPixels];
double baseline_us[kRounds];
double candidate_us[kRounds];

typedef std::chrono::steady_clock Clock;

double runBaseline(int effect, const cyd_shader_flow::Controls& controls,
                   uint32_t frame) {
  const Clock::time_point begin = Clock::now();
  for (int i = 0; i < kFramesPerRound; ++i) {
    for (int y = 0; y < cyd_shader_flow::kHeight; y += 16) {
      cyd_shader_flow::renderRect(
          static_cast<cyd_shader_flow::Effect>(effect), controls,
          frame + static_cast<uint32_t>(i), 0, y, cyd_shader_flow::kWidth, 16,
          baseline + y * cyd_shader_flow::kWidth);
    }
  }
  const Clock::time_point end = Clock::now();
  return std::chrono::duration<double, std::micro>(end - begin).count() /
         kFramesPerRound;
}

double runCandidate(int effect,
                    const cyd_shader_flow_block_cache::Controls& controls,
                    uint32_t frame) {
  const Clock::time_point begin = Clock::now();
  for (int i = 0; i < kFramesPerRound; ++i) {
    for (int y = 0; y < cyd_shader_flow_block_cache::kHeight; y += 16) {
      cyd_shader_flow_block_cache::renderRect(
          static_cast<cyd_shader_flow_block_cache::Effect>(effect), controls,
          frame + static_cast<uint32_t>(i), 0, y,
          cyd_shader_flow_block_cache::kWidth, 16,
          candidate + y * cyd_shader_flow_block_cache::kWidth);
    }
  }
  const Clock::time_point end = Clock::now();
  return std::chrono::duration<double, std::micro>(end - begin).count() /
         kFramesPerRound;
}

double median(double* values) {
  for (int i = 1; i < kRounds; ++i) {
    const double value = values[i];
    int j = i;
    while (j > 0 && values[j - 1] > value) {
      values[j] = values[j - 1];
      --j;
    }
    values[j] = value;
  }
  return values[kRounds / 2];
}

uint32_t checksum(const uint16_t* pixels, int count) {
  uint32_t sum = 0;
  for (int i = 0; i < count; ++i) sum = (sum * 33U) ^ pixels[i];
  return sum;
}

}  // namespace

int main() {
  const cyd_shader_flow::Controls base_controls = {220, 7, 1};
  const cyd_shader_flow_block_cache::Controls opt_controls = {220, 7, 1};
  for (int effect = 0; effect < 2; ++effect) {
    // Warm both paths, then alternate which implementation runs first to
    // reduce systematic cache/clock-order bias.
    runBaseline(effect, base_controls, 37);
    runCandidate(effect, opt_controls, 37);
    for (int round = 0; round < kRounds; ++round) {
      if (round & 1) {
        candidate_us[round] = runCandidate(effect, opt_controls, 37);
        baseline_us[round] = runBaseline(effect, base_controls, 37);
      } else {
        baseline_us[round] = runBaseline(effect, base_controls, 37);
        candidate_us[round] = runCandidate(effect, opt_controls, 37);
      }
      if (std::memcmp(baseline, candidate, sizeof(baseline)) != 0) {
        std::fprintf(stderr, "ERROR,bench_output_mismatch,effect=%d,round=%d\n",
                     effect, round);
        return 1;
      }
    }
    const double base_median = median(baseline_us);
    const double candidate_median = median(candidate_us);
    std::printf("effect=%s,baseline_us_frame=%.1f,candidate_us_frame=%.1f,"
                "ratio=%.3f,checksum=%08x\n",
                effect == 0 ? "silk" : "braid", base_median, candidate_median,
                candidate_median / base_median,
                checksum(candidate, cyd_shader_flow_block_cache::kPixels));
  }
  return 0;
}

