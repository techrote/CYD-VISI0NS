#include "visions/scene.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace visions { namespace population { Scene* makeCanopyVoxel(); }}

namespace {
using Pixels = std::vector<uint16_t>;

Pixels render(const visions::Scene& scene, const visions::Palette& palette,
              const visions::Parameters& params, int16_t horizon) {
  Pixels pixels(size_t(visions::kWidth) * size_t(visions::kHeight));
  visions::RenderContext context{palette, params};
  context.horizon_row = horizon;
  for (int y = 0; y < visions::kHeight; ++y)
    scene.renderSpan(0, y, visions::kWidth,
                     pixels.data() + size_t(y) * size_t(visions::kWidth), context);
  return pixels;
}

bool writePixels(const std::string& path, const Pixels& pixels) {
  std::ofstream output(path, std::ios::binary | std::ios::trunc);
  if (!output) return false;
  output.write(reinterpret_cast<const char*>(pixels.data()),
               std::streamsize(pixels.size() * sizeof(uint16_t)));
  return bool(output);
}

size_t changedPixels(const Pixels& a, const Pixels& b) {
  size_t count = 0;
  for (size_t i = 0; i < a.size(); ++i) count += a[i] != b[i];
  return count;
}
}

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: canopy_paused_horizon OUTPUT_DIR\n";
    return 2;
  }
  const std::string outputDir = argv[1];
  visions::Palette palette{};
  visions::Parameters params{};
  params.x = 0.5f;
  params.y = 0.5f;

  for (unsigned preset = 0; preset < visions::kPresetCount; ++preset) {
    std::unique_ptr<visions::Scene> scene(visions::population::makeCanopyVoxel());
    if (!scene) return 3;
    const visions::SceneInfo& info = scene->info();
    std::vector<uint8_t> arenaStorage(144u * 1024u, 0u);
    visions::Arena arena(arenaStorage.data(), arenaStorage.size());
    if (!scene->init(arena, info.default_seed, preset) || arena.used() != info.state_bytes)
      return 4;

    const uint64_t defaultHash = scene->stateHash();
    const Pixels defaultPixels = render(*scene, palette, params, -1);
    if (!writePixels(outputDir + "/p" + std::to_string(preset) + "-default.rgb565", defaultPixels))
      return 5;

    scene->setHorizonRow(32, params); // Simulate a control change while paused.
    const uint64_t lowHash = scene->stateHash();
    const Pixels lowPixels = render(*scene, palette, params, 32);
    if (!writePixels(outputDir + "/p" + std::to_string(preset) + "-paused-h32.rgb565", lowPixels))
      return 6;
    const size_t lowChanged = changedPixels(defaultPixels, lowPixels);

    scene->setHorizonRow(31, params); // Must clamp to the same active row 32.
    const uint64_t clampedLowHash = scene->stateHash();
    const Pixels clampedLowPixels = render(*scene, palette, params, 31);

    scene->setHorizonRow(144, params);
    const uint64_t highHash = scene->stateHash();
    const Pixels highPixels = render(*scene, palette, params, 144);
    scene->setHorizonRow(145, params); // Must clamp to the same active row 144.
    const uint64_t clampedHighHash = scene->stateHash();
    const Pixels clampedHighPixels = render(*scene, palette, params, 145);

    scene->setHorizonRow(54, params);
    const uint64_t restoredHash = scene->stateHash();
    const Pixels restoredPixels = render(*scene, palette, params, 54);
    scene->setHorizonRow(-1, params);
    const uint64_t autoHash = scene->stateHash();
    const Pixels autoPixels = render(*scene, palette, params, -1);

    const bool rowChangedState = lowHash != defaultHash;
    const bool clampsExact = clampedLowHash == lowHash && clampedLowPixels == lowPixels
                          && clampedHighHash == highHash && clampedHighPixels == highPixels;
    const bool restoresExact = restoredHash == defaultHash && restoredPixels == defaultPixels
                            && autoHash == defaultHash && autoPixels == defaultPixels;
    const bool passes = lowChanged > 0u && rowChangedState && clampsExact && restoresExact;
    std::cout << "{\"preset\":" << preset
              << ",\"default_state\":\"0x" << std::hex << defaultHash
              << "\",\"paused_h32_state\":\"0x" << lowHash << std::dec
              << "\",\"h32_changed_pixels\":" << lowChanged
              << ",\"horizon_changes_state_hash\":" << (rowChangedState ? "true" : "false")
              << ",\"31_to_32_and_145_to_144_clamp_exact\":" << (clampsExact ? "true" : "false")
              << ",\"h54_and_auto_restore_default_frame_and_state\":" << (restoresExact ? "true" : "false")
              << ",\"passed\":" << (passes ? "true" : "false") << "}\n";
    if (!passes) return 7;
  }
  return 0;
}
