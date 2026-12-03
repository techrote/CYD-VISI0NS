#include "../src/material_prismatic.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace {

uint32_t fnvRgb565(const std::vector<uint16_t>& pixels) {
  uint32_t hash = 2166136261u;
  for (size_t i = 0; i < pixels.size(); ++i) {
    hash = (hash ^ static_cast<uint8_t>(pixels[i])) * 16777619u;
    hash = (hash ^ static_cast<uint8_t>(pixels[i] >> 8)) * 16777619u;
  }
  return hash;
}

bool samePixels(const std::vector<uint16_t>& a,
                const std::vector<uint16_t>& b) {
  return a.size() == b.size() &&
         memcmp(a.data(), b.data(), a.size() * sizeof(uint16_t)) == 0;
}

unsigned changedPixels(const std::vector<uint16_t>& a,
                       const std::vector<uint16_t>& b) {
  unsigned changed = 0;
  for (size_t i = 0; i < a.size(); ++i) changed += a[i] != b[i];
  return changed;
}

bool require(bool okay, const char* label) {
  if (!okay) fprintf(stderr, "FAIL prismatic check=%s\n", label);
  return okay;
}

bool writePpm(const char* path, const std::vector<uint16_t>& pixels) {
  FILE* file = fopen(path, "wb");
  if (!file) return false;
  fprintf(file, "P6\n320 240\n255\n");
  for (size_t i = 0; i < pixels.size(); ++i) {
    const uint16_t p = pixels[i];
    const uint8_t rgb[3] = {
        static_cast<uint8_t>(((p >> 11) & 31u) * 255u / 31u),
        static_cast<uint8_t>(((p >> 5) & 63u) * 255u / 63u),
        static_cast<uint8_t>((p & 31u) * 255u / 31u)};
    if (fwrite(rgb, 1, sizeof(rgb), file) != sizeof(rgb)) {
      fclose(file);
      return false;
    }
  }
  return fclose(file) == 0;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc > 2) {
    fprintf(stderr, "usage: material_prismatic_check [preview.ppm]\n");
    return 2;
  }

  const size_t count = static_cast<size_t>(vl::kPrismaticFxWidth) *
                       static_cast<size_t>(vl::kPrismaticFxHeight);
  std::vector<uint16_t> full(count, 0);
  std::vector<uint16_t> replay(count, 0);
  std::vector<uint16_t> later(count, 0);
  vl::renderPrismaticTexture(full.data(), 0, 0, vl::kPrismaticFxWidth,
                             vl::kPrismaticFxHeight, 17u);
  const uint32_t hash17 = fnvRgb565(full);
  printf("PRISMATIC tick=17 fnv1a=%08x pixels=%lu\n", hash17,
         static_cast<unsigned long>(count));

  constexpr uint32_t kExpectedTick17Hash = 0x3b9b58a3u;
  bool okay = require(hash17 == kExpectedTick17Hash,
                      "frozen-tick17-hash");

  vl::renderPrismaticTexture(replay.data(), 0, 0, vl::kPrismaticFxWidth,
                             vl::kPrismaticFxHeight, 17u);
  okay &= require(samePixels(full, replay), "repeatable-same-tick");
  vl::renderPrismaticTexture(later.data(), 0, 0, vl::kPrismaticFxWidth,
                             vl::kPrismaticFxHeight, 18u);
  const unsigned changed = changedPixels(full, later);
  printf("PRISMATIC_MOTION changed=%u/%lu\n", changed,
         static_cast<unsigned long>(count));
  okay &= require(changed > 1000u, "tick-animates-field");

  memset(replay.data(), 0xa5, replay.size() * sizeof(uint16_t));
  for (int y = 0; y < vl::kPrismaticFxHeight; y += 13) {
    const int rows = y + 13 <= vl::kPrismaticFxHeight ?
        13 : vl::kPrismaticFxHeight - y;
    vl::renderPrismaticTexture(replay.data() + y * vl::kPrismaticFxWidth,
                               0, y, vl::kPrismaticFxWidth, rows, 17u);
  }
  okay &= require(samePixels(full, replay), "13-row-strip-equivalence");

  const int cropX = 67, cropY = 39, cropW = 143, cropH = 97;
  std::vector<uint16_t> crop(static_cast<size_t>(cropW) * cropH, 0xbeefu);
  vl::renderPrismaticTexture(crop.data(), cropX, cropY, cropW, cropH, 17u);
  bool cropMatches = true;
  for (int y = 0; y < cropH && cropMatches; ++y) {
    for (int x = 0; x < cropW; ++x) {
      if (crop[static_cast<size_t>(y) * cropW + x] !=
          full[static_cast<size_t>(cropY + y) * vl::kPrismaticFxWidth +
               cropX + x]) {
        cropMatches = false;
        break;
      }
    }
  }
  okay &= require(cropMatches, "crop-equivalence");

  std::vector<uint8_t> seen(65536u, 0u);
  unsigned unique = 0;
  for (size_t i = 0; i < full.size(); ++i) {
    if (!seen[full[i]]) {
      seen[full[i]] = 1u;
      ++unique;
    }
  }
  printf("PRISMATIC_COLOR unique_rgb565=%u\n", unique);
  okay &= require(unique > 256u, "rich-color-variation");

  vl::renderPrismaticTexture(later.data(), 0, 0, vl::kPrismaticFxWidth,
                             vl::kPrismaticFxHeight, 0xffffffffu);
  vl::renderPrismaticTexture(replay.data(), 0, 0, vl::kPrismaticFxWidth,
                             vl::kPrismaticFxHeight, 2047u);
  okay &= require(samePixels(later, replay), "large-tick-periodic-wrap");

  uint16_t guard[6] = {0x5a5au, 0x5a5au, 0x5a5au,
                       0x5a5au, 0x5a5au, 0x5a5au};
  vl::renderPrismaticTexture(&guard[1], 0, 0, 0, 1, 17u);
  vl::renderPrismaticTexture(&guard[1], -1, 0, 2, 2, 17u);
  vl::renderPrismaticTexture(&guard[1], 319, 239, 2, 2, 17u);
  vl::renderPrismaticTexture(&guard[1], 0, 0, 321, 2, 17u);
  vl::renderPrismaticTexture(0, 0, 0, 2, 2, 17u);
  okay &= require(guard[0] == 0x5a5au && guard[1] == 0x5a5au &&
                  guard[2] == 0x5a5au && guard[3] == 0x5a5au &&
                  guard[4] == 0x5a5au && guard[5] == 0x5a5au,
                  "invalid-arguments-preserve-guard");

  if (argc == 2 && !writePpm(argv[1], full)) {
    fprintf(stderr, "FAIL prismatic preview-write\n");
    return 1;
  }
  if (!okay) return 1;
  puts("PRISMATICCHECK PASS");
  return 0;
}
