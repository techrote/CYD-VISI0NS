#include "saltglass_dunes_voxel.h"
#include "visions/population/common.h"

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

#ifndef VISIONS_SALTGLASS_MAX_DEPTH
#define VISIONS_SALTGLASS_MAX_DEPTH 72u
#endif

namespace visions { namespace population {
extern uint32_t saltglassProjectionSamples;
}}

namespace {
constexpr size_t kPixels = size_t(kWidth) * size_t(kHeight);
constexpr uint32_t kCameraMaskQ8 = 32767u;

struct RouteWrapTestMetrics {
  uint32_t camera_before_q8;
  uint32_t camera_after_q8;
  unsigned route_delta_q8;
};

int routeCenterQ8ForTest(uint32_t z_q8) {
  return 64 * 256 + sine(z_q8 * 2u) * (3 * 256) / 32768;
}

RouteWrapTestMetrics maximumPaceRouteWrap() {
  // Recompute the real camera crossing in the native harness instead of
  // consuming the older test-hook route field, which sampled 112 by mistake.
  const unsigned pace = unsigned(1.0f * 255.0f + 0.5f);
  const uint32_t step_q8 = 76u + pace * 92u / 255u;
  const uint32_t before_q8 = kCameraMaskQ8 - 7u;
  const uint32_t after_q8 = (before_q8 + step_q8) & kCameraMaskQ8;
  const int before_route_q8 = routeCenterQ8ForTest(before_q8);
  const int after_route_q8 = routeCenterQ8ForTest(after_q8);
  return {before_q8, after_q8,
          unsigned(std::abs(before_route_q8 - after_route_q8))};
}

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

uint64_t render(const Scene& scene, std::vector<uint16_t>& pixels,
                const Parameters& params) {
  Palette palette{};
  RenderContext render{palette, params, -1};
  for (int y = 0; y < kHeight; ++y)
    scene.renderSpan(0, y, kWidth, pixels.data() + size_t(y) * size_t(kWidth), render);
  return hashBytes(pixels.data(), pixels.size() * sizeof(uint16_t));
}

std::vector<uint16_t> draw(const Scene& scene, const Parameters& params) {
  std::vector<uint16_t> pixels(kPixels);
  render(scene, pixels, params);
  return pixels;
}

size_t differingPixels(const std::vector<uint16_t>& a,
                       const std::vector<uint16_t>& b) {
  if (a.size() != b.size()) return SIZE_MAX;
  size_t count = 0;
  for (size_t i = 0; i < a.size(); ++i)
    count += a[i] != b[i] ? 1u : 0u;
  return count;
}

bool routeWrapCampaign(unsigned preset, const std::string& output_dir) {
  std::unique_ptr<Scene> serial(makeSaltglassDunesVoxel());
  std::unique_ptr<Scene> parallel(makeSaltglassDunesVoxel());
  const auto& info = serial->info();
  std::vector<uint8_t> memory_a(info.state_bytes), memory_b(info.state_bytes);
  Arena arena_a(memory_a.data(), memory_a.size()), arena_b(memory_b.data(), memory_b.size());
  if (!serial->init(arena_a, info.default_seed, preset) ||
      !parallel->init(arena_b, info.default_seed, preset)) {
    std::cerr << "wrap admission failed for preset " << preset << '\n';
    return false;
  }

  const SaltglassWrapMetrics metrics = saltglassWrapMetrics(info.default_seed, preset);
  const RouteWrapTestMetrics route_wrap = maximumPaceRouteWrap();
  if (metrics.max_edge_height_step > 12u ||
      metrics.route_seam_delta_q8 != 24u ||
      route_wrap.camera_before_q8 != 32760u ||
      route_wrap.camera_after_q8 != 160u ||
      route_wrap.route_delta_q8 != 24u) {
    std::cerr << "map seam metric exceeded for preset " << preset
              << " height=" << metrics.max_edge_height_step
              << " hook_route_q8=" << metrics.route_seam_delta_q8
              << " camera_q8=" << route_wrap.camera_before_q8 << "->"
              << route_wrap.camera_after_q8
              << " route_q8=" << route_wrap.route_delta_q8 << '\n';
    return false;
  }

  const Parameters params{1.0f, 0.0f}; // maximum pace / lowest camera endpoint
  std::vector<uint16_t> previous = draw(*serial, params);
  std::vector<uint16_t> current(kPixels), parallel_pixels(kPixels);
  std::array<size_t, 9> first_seam_changes{}, second_seam_changes{};
  FourWayRows executor;
  size_t max_samples = 0;
  const std::string csv_path = output_dir + "\\route-wrap-p" +
                               std::to_string(preset) + ".csv";
  std::ofstream csv(csv_path);
  if (!csv) {
    std::cerr << "could not create " << csv_path << '\n';
    return false;
  }
  csv << "step,changed_pixels,state_hash,rgb565_hash\n";

  // At maximum pace, 1-based update 196 wraps from 32760 to row 0 + 160/256;
  // update 391 crosses again at row 0 + 152/256. Keep both neighborhoods.
  constexpr unsigned frames = 402;
  for (unsigned step = 0; step < frames; ++step) {
    FrameContext frame{};
    frame.frame = step;
    frame.params = params;
    FrameContext parallel_frame = frame;
    parallel_frame.compute = &executor;
    serial->update(frame);
    parallel->update(parallel_frame);

    const uint64_t serial_hash = render(*serial, current, params);
    const uint64_t parallel_hash = render(*parallel, parallel_pixels, params);
    if (serial->stateHash() != parallel->stateHash() ||
        serial_hash != parallel_hash || current != parallel_pixels) {
      std::cerr << "serial/four-thread wrap parity failed at preset " << preset
                << " step " << step << '\n';
      return false;
    }
    max_samples = std::max(max_samples, size_t(saltglassProjectionSamples));
    const size_t changed = differingPixels(previous, current);
    csv << step << ',' << changed << ',' << std::hex << serial->stateHash()
        << ',' << serial_hash << std::dec << '\n';
    if (step >= 192u && step <= 200u)
      first_seam_changes[step - 192u] = changed;
    if (step >= 387u && step <= 395u)
      second_seam_changes[step - 387u] = changed;
    if (step == 194u &&
        !savePpm(output_dir + "\\route-wrap-p" + std::to_string(preset) + "-before.ppm", current)) {
      std::cerr << "could not save pre-wrap image\n";
      return false;
    }
    if (step == 195u &&
        !savePpm(output_dir + "\\route-wrap-p" + std::to_string(preset) + "-after.ppm", current)) {
      std::cerr << "could not save post-wrap image\n";
      return false;
    }
    if (step == 389u &&
        !savePpm(output_dir + "\\route-wrap-p" + std::to_string(preset) + "-before-2.ppm", current)) {
      std::cerr << "could not save second pre-wrap image\n";
      return false;
    }
    if (step == 390u &&
        !savePpm(output_dir + "\\route-wrap-p" + std::to_string(preset) + "-after-2.ppm", current)) {
      std::cerr << "could not save second post-wrap image\n";
      return false;
    }
    previous.swap(current);
  }

  const auto neighboringMaximum = [](const std::array<size_t, 9>& changes) {
    size_t maximum = 0;
    for (unsigned index : {0u, 1u, 2u, 4u, 5u, 6u, 7u, 8u})
      maximum = std::max(maximum, changes[index]);
    return maximum;
  };
  const size_t first_seam = first_seam_changes[3];
  const size_t second_seam = second_seam_changes[3];
  const size_t first_neighbor_max = neighboringMaximum(first_seam_changes);
  const size_t second_neighbor_max = neighboringMaximum(second_seam_changes);
  // Enforce the documented criterion directly: neither seam step may change
  // more pixels than the largest ordinary step in its surrounding window.
  if (first_seam > first_neighbor_max ||
      second_seam > second_neighbor_max) {
    std::cerr << "seam transition changed too many pixels at preset " << preset
              << " first=" << first_seam << '/' << first_neighbor_max
              << " second=" << second_seam << '/' << second_neighbor_max << '\n';
    return false;
  }
  if (max_samples > size_t(kWidth) * (VISIONS_SALTGLASS_MAX_DEPTH / 2u)) {
    std::cerr << "wrap projection exceeded 11,520 visits at preset " << preset << '\n';
    return false;
  }
  std::cout << "route_wrap preset=" << preset << " frames=" << frames
            << " edge_height_delta=" << metrics.max_edge_height_step
            << " camera_q8=" << route_wrap.camera_before_q8 << "->"
            << route_wrap.camera_after_q8
            << " route_seam_delta_q8=" << route_wrap.route_delta_q8
            << " hook_route_delta_q8=" << metrics.route_seam_delta_q8
            << " seam1_pixels=" << first_seam << '/' << first_neighbor_max
            << " seam2_pixels=" << second_seam << '/' << second_neighbor_max
            << " samples_max=" << max_samples << " serial_parallel=exact\n";
  return true;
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
    if (max_samples > kWidth * (VISIONS_SALTGLASS_MAX_DEPTH / 2u)) {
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

    if (!routeWrapCampaign(preset, output_dir)) return 13;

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
