#include "stormglass_v2b.h"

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
#include <vector>

namespace {
constexpr unsigned kArenaBytes = 101376u;
constexpr unsigned kFrames = 180u;
constexpr uint32_t kSeed = 0x53515632u;

using Clock = std::chrono::steady_clock;
using Pixels = std::array<uint16_t, visions::kWidth * visions::kHeight>;

void render(const visions::Scene& scene, const visions::Palette& palette,
            Pixels& pixels, visions::Parameters params = {0.5f, 0.38f}, int16_t horizon = -1) {
  const visions::RenderContext context{palette, params, horizon};
  for (int y = 0; y < visions::kHeight; ++y)
    scene.renderSpan(0, y, visions::kWidth,
                     pixels.data() + size_t(y) * visions::kWidth, context);
}

uint64_t pixelHash(const Pixels& pixels) {
  return visions::hashBytes(pixels.data(), pixels.size() * sizeof(pixels[0]));
}

void writePpmHeader(std::ofstream& out, unsigned width, unsigned height) {
  out << "P6\n" << width << " " << height << "\n255\n";
}

void writeRgb(std::ofstream& out, uint16_t pixel) {
  const uint8_t r5 = uint8_t((pixel >> 11) & 31u);
  const uint8_t g6 = uint8_t((pixel >> 5) & 63u);
  const uint8_t b5 = uint8_t(pixel & 31u);
  const char rgb[3] = {char((r5 * 255u + 15u) / 31u),
                       char((g6 * 255u + 31u) / 63u),
                       char((b5 * 255u + 15u) / 31u)};
  out.write(rgb, sizeof(rgb));
}

void savePpm(const std::filesystem::path& path, const Pixels& pixels) {
  std::ofstream out(path, std::ios::binary);
  if (!out) throw std::runtime_error("cannot create " + path.string());
  writePpmHeader(out, visions::kWidth, visions::kHeight);
  for (const uint16_t pixel : pixels) writeRgb(out, pixel);
}

uint64_t outputHash(visions::Scene& scene, const visions::Palette& palette) {
  Pixels pixels{};
  render(scene, palette, pixels);
  return pixelHash(pixels);
}

void checkArenaAndReplay() {
  for (unsigned preset = 0; preset < visions::kPresetCount; ++preset) {
    std::vector<uint8_t> memory_a(kArenaBytes), memory_b(kArenaBytes);
    visions::Arena arena_a(memory_a.data(), memory_a.size());
    visions::Arena arena_b(memory_b.data(), memory_b.size());
    std::unique_ptr<visions::Scene> a(visions::population::makeStormglassV2b());
    std::unique_ptr<visions::Scene> b(visions::population::makeStormglassV2b());
    if (!a || !b || !a->init(arena_a, kSeed, preset) || !b->init(arena_b, kSeed, preset))
      throw std::runtime_error("replay initialization failed");
    if (arena_a.used() != kArenaBytes || arena_b.used() != kArenaBytes ||
        arena_a.failed() || arena_b.failed())
      throw std::runtime_error("the fixed arena allocation contract changed");
    visions::Palette palette{};
    visions::makePalette(preset == 0 ? 2u : preset == 1 ? 4u : 7u, palette);
    Pixels pa{}, pb{};
    render(*a, palette, pa);
    render(*b, palette, pb);
    if (a->stateHash() != b->stateHash() || pixelHash(pa) != pixelHash(pb))
      throw std::runtime_error("initial replay mismatch");
    for (unsigned frame = 0; frame < 96u; ++frame) {
      const visions::FrameContext context{
        frame, frame * 16u, 1.0f / 60.0f,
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
  std::unique_ptr<visions::Scene> scene(visions::population::makeStormglassV2b());
  if (!scene || !scene->init(arena, kSeed, 0)) throw std::runtime_error("control init failed");
  visions::Palette palette{};
  visions::makePalette(2, palette);
  const visions::Parameters view{0.5f, 0.38f};
  scene->setHorizonRow(-1, view);
  const uint64_t default_hash = outputHash(*scene, palette);
  scene->setHorizonRow(32, view);
  const uint64_t high_horizon_hash = outputHash(*scene, palette);
  scene->setHorizonRow(144, view);
  const uint64_t low_horizon_hash = outputHash(*scene, palette);
  scene->setHorizonRow(-1, view);
  const uint64_t restored_hash = outputHash(*scene, palette);
  if (default_hash == high_horizon_hash || high_horizon_hash == low_horizon_hash ||
      default_hash != restored_hash)
    throw std::runtime_error("horizon endpoints or exact restore failed");

  std::vector<uint8_t> slow_memory(kArenaBytes), fast_memory(kArenaBytes);
  visions::Arena slow_arena(slow_memory.data(), slow_memory.size());
  visions::Arena fast_arena(fast_memory.data(), fast_memory.size());
  std::unique_ptr<visions::Scene> slow(visions::population::makeStormglassV2b());
  std::unique_ptr<visions::Scene> fast(visions::population::makeStormglassV2b());
  if (!slow || !fast || !slow->init(slow_arena, kSeed, 1) || !fast->init(fast_arena, kSeed, 1))
    throw std::runtime_error("pace control init failed");
  slow->update({1, 16, 1.0f / 60.0f, {0.0f, 0.38f}, -1, nullptr});
  fast->update({1, 16, 1.0f / 60.0f, {1.0f, 0.38f}, -1, nullptr});
  if (slow->stateHash() == fast->stateHash()) throw std::runtime_error("flight pace has no effect");
  scene->update({2, 33, 1.0f / 60.0f, {0.53f, 0.0f}, -1, nullptr});
  const uint64_t low_eye = outputHash(*scene, palette);
  scene->update({3, 50, 1.0f / 60.0f, {0.53f, 1.0f}, -1, nullptr});
  const uint64_t high_eye = outputHash(*scene, palette);
  if (low_eye == high_eye) throw std::runtime_error("wave-clearance endpoints did not affect output");
}

int64_t percentile(std::vector<int64_t> values, unsigned p) {
  std::sort(values.begin(), values.end());
  const size_t i = std::min(values.size() - 1u, (values.size() * p + 99u) / 100u - 1u);
  return values[i];
}

void runPreset(const std::filesystem::path& out_dir, unsigned preset, unsigned palette_index,
               std::vector<Pixels>& contact_frames, unsigned contact_column) {
  std::vector<uint8_t> arena_memory(kArenaBytes);
  visions::Arena arena(arena_memory.data(), arena_memory.size());
  std::unique_ptr<visions::Scene> scene(visions::population::makeStormglassV2b());
  if (!scene || !scene->init(arena, kSeed, preset) || arena.failed() || arena.used() != kArenaBytes)
    throw std::runtime_error("scene allocation/init failed");
  visions::Palette palette{};
  visions::makePalette(palette_index, palette);

  std::ofstream csv(out_dir / ("timing-p" + std::to_string(preset) + ".csv"));
  if (!csv) throw std::runtime_error("cannot create timing CSV");
  csv << "frame,update_us,render_us,total_us,projection_samples,state_hash,pixel_hash\n";
  std::vector<int64_t> update_times, render_times, total_times;
  std::vector<uint32_t> sample_counts;
  update_times.reserve(kFrames); render_times.reserve(kFrames); total_times.reserve(kFrames);
  sample_counts.reserve(kFrames);
  Pixels pixels{};
  const std::array<unsigned, 6> captures{0u, 35u, 71u, 107u, 143u, 179u};
  size_t capture_index = 0;
  for (unsigned frame = 0; frame < kFrames; ++frame) {
    const visions::FrameContext context{frame, frame * 16u, 1.0f / 60.0f,
                                        {0.42f, 0.38f}, -1, nullptr};
    const auto start = Clock::now();
    scene->update(context);
    const auto after_update = Clock::now();
    render(*scene, palette, pixels, context.params);
    const auto finish = Clock::now();
    const int64_t update_us = std::chrono::duration_cast<std::chrono::microseconds>(after_update - start).count();
    const int64_t render_us = std::chrono::duration_cast<std::chrono::microseconds>(finish - after_update).count();
    const int64_t total_us = std::chrono::duration_cast<std::chrono::microseconds>(finish - start).count();
    update_times.push_back(update_us); render_times.push_back(render_us); total_times.push_back(total_us);
    const uint32_t samples = visions::population::stormglassV2bProjectionSamples;
    sample_counts.push_back(samples);
    const uint64_t px_hash = pixelHash(pixels);
    csv << frame << ',' << update_us << ',' << render_us << ',' << total_us << ',' << samples << ','
        << std::hex << scene->stateHash() << ',' << px_hash << std::dec << '\n';
    if (capture_index < captures.size() && frame == captures[capture_index]) {
      std::ostringstream name;
      name << "p" << preset << "-f" << std::setw(3) << std::setfill('0') << frame << ".ppm";
      savePpm(out_dir / name.str(), pixels);
      contact_frames[(capture_index * 3u + contact_column)] = pixels;
      ++capture_index;
    }
  }
  std::cout << "preset=" << preset << " palette=" << palette_index
            << " arena=" << arena.used()
            << " object_bytes=" << visions::population::stormglassV2bObjectBytes()
            << " update_host_us(p50/p95/max)=" << percentile(update_times, 50) << '/'
            << percentile(update_times, 95) << '/' << *std::max_element(update_times.begin(), update_times.end())
            << " render_host_us(p50/p95/max)=" << percentile(render_times, 50) << '/'
            << percentile(render_times, 95) << '/' << *std::max_element(render_times.begin(), render_times.end())
            << " combined_host_us(p50/p95/max)=" << percentile(total_times, 50) << '/'
            << percentile(total_times, 95) << '/' << *std::max_element(total_times.begin(), total_times.end())
            << " projection_samples_max=" << *std::max_element(sample_counts.begin(), sample_counts.end()) << '\n';
}

void saveContactSheet(const std::filesystem::path& path, const std::vector<Pixels>& frames) {
  std::ofstream out(path, std::ios::binary);
  if (!out) throw std::runtime_error("cannot create contact sheet");
  writePpmHeader(out, visions::kWidth * 3u, visions::kHeight * 6u);
  for (unsigned row = 0; row < 6u; ++row) {
    for (int y = 0; y < visions::kHeight; ++y) {
      for (unsigned col = 0; col < 3u; ++col) {
        const Pixels& frame = frames[row * 3u + col];
        for (int x = 0; x < visions::kWidth; ++x)
          writeRgb(out, frame[size_t(y) * visions::kWidth + unsigned(x)]);
      }
    }
  }
}

} // namespace

int main(int argc, char** argv) {
  try {
    const std::filesystem::path out_dir = argc > 1 ? argv[1] : "native-evidence-001";
    std::filesystem::create_directories(out_dir);
    checkArenaAndReplay();
    checkControls();
    std::vector<Pixels> contact_frames(18);
    runPreset(out_dir, 0, 2, contact_frames, 0); // Tidal: dark squall, cyan-white foam.
    runPreset(out_dir, 1, 4, contact_frames, 1); // Mineral: desaturated grey-blue crossing.
    runPreset(out_dir, 2, 0, contact_frames, 2); // Ion: violet/rose storm light.
    saveContactSheet(out_dir / "motion-presets-contact.ppm", contact_frames);
    std::cout << "PASS: exact 101376-byte arena, 3-preset 96-frame deterministic replay, "
                 "horizon restore, pace and clearance controls, native 320x240 RGB565 captures.\n"
                 "All timings are host-only and do not establish target FPS.\n";
  } catch (const std::exception& e) {
    std::cerr << "FAIL: " << e.what() << '\n';
    return 1;
  }
  return 0;
}
