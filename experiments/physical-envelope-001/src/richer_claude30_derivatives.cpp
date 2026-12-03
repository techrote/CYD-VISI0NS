#include "richer_claude30_derivatives.h"

#include "hq_kit.h"

namespace vl {
namespace {
using namespace hq;

// The first derivative turns the compact two-band Aurora Ribbons into three
// broad, independently deforming curtains. Heights are prepared once per
// frame and reused by every strip. The key contains the complete animation
// input; there are no parameter-dependent hidden values.
struct AuroraCache {
    uint32_t tick = UINT32_MAX;
    uint8_t crest[3][kWidth]{};
};
AuroraCache g_aurora;

void prepareAurora(uint32_t tick) {
    if (g_aurora.tick == tick) return;
    for (int x = 0; x < kWidth; ++x) {
        g_aurora.crest[0][x] = static_cast<uint8_t>(78 +
            (sinQ12(x * 3 + tick * 2) * 31 >> 12) +
            (sinQ12(x * 7 - tick * 3) * 17 >> 12));
        g_aurora.crest[1][x] = static_cast<uint8_t>(137 +
            (sinQ12(x * 2 - tick * 2 + 400) * 25 >> 12) +
            (sinQ12(x * 9 + tick) * 13 >> 12));
        g_aurora.crest[2][x] = static_cast<uint8_t>(190 +
            (sinQ12(x * 4 + tick * 3 + 170) * 18 >> 12) +
            (sinQ12(x * 5 - tick * 2) * 10 >> 12));
    }
    g_aurora.tick = tick;
}

inline int curtain(int distance, int rise, int tail) {
    if (distance < -rise || distance >= tail) return 0;
    if (distance < 0) return (rise + distance) * 255 / rise;
    return (tail - distance) * 255 / tail;
}

inline int absI(int v) { return v < 0 ? -v : v; }

void auroraThrone(uint16_t* dst, int x0, int y0, int w, int h, uint32_t tick) {
    prepareAurora(tick);
    const int dawn = (sinQ12(tick * 2 + 90) + 4096) >> 7;
    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const uint32_t* D = kDither[y & 3];
        uint16_t* out = dst + row * w;
        const int verticalWave = sinQ12(y * 2 + tick * 3);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int g0 = curtain(y - g_aurora.crest[0][x], 55, 15);
            const int g1 = curtain(y - g_aurora.crest[1][x], 47, 13);
            const int g2 = curtain(y - g_aurora.crest[2][x], 38, 11);

            // A single slow cross-wave braids the three luminous layers. The
            // palette is built as deliberate teal, cyan, and violet light so
            // the large forms stay saturated at RGB565 depth.
            const int braid = sinQ12(x * 2 + y + tick * 2 + verticalWave / 3);
            const int light = 176 + ((braid + 4096) >> 6);  // 176..303
            const int a = (g0 * light) >> 8;
            const int b = (g1 * light) >> 8;
            const int c = (g2 * light) >> 8;
            const int r = 2 + (a >> 3) + (b >> 2) + c;
            const int g = 4 + (a * 3 >> 2) + (b * 3 >> 2) + (c >> 2);
            const int blueColor = 12 + (a * 3 >> 2) + b + (c * 3 >> 2);
            const int ambient = 10 + (y < 120 ? y / 12 : (239 - y) / 12);
            out[col] = rgb(r + (dawn >> 5), g + (ambient >> 4), blueColor + (ambient >> 1), D, x);
        }
    }
}

void eclipticCrown(uint16_t* dst, int x0, int y0, int w, int h, uint32_t tick) {
    const uint32_t* nebula = kPalette[kNebula];
    const uint32_t* candy = kPalette[kCandy];
    const uint32_t* gold = kPalette[kGold];
    const uint32_t t = tick & 0x000fffffU;
    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const uint32_t* D = kDither[y & 3];
        uint16_t* out = dst + row * w;
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int r = p.r_q4 >> 4;
            const int petal = sinQ12(static_cast<uint32_t>(p.angle * 10 + t * 2));
            const int petalRadius = 58 + (petal * 34 >> 12);
            const int petalEdge = absI(r - petalRadius);
            const int petalGlow = kFalloff[clampInt(petalEdge * 18, 0, 1023)] >> 4;

            const int haloRadius = 112 + (sinQ12(static_cast<uint32_t>(p.angle * 4 - t * 3)) >> 9);
            const int haloEdge = absI(r - haloRadius);
            const int halo = kFalloff[clampInt(haloEdge * 20, 0, 1023)] >> 5;
            const int core = kFalloff[clampInt(r * 12, 0, 1023)] >> 5;

            const int facet = sinQ12(static_cast<uint32_t>(p.angle * 20 + r * 8 - t * 7));
            const int tracer = sinQ12(static_cast<uint32_t>(r * 13 - (petal >> 5) + t * 5));
            const int groundIndex = 8 + ((r * 2 + (p.angle >> 3) + (t >> 2) +
                                         ((facet + 4096) >> 7)) & 127);
            const int jewelIndex = (72 + ((facet + 4096) >> 5) + (t >> 1) +
                                    ((tracer + 4096) >> 6)) & 255;
            const int mix = clampInt(petalGlow + (halo >> 1) + (core >> 2), 0, 255);
            const uint32_t a = nebula[groundIndex];
            const uint32_t b = candy[jewelIndex];
            const int inv = 255 - mix;
            int rr = (red(a) * inv + red(b) * mix) >> 8;
            int gg = (green(a) * inv + green(b) * mix) >> 8;
            int bb = (blue(a) * inv + blue(b) * mix) >> 8;

            // Angularly segmented outer ring and a luminous central seed make
            // the composition read as a large jewel/crown, not a small rosette.
            const int goldMix = clampInt(halo * 2 + core * 3, 0, 255);
            const uint32_t c = gold[(jewelIndex + (p.angle >> 2)) & 255];
            rr = (rr * (255 - goldMix) + red(c) * goldMix) >> 8;
            gg = (gg * (255 - goldMix) + green(c) * goldMix) >> 8;
            bb = (bb * (255 - goldMix) + blue(c) * goldMix) >> 8;
            const int glint = ((tracer + 4096) >> 5) * (petalGlow >> 3) >> 8;
            rr = clampInt(rr + glint, 0, 248);
            gg = clampInt(gg + glint, 0, 252);
            bb = clampInt(bb + (glint >> 1), 0, 248);
            out[x - x0] = rgb(rr, gg, bb, D, x);
        });
    }
}

}  // namespace

const char* richerClaude30Name(unsigned local) {
    static const char* const names[kRicherClaude30DerivativeCount] = {
        "aurora-throne", "ecliptic-crown"};
    return local < kRicherClaude30DerivativeCount ? names[local] : "unknown";
}

void renderRicherClaude30(uint16_t* dst, int x0, int y0, int w, int h,
                          uint32_t tick, unsigned local) {
    if (!validTile(dst, x0, y0, w, h) || local >= kRicherClaude30DerivativeCount) return;
    tick &= 0x000fffffU;
    if (local == 0) auroraThrone(dst, x0, y0, w, h, tick);
    else eclipticCrown(dst, x0, y0, w, h, tick);
}

}  // namespace vl
