#include "rift_voxel.h"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {
using namespace visions;
using namespace visions::population;
constexpr size_t kExpectedArenaBytes = 101376u;
constexpr unsigned kFrames = 36u;

class SplitExecutor final : public ComputeExecutor {
 public:
  void forRows(unsigned rows, Function function, void* context) override {
    const unsigned middle = rows / 2u;
    function(context, 0u, middle);
    function(context, middle, rows);
  }
};

uint64_t hashPixels(const std::vector<uint16_t>& pixels) {
  return hashBytes(pixels.data(), pixels.size() * sizeof(uint16_t));
}

void writePpm(const std::filesystem::path& path,
              const std::vector<uint16_t>& pixels) {
  std::ofstream out(path, std::ios::binary);
  if (!out) throw std::runtime_error("cannot create preview " + path.string());
  out << "P6\n320 240\n255\n";
  for (const uint16_t value : pixels) {
    const unsigned r = ((value >> 11) & 31u) * 255u / 31u;
    const unsigned g = ((value >> 5) & 63u) * 255u / 63u;
    const unsigned b = (value & 31u) * 255u / 31u;
    const char bytes[3] = {char(r), char(g), char(b)};
    out.write(bytes, sizeof(bytes));
  }
}

uint64_t renderHash(const Scene& scene, const RenderContext& context,
                    std::vector<uint16_t>& pixels) {
  for (int y = 0; y < kHeight; ++y)
    scene.renderSpan(0, y, kWidth, pixels.data() + size_t(y) * kWidth, context);
  return hashPixels(pixels);
}

struct SceneInstance {
  std::vector<uint8_t> arena_memory = std::vector<uint8_t>(kExpectedArenaBytes);
  Arena arena{arena_memory.data(), arena_memory.size()};
  std::unique_ptr<Scene> scene{makeRiftVoxel()};
  std::vector<uint16_t> pixels = std::vector<uint16_t>(size_t(kWidth) * size_t(kHeight));
};

struct HorizonResult {
  uint64_t pixels;
  uint64_t state;
};

Palette makeTestPalette() {
  Palette palette{};
  for (unsigned i = 0; i < 256; ++i)
    palette.colors[i] = rgb565(i, (i * 5u) & 255u, 255u - i);
  return palette;
}

void initializeRift(SceneInstance& instance, unsigned preset) {
  if (!instance.scene ||
      !instance.scene->init(instance.arena, 0x4c554e41u, preset))
    throw std::runtime_error("horizon test scene initialization failed");
  if (instance.arena.used() != kExpectedArenaBytes)
    throw std::runtime_error("horizon test changed arena allocation");
}

HorizonResult capture(SceneInstance& instance, const RenderContext& context) {
  return {renderHash(*instance.scene, context, instance.pixels),
          instance.scene->stateHash()};
}

HorizonResult renderAtHorizon(unsigned preset, int16_t horizon_row) {
  SceneInstance instance;
  initializeRift(instance, preset);

  FrameContext tick{};
  tick.frame = 1u;
  tick.dt = 1.0f / 30.0f;
  tick.params.x = 0.5f;
  tick.params.y = 0.5f;
  tick.horizon_row = horizon_row;
  instance.scene->update(tick);

  Palette palette = makeTestPalette();
  const RenderContext context{palette, {0.5f, 0.5f}};
  return capture(instance, context);
}

void checkHorizonOverrides(unsigned preset) {
  const HorizonResult automatic = renderAtHorizon(preset, -1);
  const HorizonResult default_explicit = renderAtHorizon(preset, 72);
  const HorizonResult low = renderAtHorizon(preset, 32);
  const HorizonResult high = renderAtHorizon(preset, 144);
  const HorizonResult clamp_low = renderAtHorizon(preset, 31);
  const HorizonResult clamp_high = renderAtHorizon(preset, 145);

  if (automatic.pixels != default_explicit.pixels ||
      automatic.state != default_explicit.state)
    throw std::runtime_error("auto horizon differs from explicit default row 72");
  if (low.pixels == high.pixels || low.state == high.state ||
      low.pixels == automatic.pixels || high.pixels == automatic.pixels)
    throw std::runtime_error("horizon override did not affect projection and state");
  if (clamp_low.pixels != low.pixels || clamp_low.state != low.state ||
      clamp_high.pixels != high.pixels || clamp_high.state != high.state)
    throw std::runtime_error("horizon override clamp range is not 32..144");
}

void checkHorizonSetter(unsigned preset) {
  Palette palette = makeTestPalette();
  const RenderContext context{palette, {0.5f, 0.5f}};
  const Parameters params{0.5f, 0.5f};

  SceneInstance fresh;
  initializeRift(fresh, preset);
  const HorizonResult fresh_default = capture(fresh, context);
  fresh.scene->setHorizonRow(72, params);
  const HorizonResult fresh_explicit_default = capture(fresh, context);
  if (fresh_default.pixels != fresh_explicit_default.pixels ||
      fresh_default.state != fresh_explicit_default.state)
    throw std::runtime_error("setter explicit row 72 differs from fresh default");
  fresh.scene->setHorizonRow(144, params);
  const HorizonResult fresh_explicit = capture(fresh, context);
  if (fresh_explicit.pixels == fresh_default.pixels ||
      fresh_explicit.state == fresh_default.state)
    throw std::runtime_error("fresh-scene explicit setter did not reproject");
  fresh.scene->setHorizonRow(-1, params);
  const HorizonResult fresh_restored = capture(fresh, context);
  if (fresh_restored.pixels != fresh_default.pixels ||
      fresh_restored.state != fresh_default.state)
    throw std::runtime_error("fresh-scene auto setter did not restore default");

  SceneInstance paused, auto_reference, explicit_reference;
  initializeRift(paused, preset);
  initializeRift(auto_reference, preset);
  initializeRift(explicit_reference, preset);
  FrameContext tick{};
  tick.frame = 7u;
  tick.dt = 1.0f / 60.0f;
  tick.params.x = 0.71f;
  tick.params.y = 0.875f;
  paused.scene->update(tick);
  auto_reference.scene->update(tick);
  tick.horizon_row = 32;
  explicit_reference.scene->update(tick);

  const HorizonResult before = capture(paused, context);
  const HorizonResult auto_before = capture(auto_reference, context);
  if (before.pixels != auto_before.pixels || before.state != auto_before.state)
    throw std::runtime_error("paused override baseline differs from auto reference");

  // No update call occurs between captures: this models a paused horizon edit.
  const Parameters current_params{tick.params.x, tick.params.y};
  paused.scene->setHorizonRow(32, current_params);
  const HorizonResult paused_override = capture(paused, context);
  const HorizonResult explicit_after_update = capture(explicit_reference, context);
  if (paused_override.pixels == before.pixels ||
      paused_override.state == before.state)
    throw std::runtime_error("paused setter did not immediately change pixels/state");
  if (paused_override.pixels != explicit_after_update.pixels ||
      paused_override.state != explicit_after_update.state)
    throw std::runtime_error("paused setter advanced route/frame or mismatched projection");

  paused.scene->setHorizonRow(-1, current_params);
  const HorizonResult restored = capture(paused, context);
  if (restored.pixels != before.pixels || restored.state != before.state)
    throw std::runtime_error("paused auto setter did not restore the frozen default view");
}

bool runPreset(unsigned preset, const std::filesystem::path& outdir) {
  SceneInstance serial, split;
  if (!serial.scene || !split.scene) throw std::runtime_error("factory returned null");
  if (!serial.scene->init(serial.arena, 0x4c554e41u, preset) ||
      !split.scene->init(split.arena, 0x4c554e41u, preset))
    throw std::runtime_error("scene initialization failed for preset " + std::to_string(preset));
  if (serial.arena.used() != kExpectedArenaBytes || split.arena.used() != kExpectedArenaBytes)
    throw std::runtime_error("scene arena use differs from declared 101376-byte bound");
  if (serial.scene->stateHash() != split.scene->stateHash())
    throw std::runtime_error("initial serial/worker state hashes differ");

  Palette palette{};
  palette = makeTestPalette();
  RenderContext context{palette, {0.5f, 0.5f}};
  const uint64_t initial_hash = renderHash(*serial.scene, context, serial.pixels);
  const uint64_t initial_split_hash = renderHash(*split.scene, context, split.pixels);
  if (initial_hash != initial_split_hash)
    throw std::runtime_error("initial serial/worker pixel hashes differ");

  std::string safe_name = kRiftVoxelInfo.presets[preset];
  for (char& c : safe_name) if (c == ' ') c = '-';
  writePpm(outdir / (safe_name + "-initial.ppm"), serial.pixels);
  std::set<uint64_t> serial_frames{initial_hash};
  SplitExecutor executor;
  for (unsigned frame = 0; frame < kFrames; ++frame) {
    FrameContext tick{};
    tick.frame = frame + 1u;
    tick.dt = 1.0f / 30.0f;
    tick.params.x = (frame % 2u) ? 0.83f : 0.17f;
    tick.params.y = float(frame % 9u) / 8.0f;
    serial.scene->update(tick);
    tick.compute = &executor;
    split.scene->update(tick);
    if (serial.scene->stateHash() != split.scene->stateHash())
      throw std::runtime_error("serial/worker state mismatch at frame " + std::to_string(frame));
    const uint64_t a = renderHash(*serial.scene, context, serial.pixels);
    const uint64_t b = renderHash(*split.scene, context, split.pixels);
    if (a != b)
      throw std::runtime_error("serial/worker output mismatch at frame " + std::to_string(frame));
    serial_frames.insert(a);
  }
  if (serial_frames.size() < 32u)
    throw std::runtime_error("route did not produce enough distinct frames");

  const std::string preset_name = kRiftVoxelInfo.presets[preset];
  const uint64_t final_hash = renderHash(*serial.scene, context, serial.pixels);
  writePpm(outdir / (safe_name + "-final.ppm"), serial.pixels);
  const uint64_t final_state = serial.scene->stateHash();
  std::cout << "preset=" << preset << " name=\"" << preset_name
            << "\" arena=" << serial.arena.used()
            << " frames=" << serial_frames.size()
            << " initial_rgb565=0x" << std::hex << initial_hash
            << " final_rgb565=0x" << final_hash
            << " final_state=0x" << final_state << std::dec << "\n";
  return true;
}
} // namespace

int main(int argc, char** argv) {
  try {
    const std::filesystem::path outdir = argc > 1 ? argv[1] : "generated-native";
    std::filesystem::create_directories(outdir);
    for (unsigned preset = 0; preset < kPresetCount; ++preset)
      runPreset(preset, outdir);
    for (unsigned preset = 0; preset < kPresetCount; ++preset)
      checkHorizonOverrides(preset);
    for (unsigned preset = 0; preset < kPresetCount; ++preset)
      checkHorizonSetter(preset);
    std::cout << "PASS: 3 presets, exact arena bound, serial/worker parity, 36 dynamic frames each, horizon default/clamp checks, and view-only setter fresh/paused/auto checks.\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "FAIL: " << error.what() << "\n";
    return 1;
  }
}
