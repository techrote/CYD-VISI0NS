#include "shader_flow_quality.h"
#include "../../shader_flow.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

const int kRounds = 11;
const int kFramesPerRound = 6;
uint16_t reference[cyd_shader_flow::kPixels];
uint16_t candidate[cyd_shader_flow_quality::kPixels];
double reference_us[kRounds];
double candidate_us[kRounds];

typedef std::chrono::steady_clock Clock;

double renderReference(cyd_shader_flow::Effect effect, uint32_t first_frame) {
  const cyd_shader_flow::Controls controls = {220, 7, 1};
  const Clock::time_point begin = Clock::now();
  for (int frame = 0; frame < kFramesPerRound; ++frame) {
    const uint32_t tick = first_frame + static_cast<uint32_t>(frame);
    for (int y = 0; y < cyd_shader_flow::kHeight; y += 16) {
      cyd_shader_flow::renderRect(effect, controls, tick,
                                  0, y, cyd_shader_flow::kWidth, 16,
                                  reference + y * cyd_shader_flow::kWidth);
    }
  }
  const Clock::time_point end = Clock::now();
  return std::chrono::duration<double, std::micro>(end - begin).count() /
         kFramesPerRound;
}

double renderCandidate(cyd_shader_flow_quality::Effect effect,
                       uint32_t first_frame) {
  const cyd_shader_flow_quality::Controls controls = {220, 7, 1};
  const Clock::time_point begin = Clock::now();
  for (int frame = 0; frame < kFramesPerRound; ++frame) {
    const uint32_t tick = first_frame + static_cast<uint32_t>(frame);
    for (int y = 0; y < cyd_shader_flow_quality::kHeight; y += 16) {
      cyd_shader_flow_quality::renderRect(
          effect, controls, tick, 0, y, cyd_shader_flow_quality::kWidth, 16,
          candidate + y * cyd_shader_flow_quality::kWidth);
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

bool checkTiles() {
  const cyd_shader_flow_quality::Controls controls = {220, 7, 1};
  static uint16_t whole[cyd_shader_flow_quality::kPixels];
  for (int effect = 0; effect <= cyd_shader_flow_quality::kBraidFast; ++effect) {
    const cyd_shader_flow_quality::Effect mode =
        static_cast<cyd_shader_flow_quality::Effect>(effect);
    cyd_shader_flow_quality::renderFrame(mode, controls, 37, whole);
    for (int y = 0; y < cyd_shader_flow_quality::kHeight; y += 16) {
      cyd_shader_flow_quality::renderRect(
          mode, controls, 37, 0, y, cyd_shader_flow_quality::kWidth, 16,
          candidate + y * cyd_shader_flow_quality::kWidth);
    }
    if (std::memcmp(whole, candidate, sizeof(whole)) != 0) {
      std::fprintf(stderr, "ERROR,tile_output_mismatch,preset=%d\n", effect);
      return false;
    }
  }
  std::puts("PASS,16_row_tiles_match_full_candidate_frames");
  return true;
}

void bench(const char* name, cyd_shader_flow_quality::Effect effect,
           cyd_shader_flow::Effect reference_effect) {
  renderReference(reference_effect, 37);
  renderCandidate(effect, 37);
  for (int round = 0; round < kRounds; ++round) {
    if (round & 1) {
      candidate_us[round] = renderCandidate(effect, 37);
      reference_us[round] = renderReference(reference_effect, 37);
    } else {
      reference_us[round] = renderReference(reference_effect, 37);
      candidate_us[round] = renderCandidate(effect, 37);
    }
  }
  const double ref = median(reference_us);
  const double cand = median(candidate_us);
  std::printf("preset=%s,reference_us_frame=%.1f,candidate_us_frame=%.1f,"
              "ratio=%.3f\n", name, ref, cand, cand / ref);
}

}  // namespace

int main() {
  if (!checkTiles()) return 1;
  bench("silk_woven_6_sines", cyd_shader_flow_quality::kSilkWoven,
        cyd_shader_flow::kSilkFlow);
  bench("silk_soft_5_sines", cyd_shader_flow_quality::kSilkSoft,
        cyd_shader_flow::kSilkFlow);
  bench("silk_fast_4_sines", cyd_shader_flow_quality::kSilkFast,
        cyd_shader_flow::kSilkFlow);
  bench("braid_soft_5_sines", cyd_shader_flow_quality::kBraidSoft,
        cyd_shader_flow::kBraidedCurrents);
  bench("braid_fast_4_sines", cyd_shader_flow_quality::kBraidFast,
        cyd_shader_flow::kBraidedCurrents);
  return 0;
}
