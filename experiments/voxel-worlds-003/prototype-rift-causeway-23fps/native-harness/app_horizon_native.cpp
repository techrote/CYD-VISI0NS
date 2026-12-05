#include "visions/app.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace visions;

struct AppInstance {
  std::vector<uint8_t> arena = std::vector<uint8_t>(kSceneArenaCapacity);
  App app{arena.data(), arena.size()};
};

struct Snapshot {
  uint64_t pixels = 0;
  uint64_t state = 0;
  uint32_t frame = 0;
};

Snapshot capture(const App& app) {
  if (!app.scene()) throw std::runtime_error("App has no scene");
  std::vector<uint16_t> pixels(size_t(kWidth) * size_t(kHeight));
  const RenderContext context = app.renderContext();
  for (int y = 0; y < kHeight; ++y)
    app.scene()->renderSpan(0, y, kWidth, pixels.data() + size_t(y) * kWidth, context);
  return {hashBytes(pixels.data(), pixels.size() * sizeof(uint16_t)),
          app.scene()->stateHash(), app.frame()};
}

void require(bool condition, const char* message) {
  if (!condition) throw std::runtime_error(message);
}

void checkFreshSelection(unsigned preset, size_t scene_index) {
  constexpr uint32_t seed = 0x4c554e41u;
  AppInstance before_select, after_select;
  require(before_select.app.setHorizonRow(144), "preselect horizon rejected");
  require(before_select.app.select(scene_index, preset, seed), "explicit fresh select failed");
  require(after_select.app.select(scene_index, preset, seed), "auto fresh select failed");
  require(after_select.app.setHorizonRow(144), "postselect horizon rejected");
  const Snapshot applied_in_select = capture(before_select.app);
  const Snapshot applied_after_select = capture(after_select.app);
  require(applied_in_select.pixels == applied_after_select.pixels &&
          applied_in_select.state == applied_after_select.state,
          "App::select did not apply stored horizon to fresh Rift");

  AppInstance automatic, explicit_default;
  require(automatic.app.select(scene_index, preset, seed), "auto default select failed");
  require(explicit_default.app.setHorizonRow(72), "preselect row 72 rejected");
  require(explicit_default.app.select(scene_index, preset, seed), "row-72 fresh select failed");
  const Snapshot auto_default = capture(automatic.app);
  const Snapshot row_72 = capture(explicit_default.app);
  require(auto_default.pixels == row_72.pixels && auto_default.state == row_72.state,
          "fresh App auto framing differs from explicit row 72");
  std::cout << "preset=" << preset
            << " fresh_auto_pixels=0x" << std::hex << auto_default.pixels
            << " fresh_auto_state=0x" << auto_default.state
            << " fresh_144_pixels=0x" << applied_in_select.pixels
            << " fresh_144_state=0x" << applied_in_select.state << std::dec << "\n";
}

void checkPausedSetter(unsigned preset, size_t scene_index) {
  constexpr uint32_t seed = 0x4c554e41u;
  AppInstance instance;
  require(instance.app.select(scene_index, preset, seed), "paused test select failed");
  instance.app.step();
  instance.app.step();
  instance.app.setPaused(true);
  const Snapshot before = capture(instance.app);
  require(instance.app.setHorizonRow(32), "paused row 32 rejected");
  const Snapshot changed = capture(instance.app);
  require(changed.frame == before.frame, "paused horizon edit advanced App frame");
  require(changed.pixels != before.pixels && changed.state != before.state,
          "paused horizon edit did not change Rift pixels and state hash");
  require(instance.app.setHorizonRow(-1), "paused auto rejected");
  const Snapshot restored = capture(instance.app);
  require(restored.frame == before.frame && restored.pixels == before.pixels &&
          restored.state == before.state,
          "paused auto did not restore frozen default output and state");
  require(instance.app.setHorizonRow(72), "paused explicit row 72 rejected");
  const Snapshot explicit_default = capture(instance.app);
  require(explicit_default.pixels == before.pixels &&
          explicit_default.state == before.state,
          "paused auto differs from explicit row 72");
  std::cout << "preset=" << preset
            << " paused_frame=" << std::dec << before.frame
            << " auto_pixels=0x" << std::hex << before.pixels
            << " auto_state=0x" << before.state
            << " row32_pixels=0x" << changed.pixels
            << " row32_state=0x" << changed.state << std::dec << "\n";
}
} // namespace

int main() {
  try {
    const int found = findScene("riftvoxel");
    require(found >= 0, "Rift scene is not registered");
    const size_t index = static_cast<size_t>(found);
    for (unsigned preset = 0; preset < kPresetCount; ++preset) {
      checkFreshSelection(preset, index);
      checkPausedSetter(preset, index);
    }
    std::cout << "PASS: App fresh-selection horizon hook, paused view-only updates, auto restore, H72 equivalence for all Rift presets.\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "FAIL: " << error.what() << "\n";
    return 1;
  }
}
