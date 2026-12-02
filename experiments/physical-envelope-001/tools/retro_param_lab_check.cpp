#include "retro_param_lab.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <vector>

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;

uint32_t frameHash(const std::vector<uint16_t>& pixels) {
    uint32_t hash = 2166136261U;
    for (uint16_t pixel : pixels) {
        hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
    }
    return hash;
}

unsigned countColors(const std::vector<uint16_t>& pixels) {
    std::set<uint16_t> colors(pixels.begin(), pixels.end());
    return static_cast<unsigned>(colors.size());
}

bool same(const uint16_t* a, const uint16_t* b, size_t pixels) {
    return std::memcmp(a, b, pixels * sizeof(uint16_t)) == 0;
}

bool writePpm(const std::vector<uint16_t>& pixels, const char* path) {
    std::ofstream output(path, std::ios::binary);
    if (!output) return false;
    output << "P6\n" << kWidth << ' ' << kHeight << "\n255\n";
    for (uint16_t pixel : pixels) {
        const char rgb[3] = {
            static_cast<char>(((pixel >> 11) & 31U) * 255U / 31U),
            static_cast<char>(((pixel >> 5) & 63U) * 255U / 63U),
            static_cast<char>((pixel & 31U) * 255U / 31U),
        };
        output.write(rgb, sizeof(rgb));
    }
    return output.good();
}

bool checkTiles(const std::vector<uint16_t>& full, uint32_t tick,
                const vl::RetroParamLabParams& params) {
    for (int rows : {4, 8, 16}) {
        std::vector<uint16_t> tile(static_cast<size_t>(kWidth) * rows);
        for (int y = 0; y < kHeight; y += rows) {
            vl::renderRetroParamLab(tile.data(), 0, y, kWidth, rows, tick, params);
            if (!same(tile.data(), full.data() + static_cast<size_t>(y) * kWidth,
                      static_cast<size_t>(kWidth) * rows)) return false;
        }
    }
    std::vector<uint16_t> offset(37U * 9U);
    vl::renderRetroParamLab(offset.data(), 41, 73, 37, 9, tick, params);
    for (int y = 0; y < 9; ++y) {
        if (!same(offset.data() + static_cast<size_t>(y) * 37,
                  full.data() + static_cast<size_t>(73 + y) * kWidth + 41, 37)) return false;
    }
    return true;
}
}  // namespace

int main() {
    std::array<vl::RetroParamLabParams, 8> cases{};
    cases[0] = vl::retroParamLabDefaults();
    cases[1] = {16384, 1, 48, 128, 1, 0, 1};
    cases[2] = {32768, 2, 96, 256, 3, 1, 2};
    cases[3] = {49152, 3, 144, 384, 5, 2, 3};
    cases[4] = {12000, 4, 192, 512, 8, 3, 4};
    cases[5] = {22000, 0, 24, 64, 2, 0, 4};
    cases[6] = {42000, 8, 224, 1024, 6, 1, 1};
    cases[7] = {60000, 5, 80, 768, 4, 2, 2};

    std::set<uint32_t> outputs;
    for (size_t index = 0; index < cases.size(); ++index) {
        const auto& params = cases[index];
        std::vector<uint16_t> frame(static_cast<size_t>(kWidth) * kHeight);
        std::vector<uint16_t> replay(frame.size());
        std::vector<uint16_t> next(frame.size());
        vl::renderRetroParamLab(frame.data(), 0, 0, kWidth, kHeight, 17, params);
        vl::renderRetroParamLab(replay.data(), 0, 0, kWidth, kHeight, 17, params);
        if (frame != replay) {
            std::fprintf(stderr, "determinism failure at case %u\n", static_cast<unsigned>(index));
            return 1;
        }
        if (params.speed != 0) {
            vl::renderRetroParamLab(next.data(), 0, 0, kWidth, kHeight, 18, params);
            if (frame == next) {
                std::fprintf(stderr, "motion failure at case %u\n", static_cast<unsigned>(index));
                return 1;
            }
        }
        if (countColors(frame) < 16 || !checkTiles(frame, 17, params)) {
            std::fprintf(stderr, "color/tile failure at case %u\n", static_cast<unsigned>(index));
            return 1;
        }
        const uint32_t hash = frameHash(frame);
        if (!outputs.insert(hash).second) {
            std::fprintf(stderr, "variant collision at case %u\n", static_cast<unsigned>(index));
            return 1;
        }
        std::printf("PFX_CHECK,index=%u,tuple=%08lx,hash=%08lx,colors=%u\n",
                    static_cast<unsigned>(index),
                    static_cast<unsigned long>(vl::retroParamLabTupleHash(params)),
                    static_cast<unsigned long>(hash), countColors(frame));
        if ((index == 0 && !writePpm(frame, ".work/param-control-rig/pfx-default.ppm")) ||
            (index == 4 && !writePpm(frame, ".work/param-control-rig/pfx-rich.ppm"))) {
            std::fprintf(stderr, "preview write failed for case %u\n", static_cast<unsigned>(index));
            return 1;
        }
    }
    std::puts("PFX_CHECK_RESULT,PASS,cases=8,native=320x240,tile_rows=4|8|16,offset_tile=37x9");
    return 0;
}
