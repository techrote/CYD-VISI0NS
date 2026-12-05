#include "visions/app.h"
#include "../src/stormglass_v2m.h"

#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {
struct Result {
  std::vector<uint16_t> pixels;
  uint64_t state_hash = 0;
  uint64_t image_hash = 0;
  size_t arena_used = 0;
  size_t arena_required = 0;
  visions::population::WorkCounts work{};
  long long host_ns = 0;
};

bool writePpm(const char* path, const std::vector<uint16_t>& pixels) {
  std::ofstream out(path, std::ios::binary);
  if (!out) return false;
  out << "P6\n" << visions::kWidth << " " << visions::kHeight << "\n255\n";
  for (uint16_t c : pixels) {
    const unsigned char rgb[3] = {
      static_cast<unsigned char>(((c >> 11) & 31u) * 255u / 31u),
      static_cast<unsigned char>(((c >> 5) & 63u) * 255u / 63u),
      static_cast<unsigned char>((c & 31u) * 255u / 31u)
    };
    out.write(reinterpret_cast<const char*>(rgb), sizeof(rgb));
  }
  return bool(out);
}

bool renderOnce(bool reference, unsigned preset, unsigned frames, int horizon,
                float pace, float eye, Result& result) {
  using namespace visions;
  Scene* scene = reference ? population::makeStormglassV2mReference()
                          : population::makeStormglassV2m();
  if (!scene) return false;
  result.arena_required = scene->info().state_bytes;
  std::vector<uint8_t> memory(result.arena_required);
  Arena arena(memory.data(), memory.size());
  if (!scene->init(arena, scene->info().default_seed, preset)) {
    delete scene;
    return false;
  }
  FrameContext f{};
  f.params = {pace, eye};
  f.horizon_row = int16_t(horizon);
  const auto started = std::chrono::steady_clock::now();
  for (unsigned i = 0; i < frames; ++i) {
    f.frame = i;
    f.time_ms = i * 1000u / 60u;
    scene->update(f);
  }
  Palette palette{};
  makePalette(1u, palette); // Ember palette makes the ochre/glass material set legible.
  const RenderContext context{palette, f.params, int16_t(horizon)};
  result.pixels.resize(size_t(kWidth) * size_t(kHeight));
  for (int y = 0; y < kHeight; ++y)
    scene->renderSpan(0, y, kWidth,
                      result.pixels.data() + size_t(y) * size_t(kWidth), context);
  result.state_hash = scene->stateHash();
  result.image_hash = hashBytes(result.pixels.data(), result.pixels.size() * sizeof(uint16_t));
  result.arena_used = arena.used();
  result.host_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
      std::chrono::steady_clock::now() - started).count();
  if (!population::readStormglassV2mWork(scene, result.work)) {
    delete scene;
    return false;
  }
  delete scene;
  return result.arena_used == result.arena_required && result.arena_used == 101376u;
}

bool render(unsigned preset, unsigned frames, int horizon, float pace, float eye,
            const char* output) {
  Result optimizedA, optimizedB, referenceA, referenceB;
  if (!renderOnce(false, preset, frames, horizon, pace, eye, optimizedA) ||
      !renderOnce(false, preset, frames, horizon, pace, eye, optimizedB) ||
      !renderOnce(true, preset, frames, horizon, pace, eye, referenceA) ||
      !renderOnce(true, preset, frames, horizon, pace, eye, referenceB)) return false;
  const bool replay = optimizedA.state_hash == optimizedB.state_hash &&
      optimizedA.image_hash == optimizedB.image_hash && optimizedA.pixels == optimizedB.pixels &&
      referenceA.state_hash == referenceB.state_hash &&
      referenceA.image_hash == referenceB.image_hash && referenceA.pixels == referenceB.pixels;
  const bool parity = optimizedA.state_hash == referenceA.state_hash &&
      optimizedA.image_hash == referenceA.image_hash && optimizedA.pixels == referenceA.pixels;
  if (!replay || !parity || !writePpm(output, optimizedA.pixels)) return false;
  const auto& w = optimizedA.work;
  std::cerr << "preset=" << preset << " frames=" << frames << " horizon=" << horizon
      << " arena=" << optimizedA.arena_used << " state_hash=" << optimizedA.state_hash
      << " rgb565_hash=" << optimizedA.image_hash << " replay=PASS reference_parity=PASS"
      << " projection_visits=" << w.projection_visits
      << " accepted_spans=" << w.accepted_spans
      << " optimized_stepper_spans=" << w.stepper_spans
      << " reference_row_divisions=" << referenceA.work.row_divisions
      << " optimized_fog_calls=" << w.fog_evaluations
      << " reference_fog_calls=" << referenceA.work.fog_evaluations
      << " optimized_host_ns=" << optimizedA.host_ns
      << " reference_host_ns=" << referenceA.host_ns
      << " output=" << output << '\n';
  return true;
}
}

int main(int argc, char** argv) {
  using namespace visions;
  const unsigned preset = argc > 1 ? unsigned(std::stoul(argv[1])) : 0u;
  const unsigned frames = argc > 2 ? unsigned(std::stoul(argv[2])) : 0u;
  const char* output = argc > 3 ? argv[3] : "stormglass_v2m.ppm";
  const int horizon = argc > 4 ? std::stoi(argv[4]) : -1;
  const float pace = argc > 5 ? std::stof(argv[5]) : 0.5f;
  const float eye = argc > 6 ? std::stof(argv[6]) : 0.45f;
  if (preset >= kPresetCount || frames > 4096u ||
      (horizon != -1 && (horizon < 32 || horizon > 144)) ||
      pace < 0.0f || pace > 1.0f || eye < 0.0f || eye > 1.0f) return 2;
  return render(preset, frames, horizon, pace, eye, output) ? 0 : 3;
}
