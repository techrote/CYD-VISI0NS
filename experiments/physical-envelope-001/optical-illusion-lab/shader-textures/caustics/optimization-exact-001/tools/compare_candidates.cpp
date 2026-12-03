#include "exact_candidates.h"

#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace {
using shader_caustics::Controls;
using shader_caustics::Effect;
using shader_caustics::kHeight;
using shader_caustics::kPoolCaustics;
using shader_caustics::kTurbulentMarble;
using shader_caustics::kWidth;

struct FrameCase {
  Effect effect;
  uint32_t frame;
  Controls controls;
  const char* name;
};

#define CASES(effect) \
  {effect, 0, {220, 3, 19, 37}, "phase0"}, \
  {effect, 47, {220, 3, 19, 37}, "phase47"}, \
  {effect, 255, {220, 3, 19, 37}, "phase255"}, \
  {effect, 47, {220, 9, 19, 37}, "speed_clamp9"}, \
  {effect, 47, {220, 8, 19, 37}, "speed_max8"}, \
  {effect, 47, {220, 3, 0, 37}, "hue0"}, \
  {effect, 47, {220, 3, 255, 37}, "hue255"}, \
  {effect, 47, {0, 3, 19, 37}, "strength0"}, \
  {effect, 47, {255, 3, 19, 37}, "strength255"}, \
  {effect, 1, {220, 1, 19, 255}, "phase_boundary_a"}, \
  {effect, 0, {220, 1, 19, 0}, "phase_boundary_b"}, \
  {effect, 0, {220, 0, 19, 37}, "speed0_frame0"}, \
  {effect, 0xffffffffU, {220, 0, 19, 37}, "speed0_u32max"}, \
  {effect, 255, {220, 1, 19, 0}, "frame255_phase0"}, \
  {effect, 256, {220, 1, 19, 0}, "frame256_phase0"}, \
  {effect, 0xffffffffU, {255, 8, 255, 129}, "frame_u32max_speed8"}

const FrameCase kCases[] = {
    CASES(kPoolCaustics),
    CASES(kTurbulentMarble),
};
#undef CASES

typedef void (*RenderFn)(Effect, const Controls&, uint32_t, int, int, int, int,
                         uint16_t*);

struct Variant {
  const char* name;
  RenderFn render;
};

const Variant kVariants[] = {
    {"palette_map", shader_caustics_exact::renderRectPaletteMap},
    {"row_hoisted", shader_caustics_exact::renderRectRowHoisted},
    {"row_mapped", shader_caustics_exact::renderRectRowMapped},
};

void writeWords(std::ofstream& out, const std::vector<uint16_t>& pixels) {
  for (uint16_t pixel : pixels) {
    out.put(static_cast<char>(pixel & 0xff));
    out.put(static_cast<char>(pixel >> 8));
  }
}

bool same(const std::vector<uint16_t>& a, const std::vector<uint16_t>& b) {
  return a == b;
}

int runVariant(const Variant& variant, const std::string& folder) {
  const std::string fullPath = folder + "/" + variant.name + "-full.rgb565le";
  const std::string roiPath = folder + "/" + variant.name + "-roi.rgb565le";
  std::ofstream fullOut(fullPath.c_str(), std::ios::binary);
  std::ofstream roiOut(roiPath.c_str(), std::ios::binary);
  if (!fullOut || !roiOut) return 3;

  std::vector<uint16_t> reference(kWidth * kHeight);
  std::vector<uint16_t> candidate(kWidth * kHeight);
  const int roiX = 23, roiY = 29, roiWidth = 73, roiHeight = 41;
  std::vector<uint16_t> referenceRoi(roiWidth * roiHeight);
  std::vector<uint16_t> candidateRoi(roiWidth * roiHeight);
  std::vector<uint16_t> strip(kWidth * 16);

  for (size_t ci = 0; ci < sizeof(kCases) / sizeof(kCases[0]); ++ci) {
    const FrameCase& test = kCases[ci];
    shader_caustics::renderRect(test.effect, test.controls, test.frame, 0, 0,
                                kWidth, kHeight, reference.data());
    variant.render(test.effect, test.controls, test.frame, 0, 0,
                   kWidth, kHeight, candidate.data());
    if (!same(reference, candidate)) {
      for (size_t i = 0; i < reference.size(); ++i) {
        if (reference[i] != candidate[i]) {
          std::fprintf(stderr,
                       "FAIL,%s,%s,full_pixel=%lu,base=%04x,candidate=%04x\n",
                       variant.name, test.name, static_cast<unsigned long>(i),
                       reference[i], candidate[i]);
          break;
        }
      }
      return 4;
    }
    writeWords(fullOut, candidate);

    for (int y = 0; y < kHeight; y += 16) {
      variant.render(test.effect, test.controls, test.frame, 0, y,
                     kWidth, 16, strip.data());
      for (int row = 0; row < 16; ++row) {
        for (int x = 0; x < kWidth; ++x) {
          if (strip[row * kWidth + x] != reference[(y + row) * kWidth + x]) {
            std::fprintf(stderr, "FAIL,%s,%s,strip_y=%d,x=%d\n",
                         variant.name, test.name, y, x);
            return 5;
          }
        }
      }
    }

    shader_caustics::renderRect(test.effect, test.controls, test.frame,
                                roiX, roiY, roiWidth, roiHeight,
                                referenceRoi.data());
    variant.render(test.effect, test.controls, test.frame, roiX, roiY,
                   roiWidth, roiHeight, candidateRoi.data());
    if (!same(referenceRoi, candidateRoi)) {
      std::fprintf(stderr, "FAIL,%s,%s,nonzero_roi\n", variant.name, test.name);
      return 6;
    }
    writeWords(roiOut, candidateRoi);
  }
  if (!fullOut.good() || !roiOut.good()) return 7;
  std::printf("PASS,variant=%s,full_frames=%lu,rois=%lu,stitched_frames=%lu\n",
              variant.name,
              static_cast<unsigned long>(sizeof(kCases) / sizeof(kCases[0])),
              static_cast<unsigned long>(sizeof(kCases) / sizeof(kCases[0])),
              static_cast<unsigned long>(sizeof(kCases) / sizeof(kCases[0])));
  return 0;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) return 2;
  for (size_t i = 0; i < sizeof(kVariants) / sizeof(kVariants[0]); ++i) {
    const int status = runVariant(kVariants[i], argv[1]);
    if (status != 0) return status;
  }
  return 0;
}
