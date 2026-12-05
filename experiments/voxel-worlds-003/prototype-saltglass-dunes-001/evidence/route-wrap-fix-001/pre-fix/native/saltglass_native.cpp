#include "saltglass_dunes_voxel.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

using namespace visions;
using namespace visions::population;

namespace visions { namespace population {
extern uint32_t saltglassProjectionSamples;
}}

namespace {

class FourWayRows final : public ComputeExecutor {
 public:
  void forRows(unsigned rows, Function function, void* context) override {
    std::array<std::thread, 4> workers;
    const unsigned chunk = (rows + unsigned(workers.size()) - 1u) /
                           unsigned(workers.size());
    for (unsigned i = 0; i < unsigned(workers.size()); ++i) {
      const unsigned begin = i * chunk;
      const unsigned end = std::min(rows, begin + chunk);
      if (begin < end)
        workers[i] = std::thread(function, context, begin, end);
    }
    for (auto& worker : workers)
      if (worker.joinable()) worker.join();
  }
};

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

std::vector<uint16_t> draw(const Scene& scene, const Parameters& params) {
  Palette palette{};
  RenderContext render{palette, params, -1};
  std::vector<uint16_t> pixels(size_t(kWidth) * size_t(kHeight));
  for (int y = 0; y < kHeight; ++y)
    scene.renderSpan(0, y, kWidth, pixels.data() + size_t(y) * size_t(kWidth), render);
  return pixels;
}

} // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: saltglass_native OUTPUT_DIRECTORY\n";
    return 2;
  }
  const std::string output_dir = argv[1];
  std::cout << "preset,frames,host_mean_ms,host_max_ms,projection_samples_max,frame_hash\n";
  for (unsigned preset = 0; preset < kPresetCount; ++preset) {
    std::unique_ptr<Scene> scene(makeSaltglassDunesVoxel());
    if (!scene) {
      std::cerr << "scene allocation failed\n";
      return 3;
    }
    const SceneInfo& info = scene->info();
    std::vector<uint8_t> memory(info.state_bytes);
    Arena arena(memory.data(), memory.size());
    if (!scene || !scene->init(arena, kSaltglassDunesVoxelInfo.default_seed, preset)) {
      std::cerr << "init failed for preset " << preset << '\n';
      return 4;
    }
    if (arena.used() != info.state_bytes || arena.failed()) {
      std::cerr << "arena budget mismatch for preset " << preset << '\n';
      return 5;
    }

    Parameters params{0.65f, 0.52f};
    const uint64_t initial_hash = scene->stateHash();
    std::array<double, 3> host_sum{};
    double host_max = 0.0;
    unsigned max_samples = 0;
    constexpr unsigned frames = 180;
    std::vector<uint16_t> pixels;
    for (unsigned frame_index = 0; frame_index < frames; ++frame_index) {
      FrameContext frame{};
      frame.frame = frame_index;
      frame.dt = 1.0f / 30.0f;
      frame.params = params;
      const auto begin = std::chrono::steady_clock::now();
      scene->update(frame);
      pixels = draw(*scene, params);
      const auto end = std::chrono::steady_clock::now();
      const double milliseconds = std::chrono::duration<double, std::milli>(end - begin).count();
      host_sum[frame_index % host_sum.size()] += milliseconds;
      host_max = std::max(host_max, milliseconds);
      max_samples = std::max(max_samples, saltglassProjectionSamples);
    }
    if (scene->stateHash() == initial_hash) {
      std::cerr << "animation state did not change for preset " << preset << '\n';
      return 6;
    }

    const uint64_t before = scene->stateHash();
    const std::vector<uint16_t> baseline_pixels = draw(*scene, params);
    scene->setHorizonRow(32, params);
    const uint64_t changed = scene->stateHash();
    const std::vector<uint16_t> changed_pixels = draw(*scene, params);
    scene->setHorizonRow(-1, params);
    const uint64_t restored = scene->stateHash();
    const std::vector<uint16_t> restored_pixels = draw(*scene, params);
    if (before == changed || before != restored ||
        baseline_pixels == changed_pixels || baseline_pixels != restored_pixels) {
      std::cerr << "horizon reprojection check failed for preset " << preset << '\n';
      return 7;
    }
    if (max_samples > kWidth * 36u) {
      std::cerr << "projection work bound exceeded\n";
      return 8;
    }

    std::unique_ptr<Scene> serial(makeSaltglassDunesVoxel());
    std::unique_ptr<Scene> parallel(makeSaltglassDunesVoxel());
    std::vector<uint8_t> serial_memory(info.state_bytes);
    std::vector<uint8_t> parallel_memory(info.state_bytes);
    Arena serial_arena(serial_memory.data(), serial_memory.size());
    Arena parallel_arena(parallel_memory.data(), parallel_memory.size());
    if (!serial || !parallel ||
        !serial->init(serial_arena, kSaltglassDunesVoxelInfo.default_seed, preset) ||
        !parallel->init(parallel_arena, kSaltglassDunesVoxelInfo.default_seed, preset)) {
      std::cerr << "parallel parity setup failed for preset " << preset << '\n';
      return 9;
    }
    FourWayRows executor;
    constexpr unsigned parity_frames = 12;
    for (unsigned frame_index = 0; frame_index < parity_frames; ++frame_index) {
      FrameContext serial_frame{};
      serial_frame.frame = frame_index;
      serial_frame.dt = 1.0f / 30.0f;
      serial_frame.params = params;
      FrameContext parallel_frame = serial_frame;
      parallel_frame.compute = &executor;
      serial->update(serial_frame);
      parallel->update(parallel_frame);
      if (serial->stateHash() != parallel->stateHash()) {
        std::cerr << "serial/parallel mismatch at preset " << preset
                  << " frame " << frame_index << '\n';
        return 10;
      }
    }
    if (draw(*serial, params) != draw(*parallel, params)) {
      std::cerr << "serial/parallel pixel mismatch for preset " << preset << '\n';
      return 11;
    }

    pixels = draw(*scene, params);
    const std::string path = output_dir + "\\saltglass-preset-" + std::to_string(preset) + ".ppm";
    if (!savePpm(path, pixels)) {
      std::cerr << "failed writing " << path << '\n';
      return 12;
    }
    const double mean = (host_sum[0] + host_sum[1] + host_sum[2]) / double(frames);
    std::cout << preset << ',' << frames << ',' << mean << ',' << host_max << ','
              << max_samples << ',' << std::hex << restored << std::dec << '\n';
  }
  return 0;
}
