#include "../src/material_thermal.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
const size_t kPixels = 320U * 240U;

void require(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

uint32_t fnv(const std::vector<uint16_t>& pixels) {
  uint32_t h = 2166136261U;
  for (size_t i = 0; i < pixels.size(); ++i) {
    h = (h ^ (pixels[i] & 255U)) * 16777619U;
    h = (h ^ (pixels[i] >> 8)) * 16777619U;
  }
  return h;
}

void writeRaw(const std::string& path, const std::vector<uint16_t>& pixels) {
  std::ofstream out(path.c_str(), std::ios::binary);
  for (size_t i = 0; i < pixels.size(); ++i) {
    const char bytes[2] = {static_cast<char>(pixels[i] & 255U),
                           static_cast<char>(pixels[i] >> 8)};
    out.write(bytes, 2);
  }
  require(out.good(), "preview write failed");
}
}

int main(int argc, char** argv) {
  try {
    std::vector<uint16_t> full(kPixels), tiled(kPixels), replay(kPixels);
    const uint32_t ticks[] = {0U, 1U, 17U, 255U, 1536U, 0xffffffffU};
    const uint32_t expected[2][6] = {
        {0x9ced86a5U, 0x9f20a91dU, 0x4d7cb600U, 0xe81b640bU,
         0xd4790806U, 0xfc12b8a3U},
        {0x3bcbb21cU, 0xc44c61aaU, 0x767302ecU, 0xe96b0c6dU,
         0x302fccd9U, 0x4033231aU}};
    for (unsigned effect = 0; effect < vl::kThermalFxCount; ++effect) {
      require(std::string(vl::thermalFxName(effect)) ==
                  (effect == 0U ? "fire" : "lava"),
              "effect name mismatch");
      for (size_t t = 0; t < sizeof(ticks) / sizeof(ticks[0]); ++t) {
        vl::renderThermalFx(full.data(), 0, 0, 320, 240, ticks[t], effect);
        const uint32_t h = fnv(full);
        require(h == expected[effect][t], "full-frame oracle hash mismatch");
        std::printf("THERMAL_HASH,effect=%u,tick=%u,fnv32=%08x\n",
                    effect, ticks[t], h);
        for (int stripRows = 4; stripRows <= 16; stripRows += 4) {
          for (int y = 0; y < 240; y += stripRows) {
            vl::renderThermalFx(tiled.data() + static_cast<size_t>(y) * 320,
                                0, y, 320, stripRows, ticks[t], effect);
          }
          require(full == tiled, "strip output differs from full frame");
        }

        std::vector<uint16_t> crop(31U * 13U + 2U, 0xdeadu);
        vl::renderThermalFx(crop.data() + 1, 19, 27, 31, 13, ticks[t], effect);
        require(crop.front() == 0xdeadu && crop.back() == 0xdeadu,
                "crop guard changed");
        for (int y = 0; y < 13; ++y) {
          for (int x = 0; x < 31; ++x) {
            require(crop[1U + static_cast<size_t>(y) * 31U + x] ==
                        full[static_cast<size_t>(y + 27) * 320U + x + 19],
                    "crop differs from full frame");
          }
        }

        vl::renderThermalFx(replay.data(), 0, 0, 320, 240,
                            ticks[t] ^ 987U, (effect + 1U) % vl::kThermalFxCount);
        vl::renderThermalFx(replay.data(), 0, 0, 320, 240, ticks[t], effect);
        require(full == replay, "deterministic replay failed");
      }
    }

    vl::renderThermalFx(full.data(), 0, 0, 320, 240, 0U, 0U);
    const std::vector<uint16_t> fire0 = full;
    vl::renderThermalFx(full.data(), 0, 0, 320, 240, 17U, 0U);
    require(full != fire0, "fire animation did not vary with tick");
    vl::renderThermalFx(full.data(), 0, 0, 320, 240, 0U, 1U);
    const std::vector<uint16_t> lava0 = full;
    require(lava0 != fire0, "fire and lava frames are identical");
    vl::renderThermalFx(full.data(), 0, 0, 320, 240, 17U, 1U);
    require(full != lava0, "lava animation did not vary with tick");

    std::vector<uint16_t> guard(7U, 0x1234U);
    vl::renderThermalFx(guard.data(), -1, 0, 1, 1, 0U, 0U);
    vl::renderThermalFx(guard.data(), 320, 0, 1, 1, 0U, 0U);
    vl::renderThermalFx(guard.data(), 0, 240, 1, 1, 0U, 0U);
    vl::renderThermalFx(guard.data(), 319, 0, 2, 1, 0U, 0U);
    vl::renderThermalFx(guard.data(), 0, 239, 1, 2, 0U, 0U);
    vl::renderThermalFx(guard.data(), 0, 0, 1, 1, 0U, 2U);
    vl::renderThermalFx(0, 0, 0, 1, 1, 0U, 0U);
    require(std::all_of(guard.begin(), guard.end(),
                        [](uint16_t v) { return v == 0x1234U; }),
            "invalid input changed guard");
    require(vl::thermalFxStateBytes() == 2U * 81U * 61U,
            "unexpected scalar grid footprint");
    std::printf("PASS,thermal-state,bytes=%lu,allocation=none\n",
                static_cast<unsigned long>(vl::thermalFxStateBytes()));

    if (argc == 3 && std::string(argv[1]) == "--preview") {
      for (unsigned effect = 0; effect < vl::kThermalFxCount; ++effect) {
        vl::renderThermalFx(full.data(), 0, 0, 320, 240, 17U, effect);
        writeRaw(std::string(argv[2]) + (effect == 0U ? "-fire.rgb565le" :
                                                  "-lava.rgb565le"), full);
      }
    } else {
      require(argc == 1, "usage: material_thermal_check [--preview prefix]");
    }
    std::puts("PASS,thermal-material-checks");
    return 0;
  } catch (const std::exception& e) {
    std::fprintf(stderr, "FAIL,thermal,%s\n", e.what());
    return 1;
  }
}
