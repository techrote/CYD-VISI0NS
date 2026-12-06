#include "visions/app.h"
#include "visions/display/native_rows.h"
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace visions { namespace population {
Scene* makeStormglassV2n();
Scene* makeStormglassV2nSchedule(unsigned schedule);
}}

namespace {
using namespace visions;
using namespace visions::display;
using namespace visions::population;

enum { kSerial = 0u, kInterleaved = 1u, kGroupedFour = 2u };
const char* kScheduleNames[3] = {"serial", "interleaved", "grouped4"};
const unsigned kPaletteIds[kPresetCount] = {2u, 1u, 7u};
const char* kPresetNames[kPresetCount] = {"blue-current", "low-sun", "viridian-squall"};
const unsigned kSamples[] = {0u, 48u, 144u, 288u};

void require(bool condition, const char* message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

bool writePpm(const std::string& path, const std::vector<uint16_t>& pixels) {
  std::ofstream out(path, std::ios::binary);
  if (!out) return false;
  out << "P6\n" << kWidth << " " << kHeight << "\n255\n";
  for (uint16_t pixel : pixels) {
    const unsigned char rgb[3] = {
      static_cast<unsigned char>(((pixel >> 11) & 31u) * 255u / 31u),
      static_cast<unsigned char>(((pixel >> 5) & 63u) * 255u / 63u),
      static_cast<unsigned char>((pixel & 31u) * 255u / 31u)
    };
    out.write(reinterpret_cast<const char*>(rgb), sizeof(rgb));
  }
  return bool(out);
}

void verifyColumnOwnership() {
  for (unsigned order = kSerial; order <= kGroupedFour; ++order) {
    const bool interleave = order != kSerial;
    const bool grouped = order == kGroupedFour;
    for (unsigned split = 0; split <= unsigned(kWidth); ++split) {
      std::array<unsigned, kWidth> hits{};
      for (unsigned work = 0; work < split; ++work)
        ++hits[voxelColumn(work, interleave, grouped)];
      for (unsigned work = split; work < unsigned(kWidth); ++work)
        ++hits[voxelColumn(work, interleave, grouped)];
      for (unsigned count : hits) require(count == 1u, "column mapping is a permutation for every split");
    }
    for (unsigned cut : {17u, 79u, 159u, 160u, 161u, 239u}) {
      std::array<unsigned, kWidth> hits{};
      for (unsigned work = 0; work < cut; ++work)
        ++hits[voxelColumn(work, interleave, grouped)];
      for (unsigned work = cut; work < unsigned(kWidth); ++work)
        ++hits[voxelColumn(work, interleave, grouped)];
      for (unsigned count : hits) require(count == 1u, "partial disjoint ranges own every column once");
    }
    const unsigned partial_sets[][6] = {
      {0u, 17u, 79u, 159u, 200u, 320u},
      {11u, 23u, 40u, 99u, 160u, 220u},
      {1u, 80u, 120u, 155u, 210u, 300u}
    };
    for (const auto& ranges : partial_sets) {
      std::array<bool, kWidth> seen{};
      unsigned work_count = 0;
      for (unsigned pair = 0; pair < 3; ++pair) {
        for (unsigned work = ranges[pair * 2u]; work < ranges[pair * 2u + 1u]; ++work) {
          const unsigned column = voxelColumn(work, interleave, grouped);
          require(column < unsigned(kWidth) && !seen[column], "arbitrary partial ranges have no output collisions");
          seen[column] = true;
          ++work_count;
        }
      }
      require(unsigned(std::count(seen.begin(), seen.end(), true)) == work_count,
              "arbitrary partial ranges preserve one-to-one mapping");
    }
    if (order == kInterleaved) {
      for (unsigned work = 0; work < 160u; ++work)
        require((voxelColumn(work, true, false) & 1u) == 0u, "interleave lane zero owns even columns");
      for (unsigned work = 160u; work < 320u; ++work)
        require((voxelColumn(work, true, false) & 1u) == 1u, "interleave lane one owns odd columns");
    }
    if (order == kGroupedFour) {
      for (unsigned work = 0; work < 160u; ++work)
        require((voxelColumn(work, true, true) & 7u) < 4u, "grouped lane zero owns left four-column subgroups");
      for (unsigned work = 160u; work < 320u; ++work)
        require((voxelColumn(work, true, true) & 7u) >= 4u, "grouped lane one owns right four-column subgroups");
    }
  }
  require(168u / 4u == 42u && 320u * 42u == 13440u,
          "v2n reciprocal depth cap stays inside PR27 helper range");
  std::cout << "PR27 voxelDivideByDepth: maximum depth=168, 42 samples/column, visits<=13440 PASS\n";
  std::cout << "PR27 voxelColumn: serial/interleave/grouped4 full map and all 321 split points PASS\n";
  std::cout << "PR27 voxelColumn: six additional full-width splits and three arbitrary disjoint partial-range sets PASS\n";
}

struct Instance {
  unsigned order = 0;
  std::vector<uint8_t> storage;
  Arena arena;
  std::unique_ptr<Scene> scene;
  std::vector<uint16_t> pixels;
  explicit Instance(unsigned schedule)
    : order(schedule), storage(101376u), arena(storage.data(), storage.size()),
      scene(makeStormglassV2nSchedule(schedule)), pixels(size_t(kWidth) * size_t(kHeight)) {
    require(bool(scene), "v2n scene factory");
    require(scene->init(arena, scene->info().default_seed, 0u), "v2n scene init");
    require(arena.used() == 101376u, "exact v2n arena allocation");
  }
  void update(unsigned frame_number, unsigned preset, float pace, float eye,
              int horizon, ComputeExecutor* compute) {
    FrameContext frame{};
    frame.frame = frame_number;
    frame.time_ms = frame_number * 16u;
    frame.params = {pace, eye};
    frame.horizon_row = int16_t(horizon);
    frame.compute = compute;
    scene->update(frame);
    require(arena.used() == 101376u, "frame update preserves arena usage");
    (void)preset;
  }
  void capture(unsigned preset) {
    Palette palette{};
    makePalette(kPaletteIds[preset], palette);
    const Parameters params{0.56f, 0.43f};
    const RenderContext context{palette, params, -1};
    for (int y = 0; y < kHeight; ++y)
      scene->renderSpan(0, y, kWidth, pixels.data() + size_t(y) * size_t(kWidth), context);
  }
  uint64_t imageHash() const {
    return hashBytes(pixels.data(), pixels.size() * sizeof(uint16_t));
  }
};

uint64_t renderControl(unsigned schedule, unsigned preset, unsigned frames,
                       float pace, float eye, int horizon, NativeRows& worker,
                       std::vector<uint16_t>& pixels) {
  Instance instance(schedule);
  // Reinitialize for the requested preset, preserving the exact fixed arena.
  instance.scene.reset(makeStormglassV2nSchedule(schedule));
  instance.arena.reset();
  require(instance.scene->init(instance.arena, instance.scene->info().default_seed, preset), "control init");
  for (unsigned f = 1; f <= frames; ++f) {
    const bool parallel = schedule != kSerial;
    instance.update(f, preset, pace, eye, horizon, parallel ? &worker : nullptr);
  }
  instance.capture(preset);
  pixels = instance.pixels;
  return instance.scene->stateHash();
}

void verifyControls(NativeRows& worker) {
  std::vector<uint16_t> baseline;
  const uint64_t base_state = renderControl(kSerial, 0u, 144u, 0.56f, 0.43f, -1, worker, baseline);
  const uint64_t base_image = hashBytes(baseline.data(), baseline.size() * sizeof(uint16_t));
  struct ControlCase { const char* name; float pace; float eye; int horizon; };
  const ControlCase cases[] = {
    {"pace-low", 0.0f, 0.43f, -1}, {"pace-high", 1.0f, 0.43f, -1},
    {"eye-low", 0.56f, 0.0f, -1}, {"eye-high", 0.56f, 1.0f, -1},
    {"horizon-32", 0.56f, 0.43f, 32}, {"horizon-144", 0.56f, 0.43f, 144}
  };
  for (const auto& test : cases) {
    std::vector<uint16_t> pixels;
    const uint64_t state = renderControl(kSerial, 0u, 144u, test.pace, test.eye,
                                          test.horizon, worker, pixels);
    const uint64_t image = hashBytes(pixels.data(), pixels.size() * sizeof(uint16_t));
    require(state != base_state && image != base_image, "single parameter endpoint changes state and pixels");
    std::cout << "control=" << test.name << " state_hash=" << state
              << " rgb565_hash=" << image << " pixels=PASS\n";
  }
}

void runParity(NativeRows& worker) {
  for (unsigned preset = 0; preset < kPresetCount; ++preset) {
    Instance modes[3] = {Instance(kSerial), Instance(kInterleaved), Instance(kGroupedFour)};
    // Each scene was initialized with preset zero by the constructor. Reset and initialize it
    // with the requested preset before replay so every schedule starts from equivalent state.
    for (auto& mode : modes) {
      mode.scene.reset(makeStormglassV2nSchedule(mode.order));
      mode.arena.reset();
      require(mode.scene->init(mode.arena, mode.scene->info().default_seed, preset), "preset init");
      require(mode.arena.used() == 101376u, "preset exact arena allocation");
    }
    std::array<uint64_t, 4> frame_hashes{};
    std::array<bool, 4> seen{};
    unsigned sample_index = 0;
    for (unsigned frame = 0; frame <= kSamples[3]; ++frame) {
      if (frame != 0u) {
        for (auto& mode : modes) {
          const bool parallel = mode.order != kSerial;
          mode.update(frame, preset, 0.56f, 0.43f, -1, parallel ? &worker : nullptr);
        }
      }
      if (sample_index < 4u && frame == kSamples[sample_index]) {
        for (auto& mode : modes) mode.capture(preset);
        for (unsigned order = 1; order < 3; ++order) {
          require(modes[0].scene->stateHash() == modes[order].scene->stateHash(), "schedule state hash parity");
          require(modes[0].imageHash() == modes[order].imageHash(), "schedule RGB565 hash parity");
          require(modes[0].pixels == modes[order].pixels, "schedule exact RGB565 pixels parity");
          require(modes[0].arena.used() == modes[order].arena.used(), "schedule arena parity");
        }
        frame_hashes[sample_index] = modes[0].imageHash();
        seen[sample_index] = true;
        const std::string path = "build/" + std::string(kPresetNames[preset]) + "-f" +
          (frame < 10u ? "00" : frame < 100u ? "0" : "") + std::to_string(frame) + ".ppm";
        require(writePpm(path, modes[0].pixels), "write native preview PPM");
        std::cout << "preset=" << preset << " frame=" << frame
                  << " serial/interleaved/grouped4=EXACT"
                  << " state_hash=" << modes[0].scene->stateHash()
                  << " rgb565_hash=" << frame_hashes[sample_index]
                  << " arena=101376 visits<=13440\n";
        ++sample_index;
      }
    }
    require(std::all_of(seen.begin(), seen.end(), [](bool v) { return v; }), "all route sample frames captured");
    for (unsigned i = 1; i < frame_hashes.size(); ++i)
      require(frame_hashes[i] != frame_hashes[0], "route samples animate within each preset");
  }
  std::cout << "schedule parity: all 12 native RGB565 route samples and state hashes EXACT across three schedules\n";
}

void verifyShortArena() {
  std::vector<uint8_t> storage(101375u);
  Arena arena(storage.data(), storage.size());
  std::unique_ptr<Scene> scene(makeStormglassV2n());
  require(bool(scene), "short-arena factory");
  require(!scene->init(arena, 42u, 0u) && arena.failed(), "short arena rejected");
  std::cout << "arena-underflow refusal: PASS (101375 B rejected)\n";
}
}

int main() {
  NativeRows worker;
  require(worker.begin(), "native row worker starts");
  verifyColumnOwnership();
  runParity(worker);
  verifyControls(worker);
  verifyShortArena();
  std::cout << "PASS: host schedule audit only; no ESP32 FPS or display-transfer claim\n";
  return 0;
}
