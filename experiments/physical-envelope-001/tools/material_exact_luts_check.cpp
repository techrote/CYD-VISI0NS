// Standalone translation unit: do not separately link material_thermal.cpp.
// The scalar oracle below retains the formulas from source revision
// 32c947c5e2af850839770aad5ac444c78c8ebe0a, independently of the Python LUT
// generator. Including the implementation exercises the actual new lerp.
#include "../src/material_thermal.cpp"

#include <cstdio>
#include <cstdlib>

namespace {
void check(bool okay, const char* message) {
    if (!okay) { std::fprintf(stderr, "FAIL %s\n", message); std::exit(1); }
}
int clamp(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }
uint16_t rgb(int r, int g, int b) {
    return static_cast<uint16_t>(((clamp(r) >> 3) << 11) |
                                 ((clamp(g) >> 2) << 5) | (clamp(b) >> 3));
}
int red(uint16_t c) { return ((c >> 11) & 31) * 255 / 31; }
int green(uint16_t c) { return ((c >> 5) & 63) * 255 / 63; }
int blue(uint16_t c) { return (c & 31) * 255 / 31; }
uint16_t blend(uint16_t a, uint16_t b, int amount) {
    return rgb((red(a) * (255 - amount) + red(b) * amount) / 255,
               (green(a) * (255 - amount) + green(b) * amount) / 255,
               (blue(a) * (255 - amount) + blue(b) * amount) / 255);
}
uint16_t add(uint16_t a, int r, int g, int b) {
    return rgb(red(a) + r, green(a) + g, blue(a) + b);
}
uint8_t oldLerp(uint8_t a, uint8_t b, uint8_t t) {
    const int32_t p = (static_cast<int32_t>(b) - a) * t;
    const int32_t d = p >= 0 ? (p + 128) / 256 : -((-p + 128) / 256);
    return static_cast<uint8_t>(clamp(static_cast<int32_t>(a) + d));
}
uint8_t smooth(uint8_t x) {
    if (x <= 117) return 0;
    if (x >= 174) return 255;
    const uint32_t t = static_cast<uint32_t>(x - 117) * 256 / 57;
    const uint32_t q = (t * t * (768 - 2 * t) + 32768) >> 16;
    return static_cast<uint8_t>(q > 255 ? 255 : q);
}
uint16_t oldLavaColour(uint8_t heat) {
    uint8_t r = 0, g = 0, b = 0;
    if (heat < 48U) {
        r = static_cast<uint8_t>(heat * 42U / 48U);
        g = static_cast<uint8_t>(heat * 7U / 48U);
        b = static_cast<uint8_t>(heat * 5U / 48U);
    } else if (heat < 112U) {
        const uint8_t q = static_cast<uint8_t>(heat - 48U);
        r = static_cast<uint8_t>(42U + q * 150U / 64U);
        g = static_cast<uint8_t>(7U + q * 25U / 64U);
        b = static_cast<uint8_t>(5U + q * 5U / 64U);
    } else if (heat < 184U) {
        const uint8_t q = static_cast<uint8_t>(heat - 112U);
        r = static_cast<uint8_t>(192U + q * 63U / 72U);
        g = static_cast<uint8_t>(32U + q * 83U / 72U);
        b = static_cast<uint8_t>(10U + q * 9U / 72U);
    } else {
        const uint8_t q = static_cast<uint8_t>(heat - 184U);
        r = 255U;
        g = static_cast<uint8_t>(115U + q * 130U / 71U);
        b = static_cast<uint8_t>(19U + q * 90U / 71U);
    }
    return rgb(r, g, b);
}
uint32_t oldHash(int x, int y) {
    uint32_t h = static_cast<uint32_t>(x) * 0x9e3779b1U;
    h ^= static_cast<uint32_t>(y) * 0x85ebca77U;
    h ^= h >> 16;
    h *= 0x7feb352dU;
    h ^= h >> 15;
    h *= 0x846ca68bU;
    return h ^ (h >> 16);
}
}  // namespace

int main() {
    using namespace vl::material_luts;
    unsigned iceCases = 0;
    for (unsigned plane = 0; plane < 2; ++plane) {
        for (unsigned fracture = 0; fracture < 2; ++fracture) {
            for (unsigned centre = 0; centre < 2; ++centre) {
                for (unsigned amount = 0; amount <= 102; ++amount) {
                    uint16_t color = blend(plane ? rgb(35, 105, 154) : rgb(17, 69, 121),
                                             rgb(112, 182, 210), amount);
                    if (fracture) color = add(color, 54, 92, 105);
                    if (centre) color = add(color, 26, 47, 63);
                    const unsigned index = ((plane * 2 + fracture) * 2 + centre) * 103 + amount;
                    check(kIceColour[index] == color, "ice palette preserves intermediate rounding");
                    ++iceCases;
                }
            }
        }
    }
    for (int p = 0; p < 256; ++p) {
        const int distance = p > 128 ? p - 128 : 128 - p;
        const int seam = clamp(255 - distance * 9);
        check(kLavaSeam[p] == seam, "lava seam");
        check(kLavaCrustMask[p] == smooth(p) * (255U - seam) * 220U / (255U * 255U),
              "lava crust mask");
        check(kLavaColour[p] == oldLavaColour(p), "lava palette");
        const int rough = (p - 128) / 8;
        check(kLavaCrustColour[p] == rgb(18 + rough, 7 + rough / 3, 8 + rough / 4),
              "lava crust palette");
    }
    uint32_t lerpCases = 0;
    for (unsigned a = 0; a < 256; ++a) {
        for (unsigned b = 0; b < 256; ++b) {
            for (unsigned t = 0; t < 256; ++t) {
                check(vl::lavaGridLerp(a, b, t) == oldLerp(a, b, t),
                      "lava interpolation including signed half ties");
                ++lerpCases;
            }
        }
    }
    unsigned sparkCases = 0;
    for (int y = 0; y < 240; ++y) {
        unsigned i = kMercurySparkOffsets[y];
        const unsigned end = kMercurySparkOffsets[y + 1];
        check(i <= end && end <= sizeof(kMercurySparkX) / sizeof(kMercurySparkX[0]),
              "mercury sparse row bounds");
        for (int x = 0; x < 320; ++x) {
            const uint32_t seed = oldHash(x + 57, y - 21);
            const bool expected = (seed & 1023u) == 7u;
            const bool present = i < end && kMercurySparkX[i] == x;
            check(present == expected, "mercury sparse membership");
            if (present) {
                check(kMercurySparkPhase[i] == ((seed >> 13) & 65535u),
                      "mercury sparse phase residue");
                ++i;
            }
            ++sparkCases;
        }
        check(i == end, "mercury sparse row complete");
    }
    std::printf("EXACT_LUT_ORACLE PASS ice_colours=%u lava_table_entries=1024 "
                "lerp_cases=%u mercury_positions=%u spark_entries=%zu\n",
                iceCases, lerpCases, sparkCases, sizeof(kMercurySparkX) / sizeof(kMercurySparkX[0]));
}
