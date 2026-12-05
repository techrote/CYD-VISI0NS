#include "visions/app.h"
#include "visions/population/common.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace vp = visions::population;
namespace visions::population { visions::Scene* makeStormglassV2d(); }

// Exercises the same disjoint-column update callback used by the target path.
// The two ranges are run sequentially here; this checks ownership and output
// parity, not host-thread or target multicore timing.
class SplitColumns final : public visions::ComputeExecutor {
 public:
  void forRows(unsigned rows, Function function, void* context) override {
    const unsigned split = rows / 2u;
    function(context, 0u, split);
    function(context, split, rows);
  }
};

struct Instance {
  std::unique_ptr<visions::Scene> scene{vp::makeStormglassV2d()};
  std::vector<uint8_t> arena_memory = std::vector<uint8_t>(101376u);
  visions::Arena arena{arena_memory.data(), arena_memory.size()};
  std::array<uint16_t, visions::kWidth * visions::kHeight> pixels{};
};

static void render(const visions::Scene& scene, const visions::RenderContext& context,
                   std::array<uint16_t, visions::kWidth * visions::kHeight>& pixels) {
  for (int y = 0; y < visions::kHeight; ++y)
    scene.renderSpan(0, y, visions::kWidth, pixels.data() + y * visions::kWidth, context);
}

static void writePpm(const std::filesystem::path& path,
                     const std::array<uint16_t, visions::kWidth * visions::kHeight>& pixels) {
  std::ofstream out(path, std::ios::binary);
  out << "P6\n" << visions::kWidth << ' ' << visions::kHeight << "\n255\n";
  for (uint16_t value : pixels) {
    const unsigned r = ((value >> 11) & 31u) * 255u / 31u;
    const unsigned g = ((value >> 5) & 63u) * 255u / 63u;
    const unsigned b = (value & 31u) * 255u / 31u;
    const char rgb[3] = {char(r), char(g), char(b)};
    out.write(rgb, sizeof(rgb));
  }
  if (!out) throw std::runtime_error("snapshot write failed: " + path.string());
}

int main(int argc, char** argv) {
  const std::filesystem::path output = argc > 1 ? argv[1] : "build-v2d";
  std::filesystem::create_directories(output);
  for (unsigned preset = 0; preset < visions::kPresetCount; ++preset) {
    Instance serial;
    Instance split;
    if (!serial.scene || !split.scene) throw std::runtime_error("scene factory failed");
    const uint32_t seed = 0x53544734u;
    if (!serial.scene->init(serial.arena, seed, preset) ||
        !split.scene->init(split.arena, seed, preset))
      throw std::runtime_error("scene initialization failed");
    if (serial.arena.used() != 101376u || split.arena.used() != 101376u)
      throw std::runtime_error("arena accounting mismatch");

    visions::Palette palette{};
    visions::makePalette(preset == 0 ? 2u : preset == 1 ? 6u : 7u, palette);
    visions::Parameters params{0.45f, 0.5f};
    const visions::RenderContext initial_context{palette, params, -1};
    render(*serial.scene, initial_context, serial.pixels);
    render(*split.scene, initial_context, split.pixels);
    if (serial.pixels != split.pixels || serial.scene->stateHash() != split.scene->stateHash())
      throw std::runtime_error("initial serial/split parity mismatch");
    writePpm(output / ("stormglass_v2d_p" + std::to_string(preset) + "_f000.ppm"), serial.pixels);

    SplitColumns executor;
    for (unsigned frame = 1; frame <= 500; ++frame) {
      params.x = 0.45f;
      params.y = 0.5f;
      constexpr int16_t horizon = -1;
      visions::FrameContext serial_frame{frame, frame * 16u, 1.0f / 60.0f, params, horizon, nullptr};
      visions::FrameContext split_frame{frame, frame * 16u, 1.0f / 60.0f, params, horizon, &executor};
      serial.scene->update(serial_frame);
      split.scene->update(split_frame);
      if (serial.scene->stateHash() != split.scene->stateHash())
        throw std::runtime_error("serial/split state mismatch at frame " + std::to_string(frame));
      if (frame % 100u == 0u) {
        const visions::RenderContext context{palette, params, horizon};
        render(*serial.scene, context, serial.pixels);
        render(*split.scene, context, split.pixels);
        if (serial.pixels != split.pixels)
          throw std::runtime_error("serial/split pixel mismatch at frame " + std::to_string(frame));
        writePpm(output / ("stormglass_v2d_p" + std::to_string(preset) + "_f" +
                           (frame < 100u ? "0" : "") + std::to_string(frame) + ".ppm"), serial.pixels);
      }
    }
    const int16_t horizons[] = {32, 144, -1};
    const visions::Parameters extremes[] = {{0.0f, 0.0f}, {1.0f, 1.0f}, {0.5f, 0.5f}};
    for (unsigned i = 0; i < 3u; ++i) {
      const uint32_t frame = 501u + i;
      visions::FrameContext serial_frame{frame, frame * 16u, 1.0f / 60.0f, extremes[i], horizons[i], nullptr};
      visions::FrameContext split_frame{frame, frame * 16u, 1.0f / 60.0f, extremes[i], horizons[i], &executor};
      serial.scene->update(serial_frame);
      split.scene->update(split_frame);
      if (serial.scene->stateHash() != split.scene->stateHash())
        throw std::runtime_error("serial/split parameter test state mismatch");
      const visions::RenderContext context{palette, extremes[i], horizons[i]};
      render(*serial.scene, context, serial.pixels);
      render(*split.scene, context, split.pixels);
      if (serial.pixels != split.pixels)
        throw std::runtime_error("serial/split parameter test pixel mismatch");
    }
    std::cout << "PASS preset=" << preset << " arena=" << serial.arena.used()
              << " bytes state=0x" << std::hex << serial.scene->stateHash() << std::dec << '\n';
  }
  std::cout << "PASS 3 presets x 500 frames plus 3 parameter endpoints; serial/split state and sampled RGB565 frames match.\n";
}
