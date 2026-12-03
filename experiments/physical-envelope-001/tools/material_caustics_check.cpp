#include "../src/material_caustics.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace {

void require(bool okay, const char* message) {
  if (!okay) {
    std::fprintf(stderr, "FAIL %s\n", message);
    std::exit(1);
  }
}

uint32_t hashFrame(const std::vector<uint16_t>& pixels) {
  uint32_t hash = 2166136261U;
  for (size_t i = 0; i < pixels.size(); ++i) {
    const uint16_t pixel = pixels[i];
    hash = (hash ^ static_cast<uint8_t>(pixel & 255U)) * 16777619U;
    hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
  }
  return hash;
}

unsigned differences(const std::vector<uint16_t>& a,
                     const std::vector<uint16_t>& b) {
  unsigned count = 0;
  for (size_t i = 0; i < a.size(); ++i) count += a[i] != b[i];
  return count;
}

uint32_t meanRgbDelta(const std::vector<uint16_t>& a,
                      const std::vector<uint16_t>& b) {
  uint64_t total = 0;
  for (size_t i = 0; i < a.size(); ++i) {
    const uint16_t p = a[i];
    const uint16_t q = b[i];
    const int redP = ((p >> 11) & 31U) * 255 / 31;
    const int greenP = ((p >> 5) & 63U) * 255 / 63;
    const int blueP = (p & 31U) * 255 / 31;
    const int redQ = ((q >> 11) & 31U) * 255 / 31;
    const int greenQ = ((q >> 5) & 63U) * 255 / 63;
    const int blueQ = (q & 31U) * 255 / 31;
    total += static_cast<unsigned>(std::abs(redP - redQ) +
                                   std::abs(greenP - greenQ) +
                                   std::abs(blueP - blueQ));
  }
  return static_cast<uint32_t>(total / (a.size() * 3U));
}

void writePpm(const std::string& path, const std::vector<uint16_t>& frame) {
  std::ofstream ppm(path.c_str(), std::ios::binary);
  require(ppm.good(), "open PPM output");
  ppm << "P6\n" << vl::kCausticsFxWidth << " " << vl::kCausticsFxHeight
      << "\n255\n";
  for (size_t i = 0; i < frame.size(); ++i) {
    const uint16_t pixel = frame[i];
    const unsigned char rgb[3] = {
      static_cast<unsigned char>(((pixel >> 11) & 31U) * 255U / 31U),
      static_cast<unsigned char>(((pixel >> 5) & 63U) * 255U / 63U),
      static_cast<unsigned char>((pixel & 31U) * 255U / 31U),
    };
    ppm.write(reinterpret_cast<const char*>(rgb), 3);
  }
  require(ppm.good(), "write PPM output");
}

}  // namespace

int main(int argc, char** argv) {
  const std::string previewPrefix = argc > 1 ? argv[1] : "";
  const uint32_t ticks[] = {17U, 83U, 211U};
  const uint32_t expected[] = {0x2ab09864U, 0x96f37949U, 0x6c80c365U};
  const size_t pixels = static_cast<size_t>(vl::kCausticsFxWidth) *
                        vl::kCausticsFxHeight;

  std::printf("CAUSTICSCHECK begin width=%d height=%d state=%lu\n",
              vl::kCausticsFxWidth, vl::kCausticsFxHeight,
              static_cast<unsigned long>(vl::causticsFxStateBytes()));
  require(vl::causticsFxStateBytes() == 9887U,
          "exact scalar-grid state budget");

  for (unsigned sample = 0; sample < 3U; ++sample) {
    std::vector<uint16_t> full(pixels, 0U);
    std::vector<uint16_t> replay(pixels, 0U);
    std::vector<uint16_t> later(pixels, 0U);
    vl::prepareCausticsFx(ticks[sample]);
    vl::renderCausticsFx(&full[0], 0, 0, vl::kCausticsFxWidth,
                         vl::kCausticsFxHeight, ticks[sample]);
    vl::prepareCausticsFx(ticks[sample]);
    vl::renderCausticsFx(&replay[0], 0, 0, vl::kCausticsFxWidth,
                         vl::kCausticsFxHeight, ticks[sample]);
    require(full == replay, "same-tick deterministic replay");

    const uint32_t hash = hashFrame(full);
    std::printf("CAUSTICSHASH tick=%u fnv1a=%08x rgb565_bytes=%lu\n",
                static_cast<unsigned>(ticks[sample]), hash,
                static_cast<unsigned long>(pixels * sizeof(uint16_t)));
    if (expected[sample] != 0U) require(hash == expected[sample], "frozen frame hash");

    vl::renderCausticsFx(&later[0], 0, 0, vl::kCausticsFxWidth,
                         vl::kCausticsFxHeight, ticks[sample] + 31U);
    const unsigned changed = differences(full, later);
    std::printf("CAUSTICSMOTION tick=%u changed=%u/%lu mean_rgb_delta=%lu\n",
                static_cast<unsigned>(ticks[sample]), changed,
                static_cast<unsigned long>(pixels),
                static_cast<unsigned long>(meanRgbDelta(full, later)));
    require(changed > 4000U, "field visibly evolves over time");

    std::vector<uint16_t> strips(pixels, 0xdeadU);
    for (int y = 0; y < vl::kCausticsFxHeight; y += 13) {
      const int rows = std::min(13, vl::kCausticsFxHeight - y);
      vl::renderCausticsFx(&strips[static_cast<size_t>(y) *
                                   vl::kCausticsFxWidth],
                           0, y, vl::kCausticsFxWidth, rows, ticks[sample]);
    }
    require(strips == full, "13-row strips equal full-frame output");

    const int cropX = 73, cropY = 41, cropW = 119, cropH = 87;
    std::vector<uint16_t> crop(static_cast<size_t>(cropW) * cropH, 0xbeefU);
    vl::renderCausticsFx(&crop[0], cropX, cropY, cropW, cropH, ticks[sample]);
    for (int y = 0; y < cropH; ++y) {
      for (int x = 0; x < cropW; ++x) {
        require(crop[static_cast<size_t>(y) * cropW + x] ==
                    full[static_cast<size_t>(cropY + y) *
                             vl::kCausticsFxWidth + cropX + x],
                "crop equals full-frame pixels");
      }
    }

    uint16_t guard[6] = {0x1234U, 0x1234U, 0x1234U,
                         0x1234U, 0x1234U, 0x1234U};
    vl::renderCausticsFx(&guard[1], 0, 0, 0, 1, ticks[sample]);
    vl::renderCausticsFx(&guard[1], -1, 0, 2, 2, ticks[sample]);
    vl::renderCausticsFx(&guard[1], 319, 239, 2, 2, ticks[sample]);
    vl::renderCausticsFx(&guard[1], 0, 0, 2, 241, ticks[sample]);
    vl::renderCausticsFx(nullptr, 0, 0, 2, 2, ticks[sample]);
    for (unsigned i = 0; i < 6U; ++i) {
      require(guard[i] == 0x1234U, "invalid input preserves guards");
    }

    if (!previewPrefix.empty() && sample == 0U) {
      writePpm(previewPrefix + "-t017.ppm", full);
      writePpm(previewPrefix + "-t048.ppm", later);
    }
  }
  std::puts("CAUSTICSCHECK PASS");
  return 0;
}
