#include "../src/richer_claude16_derivatives.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>
#include <vector>

namespace {
constexpr int kW = 320, kH = 240;

uint32_t hashPixels(const std::vector<uint16_t>& pixels) {
    uint32_t h = 2166136261U;
    for (const uint16_t p : pixels) {
        h = (h ^ static_cast<uint8_t>(p)) * 16777619U;
        h = (h ^ static_cast<uint8_t>(p >> 8)) * 16777619U;
    }
    return h;
}

void savePpm(const std::string& path, const std::vector<uint16_t>& pixels) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n320 240\n255\n";
    for (uint16_t p : pixels) {
        const char rgb[3] = {
            static_cast<char>(((p >> 11) & 31) * 255 / 31),
            static_cast<char>(((p >> 5) & 63) * 255 / 63),
            static_cast<char>((p & 31) * 255 / 31)};
        out.write(rgb, 3);
    }
}

bool tiled(unsigned scene, uint32_t tick, const std::vector<uint16_t>& full) {
    std::vector<uint16_t> tile(kW * 16), split(kW * kH);
    for (int rows : {4, 8, 16}) {
        for (int y = 0; y < kH; y += rows) {
            vl::renderRicherClaude16(tile.data(), 0, y, kW, rows, tick, scene);
            std::copy_n(tile.data(), kW * rows, split.data() + y * kW);
        }
        if (split != full) return false;
    }
    std::vector<uint16_t> offset(37 * 9 + 2, 0xA55A);
    vl::renderRicherClaude16(offset.data() + 1, 19, 73, 37, 9, tick, scene);
    if (offset.front() != 0xA55A || offset.back() != 0xA55A) return false;
    for (int y = 0; y < 9; ++y)
        for (int x = 0; x < 37; ++x)
            if (offset[1 + y * 37 + x] != full[(73 + y) * kW + 19 + x]) return false;
    return true;
}
}  // namespace

int main(int argc, char** argv) {
    const std::string output = argc > 1 ? argv[1] : ".";
    for (unsigned scene = 0; scene < vl::kRicherClaude16Count; ++scene) {
        std::vector<uint16_t> frame(kW * kH), repeat(kW * kH), later(kW * kH);
        vl::renderRicherClaude16(frame.data(), 0, 0, kW, kH, 17, scene);
        vl::renderRicherClaude16(repeat.data(), 0, 0, kW, kH, 17, scene);
        vl::renderRicherClaude16(later.data(), 0, 0, kW, kH, 118, scene);
        if (frame != repeat || hashPixels(frame) == hashPixels(later)) {
            std::printf("FAIL deterministic/motion scene=%u\n", scene);
            return 1;
        }
        for (uint32_t tick : {0U, 17U, 512U, 1023U, 0xFFFFFU})
            if (!tiled(scene, tick, [&]() -> const std::vector<uint16_t>& {
                    if (tick == 17U) return frame;
                    vl::renderRicherClaude16(repeat.data(), 0, 0, kW, kH, tick, scene);
                    return repeat;
                }())) {
                std::printf("FAIL tiling scene=%u tick=%u\n", scene, tick);
                return 1;
            }
        std::set<uint16_t> colors(frame.begin(), frame.end());
        if (colors.size() < 64) {
            std::printf("FAIL palette scene=%u colors=%zu\n", scene, colors.size());
            return 1;
        }
        vl::renderRicherClaude16(repeat.data(), 0, 0, kW, kH, 0x100000U + 17U, scene);
        if (repeat != frame) {
            std::printf("FAIL tick-wrap scene=%u\n", scene);
            return 1;
        }
        savePpm(output + "/claude16-" + std::to_string(scene) + "-tick17.ppm", frame);
        savePpm(output + "/claude16-" + std::to_string(scene) + "-tick118.ppm", later);
        std::printf("DERIVATIVE,id=%u,name=%s,hash=%08x,later=%08x,colors=%zu,tiles=PASS,wrap=PASS\n",
                    scene, vl::richerClaude16Name(scene), hashPixels(frame), hashPixels(later), colors.size());
    }
    std::puts("RICHER_CLAUDE16_CHECK=PASS,scenes=2,tiles=4/8/16+offset,tick_wrap=PASS,motion=PASS");
    return 0;
}
