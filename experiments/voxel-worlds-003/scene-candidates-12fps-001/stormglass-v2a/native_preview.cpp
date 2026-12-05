#include "stormglass_v2a.h"

#include "visions/app.h"
#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {
constexpr unsigned kArenaBytes = 101376u;
constexpr unsigned kFrames = 180u;
constexpr uint32_t kSeed = 0x53544732u;

using Clock = std::chrono::steady_clock;
using Pixels = std::array<uint16_t, visions::kWidth * visions::kHeight>;

class SplitColumns final : public visions::ComputeExecutor {
 public:
  void forRows(unsigned columns, Function function, void* context) override {
    const unsigned split = columns / 2u;
    std::thread left([=] { function(context, 0u, split); });
    function(context, split, columns);
    left.join();
  }
};

void render(const visions::Scene& scene, const visions::Palette& palette, Pixels& pixels) {
  const visions::RenderContext context{palette, {0.53f, 0.38f}, -1};
  for (int y = 0; y < visions::kHeight; ++y)
    scene.renderSpan(0, y, visions::kWidth,
                     pixels.data() + size_t(y) * visions::kWidth, context);
}

uint64_t pixelHash(const Pixels& pixels) {
  return visions::hashBytes(pixels.data(), pixels.size() * sizeof(pixels[0]));
}

void savePpm(const std::filesystem::path& path, const Pixels& pixels) {
  std::ofstream out(path, std::ios::binary);
  out << "P6\n" << visions::kWidth << " " << visions::kHeight << "\n255\n";
  for (const uint16_t pixel : pixels) {
    const uint8_t r5 = uint8_t((pixel >> 11) & 31u);
    const uint8_t g6 = uint8_t((pixel >> 5) & 63u);
    const uint8_t b5 = uint8_t(pixel & 31u);
    const char rgb[3] = {char((r5 * 255u + 15u) / 31u),
                         char((g6 * 255u + 31u) / 63u),
                         char((b5 * 255u + 15u) / 31u)};
    out.write(rgb, sizeof(rgb));
  }
}

uint64_t outputHash(visions::Scene& scene, const visions::Palette& palette) {
  Pixels pixels{};
  render(scene, palette, pixels);
  return pixelHash(pixels);
}

void checkReplay() {
  for (unsigned preset = 0; preset < visions::kPresetCount; ++preset) {
    std::vector<uint8_t> memory_a(kArenaBytes), memory_b(kArenaBytes);
    visions::Arena arena_a(memory_a.data(), memory_a.size());
    visions::Arena arena_b(memory_b.data(), memory_b.size());
    std::unique_ptr<visions::Scene> a(visions::population::makeStormglassV2A());
    std::unique_ptr<visions::Scene> b(visions::population::makeStormglassV2A());
    if (!a || !b || !a->init(arena_a, kSeed, preset) || !b->init(arena_b, kSeed, preset))
      throw std::runtime_error("replay initialization failed");
    visions::Palette palette{};
    visions::makePalette(preset == 0 ? 2u : preset == 1 ? 4u : 7u, palette);
    Pixels pa{}, pb{};
    render(*a, palette, pa);
    render(*b, palette, pb);
    if (a->stateHash() != b->stateHash() || pixelHash(pa) != pixelHash(pb))
      throw std::runtime_error("initial replay mismatch");
    for (unsigned frame = 0; frame < 96u; ++frame) {
      const visions::FrameContext context{frame, frame * 16u, 1.0f / 60.0f,
                                          {float((frame % 71u) / 70.0f), float((frame % 59u) / 58.0f)}, -1, nullptr};
      a->update(context);
      b->update(context);
      render(*a, palette, pa);
      render(*b, palette, pb);
      if (a->stateHash() != b->stateHash() || pixelHash(pa) != pixelHash(pb))
        throw std::runtime_error("96-frame deterministic replay mismatch");
    }
  }
}

void checkControls() {
  std::vector<uint8_t> memory(kArenaBytes);
  visions::Arena arena(memory.data(), memory.size());
  std::unique_ptr<visions::Scene> scene(visions::population::makeStormglassV2A());
  if (!scene || !scene->init(arena, kSeed, 0)) throw std::runtime_error("control init failed");
  visions::Palette palette{};
  visions::makePalette(2, palette);
  scene->setHorizonRow(-1, {0.53f, 0.38f});
  const uint64_t default_hash = outputHash(*scene, palette);
  scene->setHorizonRow(32, {0.53f, 0.38f});
  const uint64_t steep_hash = outputHash(*scene, palette);
  scene->setHorizonRow(144, {0.53f, 0.38f});
  const uint64_t low_hash = outputHash(*scene, palette);
  scene->setHorizonRow(-1, {0.53f, 0.38f});
  const uint64_t restored_hash = outputHash(*scene, palette);
  if (default_hash == steep_hash || steep_hash == low_hash || default_hash != restored_hash)
    throw std::runtime_error("horizon endpoint/restore check failed");

  scene->update({1, 16, 1.0f / 60.0f, {0.53f, 0.0f}, -1, nullptr});
  const uint64_t low_eye = outputHash(*scene, palette);
  scene->update({2, 33, 1.0f / 60.0f, {0.53f, 1.0f}, -1, nullptr});
  const uint64_t high_eye = outputHash(*scene, palette);
  if (low_eye == high_eye) throw std::runtime_error("eye-height endpoints did not affect output");
}

void checkParallelProjection() {
  std::vector<uint8_t> serial_memory(kArenaBytes), parallel_memory(kArenaBytes);
  visions::Arena serial_arena(serial_memory.data(), serial_memory.size());
  visions::Arena parallel_arena(parallel_memory.data(), parallel_memory.size());
  std::unique_ptr<visions::Scene> serial(visions::population::makeStormglassV2A());
  std::unique_ptr<visions::Scene> parallel(visions::population::makeStormglassV2A());
  if (!serial || !parallel || !serial->init(serial_arena, kSeed, 0) ||
      !parallel->init(parallel_arena, kSeed, 0))
    throw std::runtime_error("parallel comparison init failed");

  const visions::FrameContext serial_frame{17u, 272u, 1.0f / 60.0f, {0.42f, 0.38f}, -1, nullptr};
  SplitColumns executor;
  const visions::FrameContext parallel_frame{17u, 272u, 1.0f / 60.0f,
                                               {0.42f, 0.38f}, -1, &executor};
  serial->update(serial_frame);
  parallel->update(parallel_frame);
  visions::Palette palette{};
  visions::makePalette(2u, palette);
  if (serial->stateHash() != parallel->stateHash() ||
      outputHash(*serial, palette) != outputHash(*parallel, palette))
    throw std::runtime_error("serial/parallel projection mismatch");
  if (visions::population::stormglassV2AProjectionSamples == 0u ||
      visions::population::stormglassV2AProjectionSamples > 15360u)
    throw std::runtime_error("parallel sample reduction is outside the source cap");
}

void runPreset(const std::filesystem::path& out_dir, unsigned preset, unsigned palette_index) {
  std::vector<uint8_t> arena_memory(kArenaBytes);
  visions::Arena arena(arena_memory.data(), arena_memory.size());
  std::unique_ptr<visions::Scene> scene(visions::population::makeStormglassV2A());
  if (!scene || !scene->init(arena, kSeed, preset) || arena.failed() || arena.used() != kArenaBytes)
    throw std::runtime_error("scene allocation/init failed");
  visions::Palette palette{};
  visions::makePalette(palette_index, palette);

  std::ofstream csv(out_dir / ("timing-p" + std::to_string(preset) + ".csv"));
  csv << "frame,update_us,raster_us,total_us,projection_samples,state_hash,pixel_hash\n";
  std::vector<int64_t> update_times, raster_times, total_times;
  std::vector<uint32_t> sample_counts;
  update_times.reserve(kFrames); raster_times.reserve(kFrames); total_times.reserve(kFrames);
  sample_counts.reserve(kFrames);
  Pixels pixels{};
  const std::array<unsigned, 6> captures{0u, 35u, 71u, 107u, 143u, 179u};
  size_t capture_index = 0;
  for (unsigned frame = 0; frame < kFrames; ++frame) {
    const visions::FrameContext context{frame, frame * 16u, 1.0f / 60.0f,
                                        {0.53f, 0.38f}, -1, nullptr};
    const auto start = Clock::now();
    scene->update(context);
    const auto after_update = Clock::now();
    render(*scene, palette, pixels);
    const auto finish = Clock::now();
    const int64_t update_us = std::chrono::duration_cast<std::chrono::microseconds>(after_update - start).count();
    const int64_t raster_us = std::chrono::duration_cast<std::chrono::microseconds>(finish - after_update).count();
    const int64_t total_us = std::chrono::duration_cast<std::chrono::microseconds>(finish - start).count();
    update_times.push_back(update_us); raster_times.push_back(raster_us); total_times.push_back(total_us);
    const uint32_t samples = visions::population::stormglassV2AProjectionSamples;
    sample_counts.push_back(samples);
    const uint64_t px_hash = pixelHash(pixels);
    csv << frame << ',' << update_us << ',' << raster_us << ',' << total_us << ',' << samples << ','
        << std::hex << scene->stateHash() << ',' << px_hash << std::dec << '\n';
    if (capture_index < captures.size() && frame == captures[capture_index]) {
      std::ostringstream name;
      name << "p" << preset << "-f" << std::setw(3) << std::setfill('0') << frame << ".ppm";
      savePpm(out_dir / name.str(), pixels);
      ++capture_index;
    }
  }
  const auto percentile = [](std::vector<int64_t> values, unsigned p) {
    std::sort(values.begin(), values.end());
    const size_t i = std::min(values.size() - 1u, (values.size() * p + 99u) / 100u - 1u);
    return values[i];
  };
  std::cout << "preset=" << preset << " palette=" << palette_index
            << " arena=" << arena.used()
            << " object_bytes=" << visions::population::stormglassV2AObjectBytes()
            << " update_host_us(p50/p95/max)=" << percentile(update_times, 50) << '/'
            << percentile(update_times, 95) << '/' << *std::max_element(update_times.begin(), update_times.end())
            << " raster_host_us(p50/p95/max)=" << percentile(raster_times, 50) << '/'
            << percentile(raster_times, 95) << '/' << *std::max_element(raster_times.begin(), raster_times.end())
            << " combined_host_us(p50/p95/max)=" << percentile(total_times, 50) << '/'
            << percentile(total_times, 95) << '/' << *std::max_element(total_times.begin(), total_times.end())
            << " projection_samples_max=" << *std::max_element(sample_counts.begin(), sample_counts.end()) << '\n';
}

} // namespace

int main(int argc, char** argv) {
  try {
    const std::filesystem::path out_dir = argc > 1 ? argv[1] : "native-evidence-001";
    std::filesystem::create_directories(out_dir);
    checkReplay();
    checkControls();
    checkParallelProjection();
    runPreset(out_dir, 0, 2); // Cobalt Break: blue channel, warm stormbreak.
    runPreset(out_dir, 1, 4); // Ember Breach: amber light on the basalt wall.
    runPreset(out_dir, 2, 7); // Green Tempest: cool green storm palette.
    std::cout << "PASS: 3-preset deterministic replay, serial/parallel parity, live horizon restore, camera-height change, "
                 "native 320x240 captures; timings are host-only and not CYD FPS.\n";
  } catch (const std::exception& e) {
    std::cerr << "FAIL: " << e.what() << '\n';
    return 1;
  }
  return 0;
}
