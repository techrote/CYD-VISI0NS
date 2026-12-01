#include "../src/material_nature.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vector>

namespace {

const char* const kNames[vl::kNatureFxCount] = {
    "foam", "powder", "ice", "wet-stone", "rust", "plant", "fungus", "mite"};
const uint32_t kTicks[vl::kNatureFxCount] = {17, 43, 61, 83, 127, 211, 257, 293};
const uint32_t kExpected[vl::kNatureFxCount] = {
    0x7eb39b29u, 0x0398887cu, 0xd65eb5aau, 0xdb585f62u,
    0x34d2c15bu, 0xa235c18fu, 0xd71f2752u, 0x75f7b754u};

uint32_t hashFrame(const std::vector<uint16_t>& pixels) {
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < pixels.size(); ++i) {
        hash = (hash ^ static_cast<uint8_t>(pixels[i])) * 16777619u;
        hash = (hash ^ static_cast<uint8_t>(pixels[i] >> 8)) * 16777619u;
    }
    return hash;
}

bool equal(const std::vector<uint16_t>& a, const std::vector<uint16_t>& b) {
    return a.size() == b.size() &&
           memcmp(a.data(), b.data(), a.size() * sizeof(uint16_t)) == 0;
}

bool check(bool value, const char* what) {
    if (value) return true;
    fprintf(stderr, "FAIL %s\n", what);
    return false;
}

bool writePpm(const char* prefix, const char* name,
              const std::vector<uint16_t>& pixels) {
    char path[1024];
    const int n = snprintf(path, sizeof(path), "%s-%s.ppm", prefix, name);
    if (n < 0 || static_cast<size_t>(n) >= sizeof(path)) return false;
    FILE* file = fopen(path, "wb");
    if (!file) { perror(path); return false; }
    fprintf(file, "P6\n320 240\n255\n");
    bool okay = true;
    for (size_t i = 0; i < pixels.size() && okay; ++i) {
        const uint16_t p = pixels[i];
        const uint8_t rgb[3] = {
            static_cast<uint8_t>(((p >> 11) & 31u) * 255u / 31u),
            static_cast<uint8_t>(((p >> 5) & 63u) * 255u / 63u),
            static_cast<uint8_t>((p & 31u) * 255u / 31u)};
        okay = fwrite(rgb, 1, sizeof(rgb), file) == sizeof(rgb);
    }
    if (fclose(file) != 0) okay = false;
    return okay;
}

}  // namespace

int main(int argc, char** argv) {
    using namespace vl;
    bool okay = true;
    std::vector<uint16_t> full(kNatureFxWidth * kNatureFxHeight, 0);
    std::vector<uint16_t> replay(full.size(), 0);
    std::vector<uint16_t> tiled(full.size(), 0xa55au);

    for (unsigned effect = 0; effect < kNatureFxCount; ++effect) {
        const uint32_t tick = kTicks[effect];
        prepareNatureFx(tick, effect);
        renderNatureFx(full.data(), 0, 0, kNatureFxWidth, kNatureFxHeight,
                       tick, effect);
        const uint32_t hash = hashFrame(full);
        prepareNatureFx(tick, effect);
        renderNatureFx(replay.data(), 0, 0, kNatureFxWidth, kNatureFxHeight,
                       tick, effect);
        okay &= check(equal(full, replay), "deterministic-replay");
        okay &= check(hash == kExpected[effect], "frozen-frame-hash");
        okay &= check(strcmp(natureFxName(effect), kNames[effect]) == 0,
                      "effect-name");
        okay &= check(hash != 0u, "nonzero-frame-hash");

        const uint32_t later = tick + 31u;
        renderNatureFx(replay.data(), 0, 0, kNatureFxWidth, kNatureFxHeight,
                       later, effect);
        okay &= check(hashFrame(replay) != hash, "temporal-change");

        const uint32_t maxTick = UINT32_MAX;
        renderNatureFx(replay.data(), 0, 0, kNatureFxWidth, kNatureFxHeight,
                       maxTick, effect);
        const uint32_t maxHash = hashFrame(replay);
        renderNatureFx(full.data(), 0, 0, kNatureFxWidth, kNatureFxHeight,
                       maxTick, effect);
        okay &= check(hashFrame(full) == maxHash, "maximum-tick-replay");
        renderNatureFx(full.data(), 0, 0, kNatureFxWidth, kNatureFxHeight,
                       tick, effect);

        const int stripRows[] = {7, 12, 16};
        for (size_t s = 0; s < sizeof(stripRows) / sizeof(stripRows[0]); ++s) {
            const int rows = stripRows[s];
            for (int y = 0; y < kNatureFxHeight; y += rows) {
                const int count = (y + rows <= kNatureFxHeight)
                                      ? rows : kNatureFxHeight - y;
                renderNatureFx(tiled.data() + y * kNatureFxWidth, 0, y,
                               kNatureFxWidth, count, tick, effect);
            }
            okay &= check(equal(full, tiled), "strip-equivalence");
        }

        const int cropX = 47, cropY = 29, cropW = 137, cropH = 89;
        std::vector<uint16_t> crop(cropW * cropH, 0);
        renderNatureFx(crop.data(), cropX, cropY, cropW, cropH, tick, effect);
        bool cropEqual = true;
        for (int y = 0; y < cropH && cropEqual; ++y) {
            cropEqual = memcmp(crop.data() + y * cropW,
                               full.data() + (cropY + y) * kNatureFxWidth + cropX,
                               cropW * sizeof(uint16_t)) == 0;
        }
        okay &= check(cropEqual, "crop-equivalence");

        uint16_t guarded[10];
        for (size_t i = 0; i < 10; ++i) guarded[i] = static_cast<uint16_t>(0xa000u + i);
        renderNatureFx(guarded + 1, 1, 1, 3, 2, tick, effect);
        okay &= check(guarded[0] == 0xa000u && guarded[7] == 0xa007u &&
                          guarded[9] == 0xa009u,
                      "write-guards");
        renderNatureFx(guarded + 1, -1, 0, 3, 2, tick, effect);
        renderNatureFx(guarded + 1, 319, 0, 2, 2, tick, effect);
        renderNatureFx(guarded + 1, 0, 239, 2, 2, tick, effect);
        renderNatureFx(guarded + 1, 0, 0, 3, 2, tick, kNatureFxCount);
        renderNatureFx(0, 0, 0, 3, 2, tick, effect);
        okay &= check(guarded[0] == 0xa000u && guarded[9] == 0xa009u,
                      "invalid-input-no-write");

        if (argc == 2) okay &= check(writePpm(argv[1], kNames[effect], full),
                                     "write-preview");
        printf("NATURE_HASH,effect=%s,tick=%lu,fnv32=%08lx,state_bytes=%lu\n",
               kNames[effect], static_cast<unsigned long>(tick),
               static_cast<unsigned long>(hash),
               static_cast<unsigned long>(natureFxStateBytes()));
        printf("NATURE_WRAP,effect=%s,tick=4294967295,fnv32=%08lx\n",
               kNames[effect], static_cast<unsigned long>(maxHash));
    }

    std::vector<uint16_t> distinct(kNatureFxWidth * kNatureFxHeight, 0);
    uint32_t distinctHashes[kNatureFxCount] = {};
    for (unsigned effect = 0; effect < kNatureFxCount; ++effect) {
        renderNatureFx(distinct.data(), 0, 0, kNatureFxWidth, kNatureFxHeight,
                       kTicks[effect], effect);
        distinctHashes[effect] = hashFrame(distinct);
        for (unsigned other = 0; other < effect; ++other) {
            okay &= check(distinctHashes[effect] != distinctHashes[other],
                          "effect-distinction");
        }
    }
    okay &= check(natureFxStateBytes() <= 32768u, "state-bound");
    okay &= check(strcmp(natureFxName(kNatureFxCount), "unknown") == 0,
                  "invalid-name");
    printf("NATURE_STATE_BYTES %lu\n", static_cast<unsigned long>(natureFxStateBytes()));
    printf("NATURE_CHECK %s\n", okay ? "PASS" : "FAIL");
    return okay ? 0 : 1;
}
