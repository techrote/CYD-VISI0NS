#include "visions/scene.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace visions { namespace population { Scene* makeCanopyVoxel(); }}
#if defined(VISIONS_CANOPY_COUNT_WORK)
namespace visions { namespace population { extern uint32_t canopyProjectionSamples; }}
#endif

int main(int argc, char** argv) {
  if (argc < 2 || argc > 3) {
    std::cerr << "usage: canopy_{reference|optimized} OUTPUT_DIR [HORIZON_ROW]\n";
    return 2;
  }

  const std::string outputDir = argv[1];
  int horizonOverride = -1;
  if (argc == 3) {
    try { horizonOverride = std::stoi(argv[2]); }
    catch (const std::exception&) { return 2; }
  }
  for (unsigned preset = 0; preset < visions::kPresetCount; ++preset) {
    std::unique_ptr<visions::Scene> scene(visions::population::makeCanopyVoxel());
    if (!scene) return 3;
    const visions::SceneInfo& info = scene->info();
    std::vector<uint8_t> arenaStorage(144u * 1024u, 0u);
    visions::Arena arena(arenaStorage.data(), arenaStorage.size());
#if defined(VISIONS_CANOPY_COUNT_WORK)
    visions::population::canopyProjectionSamples = 0;
#endif
    if (!scene->init(arena, info.default_seed, preset)) return 4;
    if (arena.used() != info.state_bytes) {
      std::cerr << "arena mismatch preset=" << preset << " used=" << arena.used()
                << " info=" << info.state_bytes << "\n";
      return 5;
    }

    visions::Palette palette{};
    std::vector<uint16_t> pixels(size_t(visions::kWidth) * size_t(visions::kHeight));
    for (unsigned frame = 0; frame <= 36; ++frame) {
      const int requestedHorizon = frame ? horizonOverride : -1;
      if (frame) {
        visions::FrameContext update;
        update.frame = frame;
        update.time_ms = frame * 16u;
        update.params.x = 0.5f;
        update.params.y = 0.5f;
        update.horizon_row = int16_t(requestedHorizon);
        scene->update(update);
      }
      visions::RenderContext render{palette, visions::Parameters{}};
      render.horizon_row = int16_t(requestedHorizon);
      for (int y = 0; y < visions::kHeight; ++y)
        scene->renderSpan(0, y, visions::kWidth,
                          pixels.data() + size_t(y) * size_t(visions::kWidth), render);

      std::ostringstream filename;
      filename << outputDir << "/p" << preset << "-frame-" << std::setw(2)
               << std::setfill('0') << frame << ".rgb565";
      std::ofstream output(filename.str(), std::ios::binary | std::ios::trunc);
      if (!output) return 6;
      output.write(reinterpret_cast<const char*>(pixels.data()),
                   std::streamsize(pixels.size() * sizeof(uint16_t)));
      if (!output) return 7;
      const int reportedHorizon = requestedHorizon < 0
        ? 54 : std::max(32, std::min(144, requestedHorizon));
      std::cout << "preset=" << preset << " frame=" << frame
                << " state=0x" << std::hex << scene->stateHash() << std::dec;
#if defined(VISIONS_CANOPY_COUNT_WORK)
      std::cout << " samples=" << visions::population::canopyProjectionSamples;
      visions::population::canopyProjectionSamples = 0;
#endif
      std::cout << " horizon=" << reportedHorizon << "\n";
    }
    std::cout << "preset=" << preset << " arena_used=" << arena.used()
              << " state_bytes=" << info.state_bytes << "\n";
  }
  return 0;
}
