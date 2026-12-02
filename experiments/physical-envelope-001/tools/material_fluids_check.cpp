#include "../src/material_fluids.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace {
void require(bool ok, const char* message) {
  if (!ok) {
    std::fprintf(stderr, "FAIL %s\n", message);
    std::exit(1);
  }
}

uint32_t hashFrame(const std::vector<uint16_t>& pixels) {
  uint32_t h = 2166136261U;
  for (size_t i = 0; i < pixels.size(); ++i) {
    const uint16_t p = pixels[i];
    h = (h ^ static_cast<uint8_t>(p & 255U)) * 16777619U;
    h = (h ^ static_cast<uint8_t>(p >> 8)) * 16777619U;
  }
  return h;
}

unsigned differences(const std::vector<uint16_t>& a, const std::vector<uint16_t>& b) {
  unsigned n = 0;
  for (size_t i = 0; i < a.size(); ++i) n += a[i] != b[i];
  return n;
}
}

int main(int argc, char** argv) {
  const std::string dumpPrefix = argc > 1 ? argv[1] : "";
  const std::string acidSequencePrefix = argc > 2 ? argv[2] : "";
  const char* names[vl::kFluidFxCount] = {"acid", "water", "mercury"};
  const uint32_t ticks[vl::kFluidFxCount] = {17U, 83U, 211U};
  const uint32_t expected[vl::kFluidFxCount] = {0x1eeac2bdU, 0x765316d8U, 0xac999ee1U};
  std::printf("FLUIDCHECK begin width=%d height=%d state=%lu\n", vl::kFluidFxWidth,
              vl::kFluidFxHeight, static_cast<unsigned long>(vl::fluidFxStateBytes()));
  require(vl::fluidFxStateBytes() <= 24576U, "bounded 24 KiB scalar state");
  require(std::strcmp(vl::fluidFxName(3), "invalid") == 0, "invalid name");

  for (unsigned effect = 0; effect < vl::kFluidFxCount; ++effect) {
    require(std::strcmp(vl::fluidFxName(effect), names[effect]) == 0, "effect name");
    std::vector<uint16_t> full(static_cast<size_t>(vl::kFluidFxWidth) * vl::kFluidFxHeight);
    std::vector<uint16_t> replay(full.size());
    std::vector<uint16_t> later(full.size());
    vl::prepareFluidFx(ticks[effect], effect);
    vl::renderFluidFx(&full[0], 0, 0, vl::kFluidFxWidth, vl::kFluidFxHeight, ticks[effect], effect);
    vl::prepareFluidFx(ticks[effect], effect);
    vl::renderFluidFx(&replay[0], 0, 0, vl::kFluidFxWidth, vl::kFluidFxHeight, ticks[effect], effect);
    require(full == replay, "deterministic same-tick replay");
    const uint32_t got = hashFrame(full);
    std::printf("FLUIDHASH effect=%s tick=%u fnv1a=%08x bytes=%lu\n", names[effect],
                static_cast<unsigned>(ticks[effect]), got, static_cast<unsigned long>(full.size() * sizeof(uint16_t)));
    require(got == expected[effect], "frozen reference hash");
    if (!dumpPrefix.empty()) {
      static const char* suffix[vl::kFluidFxCount] = {"acid", "water", "mercury"};
      const std::string path = dumpPrefix + "-" + suffix[effect] + ".ppm";
      std::ofstream ppm(path.c_str(), std::ios::binary);
      require(ppm.good(), "open preview output");
      ppm << "P6\n" << vl::kFluidFxWidth << " " << vl::kFluidFxHeight << "\n255\n";
      for (size_t i = 0; i < full.size(); ++i) {
        const uint16_t p = full[i];
        const unsigned char rgb[3] = {
          static_cast<unsigned char>(((p >> 11) & 31U) * 255U / 31U),
          static_cast<unsigned char>(((p >> 5) & 63U) * 255U / 63U),
          static_cast<unsigned char>((p & 31U) * 255U / 31U)
        };
        ppm.write(reinterpret_cast<const char*>(rgb), 3);
      }
      require(ppm.good(), "write preview output");
      std::printf("FLUIDPREVIEW effect=%s path=%s\n", suffix[effect], path.c_str());
    }

    const uint32_t nextTick = ticks[effect] + 31U;
    vl::renderFluidFx(&later[0], 0, 0, vl::kFluidFxWidth, vl::kFluidFxHeight, nextTick, effect);
    const unsigned changed = differences(full, later);
    std::printf("FLUIDMOTION effect=%s changed=%u/76800\n", names[effect], changed);
    require(changed > 1500U, "time changes a meaningful part of the frame");

    // Reassemble with an awkward row height and then a mixed two-dimensional tile.
    std::vector<uint16_t> strips(full.size(), 0xdeadU);
    for (int y = 0; y < vl::kFluidFxHeight; y += 13) {
      const int rows = std::min(13, vl::kFluidFxHeight - y);
      vl::renderFluidFx(&strips[static_cast<size_t>(y) * vl::kFluidFxWidth],
                        0, y, vl::kFluidFxWidth, rows, ticks[effect], effect);
    }
    require(strips == full, "13-row strips equal full render");
    const int cropX = 73, cropY = 41, cropW = 119, cropH = 87;
    std::vector<uint16_t> crop(static_cast<size_t>(cropW) * cropH, 0xbeefU);
    vl::renderFluidFx(&crop[0], cropX, cropY, cropW, cropH, ticks[effect], effect);
    for (int y = 0; y < cropH; ++y) {
      for (int x = 0; x < cropW; ++x) {
        require(crop[static_cast<size_t>(y) * cropW + x] ==
                full[static_cast<size_t>(cropY + y) * vl::kFluidFxWidth + cropX + x],
                "crop equals full-frame pixels");
      }
    }

    uint16_t guard[6] = {0x1234U, 0x1234U, 0x1234U, 0x1234U, 0x1234U, 0x1234U};
    vl::renderFluidFx(&guard[1], 0, 0, 0, 1, ticks[effect], effect);
    vl::renderFluidFx(&guard[1], -1, 0, 2, 2, ticks[effect], effect);
    vl::renderFluidFx(&guard[1], 319, 239, 2, 2, ticks[effect], effect);
    vl::renderFluidFx(&guard[1], 0, 0, 2, 2, ticks[effect], 99U);
    vl::renderFluidFx(0, 0, 0, 2, 2, ticks[effect], effect);
    for (unsigned i = 0; i < 6; ++i) require(guard[i] == 0x1234U, "invalid arguments preserve guards");
    vl::prepareFluidFx(ticks[effect], 99U);
  }
  if (!acidSequencePrefix.empty()) {
    std::vector<uint16_t> frame(static_cast<size_t>(vl::kFluidFxWidth) * vl::kFluidFxHeight);
    for (unsigned sample = 0; sample < 24U; ++sample) {
      const uint32_t tick = 17U + sample * 4U;
      vl::renderFluidFx(&frame[0], 0, 0, vl::kFluidFxWidth, vl::kFluidFxHeight, tick, 0U);
      char path[1024];
      const int length = std::snprintf(path, sizeof(path), "%s-acid-t%03u.ppm",
                                       acidSequencePrefix.c_str(), static_cast<unsigned>(tick));
      require(length > 0 && static_cast<size_t>(length) < sizeof(path),
              "acid sequence path is bounded");
      std::ofstream ppm(path, std::ios::binary);
      require(ppm.good(), "open acid sequence output");
      ppm << "P6\n" << vl::kFluidFxWidth << " " << vl::kFluidFxHeight << "\n255\n";
      for (size_t i = 0; i < frame.size(); ++i) {
        const uint16_t p = frame[i];
        const unsigned char rgb[3] = {
          static_cast<unsigned char>(((p >> 11) & 31U) * 255U / 31U),
          static_cast<unsigned char>(((p >> 5) & 63U) * 255U / 63U),
          static_cast<unsigned char>((p & 31U) * 255U / 31U)
        };
        ppm.write(reinterpret_cast<const char*>(rgb), 3);
      }
      require(ppm.good(), "write acid sequence output");
    }
    std::printf("FLUIDACIDSEQUENCE frames=24 ticks=17..109 step=4 prefix=%s\n",
                acidSequencePrefix.c_str());
  }
  std::puts("FLUIDCHECK PASS");
  return 0;
}
