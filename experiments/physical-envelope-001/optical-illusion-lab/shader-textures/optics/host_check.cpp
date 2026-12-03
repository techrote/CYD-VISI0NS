#include "shader_textures.h"

#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace {
struct Case {
  shader_textures::Effect effect;
  uint32_t frame;
  shader_textures::Controls controls;
  const char* name;
};

const Case kCases[] = {
    {shader_textures::Effect::LiquidCrystal, 0, {220, 72, 4}, "liquid_crystal_000"},
    {shader_textures::Effect::LiquidCrystal, 96, {255, 72, 4}, "liquid_crystal_096"},
    {shader_textures::Effect::LiquidCrystal, 224, {190, 184, 4}, "liquid_crystal_224"},
    {shader_textures::Effect::ThinFilmMoire, 0, {220, 168, 4}, "thin_film_moire_000"},
    {shader_textures::Effect::ThinFilmMoire, 96, {255, 168, 4}, "thin_film_moire_096"},
    {shader_textures::Effect::ThinFilmMoire, 224, {190, 24, 4}, "thin_film_moire_224"},
};

bool writeFrame(const std::string& directory, const Case& test) {
  const std::string path = directory + "/" + test.name + ".rgb565le";
  std::ofstream output(path.c_str(), std::ios::binary);
  if (!output) return false;
  std::vector<uint16_t> frame(shader_textures::kWidth * shader_textures::kHeight);
  std::vector<uint16_t> strip(shader_textures::kWidth * 11);
  for (int y = 0; y < shader_textures::kHeight; y += 11) {
    const int rows = y + 11 <= shader_textures::kHeight ? 11 : shader_textures::kHeight - y;
    shader_textures::renderRows(test.effect, strip.data(), y, rows,
                                test.controls, test.frame);
    for (int i = 0; i < rows * shader_textures::kWidth; ++i) {
      frame[y * shader_textures::kWidth + i] = strip[i];
    }
  }
  bool probes_ok = true;
  for (int y = 0; y < shader_textures::kHeight; y += 17) {
    for (int x = 0; x < shader_textures::kWidth; x += 19) {
      if (shader_textures::renderPixel(test.effect, x, y, test.controls, test.frame) !=
          frame[y * shader_textures::kWidth + x]) probes_ok = false;
    }
  }
  for (size_t i = 0; i < frame.size(); ++i) {
    const uint8_t bytes[2] = {static_cast<uint8_t>(frame[i]),
                              static_cast<uint8_t>(frame[i] >> 8)};
    output.write(reinterpret_cast<const char*>(bytes), sizeof(bytes));
    if (!output) {
      return false;
    }
  }
  output.close();
  return probes_ok && !output.fail();
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    std::fprintf(stderr, "usage: host_check OUTPUT_DIRECTORY\n");
    return 2;
  }
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    if (!writeFrame(argv[1], kCases[i])) {
      std::fprintf(stderr, "FAIL,%s\n", kCases[i].name);
      return 1;
    }
    std::printf("PASS,%s\n", kCases[i].name);
  }
  return 0;
}
