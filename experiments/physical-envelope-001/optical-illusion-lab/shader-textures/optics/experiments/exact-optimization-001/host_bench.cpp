#include "shader_textures.h"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace optics_full_sine {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}
namespace optics_exact_div255 {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}
namespace optics_combined {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}
namespace optics_phase_narrow {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}
namespace optics_full_sine_phase_narrow {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}
namespace optics_reused_macro {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}
namespace optics_pruned_warp_ripple {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}
namespace optics_thinfilm_turbulence_reuse {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}

typedef void (*Renderer)(shader_textures::Effect, uint16_t*, int, int,
                         const shader_textures::Controls&, uint32_t);

struct Kernel {
  const char* name;
  Renderer render;
};

int main(int argc, char** argv) {
  const int batches = argc > 1 ? std::atoi(argv[1]) : 5;
  const int frames_per_batch = argc > 2 ? std::atoi(argv[2]) : 16;
  if (batches < 1 || frames_per_batch < 1) {
    std::cerr << "positive batch and frame counts required\n";
    return 2;
  }
  const Kernel kernels[] = {
      {"baseline", shader_textures::renderRows},
      {"full_sine", optics_full_sine::renderRows},
      {"exact_div255", optics_exact_div255::renderRows},
      {"combined", optics_combined::renderRows},
      {"phase_narrow", optics_phase_narrow::renderRows},
      {"full_sine_phase_narrow", optics_full_sine_phase_narrow::renderRows},
      {"reused_macro", optics_reused_macro::renderRows},
      {"pruned_warp_ripple", optics_pruned_warp_ripple::renderRows},
      {"thinfilm_turbulence_reuse", optics_thinfilm_turbulence_reuse::renderRows},
  };
  const struct Scene {
    const char* name;
    shader_textures::Effect effect;
  } scenes[] = {
      {"liquid-crystal", shader_textures::Effect::LiquidCrystal},
      {"thin-film-moire", shader_textures::Effect::ThinFilmMoire},
  };
  const shader_textures::Controls controls = {220, 168, 4};
  const std::size_t pixels_count =
      static_cast<std::size_t>(shader_textures::kWidth * shader_textures::kHeight);
  std::vector<uint16_t> pixels(pixels_count);
  uint64_t checksum = 0;
  std::cout << "scene,kernel,batch,frames,elapsed_us,checksum\n";
  for (const Scene& scene : scenes) {
    for (const Kernel& kernel : kernels) {
      for (int warm = 0; warm < 3; ++warm) {
        kernel.render(scene.effect, pixels.data(), 0, shader_textures::kHeight,
                      controls, static_cast<uint32_t>(warm * 17));
      }
      for (int batch = 0; batch < batches; ++batch) {
        const auto start = std::chrono::steady_clock::now();
        for (int frame = 0; frame < frames_per_batch; ++frame) {
          const uint32_t phase_frame = static_cast<uint32_t>(
              batch * frames_per_batch + frame);
          kernel.render(scene.effect, pixels.data(), 0, shader_textures::kHeight,
                        controls, phase_frame);
          checksum ^= pixels[static_cast<std::size_t>(
              (phase_frame * 1543U) % pixels_count)];
        }
        const auto end = std::chrono::steady_clock::now();
        const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
            end - start).count();
        std::cout << scene.name << "," << kernel.name << "," << batch << ","
                  << frames_per_batch << "," << elapsed << "," << checksum << "\n";
      }
    }
  }
  return 0;
}
