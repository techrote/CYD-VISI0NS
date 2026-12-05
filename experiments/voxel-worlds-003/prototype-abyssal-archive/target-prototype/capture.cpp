#include "abyssal_archive_voxel.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace visions;
using namespace visions::population;

namespace {
constexpr size_t kArenaBytes = 101376u;
uint64_t pixelHash(const std::vector<uint16_t>& pixels) {
  return hashBytes(pixels.data(), pixels.size() * sizeof(uint16_t));
}
struct WorkSummary {
  uint64_t samples = 0, clear = 0, floor = 0, wall = 0, ribs = 0;
  uint32_t maxSamples = 0;
};
void capture(Scene& scene, std::vector<uint16_t>& pixels) {
  Palette palette{};
  RenderContext context{palette, Parameters{}, -1};
  for (int y = 0; y < kHeight; ++y)
    scene.renderSpan(0, y, kWidth, pixels.data() + size_t(y) * kWidth, context);
}
bool writePpm(const char* path, const std::vector<uint16_t>& pixels) {
  FILE* f = std::fopen(path, "wb");
  if (!f) return false;
  std::fprintf(f, "P6\n%d %d\n255\n", kWidth, kHeight);
  for (uint16_t p : pixels) {
    const uint8_t rgb[3] = {uint8_t(((p >> 11) & 31u) * 255u / 31u),
                            uint8_t(((p >> 5) & 63u) * 255u / 63u),
                            uint8_t((p & 31u) * 255u / 31u)};
    if (std::fwrite(rgb, 1, sizeof(rgb), f) != sizeof(rgb)) { std::fclose(f); return false; }
  }
  return std::fclose(f) == 0;
}
}

int main(int argc, char** argv) {
  const char* previewPrefix = argc > 1 ? argv[1] : "abyssal-archive";
  std::vector<uint8_t> bytes(kArenaBytes);
  std::vector<uint16_t> pixels(size_t(kWidth) * kHeight);
  std::array<uint64_t, kPresetCount> presetHashes{};
  std::array<double, kPresetCount> hostMedianUs{}, hostP95Us{}, hostMaxUs{};
  std::array<WorkSummary, kPresetCount> work{};

  for (unsigned preset = 0; preset < kPresetCount; ++preset) {
    Arena arena(bytes.data(), bytes.size());
    arena.reset();
    Scene* scene = makeAbyssalArchiveVoxel();
    if (!scene || !scene->init(arena, 0xA8A55A17u, preset) || arena.used() != kArenaBytes) return 10;
    capture(*scene, pixels);
    const uint64_t initial = pixelHash(pixels);

    FrameContext frame{};
    frame.params = Parameters{0.45f, 0.43f};
    std::array<double, 128> updateUs{};
    std::vector<uint16_t> auditionPixels(pixels.size());
    uint64_t auditionHash = 0;
    for (unsigned i = 0; i < updateUs.size(); ++i) {
      frame.frame = i;
      const auto begin = std::chrono::steady_clock::now();
      scene->update(frame);
      const auto end = std::chrono::steady_clock::now();
      updateUs[i] = std::chrono::duration<double, std::micro>(end - begin).count();
#if defined(VISIONS_ABYSSAL_COUNT_WORK)
      const auto& counters = gAbyssalArchiveWork;
      auto& summary = work[preset];
      summary.samples += counters.depth_samples;
      summary.clear += counters.clear_writes;
      summary.floor += counters.floor_writes;
      summary.wall += counters.wall_writes;
      summary.ribs += counters.rib_writes;
      summary.maxSamples = std::max(summary.maxSamples, counters.depth_samples);
#endif
      if (i == 47u) {
        capture(*scene, auditionPixels);
        auditionHash = pixelHash(auditionPixels);
      }
    }
    std::sort(updateUs.begin(), updateUs.end());
    hostMedianUs[preset] = (updateUs[63] + updateUs[64]) * 0.5;
    hostP95Us[preset] = updateUs[121];
    hostMaxUs[preset] = updateUs[127];
    capture(*scene, pixels);
    presetHashes[preset] = auditionHash;
    if (!presetHashes[preset] || presetHashes[preset] == initial) return 11;
    char previewPath[1024];
    const int pathLength = std::snprintf(previewPath, sizeof(previewPath), "%s-preset%u.ppm", previewPrefix, preset);
    if (pathLength <= 0 || size_t(pathLength) >= sizeof(previewPath) || !writePpm(previewPath, auditionPixels)) return 12;

    const uint64_t advancedHash = scene->stateHash();
    const uint64_t finalPixelHash = pixelHash(pixels);
    scene->setHorizonRow(32, frame.params);
    const uint64_t lowerView = scene->stateHash();
    capture(*scene, pixels);
    const uint64_t lowerPixels = pixelHash(pixels);
    if (lowerView == advancedHash || lowerPixels == presetHashes[preset]) return 13;
    scene->setHorizonRow(-1, frame.params);
    capture(*scene, pixels);
    if (pixelHash(pixels) != finalPixelHash || scene->stateHash() != advancedHash) return 14;

    delete scene;
  }
  if (presetHashes[0] == presetHashes[1] || presetHashes[1] == presetHashes[2]) return 15;
  std::printf("PASS presets=3 updates=128 per-preset arena=%zu\n", kArenaBytes);
  std::printf("preset_frame_hashes=%016llx,%016llx,%016llx\n",
              static_cast<unsigned long long>(presetHashes[0]),
              static_cast<unsigned long long>(presetHashes[1]),
              static_cast<unsigned long long>(presetHashes[2]));
  for (unsigned preset = 0; preset < kPresetCount; ++preset)
    std::printf("preset%u_host_projection_us median=%.1f p95=%.1f max=%.1f\n", preset,
                hostMedianUs[preset], hostP95Us[preset], hostMaxUs[preset]);
#if defined(VISIONS_ABYSSAL_COUNT_WORK)
  for (unsigned preset = 0; preset < kPresetCount; ++preset) {
    const auto& summary = work[preset];
    std::printf("preset%u_work_per_update samples_avg=%llu samples_max=%u clear=%llu floor=%llu wall=%llu ribs=%llu\n",
                preset, static_cast<unsigned long long>(summary.samples / 128u), summary.maxSamples,
                static_cast<unsigned long long>(summary.clear / 128u),
                static_cast<unsigned long long>(summary.floor / 128u),
                static_cast<unsigned long long>(summary.wall / 128u),
                static_cast<unsigned long long>(summary.ribs / 128u));
  }
#endif
  std::printf("preview_prefix=%s\n", previewPrefix);
  return 0;
}
