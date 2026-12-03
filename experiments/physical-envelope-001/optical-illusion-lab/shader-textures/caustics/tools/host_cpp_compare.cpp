#include "shader_textures.h"

#include <cstdio>
#include <fstream>
#include <vector>

namespace {
struct FrameCase {
  shader_caustics::Effect effect;
  uint32_t frame;
  shader_caustics::Controls controls;
};

#define CAUSTIC_CASES(effect) \
  {effect, 0, {220, 3, 19, 37}}, \
  {effect, 47, {220, 3, 19, 37}}, \
  {effect, 255, {220, 3, 19, 37}}, \
  {effect, 47, {220, 9, 19, 37}}, \
  {effect, 47, {220, 8, 19, 37}}, \
  {effect, 47, {220, 3, 0, 37}}, \
  {effect, 47, {220, 3, 255, 37}}, \
  {effect, 47, {0, 3, 19, 37}}, \
  {effect, 47, {255, 3, 19, 37}}, \
  {effect, 1, {220, 1, 19, 255}}, \
  {effect, 0, {220, 1, 19, 0}}, \
  {effect, 0, {220, 0, 19, 37}}, \
  {effect, 0xffffffffU, {220, 0, 19, 37}}, \
  {effect, 255, {220, 1, 19, 0}}, \
  {effect, 256, {220, 1, 19, 0}}, \
  {effect, 0xffffffffU, {255, 8, 255, 129}}

const FrameCase kCases[] = {
    CAUSTIC_CASES(shader_caustics::kPoolCaustics),
    CAUSTIC_CASES(shader_caustics::kTurbulentMarble),
};
#undef CAUSTIC_CASES

bool verifyLayout(shader_caustics::Effect effect) {
  const shader_caustics::Controls controls = {220, 3, 19, 37};
  const uint32_t frame = 47;
  std::vector<uint16_t> full(shader_caustics::kWidth * shader_caustics::kHeight);
  std::vector<uint16_t> strip(shader_caustics::kWidth * 16);
  shader_caustics::renderRect(effect, controls, frame, 0, 0,
                              shader_caustics::kWidth, shader_caustics::kHeight,
                              full.data());
  for (int y = 0; y < shader_caustics::kHeight; y += 16) {
    shader_caustics::renderRect(effect, controls, frame, 0, y,
                                shader_caustics::kWidth, 16, strip.data());
    for (int row = 0; row < 16; ++row) {
      for (int x = 0; x < shader_caustics::kWidth; ++x) {
        if (strip[row * shader_caustics::kWidth + x] !=
            full[(y + row) * shader_caustics::kWidth + x]) return false;
      }
    }
  }

  const int roi_x = 23, roi_y = 29, roi_w = 73, roi_h = 41;
  std::vector<uint16_t> roi(roi_w * roi_h);
  shader_caustics::renderRect(effect, controls, frame, roi_x, roi_y,
                              roi_w, roi_h, roi.data());
  for (int y = 0; y < roi_h; ++y) {
    for (int x = 0; x < roi_w; ++x) {
      if (roi[y * roi_w + x] !=
          full[(roi_y + y) * shader_caustics::kWidth + roi_x + x]) return false;
    }
  }
  std::printf("PASS,layout,effect=%u,strip_rows=16,roi=23:29:73:41\n",
              static_cast<unsigned>(effect));
  return true;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) return 2;
  std::ofstream out(argv[1], std::ios::binary);
  if (!out) return 3;
  if (!verifyLayout(shader_caustics::kPoolCaustics) ||
      !verifyLayout(shader_caustics::kTurbulentMarble)) {
    std::fprintf(stderr, "FAIL,16-row strips or nonzero-origin ROI differ from full frame\n");
    return 5;
  }

  std::vector<uint16_t> pixels(shader_caustics::kWidth * shader_caustics::kHeight);
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    const FrameCase& test = kCases[i];
    shader_caustics::renderRect(test.effect, test.controls, test.frame,
                                0, 0, shader_caustics::kWidth,
                                shader_caustics::kHeight, pixels.data());
    for (uint16_t pixel : pixels) {
      out.put(static_cast<char>(pixel & 0xff));
      out.put(static_cast<char>(pixel >> 8));
    }
    if (!out) return 4;
  }
  return out.good() ? 0 : 4;
}
