#include "visions/app.h"
#include "visions/population/common.h"
#include <iostream>
#include <memory>
#include <set>
#include <vector>

namespace {
using namespace visions;
uint64_t imageHash(const Scene& scene, const Palette& palette) {
  std::vector<uint16_t> image(320 * 240);
  RenderContext context{palette, {}};
  for (int y = 0; y < 240; ++y) scene.renderSpan(0, y, 320, image.data() + 320 * y, context);
  return hashBytes(image.data(), image.size() * sizeof(uint16_t));
}
} // namespace
int main() {
  Palette palette{}; makePalette(0, palette);
  for (size_t index : {size_t(population::OrganismIndex), size_t(population::ExcitableIndex)}) {
    const bool organism = index == population::OrganismIndex;
    const std::vector<unsigned> warmups = organism ? std::vector<unsigned>{0, 30, 60, 120, 180, 600} : std::vector<unsigned>{180, 600};
    const std::vector<unsigned> strides = organism ? std::vector<unsigned>{4} : std::vector<unsigned>{4, 5};
    for (unsigned preset = 0; preset < 3; ++preset) for (unsigned warm : warmups) for (unsigned stride : strides) {
      std::unique_ptr<Scene> scene(createPopulationScene(index));
      std::vector<uint64_t> memory((scene->info().state_bytes + 7) / 8);
      Arena arena(memory.data(), scene->info().state_bytes);
      if (!scene->init(arena, scene->info().default_seed, preset)) return 1;
      FrameContext frame;
      for (unsigned step = 0; step < warm; ++step) scene->update(frame);
      unsigned unchanged = 0;
      uint64_t previous = imageHash(*scene, palette);
      std::set<uint64_t> unique{previous};
      for (unsigned sample = 1; sample < 36; ++sample) {
        for (unsigned step = 0; step < stride; ++step) scene->update(frame);
        const uint64_t hash = imageHash(*scene, palette);
        unchanged += hash == previous; previous = hash; unique.insert(hash);
      }
      std::cout << "{\"scene\":\"" << scene->info().id << "\",\"preset\":" << preset << ",\"warmup\":" << warm
        << ",\"stride\":" << stride << ",\"frames\":36,\"unchanged_adjacent\":" << unchanged
        << ",\"unique_frames\":" << unique.size() << "}\n";
    }
  }
}
