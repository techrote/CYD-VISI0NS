#include "skyreef_voxel.h"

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
#include <numeric>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace visions { namespace population {
extern uint32_t skyreefProjectionSamples;
}}

namespace {
using namespace visions;
constexpr size_t kPixels = size_t(kWidth) * size_t(kHeight);
constexpr unsigned kPaletteByPreset[kPresetCount] = {4u, 2u, 0u}; // Mineral, Tidal, Ion
constexpr unsigned kCaptureFrames[4] = {0u, 59u, 119u, 179u};
constexpr uint64_t kExpectedRgb565[kPresetCount][4] = {
  {0xc82d122a54c0017eull, 0xc5cd55b326957068ull, 0xe99035fb22ce4574ull, 0xd0459955aea4d51dull},
  {0xaf50b9cb8117a689ull, 0xdaaa7a74957a5c6cull, 0x77d7c45a3eb4d873ull, 0x6ff1dac115941b4aull},
  {0xb54501a1f05e291cull, 0x7e4e90f76bf42493ull, 0x8e0ce8c504ea6530ull, 0x0c60f74cdff33c4bull}
};
void require(bool okay, const char* message) {
  if (!okay) throw std::runtime_error(message);
}

uint64_t render(const Scene& scene, std::vector<uint16_t>& image, const RenderContext& context) {
  for (int y = 0; y < kHeight; ++y)
    scene.renderSpan(0, y, kWidth, image.data() + size_t(y) * kWidth, context);
  return hashBytes(image.data(), image.size() * sizeof(uint16_t));
}

void writePpm(const std::filesystem::path& path, const std::vector<uint16_t>& image) {
  std::ofstream out(path, std::ios::binary);
  require(bool(out), "could not create native PPM");
  out << "P6\n320 240\n255\n";
  for (uint16_t pixel : image) {
    const char rgb[3] = {
      char(((pixel >> 11) & 31u) * 255u / 31u),
      char(((pixel >> 5) & 63u) * 255u / 63u),
      char((pixel & 31u) * 255u / 31u)
    };
    out.write(rgb, 3);
  }
}

std::vector<uint8_t> arenaFor(const SceneInfo& info) {
  return std::vector<uint8_t>(info.state_bytes + alignof(std::max_align_t));
}

class ThreadPartitions final : public ComputeExecutor {
 public:
  void forRows(unsigned rows, Function function, void* context) override {
    constexpr unsigned workers = 4;
    std::array<std::thread, workers> threads;
    for (unsigned worker = 0; worker < workers; ++worker) {
      const unsigned begin = rows * worker / workers;
      const unsigned end = rows * (worker + 1u) / workers;
      threads[worker] = std::thread([=] { function(context, begin, end); });
    }
    for (auto& thread : threads) thread.join();
  }
};

void sameSeedReplay(unsigned preset) {
  std::unique_ptr<Scene> a(population::makeSkyreefVoxel());
  std::unique_ptr<Scene> b(population::makeSkyreefVoxel());
  const auto& info = a->info();
  auto memoryA = arenaFor(info), memoryB = arenaFor(info);
  Arena arenaA(memoryA.data(), info.state_bytes), arenaB(memoryB.data(), info.state_bytes);
  require(a->init(arenaA, info.default_seed, preset) && b->init(arenaB, info.default_seed, preset),
          "same-seed scene admission failed");
  Palette palette{};
  makePalette(kPaletteByPreset[preset], palette);
  std::vector<uint16_t> imageA(kPixels), imageB(kPixels);
  ThreadPartitions workers;
  const uint64_t initialState = a->stateHash();
  const uint64_t initialPixels = render(*a, imageA, RenderContext{palette, Parameters{}, -1});
  uint64_t finalPixels = initialPixels;
  for (uint32_t frame = 0; frame < 96; ++frame) {
    FrameContext step{};
    step.frame = frame;
    step.time_ms = frame * 33u;
    step.params = {0.63f, 0.42f};
    a->update(step);
    FrameContext parallelStep = step;
    parallelStep.compute = &workers;
    b->update(parallelStep);
    const uint64_t pixelsA = render(*a, imageA, RenderContext{palette, step.params, -1});
    const uint64_t pixelsB = render(*b, imageB, RenderContext{palette, step.params, -1});
    require(a->stateHash() == b->stateHash() && pixelsA == pixelsB,
            "parallel/serial replay changed state or pixels");
    finalPixels = pixelsA;
  }
  require(a->stateHash() != initialState && finalPixels != initialPixels,
          "flight route did not animate state and pixels");
}

void horizonReprojection(unsigned preset) {
  std::unique_ptr<Scene> scene(population::makeSkyreefVoxel());
  const auto& info = scene->info();
  auto memory = arenaFor(info);
  Arena arena(memory.data(), info.state_bytes);
  require(scene->init(arena, info.default_seed, preset), "horizon scene admission failed");
  Palette palette{};
  makePalette(kPaletteByPreset[preset], palette);
  std::vector<uint16_t> before(kPixels), changed(kPixels), restored(kPixels);
  const uint64_t initialState = scene->stateHash();
  const uint64_t initialPixels = render(*scene, before, RenderContext{palette, Parameters{}, -1});
  for (int16_t row : {int16_t(32), int16_t(54), int16_t(72), int16_t(144)}) {
    scene->setHorizonRow(row, Parameters{});
    const uint64_t changedState = scene->stateHash();
    const uint64_t changedPixels = render(*scene, changed, RenderContext{palette, Parameters{}, row});
    require(changedState != initialState, "explicit horizon control state did not change");
    if (row != 72) require(changedPixels != initialPixels, "horizon endpoint did not reproject pixels");
    scene->setHorizonRow(-1, Parameters{});
    const uint64_t restoredPixels = render(*scene, restored, RenderContext{palette, Parameters{}, -1});
    require(restoredPixels == initialPixels && scene->stateHash() == initialState,
            "automatic horizon did not restore exact projection and paused state");
  }
}

uint64_t elapsedUs(std::chrono::steady_clock::time_point start) {
  return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
      std::chrono::steady_clock::now() - start).count());
}

void benchmark(unsigned preset, const std::filesystem::path& output) {
  constexpr unsigned warmup = 16, frames = 180;
  std::unique_ptr<Scene> scene(population::makeSkyreefVoxel());
  const auto& info = scene->info();
  auto memory = arenaFor(info);
  Arena arena(memory.data(), info.state_bytes);
  require(scene->init(arena, info.default_seed, preset), "benchmark scene admission failed");
  Palette palette{};
  makePalette(kPaletteByPreset[preset], palette);
  std::vector<uint16_t> image(kPixels);
  std::vector<uint64_t> updateUs, rasterUs, totalUs;
  updateUs.reserve(frames); rasterUs.reserve(frames); totalUs.reserve(frames);
  unsigned maximumSamples = 0;
  std::ofstream csv(output / ("native-timing-p" + std::to_string(preset) + ".csv"));
  require(bool(csv), "could not create timing CSV");
  std::ofstream visual(output / ("visual-regression-p" + std::to_string(preset) + ".csv"));
  require(bool(visual), "could not create visual regression CSV");
  csv << "frame,x,y,horizon,palette_index,update_us,raster_us,total_us,projection_samples,state_hash,rgb565_hash\n";
  visual << "preset,palette_index,frame,rgb565_hash\n";
  for (unsigned step = 0; step < warmup + frames; ++step) {
    FrameContext frame{};
    frame.frame = step;
    frame.time_ms = step * 33u;
    frame.params = {float((step * 7u) % 101u) / 100.0f, float((step * 3u) % 101u) / 100.0f};
    const auto started = std::chrono::steady_clock::now();
    const auto updateStart = started;
    scene->update(frame);
    const uint64_t update = elapsedUs(updateStart);
    maximumSamples = std::max(maximumSamples, population::skyreefProjectionSamples);
    const auto rasterStart = std::chrono::steady_clock::now();
    const uint64_t pixels = render(*scene, image, RenderContext{palette, frame.params, -1});
    const uint64_t raster = elapsedUs(rasterStart);
    const uint64_t total = elapsedUs(started);
    if (step < warmup) continue;
    const unsigned measured = step - warmup;
    updateUs.push_back(update); rasterUs.push_back(raster); totalUs.push_back(total);
    csv << measured << ',' << frame.params.x << ',' << frame.params.y << ",-1,"
        << kPaletteByPreset[preset] << ',' << update << ',' << raster << ',' << total << ','
        << population::skyreefProjectionSamples << ','
        << std::hex << std::setw(16) << std::setfill('0') << scene->stateHash() << ','
        << std::setw(16) << pixels << std::dec << '\n';
    for (unsigned capture = 0; capture < 4u; ++capture) {
      if (measured != kCaptureFrames[capture]) continue;
      visual << preset << ',' << kPaletteByPreset[preset] << ',' << measured << ','
             << std::hex << std::setw(16) << std::setfill('0') << pixels << std::dec << '\n';
      if (kExpectedRgb565[preset][capture])
        require(pixels == kExpectedRgb565[preset][capture], "RGB565 visual regression hash changed");
    }
    if (measured == 0 || measured == 59 || measured == 119 || measured == 179) {
      const auto name = "preview-p" + std::to_string(preset) + "-f" +
                        (measured < 10 ? "00" : measured < 100 ? "0" : "") +
                        std::to_string(measured) + ".ppm";
      writePpm(output / name, image);
    }
  }
  const auto stats = [](std::vector<uint64_t> values) {
    std::sort(values.begin(), values.end());
    return std::array<uint64_t, 3>{values[values.size() / 2], values[(values.size() * 95) / 100], values.back()};
  };
  const auto u = stats(updateUs), r = stats(rasterUs), t = stats(totalUs);
  require(maximumSamples <= 14080u, "projection sample cap exceeded");
  std::cout << "preset=" << preset << " palette=" << paletteName(kPaletteByPreset[preset])
            << " samples_max=" << maximumSamples << " native_host_us update(p50/p95/max)="
            << u[0] << '/' << u[1] << '/' << u[2]
            << " raster=" << r[0] << '/' << r[1] << '/' << r[2]
            << " combined=" << t[0] << '/' << t[1] << '/' << t[2]
            << " (not CYD timings)\n";
}
}

int main(int argc, char** argv) {
  try {
    require(argc == 2, "usage: skyreef_native OUTPUT_DIRECTORY");
    const std::filesystem::path output(argv[1]);
    std::filesystem::create_directories(output);
    std::unique_ptr<Scene> scene(population::makeSkyreefVoxel());
    require(bool(scene), "factory allocation failed");
    const SceneInfo& info = scene->info();
    require(info.state_bytes == 101376u, "declared scene arena size changed");
    for (unsigned preset = 0; preset < kPresetCount; ++preset) {
      sameSeedReplay(preset);
      horizonReprojection(preset);
      benchmark(preset, output);
    }
    std::cout << "PASS native serial/parallel replay, horizon endpoints, visual captures, and three-preset campaigns\n"
              << "arena_bytes=" << info.state_bytes << " projection_sample_upper_bound="
              << 3u * 180u * 14080u << " measured frames across presets=540\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "FAIL " << error.what() << '\n';
    return 1;
  }
}
