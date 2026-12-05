#include "visions/app.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace visions { namespace population {
Scene* makeStormglassV2j();
size_t stormglassV2jObjectBytes();
}}

namespace {
struct Rendered {
  std::vector<uint16_t> pixels;
  uint64_t state_hash = 0;
  uint64_t image_hash = 0;
  size_t arena_used = 0;
};

bool render(unsigned preset, unsigned frames, int horizon, float pace, float eye,
            Rendered& result) {
  using namespace visions;
  Scene* scene = population::makeStormglassV2j();
  if (!scene) return false;
  const size_t capacity = scene->info().state_bytes;
  std::vector<uint8_t> storage(capacity);
  Arena arena(storage.data(), storage.size());
  if (!scene->init(arena, scene->info().default_seed, preset)) { delete scene; return false; }
  FrameContext frame;
  frame.params = {pace, eye};
  frame.horizon_row = int16_t(horizon);
  for (unsigned i = 0; i < frames; ++i) {
    frame.frame = i;
    frame.time_ms = i * 16u;
    scene->update(frame);
  }
  Palette palette;
  makePalette(2u, palette);
  const RenderContext context{palette, frame.params, int16_t(horizon)};
  result.pixels.resize(size_t(kWidth) * size_t(kHeight));
  for (int y = 0; y < kHeight; ++y)
    scene->renderSpan(0, y, kWidth, result.pixels.data() + size_t(y) * kWidth, context);
  result.state_hash = scene->stateHash();
  result.image_hash = hashBytes(result.pixels.data(), result.pixels.size() * sizeof(uint16_t));
  result.arena_used = arena.used();
  delete scene;
  return result.arena_used == capacity;
}

bool writePpm(const char* path, const std::vector<uint16_t>& pixels) {
  std::ofstream out(path, std::ios::binary);
  if (!out) return false;
  out << "P6\n320 240\n255\n";
  for (const uint16_t p : pixels) {
    const char rgb[3] = {
      char(((p >> 11) & 31u) * 255u / 31u),
      char(((p >> 5) & 63u) * 255u / 63u),
      char((p & 31u) * 255u / 31u)
    };
    out.write(rgb, sizeof(rgb));
  }
  return bool(out);
}
}

int main(int argc, char** argv) {
  using namespace visions;
  const unsigned preset = argc > 1 ? unsigned(std::stoul(argv[1])) : 0u;
  const unsigned frames = argc > 2 ? unsigned(std::stoul(argv[2])) : 0u;
  const char* output = argc > 3 ? argv[3] : "stormglass_v2j.ppm";
  const int horizon = argc > 4 ? std::stoi(argv[4]) : -1;
  const float pace = argc > 5 ? std::stof(argv[5]) : 0.40f;
  const float eye = argc > 6 ? std::stof(argv[6]) : 0.34f;
  if (preset >= kPresetCount || frames > 4096u ||
      (horizon != -1 && (horizon < 32 || horizon > 144)) ||
      pace < 0.0f || pace > 1.0f || eye < 0.0f || eye > 1.0f) return 2;

  Rendered first, replay;
  if (!render(preset, frames, horizon, pace, eye, first) ||
      !render(preset, frames, horizon, pace, eye, replay)) return 3;
  const bool deterministic = first.state_hash == replay.state_hash &&
    first.image_hash == replay.image_hash && first.pixels == replay.pixels;
  if (!deterministic || !writePpm(output, first.pixels)) return 4;
  std::cerr << "preset=" << preset << " frames=" << frames << " horizon=" << horizon
            << " pace=" << pace << " eye=" << eye << " arena=" << first.arena_used
            << " object_bytes=" << population::stormglassV2jObjectBytes()
            << " state_hash=" << first.state_hash << " rgb565_hash=" << first.image_hash
            << " replay=PASS output=" << output << '\n';
  return 0;
}
