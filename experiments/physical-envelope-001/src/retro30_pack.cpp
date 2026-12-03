#include "retro30_pack.h"

#include <array>

#if defined(ARDUINO_ARCH_ESP32)
#include <esp_attr.h>
#define RETRO30_DRAM_ATTR DRAM_ATTR
#else
#define RETRO30_DRAM_ATTR
#endif

namespace vl {
namespace {

struct RGB8 { uint8_t r, g, b; };
using Palette = std::array<uint16_t, 16>;
using PaletteBank = std::array<Palette, 8>;

constexpr RGB8 kStops[8][3] = {
    {{2, 5, 20}, {18, 92, 230}, {186, 244, 255}},
    {{9, 1, 24}, {128, 22, 224}, {255, 128, 212}},
    {{1, 9, 9}, {0, 156, 111}, {176, 255, 90}},
    {{12, 1, 0}, {236, 52, 0}, {255, 226, 88}},
    {{8, 4, 1}, {142, 57, 8}, {255, 205, 94}},
    {{1, 8, 20}, {24, 180, 226}, {232, 249, 255}},
    {{8, 1, 12}, {212, 18, 168}, {82, 232, 255}},
    {{1, 8, 10}, {14, 118, 156}, {204, 254, 230}}
};

constexpr uint8_t mix8(uint8_t a, uint8_t b, unsigned t) {
    return static_cast<uint8_t>((static_cast<unsigned>(a) * (32U - t) +
                                 static_cast<unsigned>(b) * t + 16U) >> 5);
}

constexpr uint16_t pack565(RGB8 c) {
    return static_cast<uint16_t>(((static_cast<uint16_t>(c.r) >> 3) << 11) |
                                 ((static_cast<uint16_t>(c.g) >> 2) << 5) |
                                 (static_cast<uint16_t>(c.b) >> 3));
}

constexpr PaletteBank makePalettes() {
    PaletteBank bank{};
    for (unsigned p = 0; p < bank.size(); ++p) {
        for (unsigned i = 0; i < 16; ++i) {
            const unsigned segment = i < 8 ? 0U : 1U;
            const unsigned local = i < 8 ? i : i - 8U;
            const unsigned amount = local * 32U / 7U;
            const RGB8 a = kStops[p][segment];
            const RGB8 b = kStops[p][segment + 1U];
            bank[p][i] = pack565({mix8(a.r, b.r, amount),
                                  mix8(a.g, b.g, amount),
                                  mix8(a.b, b.b, amount)});
        }
    }
    return bank;
}

constexpr PaletteBank kPalettes = makePalettes();

// A tiny 32-byte DRAM table makes phase-folded palette waves cheap enough for
// the display-bound scenes. Indexing the upper five phase bits yields the
// exact output of the previous mask/xor/shift implementation.
RETRO30_DRAM_ATTR const uint8_t kTri4Lut[32] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0
};

inline uint8_t tri4(uint32_t phase) {
    return kTri4Lut[(phase >> 3U) & 31U];
}

inline uint16_t color(unsigned palette, uint32_t index) {
    return kPalettes[palette & 7U][index & 15U];
}

// Branchless absolute distance; scene kernels use Manhattan/elliptic contours
// rather than a square root, keeping radial fields inexpensive on LX6.
inline uint32_t absDistance(int a, int b) {
    const int32_t d = static_cast<int32_t>(a - b);
    const uint32_t bits = static_cast<uint32_t>(d);
    const uint32_t sign = 0U - (bits >> 31);
    return (bits ^ sign) - sign;
}

template <unsigned Scene>
void renderScene(uint16_t* dst, int x, int y, int w, int h, uint32_t tick) {
    for (int row = 0; row < h; ++row) {
        const int gy = y + row;
        uint16_t* out = dst + row * w;
        const uint32_t time = tick;
        if constexpr (Scene == 0) { // Violet Meridians: crossing smooth bands.
            uint32_t a = static_cast<uint32_t>(x + gy * 2) + time * 3U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy) - time * 2U;
            for (int col = 0; col < w; ++col, ++a, b += 3U)
                out[col] = color(1, tri4(a) + tri4(b));
        } else if constexpr (Scene == 1) { // Aurora Sweep: broad horizontal curtains.
            const uint32_t rowPhase = static_cast<uint32_t>(gy * 5) - time * 2U;
            uint32_t a = static_cast<uint32_t>(x + (gy >> 1)) + time;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy) + time * 3U;
            const uint8_t veil = tri4(rowPhase);
            for (int col = 0; col < w; ++col, ++a, b += 2U)
                out[col] = color(2, (tri4(a) + tri4(b) + veil) >> 1);
        } else if constexpr (Scene == 2) { // Lemniscate: diamond rings with a skewed core.
            uint32_t a = static_cast<uint32_t>(x * 2 + gy * 3) + time * 2U;
            for (int col = 0; col < w; ++col, a += 2U) {
                const uint32_t rx = absDistance(x + col, 160);
                const uint32_t ry = absDistance(gy, 120);
                const uint32_t radius = rx + (ry >> 1);
                out[col] = color(5, tri4(radius * 3U + time * 2U) + tri4(a));
            }
        } else if constexpr (Scene == 3) { // Vector Gate: nested diamond tunnel with radial spokes.
            uint32_t a = static_cast<uint32_t>(x + gy * 5) + time * 3U;
            for (int col = 0; col < w; ++col, ++a) {
                const uint32_t rx = absDistance(x + col, 160);
                const uint32_t ry = absDistance(gy, 120);
                const uint32_t ring = rx + ry;
                const uint32_t spoke = static_cast<uint32_t>((x + col) ^ (gy << 1));
                out[col] = color(0, tri4(ring * 2U - time * 4U) + tri4(spoke + a));
            }
        } else if constexpr (Scene == 4) { // Copper Rasters: color cycling under fine scan ribbons.
            const uint8_t rowTone = tri4(static_cast<uint32_t>(gy * 7) + time * 2U);
            uint32_t a = static_cast<uint32_t>(x + (gy >> 1)) - time * 3U;
            uint32_t b = static_cast<uint32_t>(x * 2 + gy) + time;
            for (int col = 0; col < w; ++col, ++a, b += 2U) {
                const uint32_t notch = ((static_cast<uint32_t>(x + col) + time) >> 4) & 3U;
                out[col] = color(4, (rowTone + tri4(a) + tri4(b) + notch) >> 1);
            }
        } else if constexpr (Scene == 5) { // Chevron Loom: interlocking diagonal triangles.
            uint32_t a = static_cast<uint32_t>(x + gy * 2) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x - gy * 2) - time * 3U;
            for (int col = 0; col < w; ++col, ++a, ++b)
                out[col] = color(6, tri4(a) + (tri4(b) >> 1));
        } else if constexpr (Scene == 6) { // Moire Shards: fine binary carrier over slow color envelopes.
            const uint32_t envelope = static_cast<uint32_t>(gy * 3) + time;
            uint32_t a = static_cast<uint32_t>(x * 3 + gy * 5) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy * 5) - time;
            for (int col = 0; col < w; ++col, a += 3U, b += 3U) {
                const uint32_t carrier = ((a ^ (b >> 1)) >> 2) & 3U;
                out[col] = color(6, tri4(a) + tri4(b) + ((tri4(envelope) + carrier) >> 1));
            }
        } else if constexpr (Scene == 7) { // Binary Silk: woven XOR masks, no field buffers.
            const uint32_t rowMask = static_cast<uint32_t>((gy + (time >> 2)) >> 3);
            uint32_t xq = static_cast<uint32_t>(x + (time >> 1));
            uint32_t phase = static_cast<uint32_t>(x + gy * 2) + time;
            for (int col = 0; col < w; ++col, ++xq, ++phase) {
                const uint32_t bits = ((xq >> 3) ^ rowMask ^ (xq >> 6)) & 15U;
                out[col] = color(3, bits + tri4(phase));
            }
        } else if constexpr (Scene == 8) { // Pearl Current: layered bands crossing a bright core.
            const uint32_t rowA = static_cast<uint32_t>(gy * 4) + time * 3U;
            uint32_t a = static_cast<uint32_t>(x + (gy >> 2)) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy) - time;
            const uint8_t base = tri4(rowA);
            for (int col = 0; col < w; ++col, ++a, b += 2U)
                out[col] = color(5, (base + tri4(a) + tri4(b)) >> 1);
        } else if constexpr (Scene == 9) { // Sunset Comet: radial wake and lateral color ripples.
            uint32_t a = static_cast<uint32_t>(x * 2 - gy * 3) + time * 3U;
            for (int col = 0; col < w; ++col, a += 2U) {
                const uint32_t rx = absDistance(x + col, 212);
                const uint32_t ry = absDistance(gy, 96);
                const uint32_t wake = rx + (ry >> 1) + static_cast<uint32_t>(gy + 80);
                out[col] = color(3, tri4(wake * 2U - time * 3U) + tri4(a));
            }
        } else if constexpr (Scene == 10) { // Raster Cathedral: tall mirrored beams and color steps.
            const uint32_t rowPhase = static_cast<uint32_t>(gy * 3) + time * 2U;
            uint32_t a = static_cast<uint32_t>(x + gy) + time * 3U;
            // The raster carrier advances by two per pixel from the x=0 row
            // origin. Re-seed at arbitrary tile x from that same recurrence.
            uint32_t b = static_cast<uint32_t>(gy * 4 + x * 2) - time;
            const uint32_t rail = (static_cast<uint32_t>(gy + (time >> 1)) >> 3) & 3U;
            for (int col = 0; col < w; ++col, ++a, b += 2U)
                out[col] = color(0, (tri4(a) + tri4(b) + tri4(rowPhase) + rail) >> 1);
        } else if constexpr (Scene == 11) { // Tidal Mosaic: compact 4-bit checker field with a moving seam.
            const uint32_t rowBlock = static_cast<uint32_t>((gy + (time >> 1)) >> 2);
            // xBlock advances once per pixel after the x=0 time origin.
            uint32_t xBlock = static_cast<uint32_t>(time >> 2) +
                              static_cast<uint32_t>(x);
            uint32_t wave = static_cast<uint32_t>(x + gy * 2) - time * 2U;
            for (int col = 0; col < w; ++col, ++xBlock, ++wave) {
                const uint32_t checker = (xBlock ^ rowBlock) & 3U;
                out[col] = color(7, tri4(wave) + (checker << 2));
            }
        } else if constexpr (Scene == 12) { // Emerald Shear: staggered flowing mineral ribbons.
            const uint32_t rowDrift = static_cast<uint32_t>(gy * 6) - time * 3U;
            uint32_t a = static_cast<uint32_t>(x * 2 + gy * 3) + time;
            uint32_t b = static_cast<uint32_t>(x + gy * 7) - time * 2U;
            for (int col = 0; col < w; ++col, a += 2U, ++b)
                out[col] = color(2, (tri4(a) + tri4(b) + tri4(rowDrift)) >> 1);
        } else if constexpr (Scene == 13) { // Binary Halo: ring field modulated by ordered bitplanes.
            uint32_t a = static_cast<uint32_t>(x + gy * 4) + time * 2U;
            for (int col = 0; col < w; ++col, ++a) {
                const uint32_t rx = absDistance(x + col, 160);
                const uint32_t ry = absDistance(gy, 120);
                const uint32_t ring = rx + ry;
                const uint32_t plane = (static_cast<uint32_t>(x + col + (time >> 1)) >> 3) ^
                                       (static_cast<uint32_t>(gy + (time >> 2)) >> 3);
                out[col] = color(1, tri4(ring * 3U + time) + (plane & 7U) + tri4(a));
            }
        } else if constexpr (Scene == 14) { // Prism Ribbons: three phase-shifted low-color planes.
            uint32_t a = static_cast<uint32_t>(x + gy * 3) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy) - time;
            uint32_t c = static_cast<uint32_t>(x * 2 + gy * 5) + time * 3U;
            for (int col = 0; col < w; ++col, ++a, b += 3U, c += 2U)
                out[col] = color(6, (tri4(a) + tri4(b) + tri4(c)) >> 1);
        } else { // Scene 15, Blue Shift: low-cost 3-wave plasma with a moving XOR carrier.
            const uint32_t rowPhase = static_cast<uint32_t>(gy * 5) + time * 4U;
            uint32_t a = static_cast<uint32_t>(x + gy) + time * 3U;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy * 3) - time * 2U;
            uint32_t c = static_cast<uint32_t>(x * 3 + gy * 2) + time;
            for (int col = 0; col < w; ++col, ++a, b += 2U, c += 3U)
                out[col] = color(0, (tri4(a) + tri4(b) + tri4(c) + tri4(rowPhase)) >> 2);
        }
    }
}

using Renderer = void (*)(uint16_t*, int, int, int, int, uint32_t);
constexpr Renderer kRenderers[16] = {
    &renderScene<0>, &renderScene<1>, &renderScene<2>, &renderScene<3>,
    &renderScene<4>, &renderScene<5>, &renderScene<6>, &renderScene<7>,
    &renderScene<8>, &renderScene<9>, &renderScene<10>, &renderScene<11>,
    &renderScene<12>, &renderScene<13>, &renderScene<14>, &renderScene<15>
};

constexpr const char* kNames[16] = {
    "violet-meridians", "aurora-sweep", "lemniscate", "vector-gate",
    "copper-rasters", "chevron-loom", "moire-shards", "binary-silk",
    "pearl-current", "sunset-comet", "raster-cathedral", "tidal-mosaic",
    "emerald-shear", "binary-halo", "prism-ribbons", "blue-shift"
};

}  // namespace

void renderRetro30Pack(uint16_t* dst, int x, int y, int w, int h,
                       uint32_t tick, unsigned local_scene) {
    if (!dst || w <= 0 || h <= 0 || local_scene >= 16U || x < 0 || y < 0 ||
        x > 320 - w || y > 240 - h) return;
    kRenderers[local_scene](dst, x, y, w, h, tick);
}

const char* retro30PackName(unsigned local_scene) {
    return local_scene < 16U ? kNames[local_scene] : "unknown";
}

}  // namespace vl

#undef RETRO30_DRAM_ATTR
