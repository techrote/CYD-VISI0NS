#include "visions/app.h"
#include "visions/display/native_rows.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>
#if defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
#include "../../src/population/stormglass_lmn.h"
#include "../../src/population/stormglass_lmn/stormglass_v2l.h"
#include "../../src/population/stormglass_lmn/stormglass_v2m.h"
#endif
using namespace visions;
namespace {
#if defined(VISIONS_PR_SCENES_028_036)
constexpr size_t kAdditionalPrScenes=24;
#else
constexpr size_t kAdditionalPrScenes=0;
#endif
constexpr size_t kArena = 101376u;
const char* ids[] = {"stormglass-v2l", "stormglass-v2m", "stormglass-v2n",
  "stormglass-v2n-interleaved", "stormglass-v2n-grouped4",
  "stormglass-v2l-reference", "stormglass-v2l-visibility"};
size_t comparisons = 0;
void require(bool value, const char* message) {
  if (!value) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); }
}
#if defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
struct Instance {
  std::unique_ptr<Scene> scene;
  std::vector<uint8_t> memory = std::vector<uint8_t>(kArena + 64u, 0xa7);
  Arena arena{memory.data() + 32u, kArena};
  Instance(Scene* value, uint32_t seed, unsigned preset) : scene(value) {
    require(bool(scene), "factory allocation");
    require(scene->init(arena, seed, preset), "exact-arena initialization");
    require(arena.used() == kArena && !arena.failed(), "exact arena usage");
  }
  void guards() const {
    for (size_t i = 0; i < 32u; ++i)
      require(memory[i] == 0xa7 && memory[memory.size() - 1u - i] == 0xa7, "scene arena guards");
    require(arena.used() == kArena, "arena stable after updates");
  }
};
std::vector<uint16_t> render(const Scene& scene, const RenderContext& context) {
  std::vector<uint16_t> image(size_t(kWidth * kHeight));
  std::array<uint16_t, kWidth + 2> pieces{};
  const auto before = scene.stateHash();
  for (int y = 0; y < kHeight; ++y) {
    scene.renderSpan(0, y, kWidth, image.data() + y * kWidth, context);
    pieces.front() = pieces.back() = 0xbeef;
    for (int x = 0; x < kWidth; x += 37)
      scene.renderSpan(x, y, std::min(37, kWidth - x), pieces.data() + x + 1, context);
    require(pieces.front() == 0xbeef && pieces.back() == 0xbeef, "partial span guards");
    require(std::equal(image.data() + y * kWidth, image.data() + (y + 1) * kWidth,
                       pieces.data() + 1), "partial/full row equality");
  }
  require(scene.stateHash() == before, "render is pure");
  return image;
}
void compare(Instance& a, Instance& b, const RenderContext& context) {
  require(a.scene->stateHash() == b.scene->stateHash(), "exact state parity");
  require(render(*a.scene, context) == render(*b.scene, context), "exact native RGB565 parity");
  a.guards(); b.guards(); ++comparisons;
}
void registryLifecycle() {
  std::vector<uint8_t> memory(kArena), short_memory(kArena - 1u);
  App app(memory.data(), memory.size()), short_app(short_memory.data(), short_memory.size());
  for (const char* id : ids) {
    const int index = findScene(id);
    require(index >= 0, "experimental ID registered");
    require(sceneInfo(size_t(index)).state_bytes == kArena, "registry arena contract");
    require(!short_app.select(size_t(index)), "one-byte-short app arena rejected");
    for (unsigned preset = 0; preset < kPresetCount; ++preset) {
      require(app.select(size_t(index), preset), "app scene/preset selection");
      require(std::strcmp(app.scene()->info().id, id) == 0, "honest telemetry ID");
      require(app.seed() == app.scene()->info().default_seed, "registry/specimen seed agreement");
      require(app.arenaUsed() == kArena && app.healthy(), "healthy exact-arena app");
      const bool l = std::strstr(id, "v2l") != nullptr, m = std::strstr(id, "v2m") != nullptr;
      require(app.seed() == (l ? 0x4c414e54u : m ? 0x414d4252u : 0x5354474eu), "specimen seed fixed");
      Instance oracle(l ? population::makeStormglassV2l(false, false) :
        m ? population::makeStormglassV2mReference() : population::makeStormglassV2n(), 0u, preset);
      app.setHud(false); app.setPalette(2u); app.setParameters(0.5f, 0.5f);
      require(app.scene()->stateHash() == oracle.scene->stateHash(), "App default init matches oracle");
      require(render(*app.scene(), app.renderContext()) == render(*oracle.scene, app.renderContext()), "App default pixels match oracle");
      app.setPaused(false); app.step();
      oracle.scene->update({0u, 0u, 1.0f / 60.0f, {0.5f, 0.5f}, -1, nullptr});
      require(app.scene()->stateHash() == oracle.scene->stateHash(), "App default update matches oracle");
      require(render(*app.scene(), app.renderContext()) == render(*oracle.scene, app.renderContext()), "App updated pixels match oracle");
      app.setPaused(true); const auto frame = app.frame();
      require(app.setHorizonRow(32), "horizon minimum accepted");
      const auto low = render(*app.scene(), app.renderContext());
      require(app.setHorizonRow(144), "horizon maximum accepted");
      require(render(*app.scene(), app.renderContext()) != low, "horizon changes output");
      require(app.frame() == frame && app.paused(), "horizon preserves paused simulation");
      require(app.setHorizonRow(-1), "automatic horizon accepted");
    }
  }
  app.release(); require(app.scene() == nullptr && app.arenaUsed() == 0, "lifecycle release");
}
void exactKernels(display::NativeRows& worker) {
  using namespace population;
  for (unsigned preset = 0; preset < kPresetCount; ++preset) {
    Palette palette{}; makePalette(preset == 2u ? 1u : 2u, palette);
    for (int horizon : {-1, 32, 144}) {
      const Parameters params{0.56f, 0.43f};
      const RenderContext context{palette, params, int16_t(horizon)};
      Instance reference(makeStormglassV2lReferenceProduction(), 0x4c414e54u, preset);
      Instance visibility(makeStormglassV2lVisibilityProduction(), 0x4c414e54u, preset);
      Instance bounded(makeStormglassV2lProduction(), 0x4c414e54u, preset);
      Instance nserial(makeStormglassV2nSerialProduction(), 0x5354474eu, preset);
      Instance interleaved(makeStormglassV2nInterleaved(), 0x5354474eu, preset);
      Instance grouped(makeStormglassV2nGrouped4(), 0x5354474eu, preset);
      Instance mreference(makeStormglassV2mReference(), 0x414d4252u, preset);
      Instance optimized(makeStormglassV2m(), 0x414d4252u, preset);
      for (uint32_t frame = 1; frame <= 24; ++frame) {
        FrameContext update{frame, frame * 17u, 1.0f / 60.0f, params, int16_t(horizon), nullptr};
        reference.scene->update(update); visibility.scene->update(update);
        mreference.scene->update(update); optimized.scene->update(update); nserial.scene->update(update);
        update.compute = &worker;
        bounded.scene->update(update); interleaved.scene->update(update); grouped.scene->update(update);
        require(reference.scene->stateHash() == visibility.scene->stateHash(), "visibility step parity");
        require(reference.scene->stateHash() == bounded.scene->stateHash(), "bounded parallel step parity");
        require(nserial.scene->stateHash() == interleaved.scene->stateHash(), "interleaved step parity");
        require(nserial.scene->stateHash() == grouped.scene->stateHash(), "grouped step parity");
        require(mreference.scene->stateHash() == optimized.scene->stateHash(), "span stepper step parity");
        if (frame == 1u || frame == 12u || frame == 24u) {
          compare(reference, visibility, context); compare(reference, bounded, context);
          compare(nserial, interleaved, context); compare(nserial, grouped, context);
          compare(mreference, optimized, context);
        }
      }
    }
  }
}
#endif
}
int main() {
#if defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
#if defined(VISIONS_AMBER003_EXPERIMENT)
  require(sceneCount() == 42u+kAdditionalPrScenes, "LMN/Amber roster plus explicitly gated PR scenes");
#else
  require(sceneCount() == 39u+kAdditionalPrScenes, "LMN roster plus explicitly gated PR scenes");
#endif
  registryLifecycle();
  display::NativeRows worker;
  require(worker.begin() && worker.ready(), "native two-range executor ready");
  exactKernels(worker);
  std::printf("PASS experimental registry/lifecycle, exact 101376-byte arena, paused horizon, partial-span guards, per-update kernel/schedule parity and %zu full RGB565/state comparisons\n", comparisons);
#else
  require(sceneCount() == 32u+kAdditionalPrScenes, "baseline roster plus explicitly gated PR scenes");
  for (const char* id : ids) require(findScene(id) < 0, "experimental ID hidden by default");
  std::puts("PASS default roster unchanged; seven experimental kernel IDs excluded");
#endif
}
