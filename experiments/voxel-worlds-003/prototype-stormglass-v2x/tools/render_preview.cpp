#include "visions/app.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace visions { namespace population {
Scene* makeStormglassV2e();
}}

int main(int argc, char** argv) {
  using namespace visions;
  const unsigned preset = argc > 1 ? unsigned(std::stoul(argv[1])) : 0u;
  const unsigned frames = argc > 2 ? unsigned(std::stoul(argv[2])) : 90u;
  const char* output = argc > 3 ? argv[3] : "stormglass_v2e.ppm";
  const int horizon = argc > 4 ? std::stoi(argv[4]) : -1;
  if (preset >= kPresetCount || frames > 10000u ||
      (horizon != -1 && (horizon < 32 || horizon > 144))) return 2;

  Scene* scene = population::makeStormglassV2e();
  if (!scene) return 3;
  std::vector<uint8_t> arena_storage(scene->info().state_bytes);
  Arena arena(arena_storage.data(), arena_storage.size());
  if (!scene->init(arena, scene->info().default_seed, preset)) return 4;

  FrameContext frame;
  frame.params = {0.43f, 0.50f};
  for (unsigned i = 0; i < frames; ++i) {
    frame.frame = i;
    frame.time_ms = i * 16u;
    frame.horizon_row = int16_t(horizon);
    scene->update(frame);
  }

  Palette palette;
  makePalette(2u, palette); // Tidal palette.
  const RenderContext render{palette, frame.params, -1};
  std::vector<uint16_t> row(kWidth);
  std::ofstream image(output, std::ios::binary);
  if (!image) return 5;
  image << "P6\n" << kWidth << " " << kHeight << "\n255\n";
  for (int y = 0; y < kHeight; ++y) {
    scene->renderSpan(0, y, kWidth, row.data(), render);
    for (const uint16_t pixel : row) {
      const unsigned char rgb[3] = {
        static_cast<unsigned char>(((pixel >> 11) & 31u) * 255u / 31u),
        static_cast<unsigned char>(((pixel >> 5) & 63u) * 255u / 63u),
        static_cast<unsigned char>((pixel & 31u) * 255u / 31u)
      };
      image.write(reinterpret_cast<const char*>(rgb), sizeof(rgb));
    }
  }
  std::cerr << "arena=" << arena.used() << '/' << arena.capacity()
            << " frames=" << frames << " hash=" << scene->stateHash()
            << " file=" << output << '\n';
  return image ? 0 : 6;
}
