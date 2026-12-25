#include "visions/scene.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <vector>

namespace visions { namespace population {
Scene* makeStormglassV2f();
size_t stormglassV2fObjectBytes();
extern uint32_t stormglassV2fProjectionSamples;
}}

namespace {
void makePreviewPalette(visions::Palette& palette) {
  struct Color { unsigned r, g, b; };
  const Color anchors[6] = {{0, 3, 12}, {2, 18, 40}, {3, 55, 88},
                            {2, 122, 145}, {42, 196, 211}, {221, 249, 242}};
  for (unsigned i = 0; i < 256; ++i) {
    const unsigned segment = std::min(i / 51u, 4u), f = i - segment * 51u;
    const auto& a = anchors[segment];
    const auto& b = anchors[segment + 1u];
    palette.colors[i] = visions::rgb565((a.r * (51u - f) + b.r * f + 25u) / 51u,
                                        (a.g * (51u - f) + b.g * f + 25u) / 51u,
                                        (a.b * (51u - f) + b.b * f + 25u) / 51u);
  }
}

bool writePpm(const char* path, const std::vector<uint16_t>& pixels) {
  std::FILE* file = std::fopen(path, "wb");
  if (!file) return false;
  std::fprintf(file, "P6\n%d %d\n255\n", visions::kWidth, visions::kHeight);
  for (uint16_t c : pixels) {
    const uint8_t rgb[3] = {uint8_t(((c >> 11) & 31u) * 255u / 31u),
                            uint8_t(((c >> 5) & 63u) * 255u / 63u),
                            uint8_t((c & 31u) * 255u / 31u)};
    if (std::fwrite(rgb, 1, sizeof(rgb), file) != sizeof(rgb)) {
      std::fclose(file);
      return false;
    }
  }
  return std::fclose(file) == 0;
}

void render(visions::Scene& scene, const visions::Palette& palette,
            std::vector<uint16_t>& pixels) {
  const visions::RenderContext context{palette, {0.5f, 0.5f}};
  for (int y = 0; y < visions::kHeight; ++y)
    scene.renderSpan(0, y, visions::kWidth,
                     pixels.data() + size_t(y) * visions::kWidth, context);
}
}

int main(int argc, char** argv) {
  if (argc != 2) {
    std::fprintf(stderr, "usage: stormglass_v2f_host <output-directory>\n");
    return 2;
  }
  std::array<uint8_t, 101376> arena_memory{};
  visions::Palette palette{};
  makePreviewPalette(palette);
  std::vector<uint16_t> pixels(size_t(visions::kWidth) * visions::kHeight);
  std::array<uint64_t, visions::kPresetCount> final_hashes{};

  for (unsigned preset = 0; preset < visions::kPresetCount; ++preset) {
    std::unique_ptr<visions::Scene> scene(visions::population::makeStormglassV2f());
    if (!scene) return 3;
    visions::Arena arena(arena_memory.data(), arena_memory.size());
    if (!scene->init(arena, 0, preset) || arena.used() != 101376u ||
        scene->info().state_bytes != arena.used() || !scene->supportsParallelUpdate()) return 4;
    const uint64_t initial_hash = scene->stateHash();
    visions::FrameContext frame{};
    frame.params = {0.48f, 0.50f};
    frame.horizon_row = -1;
    const char* outdir = argv[1];
    auto saveCheckpoint = [&](unsigned frame_no) {
      render(*scene, palette, pixels);
      char path[512];
      std::snprintf(path, sizeof(path), "%s/stormglass-v2f-preset-%u-frame-%03u.ppm",
                    outdir, preset, frame_no);
      if (!writePpm(path, pixels)) return false;
      std::printf("preset=%u frame=%u hash=%016llx image=%s\n", preset, frame_no,
                  static_cast<unsigned long long>(scene->stateHash()), path);
      return true;
    };
    if (!saveCheckpoint(0)) return 6;
    uint64_t sample_sum = 0;
    uint32_t sample_max = 0;
    for (unsigned i = 0; i < 96; ++i) {
      frame.frame = i;
      frame.time_ms = i * 16u;
      scene->update(frame);
      sample_sum += visions::population::stormglassV2fProjectionSamples;
      sample_max = std::max(sample_max, visions::population::stormglassV2fProjectionSamples);
      if (i + 1u == 48u || i + 1u == 96u) {
        if (!saveCheckpoint(i + 1u)) return 6;
      }
    }
    if (initial_hash == scene->stateHash()) return 5;
    final_hashes[preset] = scene->stateHash();

    std::array<uint8_t, 101376> replay_memory{};
    std::unique_ptr<visions::Scene> replay(visions::population::makeStormglassV2f());
    visions::Arena replay_arena(replay_memory.data(), replay_memory.size());
    if (!replay || !replay->init(replay_arena, 0, preset)) return 7;
    for (unsigned i = 0; i < 96; ++i) {
      frame.frame = i;
      frame.time_ms = i * 16u;
      replay->update(frame);
    }
    if (replay->stateHash() != final_hashes[preset]) return 8;
    scene->setHorizonRow(32, frame.params);
    const uint64_t low_horizon_hash = scene->stateHash();
    scene->setHorizonRow(144, frame.params);
    const uint64_t high_horizon_hash = scene->stateHash();
    scene->setHorizonRow(-1, frame.params);
    if (low_horizon_hash == high_horizon_hash ||
        scene->stateHash() != final_hashes[preset]) return 10;
    std::printf("preset=%u arena=%zu object=%zu samples/frame avg=%llu max=%u\n",
                preset, arena.used(), visions::population::stormglassV2fObjectBytes(),
                static_cast<unsigned long long>(sample_sum / 96u), sample_max);
  }
  if (final_hashes[0] == final_hashes[1] || final_hashes[1] == final_hashes[2] ||
      final_hashes[0] == final_hashes[2]) return 9;
  return 0;
}
