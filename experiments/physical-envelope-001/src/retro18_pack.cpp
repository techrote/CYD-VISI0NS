#include "retro18_pack.h"

#include <array>
#include <cstdint>

namespace vl {
namespace {

constexpr int kWidth = 320;
constexpr int kHeight = 240;

struct RGB8 { uint8_t r, g, b; };
using Palette = std::array<uint16_t, 16>;
using PaletteBank = std::array<Palette, 8>;

constexpr RGB8 kStops[8][3] = {
    {{1, 3, 18}, {36, 62, 220}, {248, 75, 220}},
    {{2, 10, 24}, {0, 166, 204}, {247, 243, 120}},
    {{10, 0, 20}, {171, 25, 194}, {36, 224, 255}},
    {{5, 5, 4}, {198, 55, 13}, {255, 222, 77}},
    {{1, 18, 13}, {0, 150, 91}, {206, 255, 94}},
    {{3, 8, 34}, {35, 74, 181}, {179, 242, 255}},
    {{17, 2, 26}, {202, 29, 136}, {253, 161, 66}},
    {{0, 8, 16}, {64, 135, 161}, {235, 250, 226}}
};

constexpr uint8_t mix7(uint8_t a, uint8_t b, unsigned t) {
    return static_cast<uint8_t>((static_cast<unsigned>(a) * (7U - t) +
                                 static_cast<unsigned>(b) * t + 3U) / 7U);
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
            const RGB8 a = kStops[p][segment];
            const RGB8 b = kStops[p][segment + 1U];
            bank[p][i] = pack565({mix7(a.r, b.r, local),
                                  mix7(a.g, b.g, local),
                                  mix7(a.b, b.b, local)});
        }
    }
    return bank;
}

constexpr PaletteBank kPalettes = makePalettes();

// Four-bit triangle wave, useful as a smoothish low-colour carrier without
// division, floating point, a sine table, or transcendental calls.
inline uint8_t tri4(uint32_t phase) {
    const uint32_t p = phase & 255U;
    const uint32_t reflection = 0U - (p >> 7);
    return static_cast<uint8_t>(((p ^ reflection) >> 3) & 15U);
}

inline uint16_t color(unsigned palette, uint32_t index) {
    return kPalettes[palette & 7U][index & 15U];
}

inline uint32_t absDistance(int a, int b) {
    const int32_t delta = static_cast<int32_t>(a - b);
    const uint32_t bits = static_cast<uint32_t>(delta);
    const uint32_t sign = 0U - (bits >> 31);
    return (bits ^ sign) - sign;
}

inline uint32_t max32(uint32_t a, uint32_t b) { return a > b ? a : b; }
inline uint32_t min32(uint32_t a, uint32_t b) { return a < b ? a : b; }

template <unsigned Scene>
void renderScene(uint16_t* dst, int x, int y, int w, int h, uint32_t tick) {
    constexpr unsigned palette = (Scene * 5U + Scene / 3U) & 7U;
    const uint32_t t = tick;
    for (int row = 0; row < h; ++row) {
        const int v = y + row;
        uint16_t* out = dst + row * w;

        if constexpr (Scene == 0) { // Four-wave plasma, crossed broad fields.
            uint32_t a = static_cast<uint32_t>(x + v * 2) + t * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - v) - t * 3U;
            uint32_t c = static_cast<uint32_t>(v * 5) + t;
            for (int col = 0; col < w; ++col, a += 1U, b += 3U)
                out[col] = color(palette, (tri4(a) + tri4(b) + tri4(c)) >> 1);
        } else if constexpr (Scene == 1) { // Two diagonal carrier planes beating as a woven moire.
            uint32_t a = static_cast<uint32_t>(x + v * 3) + t;
            uint32_t b = static_cast<uint32_t>(x * 3 - v * 2) - t * 2U;
            const uint32_t veil = static_cast<uint32_t>((v + (t >> 1)) >> 3);
            for (int col = 0; col < w; ++col, ++a, b += 3U)
                out[col] = color(palette, tri4(a) + (tri4(b) >> 1) +
                                          ((veil + (static_cast<unsigned>(x + col) >> 3)) & 3U));
        } else if constexpr (Scene == 2) { // Paired off-axis diamond orbits.
            const uint32_t ay0 = absDistance(v, 119), ay1 = absDistance(v, 71);
            uint32_t carrier = static_cast<uint32_t>(x * 2 + v * 3) + t * 2U;
            for (int col = 0; col < w; ++col, carrier += 2U) {
                const int u = x + col;
                const uint32_t ax0 = absDistance(u, 159), ax1 = absDistance(u, 237);
                const uint32_t r0 = max32(ax0, ay0) + (min32(ax0, ay0) >> 1);
                const uint32_t r1 = max32(ax1, ay1) + (min32(ax1, ay1) >> 1);
                out[col] = color(palette, tri4(r0 * 3U + t) +
                                           (tri4(r1 * 2U - t * 2U) >> 1) +
                                           (tri4(carrier) >> 2));
            }
        } else if constexpr (Scene == 3) { // Bowed rasters: parabolic row envelopes crossed by a fine ribbon.
            const int dy = v - 120;
            const uint32_t curve = static_cast<uint32_t>(dy * dy) >> 3;
            const uint32_t row = tri4(curve + t * 2U);
            uint32_t a = static_cast<uint32_t>(x * 3) + curve + t * 3U;
            uint32_t b = static_cast<uint32_t>(x + v * 4) - t;
            for (int col = 0; col < w; ++col, a += 3U, ++b) {
                const uint32_t rail = ((static_cast<uint32_t>(x + col) >> 4) ^ (curve >> 5)) & 3U;
                out[col] = color(palette, row + (tri4(a) >> 1) + (tri4(b) >> 2) + rail);
            }
        } else if constexpr (Scene == 4) { // Cross-vector field with a moving bright intersection.
            const uint32_t ay = absDistance(v, 120);
            uint32_t phase = static_cast<uint32_t>(x * 2 + v * 2) + t * 2U;
            for (int col = 0; col < w; ++col, phase += 2U) {
                const uint32_t ax = absDistance(x + col, 160);
                const uint32_t cross = min32(ax, ay);
                const uint32_t corner = max32(ax, ay);
                out[col] = color(palette, tri4(cross * 4U - t) +
                                           tri4(corner * 2U + phase) +
                                           ((phase >> 4) & 3U));
            }
        } else if constexpr (Scene == 5) { // Checker-warp: coarse cells under two fine diagonal waves.
            const uint32_t gy = static_cast<uint32_t>((v + (t >> 2)) >> 3);
            uint32_t a = static_cast<uint32_t>(x * 2 + v * 3) + t;
            for (int col = 0; col < w; ++col, a += 2U) {
                const uint32_t gx = static_cast<uint32_t>((x + col + t) >> 3);
                const uint32_t cells = (gx ^ gy ^ (gx >> 2)) & 7U;
                out[col] = color(palette, (cells << 1) + tri4(a));
            }
        } else if constexpr (Scene == 6) { // Staggered hex-like lattice with sliding color wells.
            const uint32_t gy = static_cast<uint32_t>((v + (t >> 1)) >> 4);
            uint32_t phase = static_cast<uint32_t>(x * 3 + v * 3) + t * 2U;
            for (int col = 0; col < w; ++col, phase += 3U) {
                const uint32_t gx = static_cast<uint32_t>((x + col + (v >> 1) + t) >> 4);
                const uint32_t lattice = (gx + gy * 3U + (gx ^ gy)) & 7U;
                out[col] = color(palette, (lattice << 1) + (tri4(phase) >> 1));
            }
        } else if constexpr (Scene == 7) { // Bitplane current with a compact XOR feedback fold.
            const uint32_t gy = static_cast<uint32_t>((v + t) >> 2);
            uint32_t carrier = static_cast<uint32_t>(x + v * 2) + t * 3U;
            for (int col = 0; col < w; ++col, ++carrier) {
                const uint32_t gx = static_cast<uint32_t>((x + col + t * 2U) >> 2);
                const uint32_t folded = gx ^ (gy * 13U) ^ (gx & (gy << 1U));
                const uint32_t bits = (folded ^ (folded >> 2) ^ (folded >> 5)) & 15U;
                out[col] = color(palette, bits + (tri4(carrier) >> 1));
            }
        } else if constexpr (Scene == 8) { // Prism caustics: nested phase warping folds three diagonal carriers.
            const uint32_t row = tri4(static_cast<uint32_t>(v * 5) + t * 2U);
            uint32_t a = static_cast<uint32_t>(x * 2 + v * 3) + t * 3U;
            uint32_t b = static_cast<uint32_t>(x * 5 - v * 2) - t * 2U;
            uint32_t c = static_cast<uint32_t>(x + v * 7) + t;
            for (int col = 0; col < w; ++col, a += 2U, b += 5U, ++c) {
                const uint32_t warped = tri4(a + (tri4(b) << 3U));
                const uint32_t fringe = (a ^ (b >> 1U) ^ (c >> 2U)) & 3U;
                out[col] = color(palette, (warped + (tri4(c) >> 1U) + row + fringe) & 15U);
            }
        } else if constexpr (Scene == 9) { // Cellular cameos: seeded islands repeat inside moving 16-pixel cells.
            const uint32_t cellY = static_cast<uint32_t>((v + (t >> 2U)) >> 4U);
            const uint32_t localY = static_cast<uint32_t>(v + (t >> 2U)) & 15U;
            uint32_t phase = static_cast<uint32_t>(x * 3 + v * 2) + t * 2U;
            for (int col = 0; col < w; ++col, phase += 3U) {
                const uint32_t u = static_cast<uint32_t>(x + col + (t >> 2U));
                const uint32_t cellX = u >> 4U;
                const uint32_t localX = u & 15U;
                uint32_t seed = cellX * 0x45d9f3bU ^ cellY * 0x119de1f3U;
                seed ^= seed >> 13U;
                seed += (t >> 3U) * 0x27d4eb2dU;
                const uint32_t sx = 4U + (seed & 7U);
                const uint32_t sy = 4U + ((seed >> 3U) & 7U);
                const uint32_t edge = absDistance(static_cast<int>(localX), static_cast<int>(sx)) +
                                      absDistance(static_cast<int>(localY), static_cast<int>(sy));
                out[col] = color(palette, tri4(edge * 8U + seed + t) +
                                           (tri4(seed + t * 3U) >> 1U) +
                                           (tri4(phase) >> 2U));
            }
        } else if constexpr (Scene == 10) { // Spiro-weave made from crossing angular approximations.
            uint32_t a = static_cast<uint32_t>(x * 3 + v * 2) + t * 2U;
            uint32_t b = static_cast<uint32_t>(x * 2 - v * 3) - t * 3U;
            const uint32_t row = tri4(static_cast<uint32_t>(v * 7) + t);
            for (int col = 0; col < w; ++col, a += 3U, b += 2U)
                out[col] = color(palette, (tri4(a) + tri4(b) + row) >> 1);
        } else if constexpr (Scene == 11) { // Lagoon strata: horizontal wave layers shear into a diagonal glimmer.
            const uint32_t upper = tri4(static_cast<uint32_t>(v * 3) + t * 2U);
            const uint32_t lower = tri4(static_cast<uint32_t>(v * 5) - t * 3U);
            const uint32_t seam = (static_cast<uint32_t>(v + (t >> 1U)) >> 3U) & 3U;
            uint32_t a = static_cast<uint32_t>(x * 2 + v * 3) + t * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - v * 2) - t;
            for (int col = 0; col < w; ++col, a += 2U, b += 3U) {
                const uint32_t shelf = tri4(a + (upper << 3U));
                out[col] = color(palette, ((upper + (lower >> 1U) + shelf +
                                             (tri4(b) >> 2U) + seam) >> 1U));
            }
        } else if constexpr (Scene == 12) { // Binary caustic: diamonds modulate a cross-hatched carrier.
            const uint32_t ay = absDistance(v, 120);
            uint32_t phase = static_cast<uint32_t>(x * 5 + v * 3) + t * 3U;
            for (int col = 0; col < w; ++col, phase += 5U) {
                const uint32_t ax = absDistance(x + col, 160);
                const uint32_t mask = ((static_cast<uint32_t>(x + col + v) >> 3) ^
                                       (static_cast<uint32_t>(x + col - v) >> 4) ^ (t >> 2)) & 7U;
                out[col] = color(palette, tri4(ax + ay + t * 2U) +
                                           tri4(phase) + mask);
            }
        } else if constexpr (Scene == 13) { // Bit-river: packed binary contours flow across coarse cells.
            const uint32_t gy = static_cast<uint32_t>((v + (t >> 1)) >> 2);
            uint32_t wave = static_cast<uint32_t>(x * 3 + v * 3) - t * 2U;
            for (int col = 0; col < w; ++col, wave += 3U) {
                const uint32_t gx = static_cast<uint32_t>((x + col + t * 3U) >> 2);
                const uint32_t cell = gx ^ (gy * 9U) ^ (gx >> 1);
                const uint32_t planes = ((cell >> 1) ^ (cell >> 3) ^ (cell >> 5)) & 7U;
                out[col] = color(palette, (planes << 1) + (tri4(wave) >> 1));
            }
        } else if constexpr (Scene == 14) { // Cell lattice: deterministic hash cells breathe through a palette.
            const uint32_t gy = static_cast<uint32_t>((v + t) >> 3);
            uint32_t phase = static_cast<uint32_t>(x * 2 + v * 2) + t;
            for (int col = 0; col < w; ++col, phase += 2U) {
                const uint32_t gx = static_cast<uint32_t>((x + col + (t >> 1)) >> 3);
                uint32_t hash = gx * 0x45d9f3bU ^ gy * 0x119de1f3U;
                hash ^= hash >> 13;
                const uint32_t cell = (hash >> 28) & 7U;
                out[col] = color(palette, (cell << 1) + (tri4(phase) >> 1));
            }
        } else if constexpr (Scene == 15) { // Raster waterfall: stepped curtains with diagonal glints.
            const uint32_t rowPhase = static_cast<uint32_t>(v * 4) - t * 3U;
            uint32_t a = static_cast<uint32_t>(x + (v >> 1)) + t * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - v * 2) - t;
            const uint32_t rail = (static_cast<uint32_t>(v + (t >> 2)) >> 3) & 3U;
            for (int col = 0; col < w; ++col, ++a, b += 3U)
                out[col] = color(palette, (tri4(a) + tri4(b) + tri4(rowPhase) + rail) >> 1);
        } else if constexpr (Scene == 16) { // Magnetic ribbons: bowed parallel lanes bend across the screen.
            const int dy = v - 120;
            const uint32_t bend = static_cast<uint32_t>(dy * dy) >> 4U;
            const uint32_t row = tri4(static_cast<uint32_t>(v * 3) + t * 2U);
            uint32_t a = static_cast<uint32_t>(x * 3) + bend + t * 2U;
            uint32_t b = static_cast<uint32_t>(x * 2) - bend * 2U - t;
            for (int col = 0; col < w; ++col, a += 3U, b += 2U) {
                const uint32_t rail = (static_cast<uint32_t>(x + col + (bend >> 2U)) >> 4U) & 3U;
                out[col] = color(palette, (row + tri4(a) + (tri4(b) >> 1U) + rail) & 15U);
            }
        } else if constexpr (Scene == 17) { // Spectral curtains: phase-warped vertical bands with raster gates.
            const uint32_t row = tri4(static_cast<uint32_t>(v * 5) + t * 3U);
            const uint32_t twist = tri4(static_cast<uint32_t>(v * 2) - t * 2U);
            uint32_t a = static_cast<uint32_t>(x * 4) + t * 3U;
            uint32_t b = static_cast<uint32_t>(x * 2) - t;
            for (int col = 0; col < w; ++col, a += 4U, b += 2U) {
                const uint32_t veil = tri4(a + (twist << 4U));
                const uint32_t gate = ((static_cast<uint32_t>(x + col) >> 4U) ^
                                       (static_cast<uint32_t>(v + (t >> 2U)) >> 3U)) & 3U;
                out[col] = color(palette, (row + veil + (tri4(b) >> 1U) + gate) >> 1U);
            }
        } else if constexpr (Scene == 18) { // Ordered colour dither over a broad three-wave field.
            uint32_t a = static_cast<uint32_t>(x * 2 + v * 3) + t * 2U;
            uint32_t b = static_cast<uint32_t>(x * 5 - v) - t;
            for (int col = 0; col < w; ++col, a += 2U, b += 5U) {
                const uint32_t dither = static_cast<uint32_t>(x + col + v * 3 + t) >> 2;
                const uint32_t threshold = ((dither ^ (dither >> 2)) & 3U);
                out[col] = color(palette, ((tri4(a) + tri4(b) + threshold) >> 1));
            }
        } else if constexpr (Scene == 19) { // Chevron loom with broken and rejoined diagonals.
            uint32_t a = static_cast<uint32_t>(x + v * 2) + t * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - v * 3) - t * 3U;
            for (int col = 0; col < w; ++col, ++a, b += 3U) {
                const uint32_t gate = static_cast<uint32_t>((x + col + v + (t >> 1)) >> 4);
                const uint32_t seam = (gate ^ (gate >> 2)) & 3U;
                out[col] = color(palette, tri4(a) + (tri4(b) >> 1) + (seam << 1));
            }
        } else if constexpr (Scene == 20) { // Slow lattice drift beneath a fast diagonal carrier.
            const uint32_t gy = static_cast<uint32_t>((v + (t >> 2)) >> 4);
            uint32_t phase = static_cast<uint32_t>(x * 3 - v * 2) + t * 3U;
            for (int col = 0; col < w; ++col, phase += 3U) {
                const uint32_t gx = static_cast<uint32_t>((x + col + t) >> 4);
                const uint32_t cell = ((gx + gy) ^ (gx >> 2) ^ (gy << 1)) & 7U;
                out[col] = color(palette, (cell << 1) + (tri4(phase) >> 1));
            }
        } else if constexpr (Scene == 21) { // Shadow waves: broad bright bands interrupted by a moving mask.
            const uint32_t rowA = tri4(static_cast<uint32_t>(v * 3) + t * 2U);
            uint32_t a = static_cast<uint32_t>(x * 2 + v) + t;
            uint32_t b = static_cast<uint32_t>(x * 3 - v * 2) - t * 2U;
            for (int col = 0; col < w; ++col, a += 2U, b += 3U) {
                const uint32_t mask = static_cast<uint32_t>(x + col + v + t) >> 3;
                const uint32_t dark = (mask ^ (mask >> 2)) & 3U;
                out[col] = color(palette, (rowA + tri4(a) + tri4(b) - dark) & 15U);
            }
        } else if constexpr (Scene == 22) { // Woven twill: stepped warp and weft cross four diagonal color lanes.
            const uint32_t rowCell = static_cast<uint32_t>((v + (t >> 2U)) >> 3U);
            uint32_t warp = static_cast<uint32_t>(x * 3 + v * 5) + t * 2U;
            uint32_t weft = static_cast<uint32_t>(x * 5 - v * 2) - t;
            for (int col = 0; col < w; ++col, warp += 3U, weft += 5U) {
                const uint32_t colCell = static_cast<uint32_t>((x + col + t * 2U) >> 3U);
                const uint32_t interlace = (colCell + (rowCell >> 1U) + (colCell ^ rowCell)) & 7U;
                const uint32_t thread = tri4(warp + (tri4(weft) << 3U));
                out[col] = color(palette, thread + (tri4(weft) >> 1U) + (interlace << 1U));
            }
        } else if constexpr (Scene == 23) { // Folded interference: nested tri-fields shear into a broken colour comb.
            const uint32_t row = tri4(static_cast<uint32_t>(v * 7) + t * 2U);
            uint32_t a = static_cast<uint32_t>(x * 4 + v * 3) + t * 3U;
            uint32_t b = static_cast<uint32_t>(x * 3 - v * 5) - t * 2U;
            uint32_t c = static_cast<uint32_t>(x + v * 7) + t;
            for (int col = 0; col < w; ++col, a += 4U, b += 3U, ++c) {
                const uint32_t folded = tri4(a + (tri4(b) << 3U));
                const uint32_t comb = ((a ^ (c >> 1U)) >> 4U) & 3U;
                out[col] = color(palette, (folded + (tri4(c) >> 1U) + row + comb) & 15U);
            }
        } else if constexpr (Scene == 24) { // Mirrored prism beams fold around a moving centre seam.
            const uint32_t row = tri4(static_cast<uint32_t>(v * 5) + t * 2U);
            uint32_t a = static_cast<uint32_t>(x + v) + t * 3U;
            uint32_t b = static_cast<uint32_t>(x * 3 - v) - t;
            const uint32_t rowRail = static_cast<uint32_t>((v + (t >> 1)) >> 3);
            for (int col = 0; col < w; ++col, ++a, b += 3U) {
                const uint32_t rail = rowRail + static_cast<uint32_t>(x + col);
                const uint32_t mirror = (static_cast<uint32_t>(x + col) ^ (rail << 2)) & 7U;
                out[col] = color(palette, (row + tri4(a) + tri4(b) + mirror) >> 1);
            }
        } else if constexpr (Scene == 25) { // Rolling wavefront with a stepped undercurrent.
            const uint32_t row = tri4(static_cast<uint32_t>(v * 2) + t * 3U);
            uint32_t a = static_cast<uint32_t>(x * 4 + v) + t * 2U;
            uint32_t b = static_cast<uint32_t>(x - v * 3) - t;
            for (int col = 0; col < w; ++col, a += 4U, b += 1U) {
                const uint32_t steps = (static_cast<uint32_t>(x + col + (t >> 1)) >> 3) & 3U;
                out[col] = color(palette, (row + tri4(a) + (tri4(b) >> 1) + steps) >> 1);
            }
        } else if constexpr (Scene == 26) { // RGB222 raster: three independently drifting channel ramps braid together.
            uint32_t r = static_cast<uint32_t>(x * 3 + v * 2) + t * 2U;
            uint32_t g = static_cast<uint32_t>(x + v * 5) - t * 3U;
            uint32_t b = static_cast<uint32_t>(x * 2 - v * 3) + t;
            for (int col = 0; col < w; ++col, r += 3U, ++g, b += 2U) {
                const uint32_t red = (r >> 5U) & 3U;
                const uint32_t green = (g >> 5U) & 3U;
                const uint32_t blue = (b >> 5U) & 3U;
                out[col] = color(palette, (red + (green << 1U) + (blue << 2U)) & 15U);
            }
        } else if constexpr (Scene == 27) { // Folded liquid strata with bright interleaved caustic lines.
            const uint32_t row = tri4(static_cast<uint32_t>(v * 3) + t);
            uint32_t a = static_cast<uint32_t>(x + (v >> 1)) + t * 2U;
            uint32_t b = static_cast<uint32_t>(x * 2 - v * 2) - t * 3U;
            for (int col = 0; col < w; ++col, ++a, b += 2U) {
                const uint32_t seam = static_cast<uint32_t>(x + col + v * 3 + t) >> 2;
                const uint32_t caustic = (seam ^ (seam >> 2) ^ (seam >> 4)) & 3U;
                out[col] = color(palette, (row + tri4(a) + tri4(b) + (caustic << 1)) >> 1);
            }
        } else if constexpr (Scene == 28) { // Orbiting cells: moving diamonds around a stable grid.
            const uint32_t gy = static_cast<uint32_t>((v + (t >> 2)) >> 4);
            uint32_t localX = static_cast<uint32_t>((x + t * 3U) & 15U);
            const uint32_t localY = static_cast<uint32_t>((v + t * 2U) & 15U);
            for (int col = 0; col < w; ++col, localX = (localX + 1U) & 15U) {
                const uint32_t gx = static_cast<uint32_t>((x + col + (t >> 1)) >> 4);
                const uint32_t dist = absDistance(static_cast<int>(localX), 8) +
                                      absDistance(static_cast<int>(localY), 8);
                const uint32_t cells = (gx ^ (gy * 5U) ^ (gx >> 2)) & 7U;
                out[col] = color(palette, (cells << 1) + tri4(dist * 8U + t));
            }
        } else if constexpr (Scene == 29) { // Color echo: a pair of offset fields produce repeated spectral edges.
            uint32_t a = static_cast<uint32_t>(x * 2 + v * 3) + t * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - v * 2) - t;
            uint32_t c = static_cast<uint32_t>(x - v * 5) + t * 3U;
            for (int col = 0; col < w; ++col, a += 2U, b += 3U, ++c) {
                const uint32_t aa = tri4(a), bb = tri4(b), cc = tri4(c);
                out[col] = color(palette, (aa + (bb >> 1) + (cc >> 2)) & 15U);
            }
        } else if constexpr (Scene == 30) { // Tidal terraces: stepped raster shelves are washed by crossing phase bands.
            const uint32_t rowStep = static_cast<uint32_t>((v + (t >> 2U)) >> 3U);
            const uint32_t rowWave = tri4(static_cast<uint32_t>(v * 3) - t * 2U);
            uint32_t a = static_cast<uint32_t>(x * 2 + v * 3) + t * 2U;
            uint32_t b = static_cast<uint32_t>(x * 5 - v * 2) - t;
            for (int col = 0; col < w; ++col, a += 2U, b += 5U) {
                const uint32_t shelf = ((static_cast<uint32_t>(x + col) >> 3U) +
                                        (rowStep ^ (rowStep >> 2U))) & 7U;
                out[col] = color(palette, (rowWave + tri4(a) + (tri4(b) >> 1U) + shelf) & 15U);
            }
        } else if constexpr (Scene == 31) { // Oceanic weft: stacked horizontal bands cross a moving diagonal current.
            const uint32_t rowA = tri4(static_cast<uint32_t>(v * 3) + t * 2U);
            const uint32_t rowB = tri4(static_cast<uint32_t>(v * 7) - t * 3U);
            uint32_t a = static_cast<uint32_t>(x * 2 + v * 5) + t;
            uint32_t b = static_cast<uint32_t>(x * 5 - v * 2) - t * 2U;
            for (int col = 0; col < w; ++col, a += 2U, b += 5U) {
                const uint32_t ledge = ((static_cast<uint32_t>(x + col + (t >> 1U)) >> 4U) +
                                        (static_cast<uint32_t>(v) >> 3U)) & 3U;
                const uint32_t weave = tri4(a + (rowA << 3U)) + tri4(b + (rowB << 2U));
                out[col] = color(palette, ((rowA + (rowB >> 1U) + weave + ledge) >> 1U));
            }
        } else if constexpr (Scene == 32) { // Cross-shear: three tilted waves interfere beneath a folded horizontal veil.
            const uint32_t veil = tri4(static_cast<uint32_t>(v * 5) + t * 2U);
            uint32_t a = static_cast<uint32_t>(x * 2 + v * 3) + t * 3U;
            uint32_t b = static_cast<uint32_t>(x * 5 - v * 2) - t;
            uint32_t c = static_cast<uint32_t>(x * 3 - v * 5) + t * 2U;
            for (int col = 0; col < w; ++col, a += 2U, b += 5U, c += 3U) {
                const uint32_t bend = tri4(b + (tri4(c) << 3U));
                out[col] = color(palette, (veil + tri4(a + (bend << 2U)) + (tri4(c) >> 1U)) >> 1U);
            }
        } else if constexpr (Scene == 33) { // Colored scanweave: narrow horizontal bars cut through tall phase ribbons.
            const uint32_t row = tri4(static_cast<uint32_t>(v * 7) + t * 2U);
            const uint32_t scan = (static_cast<uint32_t>(v + (t >> 1U)) >> 2U) & 7U;
            uint32_t a = static_cast<uint32_t>(x * 4 + v) + t * 3U;
            uint32_t b = static_cast<uint32_t>(x * 2 - v * 5) - t;
            for (int col = 0; col < w; ++col, a += 4U, b += 2U) {
                const uint32_t ribbon = tri4(a + (row << 3U));
                const uint32_t comb = ((static_cast<uint32_t>(x + col) >> 4U) ^ scan) & 3U;
                out[col] = color(palette, (ribbon + (tri4(b) >> 1U) + row + comb) & 15U);
            }
        } else if constexpr (Scene == 34) { // Interference dust: hash-shaped flecks ride broad wave bands.
            const uint32_t row = tri4(static_cast<uint32_t>(v * 4) + t * 2U);
            uint32_t a = static_cast<uint32_t>(x * 2 + v) + t * 3U;
            const uint32_t cellY = static_cast<uint32_t>((v + (t >> 1)) >> 2);
            for (int col = 0; col < w; ++col, a += 2U) {
                const uint32_t cellX = static_cast<uint32_t>((x + col + t) >> 2);
                const uint32_t grain = (cellX * 0x9e3779b9U) ^ (cellY * 0x85ebca6bU);
                const uint32_t fleck = (grain >> 27) & 7U;
                out[col] = color(palette, (row + tri4(a) + fleck) & 15U);
            }
        } else { // Prism curtains: broad folded veils with fine colour-shifting ribbons.
            const uint32_t veil = tri4(static_cast<uint32_t>(v * 2) - t * 2U);
            uint32_t a = static_cast<uint32_t>(x * 3 + v * 2) + t * 3U;
            uint32_t b = static_cast<uint32_t>(x - v * 4) - t;
            for (int col = 0; col < w; ++col, a += 3U, ++b)
                out[col] = color(palette, (veil + tri4(a) + (tri4(b) >> 1)) >> 1);
        }
    }
}

}  // namespace

const char* retro18PackName(unsigned local_scene) {
    static const char* const names[kRetro18PackCount] = {
        "four-wave-plasma", "diagonal-moire", "twin-orbits", "bowed-rasters",
        "cross-vector", "checker-warp", "hex-lattice", "bitplane-current",
        "prism-caustics", "cellular-cameos", "spiro-weave", "lagoon-strata",
        "binary-caustic", "bit-river", "cell-lattice", "raster-waterfall",
        "magnetic-ribbons", "spectral-curtains", "ordered-dither", "broken-chevron",
        "lattice-drift", "shadow-waves", "woven-twill", "folded-interference",
        "prism-beams", "rolling-wave", "rgb222-raster", "liquid-strata",
        "orbiting-cells", "color-echo", "tidal-terraces", "oceanic-weft",
        "cross-shear", "colored-scanweave", "interference-dust", "prism-curtains"
    };
    return local_scene < kRetro18PackCount ? names[local_scene] : "unknown";
}

unsigned retro18PackTargetFps(unsigned local_scene) {
    return local_scene < kRetro18PackCount ? 18U : 0U;
}

void renderRetro18Pack(uint16_t* dst, int x, int y, int w, int h,
                       uint32_t tick, unsigned local_scene) {
    if (!dst || x < 0 || y < 0 || w <= 0 || h <= 0 ||
        w > kWidth || h > kHeight || x > kWidth - w || y > kHeight - h ||
        local_scene >= kRetro18PackCount)
        return;
    switch (local_scene) {
#define RETRO18_CASE(N) case N: renderScene<N>(dst, x, y, w, h, tick); break
        RETRO18_CASE(0); RETRO18_CASE(1); RETRO18_CASE(2); RETRO18_CASE(3);
        RETRO18_CASE(4); RETRO18_CASE(5); RETRO18_CASE(6); RETRO18_CASE(7);
        RETRO18_CASE(8); RETRO18_CASE(9); RETRO18_CASE(10); RETRO18_CASE(11);
        RETRO18_CASE(12); RETRO18_CASE(13); RETRO18_CASE(14); RETRO18_CASE(15);
        RETRO18_CASE(16); RETRO18_CASE(17); RETRO18_CASE(18); RETRO18_CASE(19);
        RETRO18_CASE(20); RETRO18_CASE(21); RETRO18_CASE(22); RETRO18_CASE(23);
        RETRO18_CASE(24); RETRO18_CASE(25); RETRO18_CASE(26); RETRO18_CASE(27);
        RETRO18_CASE(28); RETRO18_CASE(29); RETRO18_CASE(30); RETRO18_CASE(31);
        RETRO18_CASE(32); RETRO18_CASE(33); RETRO18_CASE(34); RETRO18_CASE(35);
#undef RETRO18_CASE
    default: return;
    }
}

}  // namespace vl
