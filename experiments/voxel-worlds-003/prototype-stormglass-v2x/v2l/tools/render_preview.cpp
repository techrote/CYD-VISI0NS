#include "stormglass_v2l.h"

#include "visions/app.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

struct Instance {
  std::vector<uint8_t> storage;
  visions::Arena arena;
  visions::population::V2lProjectionStats stats{};
  visions::Scene* scene = nullptr;

  explicit Instance(bool optimized, bool use_depth_bound)
      : storage(101376), arena(storage.data(), storage.size()),
        scene(visions::population::makeStormglassV2l(optimized, use_depth_bound, &stats)) {}

  ~Instance() { delete scene; }
};

void add(visions::population::V2lProjectionStats& total,
         const visions::population::V2lProjectionStats& one) {
  total.sample_visits += one.sample_visits;
  total.visibility_rejects += one.visibility_rejects;
  total.quotient_divides += one.quotient_divides;
  total.material_reads += one.material_reads;
  total.depth_bound_evaluations += one.depth_bound_evaluations;
}

bool writePpm(const char* path, const std::vector<uint16_t>& pixels) {
  using namespace visions;
  std::ofstream out(path, std::ios::binary);
  if (!out) return false;
  out << "P6\n" << kWidth << " " << kHeight << "\n255\n";
  for (const uint16_t pixel : pixels) {
    const uint8_t rgb[3] = {
      uint8_t(((pixel >> 11) & 31u) * 255u / 31u),
      uint8_t(((pixel >> 5) & 63u) * 255u / 63u),
      uint8_t((pixel & 31u) * 255u / 31u)
    };
    out.write(reinterpret_cast<const char*>(rgb), sizeof(rgb));
  }
  return bool(out);
}

bool render(unsigned preset, unsigned frames, const char* path, int horizon,
            float pace, float eye) {
  using namespace visions;
  Instance reference(false, false), visibility_only(true, false), bounded(true, true);
  if (!reference.scene || !visibility_only.scene || !bounded.scene) return false;
  visions::Scene* uninstrumented =
      visions::population::makeStormglassV2l(true, true, nullptr);
  if (reference.scene->supportsParallelUpdate() ||
      visibility_only.scene->supportsParallelUpdate() ||
      bounded.scene->supportsParallelUpdate() || !uninstrumented ||
      !uninstrumented->supportsParallelUpdate()) {
    delete uninstrumented;
    std::cerr << "parallel-counter-contract-failure\n";
    return false;
  }
  delete uninstrumented;
  const uint32_t seed = reference.scene->info().default_seed;
  if (!reference.scene->init(reference.arena, seed, preset) ||
      !visibility_only.scene->init(visibility_only.arena, seed, preset) ||
      !bounded.scene->init(bounded.arena, seed, preset)) {
    std::cerr << "init-failure\n";
    return false;
  }
  if (reference.arena.used() != 101376 || visibility_only.arena.used() != 101376 ||
      bounded.arena.used() != 101376) {
    std::cerr << "arena-mismatch\n";
    return false;
  }
  if (reference.scene->stateHash() != visibility_only.scene->stateHash() ||
      reference.scene->stateHash() != bounded.scene->stateHash()) {
    std::cerr << "init-state-mismatch\n";
    return false;
  }

  visions::population::V2lProjectionStats ref_total{}, vis_total{}, bound_total{};
  FrameContext frame{};
  frame.params = {pace, eye};
  frame.horizon_row = int16_t(horizon);
  for (unsigned i = 0; i < frames; ++i) {
    frame.frame = i + 1u;
    frame.time_ms = (i + 1u) * 16u;
    reference.scene->update(frame);
    visibility_only.scene->update(frame);
    bounded.scene->update(frame);
    if (reference.scene->stateHash() != visibility_only.scene->stateHash() ||
        reference.scene->stateHash() != bounded.scene->stateHash()) {
      std::cerr << "frame-state-mismatch=" << i + 1u << '\n';
      return false;
    }
    add(ref_total, reference.stats);
    add(vis_total, visibility_only.stats);
    add(bound_total, bounded.stats);
  }

  Palette palette;
  makePalette(preset == 2u ? 1u : 2u, palette);
  const RenderContext context{palette, frame.params, int16_t(horizon)};
  std::vector<uint16_t> ref_pixels(size_t(kWidth) * size_t(kHeight));
  std::vector<uint16_t> vis_pixels(ref_pixels.size());
  std::vector<uint16_t> opt_pixels(ref_pixels.size());
  for (int y = 0; y < kHeight; ++y) {
    reference.scene->renderSpan(0, y, kWidth,
        ref_pixels.data() + size_t(y) * kWidth, context);
    visibility_only.scene->renderSpan(0, y, kWidth,
        vis_pixels.data() + size_t(y) * kWidth, context);
    bounded.scene->renderSpan(0, y, kWidth,
        opt_pixels.data() + size_t(y) * kWidth, context);
  }
  if (ref_pixels != vis_pixels || ref_pixels != opt_pixels) {
    std::cerr << "final-rgb565-mismatch\n";
    return false;
  }
  const uint64_t state_hash = bounded.scene->stateHash();
  const uint64_t image_hash = hashBytes(opt_pixels.data(), opt_pixels.size() * sizeof(uint16_t));
  if (!writePpm(path, opt_pixels)) return false;

  const double sample_save = ref_total.sample_visits == 0 ? 0.0 :
    100.0 * double(ref_total.sample_visits - bound_total.sample_visits) /
      double(ref_total.sample_visits);
  const double vis_div_save = ref_total.quotient_divides == 0 ? 0.0 :
    100.0 * double(ref_total.quotient_divides - vis_total.quotient_divides) /
      double(ref_total.quotient_divides);
  const double bound_div_save = ref_total.quotient_divides == 0 ? 0.0 :
    100.0 * double(ref_total.quotient_divides - bound_total.quotient_divides) /
      double(ref_total.quotient_divides);
  std::cout << "preset=" << preset << " frames=" << frames << " horizon=" << horizon
            << " pace=" << pace << " eye=" << eye << " arena=101376"
            << " state_hash=" << state_hash << " rgb565_hash=" << image_hash
            << " replay=PASS"
            << " reference_visits=" << ref_total.sample_visits
            << " visibility_only_visits=" << vis_total.sample_visits
            << " bounded_visits=" << bound_total.sample_visits
            << " visibility_rejects=" << vis_total.visibility_rejects
            << " depth_bound_evaluations=" << bound_total.depth_bound_evaluations
            << " reference_divides=" << ref_total.quotient_divides
            << " visibility_only_divides=" << vis_total.quotient_divides
            << " bounded_divides=" << bound_total.quotient_divides
            << " reference_material_reads=" << ref_total.material_reads
            << " visibility_only_material_reads=" << vis_total.material_reads
            << " bounded_material_reads=" << bound_total.material_reads
            << " sample_reduction_pct=" << sample_save
            << " visibility_divide_reduction_pct=" << vis_div_save
            << " bounded_divide_reduction_pct=" << bound_div_save
            << " output=" << path << '\n';
  return true;
}

} // namespace

int main(int argc, char** argv) {
  using namespace visions;
  const unsigned preset = argc > 1 ? unsigned(std::stoul(argv[1])) : 0u;
  const unsigned frames = argc > 2 ? unsigned(std::stoul(argv[2])) : 0u;
  const char* output = argc > 3 ? argv[3] : "stormglass_v2l.ppm";
  const int horizon = argc > 4 ? std::stoi(argv[4]) : -1;
  const float pace = argc > 5 ? std::stof(argv[5]) : 0.52f;
  const float eye = argc > 6 ? std::stof(argv[6]) : 0.30f;
  if (preset >= kPresetCount || frames > 4096u ||
      (horizon != -1 && (horizon < 32 || horizon > 144)) ||
      pace < 0.0f || pace > 1.0f || eye < 0.0f || eye > 1.0f) return 2;
  return render(preset, frames, output, horizon, pace, eye) ? 0 : 3;
}
