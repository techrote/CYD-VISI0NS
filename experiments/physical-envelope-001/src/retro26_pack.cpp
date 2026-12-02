#include "retro26_pack.h"

#include <array>
#include <cstddef>

namespace vl {
namespace {

struct RGB8 { uint8_t r, g, b; };
using Palette = std::array<uint16_t, 16>;
using PaletteBank = std::array<Palette, 8>;

constexpr RGB8 kStops[8][3] = {
    {{1, 4, 24}, {20, 107, 240}, {210, 250, 255}},
    {{12, 1, 31}, {158, 32, 228}, {255, 171, 221}},
    {{0, 13, 19}, {0, 170, 130}, {201, 255, 104}},
    {{22, 1, 0}, {234, 64, 8}, {255, 234, 121}},
    {{16, 7, 2}, {176, 78, 10}, {255, 216, 133}},
    {{0, 8, 30}, {21, 172, 221}, {217, 252, 255}},
    {{22, 0, 21}, {221, 28, 171}, {93, 247, 239}},
    {{3, 3, 13}, {79, 42, 183}, {255, 117, 188}}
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

constexpr uint8_t kBayer8[64] = {
     0,32, 8,40, 2,34,10,42, 48,16,56,24,50,18,58,26,
    12,44, 4,36,14,46, 6,38, 60,28,52,20,62,30,54,22,
     3,35,11,43, 1,33, 9,41, 51,19,59,27,49,17,57,25,
    15,47, 7,39,13,45, 5,37, 63,31,55,23,61,29,53,21
};

constexpr std::array<uint8_t, 256> makeNoise16() {
    std::array<uint8_t, 256> noise{};
    uint32_t state = 0x6d2b79f5U;
    for (std::size_t i = 0; i < noise.size(); ++i) {
        state ^= state << 13U;
        state ^= state >> 17U;
        state ^= state << 5U;
        noise[i] = static_cast<uint8_t>(state >> 28U);
    }
    return noise;
}

constexpr std::array<uint8_t, 256> kNoise16 = makeNoise16();

// Four-bit triangular field with 256 phase positions. Arithmetic is integer,
// lookup-free, and intentionally composed to stay below the CYD's frame budget.
inline uint8_t tri4(uint32_t phase) {
    const uint32_t p = phase & 255U;
    const uint32_t reflect = 0U - (p >> 7);
    return static_cast<uint8_t>(((p ^ reflect) >> 3) & 15U);
}

inline uint16_t color(unsigned palette, uint32_t index) {
    return kPalettes[palette & 7U][index & 15U];
}

inline uint32_t absDistance(int a, int b) {
    const int32_t d = static_cast<int32_t>(a - b);
    const uint32_t bits = static_cast<uint32_t>(d);
    const uint32_t sign = 0U - (bits >> 31);
    return (bits ^ sign) - sign;
}

template <unsigned Scene>
void renderScene(uint16_t* dst, int x, int y, int w, int h, uint32_t tick) {
    const uint32_t time = tick;
    for (int row = 0; row < h; ++row) {
        const int gy = y + row;
        uint16_t* out = dst + row * w;
        if constexpr (Scene == 0) { // Violet Pulse: two crossing triangular waves.
            uint32_t a = static_cast<uint32_t>(x + gy * 3) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy * 2) - time * 3U;
            for (int col = 0; col < w; ++col, ++a, b += 3U)
                out[col] = color(1, (tri4(a) + tri4(b)) >> 1);
        } else if constexpr (Scene == 1) { // Amber Crossfield: skewed bands with a folded seam.
            uint32_t a = static_cast<uint32_t>(x * 3 + gy * 2) + time;
            uint32_t b = static_cast<uint32_t>(x - gy * 3) - time * 2U;
            for (int col = 0; col < w; ++col, a += 3U, ++b)
                out[col] = color(4, tri4(a) + (tri4(b) >> 1));
        } else if constexpr (Scene == 2) { // Blue Loom: row veil crossed by diagonal carriers.
            const uint32_t veil = static_cast<uint32_t>(gy * 5) - time * 2U;
            uint32_t a = static_cast<uint32_t>(x + (gy >> 1)) + time;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy) + time * 3U;
            for (int col = 0; col < w; ++col, ++a, b += 2U)
                out[col] = color(5, (tri4(a) + tri4(b) + tri4(veil)) >> 1);
        } else if constexpr (Scene == 3) { // Ruby Diamond: concentric L1 rings and a fine wave.
            const uint32_t ry = absDistance(gy, 120);
            uint32_t carrier = static_cast<uint32_t>(x + gy * 3) + time * 2U;
            for (int col = 0; col < w; ++col, ++carrier) {
                const uint32_t radius = absDistance(x + col, 157) + ry;
                out[col] = color(3, tri4(radius * 3U - time * 2U) + tri4(carrier));
            }
        } else if constexpr (Scene == 4) { // Aurora Fold: broad horizontal curtains and fine grain.
            const uint32_t broad = static_cast<uint32_t>(gy * 3) + time * 2U;
            uint32_t cross = static_cast<uint32_t>(x * 3 - gy * 3) + time;
            uint32_t fine = static_cast<uint32_t>(x * 5 + gy) - time * 3U;
            for (int col = 0; col < w; ++col, cross += 3U, fine += 5U)
                out[col] = color(2, (tri4(broad + tri4(cross)) + tri4(fine)) >> 1);
        } else if constexpr (Scene == 5) { // Prism Bloom: three low-cost phase planes.
            uint32_t a = static_cast<uint32_t>(x * 2 + gy * 3) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy * 2) - time;
            uint32_t c = static_cast<uint32_t>(x + gy * 5) + time * 3U;
            for (int col = 0; col < w; ++col, a += 2U, b += 3U, ++c)
                out[col] = color(6, (tri4(a) + tri4(b) + tri4(c)) >> 1);
        } else if constexpr (Scene == 6) { // Copper Saw: stepped raster wedges and saw carrier.
            const uint32_t row = static_cast<uint32_t>(gy * 7) - time * 2U;
            uint32_t saw = static_cast<uint32_t>(x * 3 + gy) + time * 3U;
            for (int col = 0; col < w; ++col, saw += 3U) {
                const uint32_t notch = (static_cast<uint32_t>(x + col + (time >> 2)) >> 4) & 3U;
                out[col] = color(4, tri4(saw) + (tri4(row) >> 1) + notch);
            }
        } else if constexpr (Scene == 7) { // Binary Parallax: XOR bitplanes over a slow current.
            const uint32_t row = static_cast<uint32_t>((gy + (time >> 2)) >> 3);
            uint32_t wave = static_cast<uint32_t>(x * 2 + gy * 3) + time;
            for (int col = 0; col < w; ++col, wave += 2U) {
                const uint32_t gx = static_cast<uint32_t>(x + col + time) >> 3U;
                const uint32_t planes = (gx ^ row ^ (gx >> 2)) & 15U;
                out[col] = color(0, planes + tri4(wave));
            }
        } else if constexpr (Scene == 8) { // Pixel Cellular: moving hashed cells with folded inner seams.
            const uint32_t cellY = static_cast<uint32_t>(gy + (time >> 2U)) >> 3U;
            const uint32_t localY = static_cast<uint32_t>(gy + (time >> 2U)) & 7U;
            uint32_t localX = static_cast<uint32_t>(x + (time >> 1U)) & 7U;
            for (int col = 0; col < w; ++col, localX = (localX + 1U) & 7U) {
                const uint32_t cellX = static_cast<uint32_t>(x + col + (time >> 1U)) >> 3U;
                const uint32_t cell = (cellX * 13U) ^ (cellY * 29U) ^
                                      (cellX >> 1U) ^ (cellY >> 2U);
                const uint32_t inner = localX ^ ((localY << 1U) | (localY >> 2U));
                const uint32_t seam = ((localX == 0U) || (localY == 0U)) ? 8U : 0U;
                out[col] = color(2, ((cell >> 3U) + inner + seam +
                                     ((localX + localY + (time >> 4U)) >> 2U)) & 15U);
            }
        } else if constexpr (Scene == 9) { // Bayer Shimmer: ordered 8x8 threshold dither over a drifting ramp.
            const uint32_t rowTone = static_cast<uint32_t>(gy * 3) + time * 2U;
            const uint32_t bayerY = static_cast<uint32_t>(gy + (time >> 3U)) & 7U;
            uint32_t ramp = static_cast<uint32_t>(x * 3) + time;
            uint32_t bayerX = static_cast<uint32_t>(x + (time >> 2U)) & 7U;
            for (int col = 0; col < w; ++col, ramp += 3U, bayerX = (bayerX + 1U) & 7U) {
                const uint32_t threshold = kBayer8[(bayerY << 3U) | bayerX] >> 2U;
                const uint32_t tone = ((rowTone >> 4U) + (ramp >> 5U)) >> 1U;
                out[col] = color(3, tone + threshold);
            }
        } else if constexpr (Scene == 10) { // Cyan Garden: nested square-wave fields packed as 4 planes.
            uint32_t p0 = static_cast<uint32_t>(x + gy * 2) + time * 2U;
            uint32_t p1 = static_cast<uint32_t>(x * 2 - gy * 3) - time;
            uint32_t p2 = static_cast<uint32_t>(x * 5 + gy) + time * 3U;
            uint32_t p3 = static_cast<uint32_t>(x + gy * 5) - time * 2U;
            for (int col = 0; col < w; ++col, ++p0, p1 += 2U, p2 += 5U, ++p3) {
                const uint32_t planes = ((p0 >> 7) ^ ((p1 >> 7) << 1U) ^
                                         ((p2 >> 7) << 2U) ^ ((p3 >> 7) << 3U)) & 15U;
                out[col] = color(5, planes);
            }
        } else if constexpr (Scene == 11) { // Mosaic Current: coarse 4x4 tiles with a shifting seam.
            const uint32_t gyq = static_cast<uint32_t>((gy + (time >> 1)) >> 2);
            uint32_t wave = static_cast<uint32_t>(x + gy * 3) - time * 2U;
            for (int col = 0; col < w; ++col, ++wave) {
                const uint32_t gxq = static_cast<uint32_t>(x + col + time) >> 2U;
                const uint32_t tile = (gxq ^ (gyq * 3U)) & 15U;
                out[col] = color(6, tile + (tri4(wave) >> 1));
            }
        } else if constexpr (Scene == 12) { // Noise Atlas: coarse 16x16 memory cells spill into color.
            const uint32_t noiseY = static_cast<uint32_t>(gy + (time >> 2U)) & 15U;
            const uint32_t cellRow = static_cast<uint32_t>(gy + (time >> 3U)) >> 4U;
            uint32_t noiseX = static_cast<uint32_t>(x + (time >> 1U)) & 15U;
            for (int col = 0; col < w; ++col, noiseX = (noiseX + 1U) & 15U) {
                const uint32_t cellColumn =
                    static_cast<uint32_t>(x + col + (time >> 2U)) >> 4U;
                const uint32_t grain = kNoise16[(noiseY << 4U) | noiseX];
                const uint32_t address = (cellColumn ^ (cellRow << 1U) ^
                                          (cellColumn >> 2U)) & 15U;
                out[col] = color(1, (grain + address + ((noiseX ^ noiseY) >> 1U)) & 15U);
            }
        } else if constexpr (Scene == 13) { // Ripple Grid: bright lattice knots over a folded wave.
            const uint32_t rowgrid = static_cast<uint32_t>((gy + time) >> 3) & 3U;
            uint32_t p = static_cast<uint32_t>(x * 2 + gy * 3) + time * 2U;
            for (int col = 0; col < w; ++col, p += 2U) {
                const uint32_t xgrid = ((static_cast<uint32_t>(x + col) - time) >> 3) & 3U;
                const uint32_t knot = ((x + col) & 7) == 0 || (gy & 7) == 0 ? 7U : 0U;
                out[col] = color(0, tri4(p) + (rowgrid ^ xgrid) + knot);
            }
        } else if constexpr (Scene == 14) { // Arctic Weave: mirrored phase ribbons with a cold highlight.
            const uint32_t row = static_cast<uint32_t>(gy * 5) + time * 2U;
            uint32_t a = static_cast<uint32_t>(x * 3 + gy) + time;
            uint32_t b = static_cast<uint32_t>(x - gy * 2) - time * 3U;
            for (int col = 0; col < w; ++col, a += 3U, ++b)
                out[col] = color(5, (tri4(a) + tri4(b) + tri4(row)) >> 1);
        } else if constexpr (Scene == 15) { // Magenta Steps: ordered phase blocks and a soft carrier.
            const uint32_t row = static_cast<uint32_t>((gy + (time >> 2)) >> 2);
            uint32_t carrier = static_cast<uint32_t>(x * 2 + gy * 5) + time;
            for (int col = 0; col < w; ++col, carrier += 2U) {
                const uint32_t gx = static_cast<uint32_t>(x + col + time * 2U) >> 2U;
                out[col] = color(1, ((gx ^ row) & 7U) + tri4(carrier));
            }
        } else if constexpr (Scene == 16) { // Raster Spectrum: broad color bars cut by moving phosphor slots.
            const uint32_t rowBand = static_cast<uint32_t>(gy * 5) + time * 2U;
            const uint32_t rowSlot = static_cast<uint32_t>(gy + (time >> 2U)) >> 4U;
            uint32_t column = static_cast<uint32_t>(x + time * 3U);
            for (int col = 0; col < w; ++col, ++column) {
                const uint32_t slot = ((column >> 3U) + rowSlot) & 3U;
                const uint32_t phosphor = ((column + time) >> 5U) & 1U;
                out[col] = color(0, ((rowBand >> 3U) + slot * 3U + phosphor * 8U) & 15U);
            }
        } else if constexpr (Scene == 17) { // Rainbow Staircase: interleaved stepped diagonals.
            for (int col = 0; col < w; ++col) {
                const uint32_t a = static_cast<uint32_t>((x + col + gy * 2) >> 1) + time * 2U;
                const uint32_t b = (static_cast<uint32_t>((x + col) * 2 - gy) >> 2U) - time;
                const uint32_t step = static_cast<uint32_t>((x + col + (time >> 1)) >> 3) & 3U;
                out[col] = color(6, tri4(a) + (tri4(b) >> 1) + step * 2U);
            }
        } else if constexpr (Scene == 18) { // Prism Oscillator: three incommensurate phase gradients.
            uint32_t a = static_cast<uint32_t>(x * 4 + gy * 3) + time;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy * 5) - time * 2U;
            uint32_t c = static_cast<uint32_t>(x + gy * 7) + time * 3U;
            for (int col = 0; col < w; ++col, a += 4U, b += 2U, ++c)
                out[col] = color(7, (tri4(a) + tri4(b) + tri4(c)) >> 1);
        } else if constexpr (Scene == 19) { // Amethyst Lattice: woven square cells with a diagonal halo.
            const uint32_t row = static_cast<uint32_t>((gy + (time >> 1)) >> 3);
            uint32_t diagonal = static_cast<uint32_t>(x + gy * 3) + time * 2U;
            for (int col = 0; col < w; ++col, ++diagonal) {
                const uint32_t gx = static_cast<uint32_t>(x + col + time) >> 3U;
                const uint32_t cell = (gx ^ row ^ (row >> 1)) & 15U;
                out[col] = color(1, cell + (tri4(diagonal) >> 1));
            }
        } else if constexpr (Scene == 20) { // Walsh Wire: coarse Hadamard interference from address bits.
            const uint32_t yAddress = static_cast<uint32_t>(gy + (time >> 1U)) >> 2U;
            for (int col = 0; col < w; ++col) {
                const uint32_t xAddress = static_cast<uint32_t>(x + col + time) >> 2U;
                const uint32_t overlap = xAddress & yAddress;
                const uint32_t parity = (overlap ^ (overlap >> 1U) ^
                                         (overlap >> 2U) ^ (overlap >> 3U)) & 1U;
                const uint32_t addressMix = (xAddress * 9U) + (yAddress * 5U);
                const uint32_t cross = ((xAddress ^ yAddress) >> 2U) & 7U;
                out[col] = color(3, ((addressMix >> 1U) ^ cross ^ (parity << 3U)) & 15U);
            }
        } else if constexpr (Scene == 21) { // Dune Fold: broad diagonals with a 4-bit ridge.
            const uint32_t ridge = static_cast<uint32_t>(gy * 4) - time * 2U;
            uint32_t a = static_cast<uint32_t>(x + gy * 3) + time;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy) - time * 3U;
            for (int col = 0; col < w; ++col, ++a, b += 2U)
                out[col] = color(4, (tri4(ridge + tri4(a)) + tri4(b)) >> 1);
        } else if constexpr (Scene == 22) { // Scanline Displace: row-local phase shifts tear a color raster.
            const uint32_t rowShift = tri4(static_cast<uint32_t>(gy * 5) + time * 2U) >> 1U;
            const uint32_t rowBand = static_cast<uint32_t>(gy + (time >> 1U)) >> 3U;
            uint32_t phase = static_cast<uint32_t>(x) + rowShift + time;
            for (int col = 0; col < w; ++col, ++phase) {
                const uint32_t source = (phase >> 2U) + ((rowBand & 3U) << 2U);
                const uint32_t tear = ((source >> 2U) ^ (source >> 4U) ^ rowBand) & 3U;
                out[col] = color(6, ((source >> 1U) + (tear << 1U)) & 15U);
            }
        } else if constexpr (Scene == 23) { // Fireglass: warm interference with a moving binary shard.
            uint32_t a = static_cast<uint32_t>(x * 2 + gy * 5) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy) - time * 3U;
            for (int col = 0; col < w; ++col, a += 2U, b += 3U) {
                const uint32_t shard = ((a ^ (b >> 2) ^ (time >> 2)) >> 3) & 3U;
                out[col] = color(3, tri4(a) + tri4(b) + shard * 2U);
            }
        } else if constexpr (Scene == 24) { // Tidal Glass: folded horizontal bands with diagonal glimmer.
            const uint32_t row = static_cast<uint32_t>(gy * 6) + time * 2U;
            uint32_t a = static_cast<uint32_t>(x * 2 + gy) - time * 3U;
            uint32_t b = static_cast<uint32_t>(x + gy * 4) + time;
            for (int col = 0; col < w; ++col, a += 2U, b += 1U)
                out[col] = color(5, (tri4(row + tri4(a)) + tri4(b)) >> 1);
        } else if constexpr (Scene == 25) { // Phosphor Rows: moving scan lines with slotted color bands.
            const uint32_t rowTone = static_cast<uint32_t>(gy * 3) + time * 3U;
            const uint32_t scan = static_cast<uint32_t>(gy + (time >> 1U)) >> 2U;
            uint32_t column = static_cast<uint32_t>(x) + time * 2U;
            for (int col = 0; col < w; ++col, ++column) {
                const uint32_t subpixel = (column >> 2U) & 3U;
                const uint32_t gate = ((column >> 3U) ^ scan) & 1U;
                const uint32_t index = ((rowTone >> 3U) + subpixel * 3U + (gate << 3U)) & 15U;
                out[col] = color(7, index);
            }
        } else if constexpr (Scene == 26) { // Pinwheel: four phase planes rotate through ordered XOR.
            uint32_t a = static_cast<uint32_t>(x + gy * 3) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy * 2) - time;
            uint32_t c = static_cast<uint32_t>(x * 2 + gy * 5) + time * 3U;
            uint32_t d = static_cast<uint32_t>(x * 4 - gy) - time * 2U;
            for (int col = 0; col < w; ++col, ++a, b += 3U, c += 2U, d += 4U) {
                const uint32_t planes = ((a >> 7) ^ ((b >> 7) << 1U) ^
                                         ((c >> 7) << 2U) ^ ((d >> 7) << 3U)) & 15U;
                out[col] = color(6, planes ^ tri4(a));
            }
        } else if constexpr (Scene == 27) { // Glass Dunes: stacked raster ridges and a slow caustic.
            const uint32_t broad = static_cast<uint32_t>(gy * 3) - time;
            uint32_t a = static_cast<uint32_t>(x * 5 + gy) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy * 3) - time * 3U;
            for (int col = 0; col < w; ++col, a += 5U, b += 2U)
                out[col] = color(0, (tri4(broad + tri4(a)) + tri4(b)) >> 1);
        } else if constexpr (Scene == 28) { // Binary Pulse: phase bitplanes beat against coarse cells.
            const uint32_t row = static_cast<uint32_t>((gy + time) >> 3);
            uint32_t p0 = static_cast<uint32_t>(x + gy * 2) + time * 2U;
            uint32_t p1 = static_cast<uint32_t>(x * 3 - gy) - time * 3U;
            for (int col = 0; col < w; ++col, ++p0, p1 += 3U) {
                const uint32_t bit = ((p0 >> 7) ^ ((p1 >> 7) << 1U) ^ row) & 7U;
                out[col] = color(1, bit * 2U + tri4(p0));
            }
        } else if constexpr (Scene == 29) { // Tessellate: diamond tiles with a moving color seam.
            const uint32_t row = static_cast<uint32_t>((gy + (time >> 1)) >> 3);
            uint32_t wave = static_cast<uint32_t>(x * 2 + gy * 3) + time;
            for (int col = 0; col < w; ++col, wave += 2U) {
                const uint32_t gx = static_cast<uint32_t>(x + col + time * 2U) >> 3U;
                const uint32_t tile = ((gx + row) ^ (gx >> 1) ^ (row >> 1)) & 15U;
                out[col] = color(2, tile + (tri4(wave) >> 1));
            }
        } else if constexpr (Scene == 30) { // Cellular Multiply: nonlinear coarse address products create interlocking wells.
            const uint32_t yCell = static_cast<uint32_t>(gy + (time >> 2U)) >> 3U;
            const uint32_t rowFold = (yCell ^ (yCell >> 2U)) & 15U;
            for (int col = 0; col < w; ++col) {
                const uint32_t xCell = static_cast<uint32_t>(x + col + (time >> 1U)) >> 3U;
                const uint32_t product = xCell * ((yCell & 7U) | 1U);
                const uint32_t weave = (product ^ (xCell >> 1U) ^ (yCell << 1U)) & 15U;
                out[col] = color(5, (weave + rowFold + ((xCell + yCell) >> 2U) +
                                     (time & 3U)) & 15U);
            }
        } else if constexpr (Scene == 31) { // Silk Cross: overlaid diagonals and a folded row wash.
            const uint32_t veil = static_cast<uint32_t>(gy * 4) - time * 2U;
            uint32_t a = static_cast<uint32_t>(x + gy * 3) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy) - time;
            for (int col = 0; col < w; ++col, ++a, b += 3U)
                out[col] = color(7, (tri4(a) + tri4(b) + tri4(veil)) >> 1);
        } else if constexpr (Scene == 32) { // Opal Foil: three fine carriers under a broad envelope.
            const uint32_t broad = static_cast<uint32_t>(gy * 2) + time;
            uint32_t a = static_cast<uint32_t>(x * 5 + gy) + time * 3U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy * 4) - time * 2U;
            uint32_t c = static_cast<uint32_t>(x * 2 + gy * 5) + time;
            for (int col = 0; col < w; ++col, a += 5U, b += 3U, c += 2U)
                out[col] = color(6, (tri4(broad + tri4(a)) + tri4(b) + tri4(c)) >> 1);
        } else if constexpr (Scene == 33) { // Grain Cloud: fine precomputed noise swims under broad value bands.
            const uint32_t noiseY = static_cast<uint32_t>(gy + (time >> 3U)) & 15U;
            const uint32_t band = static_cast<uint32_t>(gy * 2) + time * 2U;
            uint32_t noiseX = static_cast<uint32_t>(x + time * 3U) & 15U;
            for (int col = 0; col < w; ++col, noiseX = (noiseX + 1U) & 15U) {
                const uint32_t columnBand = static_cast<uint32_t>(x + col + time) >> 4U;
                const uint32_t grain = kNoise16[(noiseY << 4U) | noiseX];
                const uint32_t shimmer = ((columnBand ^ (noiseY >> 1U)) & 3U) << 2U;
                out[col] = color(0, ((band >> 4U) + grain + shimmer) & 15U);
            }
        } else if constexpr (Scene == 34) { // Staggered Bars: row-encoded column scrolls create a beam curtain.
            const uint32_t band = static_cast<uint32_t>(gy) >> 3U;
            const uint32_t rowShift = (band * 5U + (time >> 2U)) & 31U;
            uint32_t column = static_cast<uint32_t>(x) + rowShift + time * ((band & 3U) + 1U);
            for (int col = 0; col < w; ++col, ++column) {
                const uint32_t bar = (column >> 3U) & 15U;
                const uint32_t seam = ((column >> 2U) ^ (band >> 1U)) & 3U;
                const uint32_t phosphor = ((column + band) >> 5U) & 1U;
                out[col] = color(7, (bar + (seam << 1U) + (phosphor << 3U)) & 15U);
            }
        } else { // Scene 35, Chromatic Wake: nested color folds under a diagonal shimmer.
            const uint32_t row = static_cast<uint32_t>(gy * 6) - time * 2U;
            uint32_t a = static_cast<uint32_t>(x * 3 + gy * 2) + time;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy * 5) - time * 3U;
            for (int col = 0; col < w; ++col, a += 3U, b += 2U)
                out[col] = color(2, (tri4(row + tri4(a)) + tri4(b) + ((a ^ b) >> 6)) >> 1);
        }
    }
}

using Renderer = void (*)(uint16_t*, int, int, int, int, uint32_t);
constexpr Renderer kRenderers[kRetro26PackCount] = {
    &renderScene<0>, &renderScene<1>, &renderScene<2>, &renderScene<3>,
    &renderScene<4>, &renderScene<5>, &renderScene<6>, &renderScene<7>,
    &renderScene<8>, &renderScene<9>, &renderScene<10>, &renderScene<11>,
    &renderScene<12>, &renderScene<13>, &renderScene<14>, &renderScene<15>,
    &renderScene<16>, &renderScene<17>, &renderScene<18>, &renderScene<19>,
    &renderScene<20>, &renderScene<21>, &renderScene<22>, &renderScene<23>,
    &renderScene<24>, &renderScene<25>, &renderScene<26>, &renderScene<27>,
    &renderScene<28>, &renderScene<29>, &renderScene<30>, &renderScene<31>,
    &renderScene<32>, &renderScene<33>, &renderScene<34>, &renderScene<35>
};

constexpr const char* kNames[kRetro26PackCount] = {
    "violet-pulse", "amber-crossfield", "blue-loom", "ruby-diamond",
    "aurora-fold", "prism-bloom", "copper-saw", "binary-parallax",
    "pixel-cellular", "bayer-shimmer", "cyan-garden", "mosaic-current",
    "noise-atlas", "ripple-grid", "arctic-weave", "magenta-steps",
    "raster-spectrum", "rainbow-staircase", "prism-oscillator", "amethyst-lattice",
    "walsh-wire", "dune-fold", "scanline-displace", "fireglass",
    "tidal-glass", "phosphor-rows", "pinwheel", "glass-dunes",
    "binary-pulse", "tessellate", "cellular-multiply", "silk-cross",
    "opal-foil", "grain-cloud", "staggered-bars", "chromatic-wake"
};

}  // namespace

void renderRetro26Pack(uint16_t* dst, int x, int y, int w, int h,
                       uint32_t tick, unsigned local_scene) {
    if (!dst || x < 0 || y < 0 || w <= 0 || h <= 0 || w > 320 || h > 240 ||
        x > 320 - w || y > 240 - h || local_scene >= kRetro26PackCount) return;
    kRenderers[local_scene](dst, x, y, w, h, tick);
}

const char* retro26PackName(unsigned local_scene) {
    return local_scene < kRetro26PackCount ? kNames[local_scene] : "unknown";
}

uint8_t retro26PackTargetFps(unsigned local_scene) {
    return local_scene < kRetro26PackCount ? kRetro26TargetFps : 0U;
}

}  // namespace vl
