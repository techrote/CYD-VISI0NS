#include "approx_candidates.h"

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
  uint32_t frame;
  Controls controls;
  const char* name;
};

const FrameCase kCases[] = {
    {0, {220, 3, 19, 37}, "phase0"},
    {47, {220, 3, 19, 37}, "phase47"},
    {255, {220, 3, 19, 37}, "phase255"},
    {47, {220, 9, 19, 37}, "speed_clamp9"},
    {47, {220, 8, 19, 37}, "speed_max8"},
    {47, {220, 3, 0, 37}, "hue0"},
    {47, {220, 3, 255, 37}, "hue255"},
    {47, {0, 3, 19, 37}, "strength0"},
    {47, {255, 3, 19, 37}, "strength255"},
    {1, {220, 1, 19, 255}, "phase_boundary_a"},
    {0, {220, 1, 19, 0}, "phase_boundary_b"},
    {0, {220, 0, 19, 37}, "speed0_frame0"},
    {0xffffffffU, {220, 0, 19, 37}, "speed0_u32max"},
    {255, {220, 1, 19, 0}, "frame255_phase0"},
    {256, {220, 1, 19, 0}, "frame256_phase0"},
    {0xffffffffU, {255, 8, 255, 129}, "frame_u32max_speed8"},
};

void writeWords(std::ofstream& out, const std::vector<uint16_t>& pixels) {
  for (uint16_t pixel : pixels) {
    out.put(static_cast<char>(pixel & 0xff));
    out.put(static_cast<char>(pixel >> 8));
  }
}

std::string effectName(Effect effect) {
  return effect == kPoolCaustics ? "pool_caustics" : "turbulent_marble";
}

int runEffect(Effect effect, const std::string& folder) {
  const std::string prefix = folder + "/" + effectName(effect);
  std::ofstream fullOut((prefix + "-full.rgb565le").c_str(), std::ios::binary);
  std::ofstream roiOut((prefix + "-roi.rgb565le").c_str(), std::ios::binary);
  if (!fullOut || !roiOut) return 3;

  std::vector<uint16_t> full(kWidth * kHeight);
  std::vector<uint16_t> strip(kWidth * 16);
  const int roiX = 23, roiY = 29, roiWidth = 73, roiHeight = 41;
  std::vector<uint16_t> roi(roiWidth * roiHeight);
  for (size_t ci = 0; ci < sizeof(kCases) / sizeof(kCases[0]); ++ci) {
    const FrameCase& test = kCases[ci];
    shader_caustics_approx::renderRect(effect, test.controls, test.frame,
                                       0, 0, kWidth, kHeight, full.data());
    writeWords(fullOut, full);
    for (int y = 0; y < kHeight; y += 16) {
      shader_caustics_approx::renderRect(effect, test.controls, test.frame,
                                         0, y, kWidth, 16, strip.data());
      for (int row = 0; row < 16; ++row) {
        for (int x = 0; x < kWidth; ++x) {
          if (strip[row * kWidth + x] != full[(y + row) * kWidth + x]) {
            std::fprintf(stderr, "FAIL,%s,%s,strip_y=%d,x=%d\n",
                         effectName(effect).c_str(), test.name, y, x);
            return 4;
          }
        }
      }
    }
    shader_caustics_approx::renderRect(effect, test.controls, test.frame,
                                       roiX, roiY, roiWidth, roiHeight, roi.data());
    writeWords(roiOut, roi);
  }
  if (!fullOut.good() || !roiOut.good()) return 5;
  std::printf("PASS,effect=%s,cases=%lu,stitched_strip_renders=%lu,roi=%dx%d\n",
              effectName(effect).c_str(),
              static_cast<unsigned long>(sizeof(kCases) / sizeof(kCases[0])),
              static_cast<unsigned long>((sizeof(kCases) / sizeof(kCases[0])) *
                                         (kHeight / 16)), roiWidth, roiHeight);
  return 0;
}

int writeTemporalSamples(Effect effect, const std::string& folder) {
  const uint32_t frames[] = {0, 4, 8, 12};
  const Controls controls = {220, 3, 19, 37};
  std::vector<uint16_t> pixels(kWidth * kHeight);
  for (size_t i = 0; i < sizeof(frames) / sizeof(frames[0]); ++i) {
    char filename[160];
    std::snprintf(filename, sizeof(filename), "%s/%s-frame-%02u.rgb565le",
                  folder.c_str(), effectName(effect).c_str(),
                  static_cast<unsigned>(frames[i]));
    std::ofstream out(filename, std::ios::binary);
    if (!out) return 6;
    shader_caustics_approx::renderRect(effect, controls, frames[i], 0, 0,
                                       kWidth, kHeight, pixels.data());
    writeWords(out, pixels);
    if (!out.good()) return 7;
  }
  return 0;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) return 2;
  const std::string folder(argv[1]);
  int status = runEffect(kPoolCaustics, folder);
  if (status != 0) return status;
  status = runEffect(kTurbulentMarble, folder);
  if (status != 0) return status;
  status = writeTemporalSamples(kPoolCaustics, folder);
  if (status != 0) return status;
  return writeTemporalSamples(kTurbulentMarble, folder);
}
