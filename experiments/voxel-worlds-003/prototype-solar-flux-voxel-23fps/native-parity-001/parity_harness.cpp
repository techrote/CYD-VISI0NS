#include "solar_flux_voxel.h"
#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace visions { namespace population {
Scene* makeSolarFluxVoxelBaseline();
}}

namespace {
using namespace visions;
using namespace visions::population;

constexpr size_t kArenaBytes = 5248u;
constexpr unsigned kFrames = 192u;
constexpr int kChunkWidths[] = {37, 53, 11, 89, 7, 61, 62};

uint64_t renderHash(const Scene& scene, const RenderContext& context,
                    std::vector<uint16_t>& pixels, bool segmented) {
  for (int y = 0; y < kHeight; ++y) {
    if (!segmented) {
      scene.renderSpan(0, y, kWidth, pixels.data() + size_t(y) * kWidth, context);
      continue;
    }
    int x = 0;
    unsigned chunk = 0;
    while (x < kWidth) {
      const int count = std::min(kChunkWidths[chunk % 7], kWidth - x);
      scene.renderSpan(x, y, count, pixels.data() + size_t(y) * kWidth + x, context);
      x += count;
      ++chunk;
    }
  }
  return hashBytes(pixels.data(), pixels.size() * sizeof(uint16_t));
}

int expectedAimShift(int horizon_row) {
  return std::max(-(kHeight - 1), std::min(kHeight - 1, horizon_row - 88));
}

void compareTranslated(const std::vector<uint16_t>& reference,
                       const std::vector<uint16_t>& candidate,
                       int horizon_row) {
  const int shift = expectedAimShift(horizon_row);
  for (int y = 0; y < kHeight; ++y) {
    const int source_y = y - shift;
    for (int x = 0; x < kWidth; ++x) {
      const uint16_t expected = source_y < 0 || source_y >= kHeight
        ? uint16_t(0) : reference[size_t(source_y) * kWidth + x];
      if (candidate[size_t(y) * kWidth + x] != expected)
        throw std::runtime_error("horizon output is not the documented whole-pixel translation");
    }
  }
}

struct Instance {
  std::vector<uint8_t> memory = std::vector<uint8_t>(kArenaBytes);
  Arena arena{memory.data(), memory.size()};
  std::unique_ptr<Scene> scene;
  std::vector<uint16_t> pixels = std::vector<uint16_t>(size_t(kWidth) * kHeight);
};

void verifyPreset(unsigned preset) {
  Instance reference, candidate;
  reference.scene.reset(makeSolarFluxVoxelBaseline());
  candidate.scene.reset(makeSolarFluxVoxel());
  if (!reference.scene || !candidate.scene) throw std::runtime_error("scene factory returned null");
  if (!reference.scene->init(reference.arena, 0x5A17F10Du, preset) ||
      !candidate.scene->init(candidate.arena, 0x5A17F10Du, preset))
    throw std::runtime_error("scene init failed");
  if (candidate.scene->info().state_bytes != kArenaBytes)
    throw std::runtime_error("SceneInfo does not declare the exact candidate state requirement");
  if (reference.arena.used() != 5232u || candidate.arena.used() != 5248u)
    throw std::runtime_error("unexpected state allocation change");
  if (reference.scene->stateHash() != candidate.scene->stateHash())
    throw std::runtime_error("initial state hash differs");

  Palette palette{};
  for (unsigned i = 0; i < 256; ++i)
    palette.colors[i] = rgb565(i, (i * 7u) & 255u, 255u - i);
  const RenderContext render{palette, {0.5f, 0.5f}};
  unsigned checked = 0;

  // App::select applies a stored horizon after init; prove it is immediate and
  // restoring -1 leaves the initial animation state unchanged.
  const Parameters initial_params{0.5f, 0.5f};
  candidate.scene->setHorizonRow(144, initial_params);
  renderHash(*reference.scene, render, reference.pixels, false);
  renderHash(*candidate.scene, render, candidate.pixels, false);
  compareTranslated(reference.pixels, candidate.pixels, 144);
  candidate.scene->setHorizonRow(-1, initial_params);
  if (reference.scene->stateHash() != candidate.scene->stateHash())
    throw std::runtime_error("post-init immediate horizon reset changed initial animation state");

  for (unsigned frame = 0; frame < kFrames; ++frame) {
    FrameContext tick{};
    tick.frame = frame + 1u;
    tick.dt = 1.0f / 60.0f;
    tick.params.x = 1.0f;
    constexpr std::array<float, 6> flare = {0.0f, 1.0f, 0.5f, 0.25f, 0.75f, 0.4f};
    tick.params.y = flare[frame % flare.size()];
    reference.scene->update(tick);
    candidate.scene->update(tick);
    if (reference.scene->stateHash() != candidate.scene->stateHash())
      throw std::runtime_error("state hash differs at frame " + std::to_string(frame));
    const bool segmented = (frame & 1u) != 0u;
    const uint64_t ref_pixels = renderHash(*reference.scene, render, reference.pixels, segmented);
    const uint64_t new_pixels = renderHash(*candidate.scene, render, candidate.pixels, segmented);
    if (ref_pixels != new_pixels)
      throw std::runtime_error("pixel hash differs at frame " + std::to_string(frame));
    ++checked;
  }

  const RenderContext default_render{palette, {0.5f, 0.5f}};
  for (int16_t row = 32; row <= 144; ++row) {
    FrameContext tick{};
    tick.frame = 1000u + static_cast<uint32_t>(row);
    tick.params.x = 1.0f;
    tick.params.y = 0.75f;
    reference.scene->update(tick);
    candidate.scene->update(tick);
    if (reference.scene->stateHash() != candidate.scene->stateHash())
      throw std::runtime_error("default state differs before immediate horizon update");
    ContentBounds bounds{};
    if (!candidate.scene->contentBounds(bounds) || bounds.height != 220)
      throw std::runtime_error("default content bounds changed before horizon update");
    candidate.scene->setHorizonRow(row, tick.params);
    if (reference.scene->stateHash() == candidate.scene->stateHash())
      throw std::runtime_error("explicit horizon override missing from stateHash");
    const int expected_bounds_height = row == 88 ? 220 : kHeight;
    if (!candidate.scene->contentBounds(bounds) || bounds.height != expected_bounds_height)
      throw std::runtime_error("explicit horizon content bounds do not cover translated image");
    const uint64_t ref_pixels = renderHash(*reference.scene, default_render, reference.pixels, false);
    renderHash(*candidate.scene, default_render, candidate.pixels, false);
    compareTranslated(reference.pixels, candidate.pixels, row);
    candidate.scene->setHorizonRow(-1, tick.params);
    if (reference.scene->stateHash() != candidate.scene->stateHash())
      throw std::runtime_error("immediate horizon reset changed animation state");
    if (!candidate.scene->contentBounds(bounds) || bounds.height != 220)
      throw std::runtime_error("default content bounds did not restore after horizon reset");
  }

  FrameContext frame_override{};
  frame_override.frame = 2000u;
  frame_override.params.x = 1.0f;
  frame_override.params.y = 0.5f;
  frame_override.horizon_row = 104;
  reference.scene->update(frame_override);
  candidate.scene->update(frame_override);
  if (reference.scene->stateHash() == candidate.scene->stateHash())
    throw std::runtime_error("FrameContext horizon override missing from stateHash");
  renderHash(*reference.scene, default_render, reference.pixels, false);
  renderHash(*candidate.scene, default_render, candidate.pixels, false);
  compareTranslated(reference.pixels, candidate.pixels, 104);
  candidate.scene->setHorizonRow(-1, frame_override.params);
  if (reference.scene->stateHash() != candidate.scene->stateHash())
    throw std::runtime_error("-1 did not restore default stateHash parity");
  const uint64_t default_reference = renderHash(*reference.scene, default_render, reference.pixels, false);
  const uint64_t default_candidate = renderHash(*candidate.scene, default_render, candidate.pixels, false);
  if (default_reference != default_candidate)
    throw std::runtime_error("-1 did not restore centered default pixels");

  FrameContext render_only_tick{};
  render_only_tick.frame = 2001u;
  render_only_tick.params.x = 1.0f;
  render_only_tick.params.y = 0.5f;
  reference.scene->update(render_only_tick);
  candidate.scene->update(render_only_tick);
  renderHash(*reference.scene, default_render, reference.pixels, false);
  const RenderContext render_only{palette, {0.5f, 0.5f}, 72};
  renderHash(*candidate.scene, render_only, candidate.pixels, false);
  compareTranslated(reference.pixels, candidate.pixels, 72);

  std::cout << "preset=" << preset << " default_frames=" << checked
            << " default_state_pixel_parity=PASS explicit_rows=113 immediate_hook=PASS"
            << " frame_context=PASS render_context=PASS"
            << " reference_arena=" << reference.arena.used()
            << " candidate_arena=" << candidate.arena.used() << "\n";
}
} // namespace

int main() {
  try {
    for (unsigned preset = 0; preset < kPresetCount; ++preset) verifyPreset(preset);
    std::cout << "PASS: default full-row/irregular-span state and pixel parity; all rows 32..144 match direct whole-pixel translations; immediate setter preserves animation state.\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "FAIL: " << error.what() << "\n";
    return 1;
  }
}
