#include "citadel_scene.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace visions;
using namespace visions::population::experimental;

#ifndef VISIONS_CITADEL_MAX_DEPTH
#define VISIONS_CITADEL_MAX_DEPTH 84u
#endif

namespace {
void writePpm(const std::string& path, const uint16_t* pixels) {
  std::ofstream out(path, std::ios::binary);
  out << "P6\n320 240\n255\n";
  for (unsigned i = 0; i < 320u * 240u; ++i) {
    const uint16_t c = pixels[i];
    const char rgb[3] = {char(((c >> 11) & 31u) * 255u / 31u),
                         char(((c >> 5) & 63u) * 255u / 63u),
                         char((c & 31u) * 255u / 31u)};
    out.write(rgb, 3);
  }
}
}

int main(int argc, char** argv) {
  unsigned preset = 0, frames = 160, horizon = 76, bench = 0;
  float eye = 0.5f, speed = 0.55f;
  std::string output = "citadel.ppm";
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    auto value = [&](const char* flag) -> const char* {
      if (i + 1 >= argc) { std::cerr << "missing value for " << flag << "\n"; std::exit(2); }
      return argv[++i];
    };
    if (arg == "--preset") preset = unsigned(std::stoul(value("--preset")));
    else if (arg == "--frames") frames = unsigned(std::stoul(value("--frames")));
    else if (arg == "--horizon") horizon = unsigned(std::stoul(value("--horizon")));
    else if (arg == "--eye") eye = std::stof(value("--eye"));
    else if (arg == "--speed") speed = std::stof(value("--speed"));
    else if (arg == "--bench") bench = unsigned(std::stoul(value("--bench")));
    else if (arg == "--output") output = value("--output");
    else if (arg == "--help") {
      std::cout << "--preset 0..2 --frames N --horizon 32..144 --eye 0..1 --speed 0..1 --bench N --output frame.ppm\n";
      return 0;
    } else { std::cerr << "unknown argument: " << arg << "\n"; return 2; }
  }

  alignas(16) static uint8_t arenaMemory[101376];
  Arena arena(arenaMemory, sizeof(arenaMemory));
  std::unique_ptr<Scene> scene(makeCitadelVoxel());
  if (!scene || !scene->init(arena, 0x43495459u, preset)) { std::cerr << "scene init failed\n"; return 3; }

  Palette dummy{};
  for (unsigned i = 0; i < 256u; ++i) dummy.colors[i] = 0;
  RenderContext render{dummy, Parameters{speed, eye}, int16_t(horizon)};
  FrameContext frame{};
  frame.params = Parameters{speed, eye};
  frame.horizon_row = int16_t(horizon);
  std::vector<uint16_t> pixels(320u * 240u);

  const unsigned count = bench ? bench : frames;
  if (!count) { std::cerr << "frame count must be nonzero\n"; return 2; }
  uint64_t elapsedNs = 0, maxNs = 0;
  std::vector<uint64_t> frameTimesNs;
  frameTimesNs.reserve(count);
  for (unsigned n = 0; n < count; ++n) {
    frame.frame = n;
    frame.time_ms = n * 16u;
    const auto begin = std::chrono::steady_clock::now();
    scene->update(frame);
    for (unsigned y = 0; y < 240u; ++y)
      scene->renderSpan(0, int(y), 320, pixels.data() + y * 320u, render);
    const auto end = std::chrono::steady_clock::now();
    const uint64_t ns = uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count());
    elapsedNs += ns;
    if (ns > maxNs) maxNs = ns;
    frameTimesNs.push_back(ns);
  }
  std::sort(frameTimesNs.begin(), frameTimesNs.end());
  writePpm(output, pixels.data());
  std::cout << "rendered native 320x240, frames=" << count
            << ", avg_host_us=" << (elapsedNs / count / 1000u)
            << ", median_host_us=" << (frameTimesNs[count / 2u] / 1000u)
            << ", p95_host_us=" << (frameTimesNs[(count * 95u) / 100u] / 1000u)
            << ", max_host_us=" << (maxNs / 1000u)
            << ", arena_used=" << arena.used()
            << ", bounded_projection_samples_per_frame="
            << (320u * (VISIONS_CITADEL_MAX_DEPTH / 2u))
            << ", output=" << output
            << ", state_hash=" << scene->stateHash() << "\n";
  return 0;
}
