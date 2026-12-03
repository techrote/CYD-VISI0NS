#include "approx_candidates.h"
#include "exact_candidates.h"
#include "shader_textures.h"

#include <chrono>
#include <cstdio>
#include <stdint.h>
#include <vector>

namespace {
using shader_caustics::Controls;
using shader_caustics::Effect;

typedef void (*RenderFn)(Effect, const Controls&, uint32_t, int, int, int, int,
                         uint16_t*);

void approxAdapter(Effect effect, const Controls& controls, uint32_t frame,
                   int x, int y, int width, int height, uint16_t* dst) {
  shader_caustics_approx::renderRect(effect, controls, frame, x, y,
                                     width, height, dst);
}

struct Renderer {
  const char* name;
  RenderFn render;
};

const Renderer kRenderers[] = {
    {"baseline", shader_caustics::renderRect},
    {"palette_map", shader_caustics_exact::renderRectPaletteMap},
    {"row_hoisted", shader_caustics_exact::renderRectRowHoisted},
    {"row_mapped", shader_caustics_exact::renderRectRowMapped},
    {"approx", approxAdapter},
};

const int kFramesPerRepeat = 80;
const int kRepeats = 5;

void measure(Effect effect, const Renderer& renderer) {
  const int width = shader_caustics::kWidth;
  const int height = shader_caustics::kHeight;
  std::vector<uint16_t> pixels(width * height);
  const Controls controls = {220, 3, 19, 37};
  for (int repeat = 0; repeat < kRepeats; ++repeat) {
    volatile uint64_t checksum = 0;
    const std::chrono::steady_clock::time_point start =
        std::chrono::steady_clock::now();
    for (int i = 0; i < kFramesPerRepeat; ++i) {
      renderer.render(effect, controls,
                      static_cast<uint32_t>(repeat * kFramesPerRepeat + i),
                      0, 0, width, height, pixels.data());
      const size_t at = static_cast<size_t>((i * 997 + repeat * 101) %
                                            (width * height));
      checksum += pixels[at];
      checksum += pixels[(at + width * 37) % (width * height)];
    }
    const std::chrono::steady_clock::time_point finish =
        std::chrono::steady_clock::now();
    const uint64_t elapsed = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(finish - start).count());
    std::printf("%s,%u,%d,%d,%llu,%llu\n", renderer.name,
                static_cast<unsigned>(effect), repeat, kFramesPerRepeat,
                static_cast<unsigned long long>(elapsed),
                static_cast<unsigned long long>(checksum));
  }
}
}  // namespace

int main() {
  std::puts("renderer,effect,repeat,frames,elapsed_ns,checksum");
  for (int effect = 0; effect < 2; ++effect) {
    for (size_t i = 0; i < sizeof(kRenderers) / sizeof(kRenderers[0]); ++i) {
      measure(static_cast<Effect>(effect), kRenderers[i]);
    }
  }
  return 0;
}
