#include "../src/richer_claude30_derivatives.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <string>
#include <vector>

namespace {
constexpr int W = 320, H = 240;

uint32_t hash(const std::vector<uint16_t>& pixels) {
    uint32_t value = 2166136261U;
    for (uint16_t p : pixels) {
        value = (value ^ static_cast<uint8_t>(p)) * 16777619U;
        value = (value ^ static_cast<uint8_t>(p >> 8)) * 16777619U;
    }
    return value;
}

bool tiled(unsigned local, uint32_t tick, const std::vector<uint16_t>& full) {
    std::vector<uint16_t> tile(W * 16), split(W * H);
    for (int rows : {4, 8, 16}) {
        for (int y = 0; y < H; y += rows) {
            vl::renderRicherClaude30(tile.data(), 0, y, W, rows, tick, local);
            std::copy_n(tile.data(), W * rows, split.data() + y * W);
        }
        if (split != full) return false;
    }
    std::vector<uint16_t> offset(37 * 9 + 2, 0xa55a);
    vl::renderRicherClaude30(offset.data() + 1, 19, 73, 37, 9, tick, local);
    if (offset.front() != 0xa55a || offset.back() != 0xa55a) return false;
    for (int y = 0; y < 9; ++y)
        for (int x = 0; x < 37; ++x)
            if (offset[1 + y * 37 + x] != full[(73 + y) * W + 19 + x]) return false;
    return true;
}

bool ppm(const std::string& path, const std::vector<uint16_t>& pixels) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out << "P6\n320 240\n255\n";
    for (uint16_t p : pixels) {
        const char rgb[3] = {
            static_cast<char>(((p >> 11) & 31) * 255 / 31),
            static_cast<char>(((p >> 5) & 63) * 255 / 63),
            static_cast<char>((p & 31) * 255 / 31)};
        out.write(rgb, 3);
    }
    return static_cast<bool>(out);
}
}  // namespace

int main(int argc, char** argv) {
    std::vector<uint16_t> frame(W * H), later(W * H);
    std::set<uint32_t> unique;
    const uint32_t ticks[] = {0, 1, 17, 120, 1023, 1024, 0xfffffU, 0xffffffffU};
    for (unsigned scene = 0; scene < vl::kRicherClaude30DerivativeCount; ++scene) {
        vl::renderRicherClaude30(frame.data(), 0, 0, W, H, 17, scene);
        const uint32_t first = hash(frame);
        if (!unique.insert(first).second) return 1;
        std::set<uint16_t> colors(frame.begin(), frame.end());
        if (colors.size() < 64) return 2;
        for (uint32_t tick : ticks) {
            vl::renderRicherClaude30(frame.data(), 0, 0, W, H, tick, scene);
            if (!tiled(scene, tick, frame)) {
                std::fprintf(stderr, "FAIL,tile,scene=%u,tick=%u\n", scene, tick);
                return 3;
            }
        }
        vl::renderRicherClaude30(frame.data(), 0, 0, W, H, 17, scene);
        vl::renderRicherClaude30(later.data(), 0, 0, W, H, 120, scene);
        if (frame == later || hash(frame) == hash(later)) return 4;
        if (argc > 1) {
            const std::string stem = std::string(argv[1]) + "/" + vl::richerClaude30Name(scene);
            if (!ppm(stem + "-17.ppm", frame)) return 5;
            if (!ppm(stem + "-120.ppm", later)) return 6;
        }
        std::printf("DERIVATIVE,id=%u,name=%s,hash17=%08x,hash120=%08x,colors=%zu,tile_splits=PASS\n",
                    scene, vl::richerClaude30Name(scene), hash(frame), hash(later), colors.size());
    }
    uint16_t canary = 0x1234;
    vl::renderRicherClaude30(&canary, -1, 0, 1, 1, 17, 0);
    vl::renderRicherClaude30(&canary, 319, 239, 2, 2, 17, 0);
    vl::renderRicherClaude30(&canary, 0, 0, 1, 1, 17, 2);
    if (canary != 0x1234) return 7;
    std::puts("CLAUDE30_DERIVATIVES_CHECK=PASS,scenes=2,ticks=8,splits=4|8|16+offset,invalid_tiles=PASS");
}
