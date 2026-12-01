#include "../src/material_vapour.h"

#include <stdint.h>
#include <cstdio>
#include <vector>

namespace {
const int kW = 320;
const int kH = 240;
const size_t kPixels = static_cast<size_t>(kW) * kH;

uint32_t hashPixels(const uint16_t* pixels, size_t count) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < count; ++i) {
        h = (h ^ static_cast<uint8_t>(pixels[i])) * 16777619u;
        h = (h ^ static_cast<uint8_t>(pixels[i] >> 8)) * 16777619u;
    }
    return h;
}

void renderFull(std::vector<uint16_t>& pixels, uint32_t tick, unsigned effect) {
    vl::prepareVapourFx(tick, effect);
    vl::renderVapourFx(pixels.data(), 0, 0, kW, kH, tick, effect);
}

bool equal(const std::vector<uint16_t>& a, const std::vector<uint16_t>& b) {
    return a.size() == b.size() && hashPixels(a.data(), a.size()) == hashPixels(b.data(), b.size()) && a == b;
}

bool tiledEquals(const std::vector<uint16_t>& full, uint32_t tick, unsigned effect) {
    std::vector<uint16_t> tiled(kPixels, 0xdead);
    const int heights[] = {1, 7, 19, 2, 31, 11, 53, 4, 28, 17, 67};
    int y = 0;
    size_t i = 0;
    while (y < kH) {
        int rows = heights[i++ % (sizeof(heights) / sizeof(heights[0]))];
        if (rows > kH - y) rows = kH - y;
        vl::renderVapourFx(tiled.data() + static_cast<size_t>(y) * kW,
                          0, y, kW, rows, tick, effect);
        y += rows;
    }
    return equal(full, tiled);
}

bool cropEquals(const std::vector<uint16_t>& full, uint32_t tick, unsigned effect,
                int x, int y, int width, int rows) {
    std::vector<uint16_t> crop(static_cast<size_t>(width) * rows, 0xbeef);
    vl::renderVapourFx(crop.data(), x, y, width, rows, tick, effect);
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < width; ++col) {
            if (crop[static_cast<size_t>(row) * width + col] !=
                full[static_cast<size_t>(y + row) * kW + x + col]) return false;
        }
    }
    return true;
}

bool validCropGuards(uint32_t tick, unsigned effect) {
    const uint16_t sentinel = 0x9a73;
    std::vector<uint16_t> guarded(29u * 17u + 2u, sentinel);
    vl::renderVapourFx(guarded.data() + 1, 73, 91, 29, 17, tick, effect);
    if (guarded.front() != sentinel || guarded.back() != sentinel) return false;
    std::vector<uint16_t> full(kPixels);
    renderFull(full, tick, effect);
    for (int y = 0; y < 17; ++y) {
        for (int x = 0; x < 29; ++x) {
            if (guarded[1 + y * 29 + x] != full[(91 + y) * kW + 73 + x]) return false;
        }
    }
    return true;
}

bool invalidCallsPreserve() {
    const uint16_t sentinel = 0xa55a;
    uint16_t pixel = sentinel;
    vl::renderVapourFx(&pixel, 0, 0, 1, 1, 9, 0);
    if (pixel == sentinel) return false;
    pixel = sentinel;
    vl::renderVapourFx(&pixel, 0, 0, 1, 1, 9, 9);
    if (pixel != sentinel) return false;
    vl::renderVapourFx(&pixel, -1, 0, 1, 1, 9, 0);
    if (pixel != sentinel) return false;
    vl::renderVapourFx(&pixel, 320, 0, 1, 1, 9, 0);
    if (pixel != sentinel) return false;
    vl::renderVapourFx(&pixel, 0, 0, 0, 1, 9, 0);
    vl::renderVapourFx(&pixel, 0, 0, 1, 0, 9, 0);
    vl::renderVapourFx(nullptr, 0, 0, 1, 1, 9, 0);
    return pixel == sentinel && vl::vapourFxName(8)[0] == 'i';
}
} // namespace

int main() {
    if (vl::vapourFxStateBytes() > 40000u) {
        std::fprintf(stderr, "FAIL scratch budget: %lu\n", static_cast<unsigned long>(vl::vapourFxStateBytes()));
        return 1;
    }
    std::vector<uint16_t> a(kPixels), b(kPixels);
    const uint32_t samples[] = {0u, 17u, 255u, 0xffffffffu};
    const uint32_t expected[2][4] = {
        {0x838ddfbeu, 0xffda810bu, 0x6260145au, 0xab91864bu},
        {0x732d1b4au, 0x42308b82u, 0x9c2ffc0bu, 0x5fa9aa5bu}
    };
    bool oracleOk = true;
    for (unsigned effect = 0; effect < 2; ++effect) {
        for (size_t s = 0; s < sizeof(samples) / sizeof(samples[0]); ++s) {
            const uint32_t tick = samples[s];
            renderFull(a, tick, effect);
            const uint32_t h0 = hashPixels(a.data(), a.size());
            if (h0 != expected[effect][s]) {
                std::fprintf(stderr, "FAIL oracle effect=%u tick=%lu expected=%08x actual=%08x\n",
                             effect, static_cast<unsigned long>(tick), expected[effect][s], h0);
                oracleOk = false;
            }
            renderFull(b, tick, effect);
            if (!equal(a, b)) {
                std::fprintf(stderr, "FAIL replay effect=%u tick=%lu\n", effect, static_cast<unsigned long>(tick));
                return 1;
            }
            if (!tiledEquals(a, tick, effect) || !cropEquals(a, tick, effect, 0, 0, 1, 1) ||
                !cropEquals(a, tick, effect, 319, 239, 1, 1) ||
                !cropEquals(a, tick, effect, 37, 51, 207, 123) || !validCropGuards(tick, effect)) {
                std::fprintf(stderr, "FAIL crop/tile effect=%u tick=%lu\n", effect, static_cast<unsigned long>(tick));
                return 1;
            }
            std::printf("VAPOUR_HASH effect=%u tick=%lu hash=%08x\n", effect,
                        static_cast<unsigned long>(tick), h0);
        }
        renderFull(a, 0u, effect);
        renderFull(b, 60u, effect);
        if (equal(a, b)) {
            std::fprintf(stderr, "FAIL animation effect=%u\n", effect);
            return 1;
        }
    }
    if (!oracleOk) return 1;
    if (!invalidCallsPreserve()) {
        std::fprintf(stderr, "FAIL invalid-call guards\n");
        return 1;
    }
    std::printf("VAPOUR_STATE_BYTES %lu\n", static_cast<unsigned long>(vl::vapourFxStateBytes()));
    std::puts("VAPOUR_CHECK PASS");
    return 0;
}
