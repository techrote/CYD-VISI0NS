#include "shader_textures.h"

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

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

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: approx_dump <output-directory>\n";
    return 2;
  }
  const shader_textures::Controls controls = {220, 168, 4};
  const uint32_t frames[] = {0, 1, 2, 3, 4, 64, 128, 192};
  const struct Scene {
    const char* name;
    shader_textures::Effect effect;
  } scenes[] = {
      {"liquid-crystal", shader_textures::Effect::LiquidCrystal},
      {"thin-film-moire", shader_textures::Effect::ThinFilmMoire},
  };
  const std::size_t pixel_count = static_cast<std::size_t>(
      shader_textures::kWidth * shader_textures::kHeight);
  std::vector<uint16_t> pixels(pixel_count);
  struct Kernel { const char* prefix; Renderer render; };
  const Kernel kernels[] = {
      {"reference-", shader_textures::renderRows},
      {"reused-", optics_reused_macro::renderRows},
      {"pruned-", optics_pruned_warp_ripple::renderRows},
      {"reuse5-", optics_thinfilm_turbulence_reuse::renderRows},
  };
  for (const Scene& scene : scenes) {
    for (uint32_t frame : frames) {
      for (const Kernel& kernel : kernels) {
        kernel.render(scene.effect, pixels.data(), 0,
            shader_textures::kHeight, controls, frame);
        const std::string path = std::string(argv[1]) + "/" +
            kernel.prefix + scene.name +
            "-f" + std::to_string(frame) + ".rgb565le";
        std::ofstream output(path, std::ios::binary);
        if (!output) { std::cerr << "cannot write " << path << "\n"; return 2; }
        for (uint16_t pixel : pixels) {
          const char bytes[] = {static_cast<char>(pixel & 255U),
                                static_cast<char>(pixel >> 8)};
          output.write(bytes, sizeof(bytes));
        }
        if (!output) { std::cerr << "write failed " << path << "\n"; return 2; }
      }
    }
  }
  std::cout << "Wrote 48 native 320x240 RGB565 frames (2 effects x 8 phases x 4 kernels).\n";
  return 0;
}
