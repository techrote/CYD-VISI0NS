#include "visions/app.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace visions { namespace population {
Scene* makeStormglassV2g();
size_t stormglassV2gObjectBytes();
extern uint32_t stormglassV2gProjectionSamples;
int stormglassV2gHostCameraEye(const Scene* scene);
uint32_t stormglassV2gHostOrbitPhase(const Scene* scene);
}}

namespace {
bool writePpm(const std::string& path, const std::vector<uint16_t>& pixels) {
  std::FILE* file = std::fopen(path.c_str(), "wb");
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

bool renderPpm(const visions::Scene& scene, const visions::Palette& palette,
               const visions::Parameters& parameters, const std::string& path) {
  const visions::RenderContext context{palette, parameters, -1};
  std::vector<uint16_t> row(visions::kWidth);
  std::vector<uint16_t> image(size_t(visions::kWidth) * visions::kHeight);
  for (int y = 0; y < visions::kHeight; ++y) {
    scene.renderSpan(0, y, visions::kWidth, row.data(), context);
    std::copy(row.begin(), row.end(), image.begin() + size_t(y) * visions::kWidth);
  }
  return writePpm(path, image);
}

bool auditionPreset(unsigned preset, const char* output_directory,
                   uint64_t& final_hash, const visions::Palette& palette) {
  std::array<uint8_t, 101376> arena_memory{};
  std::unique_ptr<visions::Scene> scene(visions::population::makeStormglassV2g());
  if (!scene) return false;
  visions::Arena arena(arena_memory.data(), arena_memory.size());
  if (!scene->init(arena, 0x47564d32u, preset) || arena.used() != 101376u ||
      scene->info().state_bytes != arena.used() || !scene->supportsParallelUpdate()) return false;

  const visions::Parameters parameters{0.58f, 0.52f};
  visions::FrameContext frame{};
  frame.params = parameters;
  frame.horizon_row = -1;
  const unsigned capture_frames[] = {0u, 180u, 360u, 540u};
  uint64_t prior_hash = scene->stateHash();
  unsigned next_capture = 0u;
  uint64_t sample_sum = 0u;
  uint32_t sample_max = 0u;

  for (unsigned i = 0; i <= capture_frames[3]; ++i) {
    if (i != 0u) {
      frame.frame = i - 1u;
      frame.time_ms = (i - 1u) * 16u;
      scene->update(frame);
      sample_sum += visions::population::stormglassV2gProjectionSamples;
      sample_max = std::max(sample_max, visions::population::stormglassV2gProjectionSamples);
    }
    if (next_capture < 4u && i == capture_frames[next_capture]) {
      char path[512];
      std::snprintf(path, sizeof(path), "%s/stormglass-v2g-p%u-f%03u.ppm",
                    output_directory, preset, i);
      if (!renderPpm(*scene, palette, parameters, path)) return false;
      std::printf("preset=%u frame=%u hash=%016llx image=%s\n", preset, i,
                  static_cast<unsigned long long>(scene->stateHash()), path);
      ++next_capture;
    }
    const uint64_t hash = scene->stateHash();
    if (i && hash == prior_hash) return false;
    prior_hash = hash;
  }
  final_hash = scene->stateHash();

  std::array<uint8_t, 101376> replay_memory{};
  std::unique_ptr<visions::Scene> replay(visions::population::makeStormglassV2g());
  visions::Arena replay_arena(replay_memory.data(), replay_memory.size());
  if (!replay || !replay->init(replay_arena, 0x47564d32u, preset)) return false;
  for (unsigned i = 0; i < capture_frames[3]; ++i) {
    frame.frame = i;
    frame.time_ms = i * 16u;
    replay->update(frame);
  }
  if (replay->stateHash() != final_hash) return false;

  const uint64_t default_hash = replay->stateHash();
  replay->setHorizonRow(32, parameters);
  const uint64_t low_horizon_hash = replay->stateHash();
  replay->setHorizonRow(144, parameters);
  const uint64_t high_horizon_hash = replay->stateHash();
  if (default_hash == low_horizon_hash || low_horizon_hash == high_horizon_hash) return false;

  std::printf("preset=%u arena=%zu/%zu object=%zu samples/update avg=%llu max=%u "
              "replay=PASS horizon=PASS final=%016llx\n",
              preset, arena.used(), arena.capacity(),
              visions::population::stormglassV2gObjectBytes(),
              static_cast<unsigned long long>(sample_sum / capture_frames[3]), sample_max,
              static_cast<unsigned long long>(final_hash));
  return true;
}

bool controlEndpointSweep(const char* output_directory,
                          const visions::Palette& palette) {
  struct Endpoint {
    unsigned pace;
    unsigned eye;
    uint64_t hash;
    uint32_t phase;
    uint32_t sample_max;
    uint64_t sample_sum;
  } endpoints[4]{};
  unsigned endpoint_index = 0u;
  for (unsigned pace = 0u; pace <= 1u; ++pace) {
    for (unsigned eye = 0u; eye <= 1u; ++eye) {
      std::array<uint8_t, 101376> arena_memory{};
      std::unique_ptr<visions::Scene> scene(visions::population::makeStormglassV2g());
      visions::Arena arena(arena_memory.data(), arena_memory.size());
      if (!scene || !scene->init(arena, 0x47564d32u, 0u) ||
          arena.used() != 101376u) return false;

      const visions::Parameters parameters{float(pace), float(eye)};
      visions::FrameContext frame{};
      frame.params = parameters;
      frame.horizon_row = -1;
      uint64_t prior_hash = scene->stateHash();
      Endpoint& result = endpoints[endpoint_index];
      result.pace = pace;
      result.eye = eye;
      for (unsigned i = 0; i < 180u; ++i) {
        frame.frame = i;
        frame.time_ms = i * 16u;
        scene->update(frame);
        result.sample_sum += visions::population::stormglassV2gProjectionSamples;
        result.sample_max = std::max(result.sample_max,
                                     visions::population::stormglassV2gProjectionSamples);
        const uint64_t current_hash = scene->stateHash();
        if (current_hash == prior_hash) return false;
        prior_hash = current_hash;
      }

      const int actual_eye = visions::population::stormglassV2gHostCameraEye(scene.get());
      const int expected_eye = eye ? 28 : 22;
      const uint32_t actual_phase = visions::population::stormglassV2gHostOrbitPhase(scene.get());
      const uint32_t expected_phase = 0x4d32u + 180u * (pace ? 146u : 72u);
      if (actual_eye != expected_eye || actual_phase != expected_phase ||
          result.sample_max > 15360u) return false;

      result.hash = scene->stateHash();
      result.phase = actual_phase;
      char path[512];
      std::snprintf(path, sizeof(path), "%s/stormglass-v2g-control-p%u-h%u-f180.ppm",
                    output_directory, pace, eye);
      if (!renderPpm(*scene, palette, parameters, path)) return false;
      std::printf("control pace=%u eye=%u actual_eye=%d phase=%u samples/update avg=%llu max=%u "
                  "state=%016llx image=%s\n", pace, eye, actual_eye, actual_phase,
                  static_cast<unsigned long long>(result.sample_sum / 180u), result.sample_max,
                  static_cast<unsigned long long>(result.hash), path);
      ++endpoint_index;
    }
  }

  if (endpoints[0].phase == endpoints[2].phase ||
      endpoints[1].phase == endpoints[3].phase) return false;
  for (unsigned i = 0; i < 4u; ++i)
    for (unsigned j = i + 1u; j < 4u; ++j)
      if (endpoints[i].hash == endpoints[j].hash) return false;
  std::puts("control endpoint sweep pace=0/1 eye=22/28 verified; PASS");
  return true;
}
}

int main(int argc, char** argv) {
  if (argc != 2) {
    std::fprintf(stderr, "usage: stormglass_v2g_host <output-directory>\n");
    return 2;
  }
  visions::Palette palette{};
  visions::makePalette(2u, palette); // Tidal palette used by current voxel auditions.
  uint64_t hashes[visions::kPresetCount]{};
  for (unsigned preset = 0; preset < visions::kPresetCount; ++preset)
    if (!auditionPreset(preset, argv[1], hashes[preset], palette)) {
      std::fprintf(stderr, "preset %u host audition/replay failed\n", preset);
      return 3;
    }
  if (!controlEndpointSweep(argv[1], palette)) {
    std::fprintf(stderr, "control endpoint sweep failed\n");
    return 5;
  }
  if (hashes[0] == hashes[1] || hashes[1] == hashes[2] || hashes[0] == hashes[2]) {
    std::fprintf(stderr, "preset states are not distinct\n");
    return 4;
  }
  std::puts("Stormglass v2g host audition/replay PASS; no FPS or hardware claim.");
  return 0;
}
