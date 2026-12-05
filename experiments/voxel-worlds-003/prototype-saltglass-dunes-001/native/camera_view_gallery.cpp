#include "saltglass_dunes_voxel.h"
#include "visions/app.h"
#include "visions/population/common.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace visions;
using namespace visions::population;

namespace {
constexpr size_t kPixels = size_t(kWidth) * size_t(kHeight);
#ifndef VISIONS_SALTGLASS_MAX_DEPTH
#define VISIONS_SALTGLASS_MAX_DEPTH 72u
#endif

bool savePpm(const std::string& path, const std::vector<uint16_t>& pixels) {
  std::ofstream output(path, std::ios::binary);
  if (!output) return false;
  output << "P6\n" << kWidth << ' ' << kHeight << "\n255\n";
  for (uint16_t pixel : pixels) {
    const unsigned r5 = (pixel >> 11) & 31u;
    const unsigned g6 = (pixel >> 5) & 63u;
    const unsigned b5 = pixel & 31u;
    const char rgb[3] = {char((r5 << 3) | (r5 >> 2)),
                         char((g6 << 2) | (g6 >> 4)),
                         char((b5 << 3) | (b5 >> 2))};
    output.write(rgb, sizeof(rgb));
  }
  return bool(output);
}

bool renderView(const std::string& output_dir, unsigned horizon,
                float camera_y) {
  std::unique_ptr<Scene> scene(makeSaltglassDunesVoxel());
  if (!scene) return false;
  const SceneInfo& info = scene->info();
  std::vector<uint8_t> memory(info.state_bytes);
  Arena arena(memory.data(), memory.size());
  if (!scene->init(arena, info.default_seed, 0) || arena.failed()) return false;

  const Parameters params{0.5f, camera_y};
  for (unsigned frame_index = 0; frame_index < 24; ++frame_index) {
    FrameContext frame{};
    frame.frame = frame_index;
    frame.params = params;
    scene->update(frame);
  }
  scene->setHorizonRow(static_cast<int16_t>(horizon), params);

  Palette palette{};
  makePalette(0, palette);
  const RenderContext context{palette, params, static_cast<int16_t>(horizon)};
  std::vector<uint16_t> pixels(kPixels);
  for (int y = 0; y < kHeight; ++y)
    scene->renderSpan(0, y, kWidth, pixels.data() + size_t(y) * kWidth, context);

  const unsigned eye_height = 27u + unsigned(camera_y * 12.0f + 0.5f);
  const std::string name = output_dir + "\\depth-" +
      std::to_string(VISIONS_SALTGLASS_MAX_DEPTH) + "-horizon-" +
      std::to_string(horizon) + "-eye-" + std::to_string(eye_height) + ".ppm";
  const uint64_t hash = hashBytes(pixels.data(), pixels.size() * sizeof(uint16_t));
  if (!savePpm(name, pixels)) return false;
  std::cout << VISIONS_SALTGLASS_MAX_DEPTH << ',' << horizon << ',' << eye_height
            << ',' << name << ',' << std::hex << hash << std::dec << '\n';
  return true;
}
} // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: saltglass_camera_views OUTPUT_DIRECTORY\n";
    return 2;
  }
  const std::string output_dir = argv[1];
  std::cout << "depth,horizon_row,eye_height,path,rgb565_fnv1a64\n";
  for (unsigned horizon : {72u, 54u, 42u, 32u})
    if (!renderView(output_dir, horizon, 1.0f)) return 3;
  if (VISIONS_SALTGLASS_MAX_DEPTH == 72u)
    for (float camera_y : {0.0f, 0.5f, 1.0f})
      for (unsigned horizon : {72u, 54u, 42u, 32u})
        if (!renderView(output_dir, horizon, camera_y)) return 4;
  return 0;
}
