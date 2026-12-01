#include "../src/material_block2.h"
#include "../src/material_dispatch.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
const unsigned kEffects[] = {vl::kMaterialIce, vl::kMaterialMercury, vl::kMaterialLava};
const uint16_t kGuard = 0x5aa5;

uint32_t fnv565(const std::vector<uint16_t>& frame) {
    uint32_t h = 2166136261u;
    for (uint16_t pixel : frame) {
        h = (h ^ static_cast<uint8_t>(pixel)) * 16777619u;
        h = (h ^ static_cast<uint8_t>(pixel >> 8)) * 16777619u;
    }
    return h;
}

void checkCrop(const std::vector<uint16_t>& oracle, unsigned effect,
               uint32_t tick, int x, int y, int width, int rows) {
    std::vector<uint16_t> crop(static_cast<size_t>(width * rows) + 2, kGuard);
    assert(vl::renderMaterialBlock2(crop.data() + 1, x, y, width, rows, tick, effect));
    assert(crop.front() == kGuard && crop.back() == kGuard);
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < width; ++col) {
            assert(crop[1 + row * width + col] == oracle[(y + row) * 320 + x + col]);
        }
    }
}

bool writeFrame(const char* directory, unsigned effect, uint32_t tick,
                const std::vector<uint16_t>& frame) {
    char path[1024];
    const int n = std::snprintf(path, sizeof(path), "%s/%s-block2-t%03u.rgb565le",
                                directory, vl::materialFxName(effect), tick);
    if (n < 0 || static_cast<size_t>(n) >= sizeof(path)) return false;
    FILE* file = std::fopen(path, "wb");
    if (!file) return false;
    bool okay = true;
    for (uint16_t pixel : frame) {
        const uint8_t b[] = {static_cast<uint8_t>(pixel), static_cast<uint8_t>(pixel >> 8)};
        if (std::fwrite(b, 1, 2, file) != 2) { okay = false; break; }
    }
    return std::fclose(file) == 0 && okay;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 2) { std::fprintf(stderr, "usage: material_block2_check [existing-frame-directory]\n"); return 2; }
    std::vector<uint16_t> full(320 * 240), oracle(full.size()), result(full.size());
    unsigned frames = 0;
    for (unsigned effect : kEffects) {
        for (unsigned sample = 0; sample < 24; ++sample) {
            const uint32_t tick = 17u + sample * 12u;
            vl::prepareMaterialFx(tick, effect);
            // Independent oracle: render the entire unchanged full-quality frame,
            // then resample by indexing that completed reference buffer.
            vl::renderMaterialFx(full.data(), 0, 0, 320, 240, tick, effect);
            for (int y = 0; y < 240; ++y) {
                for (int x = 0; x < 320; ++x) {
                    oracle[y * 320 + x] = full[(y / 2 * 2) * 320 + (x / 2 * 2)];
                }
            }
            assert(vl::renderMaterialBlock2(result.data(), 0, 0, 320, 240, tick, effect));
            assert(result == oracle);
            assert(result != full);  // The quality tradeoff must remain visible in its identity.
            for (int tileRows : {4, 8, 16}) {
                std::fill(result.begin(), result.end(), kGuard);
                for (int y = 0; y < 240; y += tileRows) {
                    assert(vl::renderMaterialBlock2(result.data() + y * 320,
                                                    0, y, 320, tileRows, tick, effect));
                }
                assert(result == oracle);
            }
            checkCrop(oracle, effect, tick, 1, 1, 319, 239);
            checkCrop(oracle, effect, tick, 13, 47, 71, 19);
            checkCrop(oracle, effect, tick, 318, 238, 2, 2);
            checkCrop(oracle, effect, tick, 319, 239, 1, 1);
            checkCrop(oracle, effect, tick, 0, 0, 1, 1);
            if (argc == 2 && !writeFrame(argv[1], effect, tick, oracle)) return 2;
            std::printf("BLOCK2_ORACLE,%s,tick=%u,full_fnv32=%08x,block2_fnv32=%08x\n",
                        vl::materialFxName(effect), tick, fnv565(full), fnv565(oracle));
            ++frames;
        }
    }

    uint16_t guard[4] = {kGuard, kGuard, kGuard, kGuard};
    assert(!vl::renderMaterialBlock2(nullptr, 0, 0, 1, 1, 17, vl::kMaterialIce));
    const int invalid[][4] = {{-1,0,1,1},{0,-1,1,1},{320,0,1,1},{0,240,1,1},
                              {0,0,0,1},{0,0,1,0},{0,0,321,1},{0,0,1,241}};
    for (const auto& r : invalid) {
        assert(!vl::renderMaterialBlock2(guard + 1, r[0], r[1], r[2], r[3], 17, vl::kMaterialIce));
    }
    for (unsigned effect = 0; effect <= vl::kMaterialFxCount; ++effect) {
        const bool expected = effect == vl::kMaterialIce || effect == vl::kMaterialMercury || effect == vl::kMaterialLava;
        assert(vl::materialBlock2Supported(effect) == expected);
        if (!expected) assert(!vl::renderMaterialBlock2(guard + 1, 0, 0, 1, 1, 17, effect));
    }
    for (uint16_t value : guard) assert(value == kGuard);
    std::printf("BLOCK2_ORACLE_PASS,frames=%u,tiles=4:8:16,odd_crops=pass,invalid_inputs=pass\n", frames);
    return 0;
}
