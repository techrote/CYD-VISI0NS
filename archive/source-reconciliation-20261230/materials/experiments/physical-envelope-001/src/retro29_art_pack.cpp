#include "retro29_art_pack.h"

#include <array>

namespace vl {
namespace {

constexpr int kWidth = 320;
constexpr int kHeight = 240;

struct RGB8 { uint8_t r, g, b; };
using Palette = std::array<uint16_t, 16>;
using PaletteBank = std::array<Palette, 16>;

// Sixteen compact, hand-balanced ramps. The midpoint gives each scene a
// deliberate dark-to-colour-to-light progression without runtime blending.
constexpr RGB8 kStops[16][3] = {
    {{1, 5, 17}, {0, 122, 160}, {189, 252, 231}},
    {{10, 1, 26}, {132, 30, 190}, {255, 190, 230}},
    {{1, 12, 4}, {73, 175, 38}, {240, 255, 115}},
    {{22, 3, 1}, {208, 54, 12}, {255, 226, 117}},
    {{1, 7, 25}, {27, 88, 196}, {170, 239, 255}},
    {{12, 4, 18}, {155, 66, 42}, {255, 210, 139}},
    {{1, 16, 12}, {0, 160, 103}, {177, 255, 197}},
    {{19, 1, 3}, {179, 24, 34}, {255, 190, 69}},
    {{0, 8, 17}, {10, 102, 138}, {114, 237, 255}},
    {{18, 1, 32}, {188, 25, 148}, {255, 143, 208}},
    {{20, 8, 1}, {186, 112, 18}, {255, 241, 138}},
    {{0, 2, 22}, {41, 87, 215}, {183, 233, 255}},
    {{20, 2, 14}, {196, 77, 86}, {255, 228, 181}},
    {{0, 12, 18}, {0, 194, 177}, {241, 84, 236}},
    {{13, 7, 4}, {136, 101, 75}, {245, 226, 186}},
    {{2, 13, 31}, {84, 175, 216}, {248, 255, 247}}
};

constexpr uint8_t mix7(uint8_t a, uint8_t b, unsigned t) {
    return static_cast<uint8_t>((static_cast<unsigned>(a) * (7U - t) +
                                 static_cast<unsigned>(b) * t + 3U) / 7U);
}

constexpr uint16_t pack565(RGB8 c) {
    return static_cast<uint16_t>(((static_cast<uint16_t>(c.r) >> 3U) << 11U) |
                                 ((static_cast<uint16_t>(c.g) >> 2U) << 5U) |
                                 (static_cast<uint16_t>(c.b) >> 3U));
}

constexpr PaletteBank makePalettes() {
    PaletteBank bank{};
    for (unsigned p = 0; p < bank.size(); ++p) {
        for (unsigned i = 0; i < 16; ++i) {
            const unsigned segment = i < 8U ? 0U : 1U;
            const unsigned local = i < 8U ? i : i - 8U;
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
constexpr uint8_t kMaterialPalettes[13][4] = {
    {14, 10, 13, 5}, {11, 15, 14, 5}, {3, 7, 10, 5}, {2, 6, 13, 9},
    {8, 0, 15, 4}, {15, 14, 11, 4}, {7, 3, 5, 10}, {1, 13, 4, 2},
    {15, 11, 14, 8}, {4, 1, 15, 10}, {6, 2, 5, 8}, {12, 13, 6, 9},
    {8, 0, 4, 13}
};

inline uint8_t tri4(uint32_t phase) {
    const uint32_t p = phase & 255U;
    const uint32_t reflect = 0U - (p >> 7U);
    return static_cast<uint8_t>(((p ^ reflect) >> 3U) & 15U);
}

inline uint8_t saw4(uint32_t phase) {
    return static_cast<uint8_t>((phase >> 4U) & 15U);
}

inline uint16_t color(unsigned palette, uint32_t index) {
    return kPalettes[palette & 15U][index & 15U];
}

inline uint32_t absDistance(int a, int b) {
    const uint32_t bits = static_cast<uint32_t>(static_cast<int32_t>(a - b));
    const uint32_t sign = 0U - (bits >> 31U);
    return (bits ^ sign) - sign;
}

inline uint32_t max32(uint32_t a, uint32_t b) { return a > b ? a : b; }
inline uint32_t min32(uint32_t a, uint32_t b) { return a < b ? a : b; }

inline uint32_t hash2(uint32_t x, uint32_t y) {
    uint32_t value = x * 0x45d9f3bU ^ y * 0x119de1f3U;
    value ^= value >> 13U;
    value *= 0x27d4eb2dU;
    return value ^ (value >> 16U);
}

template <unsigned Scene>
void renderScene(uint16_t* dst, int x, int y, int w, int h, uint32_t tick) {
    constexpr unsigned family = Scene >> 3U;
    constexpr unsigned variant = Scene & 7U;
    constexpr unsigned palette = (Scene * 7U + Scene / 9U) & 15U;
    const uint32_t t = tick;

    for (int row = 0; row < h; ++row) {
        const int v = y + row;
        const uint32_t yy = static_cast<uint32_t>(v);
        uint16_t* out = dst + row * w;

        for (int col = 0; col < w; ++col) {
            const int u = x + col;
            const uint32_t xx = static_cast<uint32_t>(u);
            uint32_t index = 0;

            if constexpr (family == 0U) { // Aurora curtains: long, bent colour veils.
                const uint32_t axis = (variant & 1U) ? yy : xx;
                const uint32_t cross = (variant & 1U) ? xx : yy;
                const uint32_t swell = tri4(cross * (2U + (variant & 3U)) +
                                             t * (1U + (variant >> 1U)));
                const uint32_t phase = axis * (2U + (variant >> 1U)) +
                                       cross * (1U + (variant & 1U)) +
                                       t * (1U + (variant & 3U));
                const uint32_t veil = tri4(phase + (swell << (2U + (variant & 1U))));
                const uint32_t thread = ((axis + (swell << (2U + (variant & 1U)))) >>
                                         (3U + (variant >> 2U))) & 3U;
                index = veil + (tri4(phase * 3U - t) >> 1U) + thread + (swell >> 2U);
            } else if constexpr (family == 1U) { // Curved ribbons: bowed, layered streams.
                const int axis = (variant & 1U) ? (u - 158 - static_cast<int>(variant * 9U))
                                                 : (v - 119 - static_cast<int>(variant * 5U));
                const uint32_t magnitude = absDistance(axis, 0);
                uint32_t curve = static_cast<uint32_t>(axis * axis) >> (3U + (variant & 1U));
                if constexpr (variant & 2U) curve += magnitude * (1U + (variant & 3U));
                const uint32_t cross = (variant & 1U) ? yy : xx;
                const uint32_t bend = tri4(cross * (2U + (variant % 3U)) + t * 2U);
                const uint32_t ribbon = tri4(cross * (3U + (variant & 3U)) +
                                              (curve >> (1U + (variant & 1U))) + t * (1U + (variant & 1U)));
                const uint32_t edge = (curve >> (3U + (variant >> 2U))) & 3U;
                index = bend + (ribbon >> 1U) + edge * 2U + (tri4(curve + t) >> 2U);
            } else if constexpr (family == 2U) { // Neon city: lit windows in hashed tower blocks.
                constexpr unsigned shift = 3U + (variant & 1U);
                constexpr uint32_t mask = (1U << shift) - 1U;
                const uint32_t cx = (variant & 4U) ? ((xx + yy) >> shift) : (xx >> shift);
                const uint32_t cy = (variant & 4U) ? ((yy + 320U - xx) >> shift) : (yy >> shift);
                const uint32_t lx = (variant & 4U) ? ((xx + yy) & mask) : (xx & mask);
                const uint32_t ly = (variant & 4U) ? ((yy + 320U - xx) & mask) : (yy & mask);
                const uint32_t tower = hash2(cx + (t >> 5U), cy + variant * 19U);
                const uint32_t top = 52U + ((tower >> 6U) & 79U);
                const uint32_t inBuilding = static_cast<uint32_t>(yy >= top && yy < 232U);
                const uint32_t rim = static_cast<uint32_t>(lx == 0U || lx == mask || ly == 0U);
                const uint32_t window = ((lx >> (1U + (variant & 1U))) + (ly >> 1U) +
                                         (tower >> (variant & 3U)) + (t >> 5U)) &
                                        ((variant & 2U) ? 3U : 7U);
                const uint32_t lit = static_cast<uint32_t>(window == 0U ||
                                      ((tower >> 3U) & 3U) == (window & 3U));
                const uint32_t sky = tri4(xx * (1U + (variant & 3U)) + yy * 2U + t);
                if (inBuilding) index = rim ? (3U + ((tower >> 12U) & 3U))
                                             : (lit ? (10U + ((tower >> 17U) & 5U))
                                                    : (4U + ((yy >> 4U) & 3U)));
                else index = 1U + (sky >> 1U) + ((yy + (t >> 3U)) >> 5U & 1U);
            } else if constexpr (family == 3U) { // Organic mosaics: seeded reefs and mineral blooms.
                constexpr unsigned shift = 4U + (variant & 1U);
                constexpr uint32_t mask = (1U << shift) - 1U;
                const uint32_t px = xx + (t >> (2U + (variant & 1U)));
                const uint32_t py = yy + (t >> (3U + (variant & 1U)));
                const uint32_t cellX = px >> shift;
                const uint32_t cellY = py >> shift;
                const uint32_t lx = px & mask;
                const uint32_t ly = py & mask;
                const uint32_t seed = hash2(cellX + variant * 13U, cellY + (variant << 4U));
                const int cx = static_cast<int>((seed >> 4U) & mask);
                const int cy = static_cast<int>((seed >> 12U) & mask);
                const uint32_t dx = absDistance(static_cast<int>(lx), cx);
                const uint32_t dy = absDistance(static_cast<int>(ly), cy);
                uint32_t dist = 0;
                if constexpr ((variant & 3U) == 0U) dist = dx + dy;
                else if constexpr ((variant & 3U) == 1U) dist = max32(dx, dy) + (min32(dx, dy) >> 1U);
                else if constexpr ((variant & 3U) == 2U) dist = (dx * dx + dy * dy) >> 2U;
                else dist = (dx + (dy << 1U) + ((seed >> 20U) & 7U)) >> 1U;
                const uint32_t radius = 4U + ((seed >> 24U) & (mask >> 1U));
                const uint32_t moving = tri4(dist * (2U + (variant & 3U)) + seed + t * 2U);
                const uint32_t outside = tri4((lx * (2U + (variant & 1U)) + ly * 3U) + seed + t);
                index = dist < radius ? (7U + ((seed >> 16U) & 3U) + (moving >> 2U) +
                                           ((radius - dist) >> 2U))
                                      : (outside >> 1U) + ((seed >> 29U) & 3U);
            } else if constexpr (family == 4U) { // Rosettes: off-centre rings with rotating spokes.
                const int cx = 48 + static_cast<int>(variant * 31U);
                const int cy = 34 + static_cast<int>(variant * 23U);
                const int dx = u - cx;
                const int dy = v - cy;
                const uint32_t ax = absDistance(dx, 0);
                const uint32_t ay = absDistance(dy, 0);
                const uint32_t hi = max32(ax, ay);
                const uint32_t lo = min32(ax, ay);
                const uint32_t norm = (variant & 1U) ? (hi + (lo >> 1U)) : (ax + ay);
                const uint32_t ring = tri4(norm * (2U + (variant & 3U)) + t * 2U);
                const uint32_t angle = tri4(static_cast<uint32_t>(dx * (3 + static_cast<int>(variant)) +
                                                                    dy * (5 - static_cast<int>(variant & 3U))) + t * 3U);
                const uint32_t petal = ((ax + ay * (1U + (variant & 3U)) + (t >> 1U)) >>
                                        (3U + (variant >> 2U))) & 3U;
                const uint32_t core = static_cast<uint32_t>((ax < 5U + variant) && (ay < 5U + variant));
                index = ring + (angle >> 1U) + (petal << 1U) + (core << 2U);
            } else if constexpr (family == 5U) { // Landscapes: terraced ridges, deltas and glacial shores.
                const uint32_t ridgeA = tri4(xx * (2U + (variant & 3U)) + t * (1U + (variant & 1U)));
                const uint32_t ridgeB = tri4(xx * (5U + (variant >> 1U)) - t * 2U + (ridgeA << 2U));
                const uint32_t ridge = 54U + ridgeA * (2U + (variant & 1U)) + (ridgeB >> 1U);
                const uint32_t river = 112U + tri4(xx * (2U + (variant & 3U)) - t) * 2U +
                                       (tri4(xx * 7U + t * 2U) >> 1U);
                if (yy < ridge) {
                    const uint32_t sky = tri4(xx + yy * (2U + (variant & 1U)) + t);
                    index = 1U + (sky >> 1U) + ((yy + (t >> 3U)) >> 5U & 1U);
                } else {
                    const uint32_t elevation = yy - ridge;
                    const uint32_t channel = absDistance(v, static_cast<int>(river));
                    const uint32_t terraces = (elevation >> (2U + (variant & 1U))) +
                                               ((ridgeA ^ ridgeB) >> 2U);
                    if (channel < 2U + (variant & 3U)) index = 9U + ((river + t) >> 3U & 5U);
                    else if (((elevation + (ridgeB >> 1U)) & ((1U << (2U + (variant & 1U))) - 1U)) == 0U)
                        index = 5U + (terraces & 7U);
                    else index = 3U + (terraces & 5U) + (tri4(elevation + t) >> 2U);
                }
            } else if constexpr (family == 6U) { // Moire cloth: diagonals warp and cross like woven threads.
                const uint32_t a = xx * (2U + (variant & 3U)) + yy * (3U + (variant >> 1U)) + t * 2U;
                const uint32_t b = xx * (5U + (variant & 1U)) - yy * (2U + (variant & 3U)) - t;
                const uint32_t ca = tri4(a);
                const uint32_t cb = tri4(b);
                const uint32_t fold = tri4(a + (cb << (2U + (variant & 3U))));
                const uint32_t over = ((xx * (variant + 1U) + yy * (variant + 3U) + (t >> 1U)) >>
                                       (2U + (variant & 1U))) & 3U;
                const uint32_t selvedge = ((xx >> (3U + (variant & 1U))) ^
                                           (yy >> (2U + (variant & 1U)))) & 1U;
                index = fold + (ca >> 1U) + (cb >> 2U) + (over << 1U) + (selvedge << 2U);
            } else if constexpr (family == 7U) { // Tesserae: triangular, hexagonal and stepped stonework.
                constexpr unsigned shift = 3U + (variant & 1U);
                constexpr uint32_t mask = (1U << shift) - 1U;
                const uint32_t rowBand = yy >> shift;
                const uint32_t stagger = (variant & 1U) ? ((rowBand & 1U) << (shift - 1U)) : 0U;
                const uint32_t tx = (xx + stagger) >> shift;
                const uint32_t ty = rowBand;
                const uint32_t lx = (xx + stagger) & mask;
                const uint32_t ly = yy & mask;
                const uint32_t dx = absDistance(static_cast<int>(lx), static_cast<int>(mask >> 1U));
                const uint32_t dy = absDistance(static_cast<int>(ly), static_cast<int>(mask >> 1U));
                uint32_t shape = 0;
                if constexpr ((variant & 3U) == 0U) shape = dx + dy;
                else if constexpr ((variant & 3U) == 1U) shape = max32(dx, dy) + (min32(dx, dy) >> 1U);
                else if constexpr ((variant & 3U) == 2U) shape = (dx * 2U + dy + ((tx ^ ty) & 3U)) >> 1U;
                else shape = absDistance(static_cast<int>(lx), static_cast<int>(ly));
                const uint32_t tile = (tx * (3U + (variant & 3U))) ^ (ty * (5U + (variant >> 1U))) ^
                                      ((tx + ty) >> (1U + (variant & 1U)));
                const uint32_t grout = static_cast<uint32_t>(lx == 0U || ly == 0U ||
                                      (((lx + ly + variant) & (mask >> 1U)) == 0U && (variant & 4U)));
                index = (tile & 7U) + ((shape + (t >> 2U)) >> (1U + (variant & 1U))) +
                        (grout << 2U) + (tri4(tile + shape + t) >> 2U);
            } else if constexpr (family == 8U) { // Stardust: sparse moving sparks over a deep field.
                constexpr unsigned shift = 4U + (variant & 1U);
                constexpr uint32_t mask = (1U << shift) - 1U;
                const uint32_t px = xx + (t >> (3U + (variant & 1U)));
                const uint32_t py = yy - (t >> (4U + (variant & 1U)));
                const uint32_t cellX = px >> shift;
                const uint32_t cellY = py >> shift;
                const uint32_t lx = px & mask;
                const uint32_t ly = py & mask;
                const uint32_t seed = hash2(cellX + (variant << 3U), cellY + variant * 17U);
                const int sx = static_cast<int>((seed >> 5U) & mask);
                const int sy = static_cast<int>((seed >> 13U) & mask);
                const uint32_t dx = absDistance(static_cast<int>(lx), sx);
                const uint32_t dy = absDistance(static_cast<int>(ly), sy);
                const uint32_t trail = (variant & 2U) ? (dx + (dy << 1U)) : (dy + (dx >> 1U));
                const uint32_t pulse = tri4(trail * (2U + (variant & 3U)) + seed + t * 3U);
                const uint32_t distant = tri4(xx * (1U + (variant & 1U)) + yy * 2U + t);
                const uint32_t glint = static_cast<uint32_t>((dx + dy) <= (2U + (variant & 3U)));
                index = glint ? (9U + (pulse >> 1U) + ((seed >> 29U) & 3U))
                              : (1U + (distant >> 2U) + ((seed >> 30U) & 1U));
            } else if constexpr (family == 9U) { // Filaments: luminous oscilloscope curves cross in motion.
                const uint32_t bendA = tri4(yy * (2U + (variant & 3U)) + t * 2U);
                const uint32_t bendB = tri4(xx * (3U + (variant >> 1U)) - t * 3U);
                const uint32_t waveA = (variant & 1U)
                    ? saw4(xx * (2U + (variant & 3U)) + (bendA << 3U) + t)
                    : tri4(xx * (2U + (variant & 3U)) + (bendA << 3U) + t);
                const uint32_t waveB = (variant & 2U)
                    ? saw4(yy * (3U + (variant >> 1U)) + (bendB << 3U) - t * 2U)
                    : tri4(yy * (3U + (variant >> 1U)) + (bendB << 3U) - t * 2U);
                const uint32_t targetA = 6U + (variant & 3U);
                const uint32_t targetB = 7U + ((variant >> 1U) & 3U);
                const uint32_t distanceA = absDistance(static_cast<int>(waveA), static_cast<int>(targetA));
                const uint32_t distanceB = absDistance(static_cast<int>(waveB), static_cast<int>(targetB));
                const uint32_t crossing = static_cast<uint32_t>(distanceA < 2U && distanceB < 3U);
                const uint32_t filament = tri4(distanceA * 5U + distanceB * 3U + t);
                index = filament + (crossing << 3U) + (waveA >> 2U) + (waveB >> 3U);
            } else if constexpr (family == 10U) { // Boolean gardens: animated XOR, Gray and parity fields.
                const uint32_t bx = (xx + t * (1U + (variant & 3U))) >> (2U + (variant & 1U));
                const uint32_t by = (yy + (t >> (1U + (variant & 1U)))) >>
                                    (2U + ((variant >> 1U) & 1U));
                uint32_t code = 0;
                if constexpr ((variant & 3U) == 0U) code = bx ^ (by * (3U + (variant >> 2U))) ^ (bx >> 2U);
                else if constexpr ((variant & 3U) == 1U) code = (bx & (by * 5U)) ^ ((bx | by) >> 1U);
                else if constexpr ((variant & 3U) == 2U) code = (bx ^ (bx >> 1U)) + (by ^ (by >> 2U));
                else code = (bx * (by | 1U)) ^ (by << (1U + (variant >> 2U))) ^ (bx >> 3U);
                const uint32_t fold = (code ^ (code >> (2U + (variant & 1U))) ^
                                       (code >> (5U + (variant & 3U)))) & 15U;
                const uint32_t wash = tri4(xx * 3U + yy * (2U + (variant & 1U)) + t * 2U);
                index = fold + (wash >> (1U + (variant & 1U))) + ((code >> 7U) & 3U);
            } else { // Perspective vaults: converging floor lanes, ribs and a luminous horizon.
                const uint32_t horizon = 48U + variant * 8U;
                const uint32_t below = yy > horizon ? yy - horizon : 0U;
                const uint32_t depth = below >> (3U + (variant & 1U));
                const uint32_t dx = absDistance(u, 160);
                const uint32_t perspectiveShift = 1U + min32(4U, depth >> (1U + (variant & 1U)));
                const uint32_t ray = (dx >> perspectiveShift) + (depth >> 1U) + (t >> 2U);
                const uint32_t floor = ((below + (t >> 1U)) >> (1U + min32(3U, depth >> 2U))) & 7U;
                const uint32_t rib = ((dx >> (3U + min32(3U, depth >> 2U))) ^ (ray >> 2U)) & 3U;
                const uint32_t side = static_cast<uint32_t>(dx > 112U - min32(96U, below));
                const uint32_t sky = tri4(xx + yy * (2U + (variant & 1U)) + t);
                if (below == 0U) index = 1U + (sky >> 1U) + ((ray >> 2U) & 3U);
                else index = 4U + floor + (tri4(ray * (2U + (variant & 3U))) >> 2U) +
                             (rib << 1U) + (side << 2U);
            }

            out[col] = color(palette, index);
        }
    }
}

// The extended catalog keeps each effect kernel specialized at compile time,
// while 32 parameter combinations per material vary orientation, profile,
// spatial scale and motion independently.
template <unsigned Scene>
void renderExtendedScene(uint16_t* dst, int x, int y, int w, int h, uint32_t tick) {
    constexpr unsigned material = (Scene - 96U) >> 5U;
    constexpr unsigned variant = (Scene - 96U) & 31U;
    constexpr unsigned orientation = variant & 1U;
    constexpr unsigned form = (variant >> 1U) & 1U;
    constexpr unsigned detail = (variant >> 2U) & 3U;
    constexpr unsigned speed = 1U + (variant >> 4U);
    constexpr unsigned palette = kMaterialPalettes[material][detail];
    const uint32_t t = tick;

    for (int row = 0; row < h; ++row) {
        const int v = y + row;
        const uint32_t yy = static_cast<uint32_t>(v);
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const int u = x + col;
            const uint32_t xx = static_cast<uint32_t>(u);
            uint32_t index = 0;

            if constexpr (material == 0U) { // Liquid marble: nested, warped mineral veins.
                const uint32_t axis = orientation ? yy : xx;
                const uint32_t cross = orientation ? xx : yy;
                const uint32_t broad = tri4(cross * (2U + detail) + t * speed);
                const uint32_t fold = tri4(axis * (3U + detail) + cross * (1U + form) + t * 2U);
                const uint32_t knot = tri4(axis * (1U + detail) - cross * (2U + detail) +
                                           (broad << (3U + form)) + t * speed);
                const uint32_t vein = absDistance(static_cast<int>(fold), static_cast<int>(knot));
                index = broad + (fold >> 1U) + (tri4(vein * (4U + detail) + t) << 1U) +
                        ((knot + fold) >> (2U + form));
            } else if constexpr (material == 1U) { // Smoke: stacked billows that rise and curl.
                const uint32_t height = orientation ? xx : (239U - yy);
                const uint32_t lateral = orientation ? yy : xx;
                const uint32_t drift = tri4(height * (2U + detail) + t * speed);
                const uint32_t eddy = tri4(height * (5U + form) - t * (1U + speed));
                const int center = 160 + (static_cast<int>(drift) - 8) * (3 + static_cast<int>(detail)) +
                                   (static_cast<int>(eddy) - 8) * (1 + static_cast<int>(form));
                const uint32_t edge = absDistance(static_cast<int>(lateral), center);
                const uint32_t width = 10U + (tri4(height * (3U + form) + t) >> 1U) + detail * 4U;
                const uint32_t billow = tri4(edge * (2U + detail) + height * 2U + t * speed);
                const uint32_t density = tri4(height * 2U + (billow << 2U) + t);
                index = edge < width ? (8U + (billow >> 1U) + ((width - edge) >> 2U) + (density >> 2U))
                                     : (1U + (tri4(edge + height + t) >> 3U) + (density >> 3U));
            } else if constexpr (material == 2U) { // Fire: rising tongues with scalloped bright edges.
                const uint32_t height = orientation ? xx : (239U - yy);
                const uint32_t across = orientation ? yy : xx;
                const uint32_t licks = tri4(across * (2U + detail) + t * speed);
                const uint32_t tongue = tri4(height * (3U + detail) + (licks << (3U + form)) + t * 2U);
                const uint32_t tip = tri4(height * (5U + form) - across * (1U + detail) - t * speed);
                const int center = 160 + (static_cast<int>(tongue) - 8) * (4 + static_cast<int>(detail));
                const uint32_t edge = absDistance(static_cast<int>(across), center);
                const uint32_t width = 40U - min32(28U, height >> (2U + (detail & 1U))) + (licks >> 2U);
                const uint32_t heat = 15U - min32(12U, height >> 4U);
                index = edge < width ? (heat + (tip >> 1U) + (tongue >> 2U) +
                                         ((width - edge) >> (2U + form)))
                                     : (1U + (tri4(across + height + t) >> 2U));
            } else if constexpr (material == 3U) { // Acid: broad amoeboid pools with luminous contours.
                const uint32_t along = orientation ? yy : xx;
                const uint32_t across = orientation ? xx : yy;
                const uint32_t a = tri4(along * (2U + detail) + across * (3U + form) + t * speed);
                const uint32_t b = tri4(along * (5U + form) - across * (2U + detail) - t * 2U);
                const uint32_t pool = tri4(a * (2U + form) + (b << (3U + detail)) + t);
                const uint32_t rim = absDistance(static_cast<int>(pool), static_cast<int>(7U + detail));
                const uint32_t bubbles = ((xx >> (3U + detail)) ^ (yy >> (2U + detail)) ^
                                          (pool >> 1U) ^ (t >> 3U)) & 3U;
                index = (pool >> 1U) + (a >> 2U) + (b >> 3U) +
                        ((rim < 2U + form) ? 7U : 0U) + (bubbles << 1U);
            } else if constexpr (material == 4U) { // Water: refracted caustic ribbons and broad wave sheets.
                const uint32_t axis = orientation ? yy : xx;
                const uint32_t cross = orientation ? xx : yy;
                const uint32_t swell = tri4(cross * (2U + detail) + t * speed);
                const uint32_t wave = tri4(axis * (3U + detail) + (swell << (3U + form)) + t * 2U);
                const uint32_t second = tri4(axis * (5U + form) - cross * (1U + detail) - t * speed);
                const uint32_t caustic = absDistance(static_cast<int>(wave), static_cast<int>(second));
                const uint32_t glint = static_cast<uint32_t>(caustic < 2U + form);
                const uint32_t shelf = ((axis + (swell << (2U + form))) >> (3U + detail)) & 3U;
                index = (wave >> 1U) + (second >> 2U) + shelf + (glint << 3U) + (swell >> 2U);
            } else if constexpr (material == 5U) { // Mercury: dark liquid metal cut by moving specular arcs.
                const int axis = orientation ? (u - 160) : (v - 120);
                const uint32_t magnitude = absDistance(axis, 0);
                const uint32_t curve = static_cast<uint32_t>(axis * axis) >> (2U + detail);
                const uint32_t cross = orientation ? yy : xx;
                const uint32_t lobe = tri4(curve + cross * (2U + detail) + t * speed);
                const uint32_t mirror = tri4(curve * (1U + form) - cross * (3U + form) - t * 2U);
                const uint32_t shine = absDistance(static_cast<int>(lobe), static_cast<int>(7U + form * 2U));
                const uint32_t glint = static_cast<uint32_t>(shine < 2U + form);
                index = (mirror >> 1U) + (lobe >> 2U) + ((magnitude >> (3U + detail)) & 3U) +
                        (glint << 3U) + (tri4(shine * 4U + t) >> 2U);
            } else if constexpr (material == 6U) { // Lava: slow molten plates split by glowing cell cracks.
                constexpr unsigned shift = 4U + detail;
                constexpr uint32_t mask = (1U << shift) - 1U;
                const uint32_t px = orientation ? (xx + (yy >> (2U + detail)) + (t >> (4U + speed)))
                                                : (xx + (t >> (4U + speed)));
                const uint32_t py = orientation ? (yy + (t >> (5U + speed)))
                                                : (yy + (xx >> (2U + detail)) + (t >> (5U + speed)));
                const uint32_t cellX = px >> shift;
                const uint32_t cellY = py >> shift;
                const uint32_t lx = px & mask;
                const uint32_t ly = py & mask;
                const uint32_t seed = hash2(cellX + (form << 3U), cellY + detail * 13U);
                const uint32_t edgeX = absDistance(static_cast<int>(lx), static_cast<int>((seed >> 5U) & mask));
                const uint32_t edgeY = absDistance(static_cast<int>(ly), static_cast<int>((seed >> 13U) & mask));
                const uint32_t crack = min32(edgeX, edgeY);
                const uint32_t plate = tri4((cellX * 7U + cellY * 5U) + (seed >> 21U) + t * speed);
                index = crack < 1U + form ? 13U + ((seed >> 28U) & 3U)
                                          : 3U + plate + ((edgeX + edgeY + (t >> 2U)) >> (3U + detail));
            } else if constexpr (material == 7U) { // Wire storm: angled traces and random circuit junctions.
                constexpr unsigned shift = 3U + detail;
                constexpr uint32_t mask = (1U << shift) - 1U;
                const uint32_t px = xx + (orientation ? yy >> 2U : 0U);
                const uint32_t py = yy + (orientation ? 0U : xx >> 2U);
                const uint32_t cx = px >> shift;
                const uint32_t cy = py >> shift;
                const uint32_t lx = px & mask;
                const uint32_t ly = py & mask;
                const uint32_t seed = hash2(cx + (t >> (4U + speed)), cy + form * 29U);
                const uint32_t laneX = (seed >> 7U) & mask;
                const uint32_t laneY = (seed >> 15U) & mask;
                const uint32_t traceX = absDistance(static_cast<int>(lx), static_cast<int>(laneX));
                const uint32_t traceY = absDistance(static_cast<int>(ly), static_cast<int>(laneY));
                const uint32_t pulse = tri4(seed + t * (1U + speed) + (cx ^ cy));
                const uint32_t junction = static_cast<uint32_t>(traceX <= 1U && traceY <= 1U);
                const uint32_t trace = static_cast<uint32_t>(traceX <= form && ((seed >> 2U) & 1U)) |
                                       static_cast<uint32_t>(traceY <= form && ((seed >> 3U) & 1U));
                index = trace ? (6U + (pulse >> 1U) + (junction << 3U))
                              : (tri4(xx * 2U + yy + t) >> 2U) + ((seed >> 29U) & 3U);
            } else if constexpr (material == 8U) { // Cloud continents: layered low-frequency vapor fields.
                const uint32_t axis = orientation ? yy : xx;
                const uint32_t cross = orientation ? xx : yy;
                const uint32_t coarse = tri4((axis >> (2U + detail)) * (2U + form) +
                                             (cross >> (3U + detail)) * 3U + t * speed);
                const uint32_t middle = tri4((axis >> (1U + detail)) * (3U + form) -
                                             (cross >> (2U + detail)) * (2U + detail) - t);
                const uint32_t fine = tri4(axis * (1U + form) + cross * (1U + detail) + t * 2U);
                const uint32_t density = coarse + (middle >> 1U) + (fine >> 2U);
                const uint32_t edge = absDistance(static_cast<int>(density), static_cast<int>(8U + detail));
                const uint32_t cloud = static_cast<uint32_t>(density > 6U + detail);
                index = cloud ? (7U + (density >> 1U) + (edge < 2U ? 4U : 0U))
                              : (1U + (fine >> 2U) + (coarse >> 2U));
            } else if constexpr (material == 9U) { // Crystal fracture: sharp facets and luminous fault lines.
                constexpr unsigned shift = 4U + detail;
                constexpr uint32_t mask = (1U << shift) - 1U;
                const uint32_t px = orientation ? xx + (yy >> 1U) : xx;
                const uint32_t py = orientation ? yy : yy + (xx >> 1U);
                const uint32_t cx = px >> shift;
                const uint32_t cy = py >> shift;
                const uint32_t lx = px & mask;
                const uint32_t ly = py & mask;
                const uint32_t seed = hash2(cx + detail * 7U, cy + form * 31U);
                const uint32_t planeA = (lx * (2U + form) + ly * (1U + detail) + (seed >> 8U)) >> (2U + form);
                const uint32_t planeB = (lx * (1U + detail) - ly * (2U + form) + (seed >> 15U)) >> (2U + form);
                const uint32_t facet = (planeA ^ planeB ^ (seed >> 22U)) & 7U;
                const uint32_t seam = static_cast<uint32_t>(((planeA + planeB + t * speed + (t >> 1U)) & 7U) == 0U);
                index = 4U + facet + ((seed >> 28U) & 3U) + (seam << 3U);
            } else if constexpr (material == 10U) { // Dendrite garden: recursive-looking branching growth.
                constexpr unsigned shift = 3U + detail;
                constexpr uint32_t mask = (1U << shift) - 1U;
                const uint32_t gx = (xx + (t >> (4U + speed))) >> shift;
                const uint32_t gy = (yy + (t >> (5U + speed))) >> shift;
                const uint32_t lx = (xx + (t >> (4U + speed))) & mask;
                const uint32_t ly = (yy + (t >> (5U + speed))) & mask;
                const uint32_t seed = hash2(gx + form * 11U, gy + orientation * 23U);
                const uint32_t trunk = absDistance(static_cast<int>(lx), static_cast<int>((seed >> 4U) & mask));
                const uint32_t branch = absDistance(static_cast<int>((lx + ly * (1U + form) +
                                                       (seed >> 12U)) & mask), static_cast<int>(mask >> 1U));
                const uint32_t levels = (ly >> (1U + (detail & 1U))) ^ (seed >> 20U);
                const uint32_t vein = static_cast<uint32_t>(trunk <= 1U + form ||
                                      (branch <= 1U && (levels & 3U) == 0U));
                const uint32_t bloom = tri4(seed + lx * 3U + ly * 5U + t * speed);
                index = vein ? (9U + (bloom >> 1U) + ((levels >> 2U) & 3U))
                             : (2U + ((seed >> 28U) & 3U) + (bloom >> 3U));
            } else if constexpr (material == 11U) { // Coral reef: branching polyps over a tiled seabed.
                constexpr unsigned shift = 4U + detail;
                constexpr uint32_t mask = (1U << shift) - 1U;
                const uint32_t cx = (xx + (orientation ? yy >> 2U : 0U)) >> shift;
                const uint32_t cy = (yy + (orientation ? 0U : xx >> 2U)) >> shift;
                const uint32_t lx = (xx + (orientation ? yy >> 2U : 0U)) & mask;
                const uint32_t ly = (yy + (orientation ? 0U : xx >> 2U)) & mask;
                const uint32_t seed = hash2(cx + form * 17U, cy + detail * 31U);
                const uint32_t centerX = (seed >> 5U) & mask;
                const uint32_t centerY = (seed >> 13U) & mask;
                const uint32_t dx = absDistance(static_cast<int>(lx), static_cast<int>(centerX));
                const uint32_t dy = absDistance(static_cast<int>(ly), static_cast<int>(centerY));
                const uint32_t trunk = min32(dx, dy);
                const uint32_t arm = (dx + dy + ((seed >> 20U) & 7U)) & (mask >> 1U);
                const uint32_t branch = static_cast<uint32_t>(trunk <= 1U + form && arm < (mask >> 2U));
                const uint32_t polyp = tri4(dx * 3U + dy * 5U + seed + t * speed);
                index = branch ? (8U + (polyp >> 1U) + ((seed >> 28U) & 3U))
                               : (2U + ((seed >> 25U) & 3U) + (tri4(lx * 2U + ly + t) >> 2U));
            } else { // Cellular surf: sliding Boolean cells dissolve into broad moving water bands.
                constexpr unsigned shift = 3U + detail;
                const uint32_t px = orientation ? (xx + (yy >> (2U + detail)) + (t >> (3U + speed)))
                                                : (xx + (t >> (3U + speed)));
                const uint32_t py = orientation ? (yy + (t >> (4U + speed)))
                                                : (yy + (xx >> (2U + detail)) + (t >> (4U + speed)));
                const uint32_t cx = px >> shift;
                const uint32_t cy = py >> shift;
                const uint32_t lx = px & ((1U << shift) - 1U);
                const uint32_t ly = py & ((1U << shift) - 1U);
                const uint32_t seed = hash2(cx + (t >> (5U + speed)), cy + form * 37U);
                const uint32_t bit = (lx * (2U + form) + ly * (3U + detail) + (seed >> 8U) + (t >> 2U)) & 31U;
                const uint32_t alive = (seed >> bit) & 1U;
                const uint32_t wave = tri4(xx * (2U + detail) + yy * (3U + form) + t * speed);
                const uint32_t contour = ((lx ^ ly ^ (seed >> 20U)) >> (1U + (detail & 1U))) & 3U;
                index = alive ? (7U + (wave >> 1U) + contour)
                              : (1U + (wave >> 2U) + ((seed >> 29U) & 3U));
            }
            out[col] = color(palette, index);
        }
    }
}

constexpr const char* kExtendedBases[13] = {
    "liquid-marble", "smoke-veil", "fire-crest", "acid-current",
    "water-caustic", "mercury-sheen", "lava-talus", "wire-storm",
    "cloud-continent", "crystal-fracture", "dendrite-garden", "coral-reef",
    "cellular-surf"
};
constexpr const char* kOrientationNames[2] = {"wide", "upright"};
constexpr const char* kFormNames[2] = {"soft", "faceted"};
constexpr const char* kDetailNames[4] = {"fine", "medium", "broad", "dense"};
constexpr const char* kMotionNames[2] = {"slow", "quick"};

constexpr void appendName(std::array<char, 48>* out, std::size_t* length, const char* text) {
    for (std::size_t i = 0; text[i] != '\0'; ++i) (*out)[(*length)++] = text[i];
}

constexpr std::array<std::array<char, 48>, 416> makeExtendedNames() {
    std::array<std::array<char, 48>, 416> result{};
    for (unsigned material = 0; material < 13U; ++material) {
        for (unsigned variant = 0; variant < 32U; ++variant) {
            const unsigned index = material * 32U + variant;
            std::size_t length = 0;
            appendName(&result[index], &length, kExtendedBases[material]);
            result[index][length++] = '-';
            appendName(&result[index], &length, kOrientationNames[variant & 1U]);
            result[index][length++] = '-';
            appendName(&result[index], &length, kFormNames[(variant >> 1U) & 1U]);
            result[index][length++] = '-';
            appendName(&result[index], &length, kDetailNames[(variant >> 2U) & 3U]);
            result[index][length++] = '-';
            appendName(&result[index], &length, kMotionNames[(variant >> 4U) & 1U]);
        }
    }
    return result;
}

constexpr auto kExtendedNames = makeExtendedNames();

}  // namespace

void renderRetro29ArtPack(uint16_t* dst, int x, int y, int w, int h,
                          uint32_t tick, unsigned local_scene) {
    if (!dst || x < 0 || y < 0 || w <= 0 || h <= 0 || w > kWidth || h > kHeight ||
        x > kWidth - w || y > kHeight - h || local_scene >= kRetro29ArtPackCount) return;
    switch (local_scene) {
#define RETRO29_CASE(N) case N: renderScene<N>(dst, x, y, w, h, tick); break
        RETRO29_CASE(0); RETRO29_CASE(1); RETRO29_CASE(2); RETRO29_CASE(3);
        RETRO29_CASE(4); RETRO29_CASE(5); RETRO29_CASE(6); RETRO29_CASE(7);
        RETRO29_CASE(8); RETRO29_CASE(9); RETRO29_CASE(10); RETRO29_CASE(11);
        RETRO29_CASE(12); RETRO29_CASE(13); RETRO29_CASE(14); RETRO29_CASE(15);
        RETRO29_CASE(16); RETRO29_CASE(17); RETRO29_CASE(18); RETRO29_CASE(19);
        RETRO29_CASE(20); RETRO29_CASE(21); RETRO29_CASE(22); RETRO29_CASE(23);
        RETRO29_CASE(24); RETRO29_CASE(25); RETRO29_CASE(26); RETRO29_CASE(27);
        RETRO29_CASE(28); RETRO29_CASE(29); RETRO29_CASE(30); RETRO29_CASE(31);
        RETRO29_CASE(32); RETRO29_CASE(33); RETRO29_CASE(34); RETRO29_CASE(35);
        RETRO29_CASE(36); RETRO29_CASE(37); RETRO29_CASE(38); RETRO29_CASE(39);
        RETRO29_CASE(40); RETRO29_CASE(41); RETRO29_CASE(42); RETRO29_CASE(43);
        RETRO29_CASE(44); RETRO29_CASE(45); RETRO29_CASE(46); RETRO29_CASE(47);
        RETRO29_CASE(48); RETRO29_CASE(49); RETRO29_CASE(50); RETRO29_CASE(51);
        RETRO29_CASE(52); RETRO29_CASE(53); RETRO29_CASE(54); RETRO29_CASE(55);
        RETRO29_CASE(56); RETRO29_CASE(57); RETRO29_CASE(58); RETRO29_CASE(59);
        RETRO29_CASE(60); RETRO29_CASE(61); RETRO29_CASE(62); RETRO29_CASE(63);
        RETRO29_CASE(64); RETRO29_CASE(65); RETRO29_CASE(66); RETRO29_CASE(67);
        RETRO29_CASE(68); RETRO29_CASE(69); RETRO29_CASE(70); RETRO29_CASE(71);
        RETRO29_CASE(72); RETRO29_CASE(73); RETRO29_CASE(74); RETRO29_CASE(75);
        RETRO29_CASE(76); RETRO29_CASE(77); RETRO29_CASE(78); RETRO29_CASE(79);
        RETRO29_CASE(80); RETRO29_CASE(81); RETRO29_CASE(82); RETRO29_CASE(83);
        RETRO29_CASE(84); RETRO29_CASE(85); RETRO29_CASE(86); RETRO29_CASE(87);
        RETRO29_CASE(88); RETRO29_CASE(89); RETRO29_CASE(90); RETRO29_CASE(91);
        RETRO29_CASE(92); RETRO29_CASE(93); RETRO29_CASE(94); RETRO29_CASE(95);
#define RETRO29_EXT_CASE(N) case N: renderExtendedScene<N>(dst, x, y, w, h, tick); break
        RETRO29_EXT_CASE(96); RETRO29_EXT_CASE(97); RETRO29_EXT_CASE(98); RETRO29_EXT_CASE(99); RETRO29_EXT_CASE(100); RETRO29_EXT_CASE(101); RETRO29_EXT_CASE(102); RETRO29_EXT_CASE(103);
        RETRO29_EXT_CASE(104); RETRO29_EXT_CASE(105); RETRO29_EXT_CASE(106); RETRO29_EXT_CASE(107); RETRO29_EXT_CASE(108); RETRO29_EXT_CASE(109); RETRO29_EXT_CASE(110); RETRO29_EXT_CASE(111);
        RETRO29_EXT_CASE(112); RETRO29_EXT_CASE(113); RETRO29_EXT_CASE(114); RETRO29_EXT_CASE(115); RETRO29_EXT_CASE(116); RETRO29_EXT_CASE(117); RETRO29_EXT_CASE(118); RETRO29_EXT_CASE(119);
        RETRO29_EXT_CASE(120); RETRO29_EXT_CASE(121); RETRO29_EXT_CASE(122); RETRO29_EXT_CASE(123); RETRO29_EXT_CASE(124); RETRO29_EXT_CASE(125); RETRO29_EXT_CASE(126); RETRO29_EXT_CASE(127);
        RETRO29_EXT_CASE(128); RETRO29_EXT_CASE(129); RETRO29_EXT_CASE(130); RETRO29_EXT_CASE(131); RETRO29_EXT_CASE(132); RETRO29_EXT_CASE(133); RETRO29_EXT_CASE(134); RETRO29_EXT_CASE(135);
        RETRO29_EXT_CASE(136); RETRO29_EXT_CASE(137); RETRO29_EXT_CASE(138); RETRO29_EXT_CASE(139); RETRO29_EXT_CASE(140); RETRO29_EXT_CASE(141); RETRO29_EXT_CASE(142); RETRO29_EXT_CASE(143);
        RETRO29_EXT_CASE(144); RETRO29_EXT_CASE(145); RETRO29_EXT_CASE(146); RETRO29_EXT_CASE(147); RETRO29_EXT_CASE(148); RETRO29_EXT_CASE(149); RETRO29_EXT_CASE(150); RETRO29_EXT_CASE(151);
        RETRO29_EXT_CASE(152); RETRO29_EXT_CASE(153); RETRO29_EXT_CASE(154); RETRO29_EXT_CASE(155); RETRO29_EXT_CASE(156); RETRO29_EXT_CASE(157); RETRO29_EXT_CASE(158); RETRO29_EXT_CASE(159);
        RETRO29_EXT_CASE(160); RETRO29_EXT_CASE(161); RETRO29_EXT_CASE(162); RETRO29_EXT_CASE(163); RETRO29_EXT_CASE(164); RETRO29_EXT_CASE(165); RETRO29_EXT_CASE(166); RETRO29_EXT_CASE(167);
        RETRO29_EXT_CASE(168); RETRO29_EXT_CASE(169); RETRO29_EXT_CASE(170); RETRO29_EXT_CASE(171); RETRO29_EXT_CASE(172); RETRO29_EXT_CASE(173); RETRO29_EXT_CASE(174); RETRO29_EXT_CASE(175);
        RETRO29_EXT_CASE(176); RETRO29_EXT_CASE(177); RETRO29_EXT_CASE(178); RETRO29_EXT_CASE(179); RETRO29_EXT_CASE(180); RETRO29_EXT_CASE(181); RETRO29_EXT_CASE(182); RETRO29_EXT_CASE(183);
        RETRO29_EXT_CASE(184); RETRO29_EXT_CASE(185); RETRO29_EXT_CASE(186); RETRO29_EXT_CASE(187); RETRO29_EXT_CASE(188); RETRO29_EXT_CASE(189); RETRO29_EXT_CASE(190); RETRO29_EXT_CASE(191);
        RETRO29_EXT_CASE(192); RETRO29_EXT_CASE(193); RETRO29_EXT_CASE(194); RETRO29_EXT_CASE(195); RETRO29_EXT_CASE(196); RETRO29_EXT_CASE(197); RETRO29_EXT_CASE(198); RETRO29_EXT_CASE(199);
        RETRO29_EXT_CASE(200); RETRO29_EXT_CASE(201); RETRO29_EXT_CASE(202); RETRO29_EXT_CASE(203); RETRO29_EXT_CASE(204); RETRO29_EXT_CASE(205); RETRO29_EXT_CASE(206); RETRO29_EXT_CASE(207);
        RETRO29_EXT_CASE(208); RETRO29_EXT_CASE(209); RETRO29_EXT_CASE(210); RETRO29_EXT_CASE(211); RETRO29_EXT_CASE(212); RETRO29_EXT_CASE(213); RETRO29_EXT_CASE(214); RETRO29_EXT_CASE(215);
        RETRO29_EXT_CASE(216); RETRO29_EXT_CASE(217); RETRO29_EXT_CASE(218); RETRO29_EXT_CASE(219); RETRO29_EXT_CASE(220); RETRO29_EXT_CASE(221); RETRO29_EXT_CASE(222); RETRO29_EXT_CASE(223);
        RETRO29_EXT_CASE(224); RETRO29_EXT_CASE(225); RETRO29_EXT_CASE(226); RETRO29_EXT_CASE(227); RETRO29_EXT_CASE(228); RETRO29_EXT_CASE(229); RETRO29_EXT_CASE(230); RETRO29_EXT_CASE(231);
        RETRO29_EXT_CASE(232); RETRO29_EXT_CASE(233); RETRO29_EXT_CASE(234); RETRO29_EXT_CASE(235); RETRO29_EXT_CASE(236); RETRO29_EXT_CASE(237); RETRO29_EXT_CASE(238); RETRO29_EXT_CASE(239);
        RETRO29_EXT_CASE(240); RETRO29_EXT_CASE(241); RETRO29_EXT_CASE(242); RETRO29_EXT_CASE(243); RETRO29_EXT_CASE(244); RETRO29_EXT_CASE(245); RETRO29_EXT_CASE(246); RETRO29_EXT_CASE(247);
        RETRO29_EXT_CASE(248); RETRO29_EXT_CASE(249); RETRO29_EXT_CASE(250); RETRO29_EXT_CASE(251); RETRO29_EXT_CASE(252); RETRO29_EXT_CASE(253); RETRO29_EXT_CASE(254); RETRO29_EXT_CASE(255);
        RETRO29_EXT_CASE(256); RETRO29_EXT_CASE(257); RETRO29_EXT_CASE(258); RETRO29_EXT_CASE(259); RETRO29_EXT_CASE(260); RETRO29_EXT_CASE(261); RETRO29_EXT_CASE(262); RETRO29_EXT_CASE(263);
        RETRO29_EXT_CASE(264); RETRO29_EXT_CASE(265); RETRO29_EXT_CASE(266); RETRO29_EXT_CASE(267); RETRO29_EXT_CASE(268); RETRO29_EXT_CASE(269); RETRO29_EXT_CASE(270); RETRO29_EXT_CASE(271);
        RETRO29_EXT_CASE(272); RETRO29_EXT_CASE(273); RETRO29_EXT_CASE(274); RETRO29_EXT_CASE(275); RETRO29_EXT_CASE(276); RETRO29_EXT_CASE(277); RETRO29_EXT_CASE(278); RETRO29_EXT_CASE(279);
        RETRO29_EXT_CASE(280); RETRO29_EXT_CASE(281); RETRO29_EXT_CASE(282); RETRO29_EXT_CASE(283); RETRO29_EXT_CASE(284); RETRO29_EXT_CASE(285); RETRO29_EXT_CASE(286); RETRO29_EXT_CASE(287);
        RETRO29_EXT_CASE(288); RETRO29_EXT_CASE(289); RETRO29_EXT_CASE(290); RETRO29_EXT_CASE(291); RETRO29_EXT_CASE(292); RETRO29_EXT_CASE(293); RETRO29_EXT_CASE(294); RETRO29_EXT_CASE(295);
        RETRO29_EXT_CASE(296); RETRO29_EXT_CASE(297); RETRO29_EXT_CASE(298); RETRO29_EXT_CASE(299); RETRO29_EXT_CASE(300); RETRO29_EXT_CASE(301); RETRO29_EXT_CASE(302); RETRO29_EXT_CASE(303);
        RETRO29_EXT_CASE(304); RETRO29_EXT_CASE(305); RETRO29_EXT_CASE(306); RETRO29_EXT_CASE(307); RETRO29_EXT_CASE(308); RETRO29_EXT_CASE(309); RETRO29_EXT_CASE(310); RETRO29_EXT_CASE(311);
        RETRO29_EXT_CASE(312); RETRO29_EXT_CASE(313); RETRO29_EXT_CASE(314); RETRO29_EXT_CASE(315); RETRO29_EXT_CASE(316); RETRO29_EXT_CASE(317); RETRO29_EXT_CASE(318); RETRO29_EXT_CASE(319);
        RETRO29_EXT_CASE(320); RETRO29_EXT_CASE(321); RETRO29_EXT_CASE(322); RETRO29_EXT_CASE(323); RETRO29_EXT_CASE(324); RETRO29_EXT_CASE(325); RETRO29_EXT_CASE(326); RETRO29_EXT_CASE(327);
        RETRO29_EXT_CASE(328); RETRO29_EXT_CASE(329); RETRO29_EXT_CASE(330); RETRO29_EXT_CASE(331); RETRO29_EXT_CASE(332); RETRO29_EXT_CASE(333); RETRO29_EXT_CASE(334); RETRO29_EXT_CASE(335);
        RETRO29_EXT_CASE(336); RETRO29_EXT_CASE(337); RETRO29_EXT_CASE(338); RETRO29_EXT_CASE(339); RETRO29_EXT_CASE(340); RETRO29_EXT_CASE(341); RETRO29_EXT_CASE(342); RETRO29_EXT_CASE(343);
        RETRO29_EXT_CASE(344); RETRO29_EXT_CASE(345); RETRO29_EXT_CASE(346); RETRO29_EXT_CASE(347); RETRO29_EXT_CASE(348); RETRO29_EXT_CASE(349); RETRO29_EXT_CASE(350); RETRO29_EXT_CASE(351);
        RETRO29_EXT_CASE(352); RETRO29_EXT_CASE(353); RETRO29_EXT_CASE(354); RETRO29_EXT_CASE(355); RETRO29_EXT_CASE(356); RETRO29_EXT_CASE(357); RETRO29_EXT_CASE(358); RETRO29_EXT_CASE(359);
        RETRO29_EXT_CASE(360); RETRO29_EXT_CASE(361); RETRO29_EXT_CASE(362); RETRO29_EXT_CASE(363); RETRO29_EXT_CASE(364); RETRO29_EXT_CASE(365); RETRO29_EXT_CASE(366); RETRO29_EXT_CASE(367);
        RETRO29_EXT_CASE(368); RETRO29_EXT_CASE(369); RETRO29_EXT_CASE(370); RETRO29_EXT_CASE(371); RETRO29_EXT_CASE(372); RETRO29_EXT_CASE(373); RETRO29_EXT_CASE(374); RETRO29_EXT_CASE(375);
        RETRO29_EXT_CASE(376); RETRO29_EXT_CASE(377); RETRO29_EXT_CASE(378); RETRO29_EXT_CASE(379); RETRO29_EXT_CASE(380); RETRO29_EXT_CASE(381); RETRO29_EXT_CASE(382); RETRO29_EXT_CASE(383);
        RETRO29_EXT_CASE(384); RETRO29_EXT_CASE(385); RETRO29_EXT_CASE(386); RETRO29_EXT_CASE(387); RETRO29_EXT_CASE(388); RETRO29_EXT_CASE(389); RETRO29_EXT_CASE(390); RETRO29_EXT_CASE(391);
        RETRO29_EXT_CASE(392); RETRO29_EXT_CASE(393); RETRO29_EXT_CASE(394); RETRO29_EXT_CASE(395); RETRO29_EXT_CASE(396); RETRO29_EXT_CASE(397); RETRO29_EXT_CASE(398); RETRO29_EXT_CASE(399);
        RETRO29_EXT_CASE(400); RETRO29_EXT_CASE(401); RETRO29_EXT_CASE(402); RETRO29_EXT_CASE(403); RETRO29_EXT_CASE(404); RETRO29_EXT_CASE(405); RETRO29_EXT_CASE(406); RETRO29_EXT_CASE(407);
        RETRO29_EXT_CASE(408); RETRO29_EXT_CASE(409); RETRO29_EXT_CASE(410); RETRO29_EXT_CASE(411); RETRO29_EXT_CASE(412); RETRO29_EXT_CASE(413); RETRO29_EXT_CASE(414); RETRO29_EXT_CASE(415);
        RETRO29_EXT_CASE(416); RETRO29_EXT_CASE(417); RETRO29_EXT_CASE(418); RETRO29_EXT_CASE(419); RETRO29_EXT_CASE(420); RETRO29_EXT_CASE(421); RETRO29_EXT_CASE(422); RETRO29_EXT_CASE(423);
        RETRO29_EXT_CASE(424); RETRO29_EXT_CASE(425); RETRO29_EXT_CASE(426); RETRO29_EXT_CASE(427); RETRO29_EXT_CASE(428); RETRO29_EXT_CASE(429); RETRO29_EXT_CASE(430); RETRO29_EXT_CASE(431);
        RETRO29_EXT_CASE(432); RETRO29_EXT_CASE(433); RETRO29_EXT_CASE(434); RETRO29_EXT_CASE(435); RETRO29_EXT_CASE(436); RETRO29_EXT_CASE(437); RETRO29_EXT_CASE(438); RETRO29_EXT_CASE(439);
        RETRO29_EXT_CASE(440); RETRO29_EXT_CASE(441); RETRO29_EXT_CASE(442); RETRO29_EXT_CASE(443); RETRO29_EXT_CASE(444); RETRO29_EXT_CASE(445); RETRO29_EXT_CASE(446); RETRO29_EXT_CASE(447);
        RETRO29_EXT_CASE(448); RETRO29_EXT_CASE(449); RETRO29_EXT_CASE(450); RETRO29_EXT_CASE(451); RETRO29_EXT_CASE(452); RETRO29_EXT_CASE(453); RETRO29_EXT_CASE(454); RETRO29_EXT_CASE(455);
        RETRO29_EXT_CASE(456); RETRO29_EXT_CASE(457); RETRO29_EXT_CASE(458); RETRO29_EXT_CASE(459); RETRO29_EXT_CASE(460); RETRO29_EXT_CASE(461); RETRO29_EXT_CASE(462); RETRO29_EXT_CASE(463);
        RETRO29_EXT_CASE(464); RETRO29_EXT_CASE(465); RETRO29_EXT_CASE(466); RETRO29_EXT_CASE(467); RETRO29_EXT_CASE(468); RETRO29_EXT_CASE(469); RETRO29_EXT_CASE(470); RETRO29_EXT_CASE(471);
        RETRO29_EXT_CASE(472); RETRO29_EXT_CASE(473); RETRO29_EXT_CASE(474); RETRO29_EXT_CASE(475); RETRO29_EXT_CASE(476); RETRO29_EXT_CASE(477); RETRO29_EXT_CASE(478); RETRO29_EXT_CASE(479);
        RETRO29_EXT_CASE(480); RETRO29_EXT_CASE(481); RETRO29_EXT_CASE(482); RETRO29_EXT_CASE(483); RETRO29_EXT_CASE(484); RETRO29_EXT_CASE(485); RETRO29_EXT_CASE(486); RETRO29_EXT_CASE(487);
        RETRO29_EXT_CASE(488); RETRO29_EXT_CASE(489); RETRO29_EXT_CASE(490); RETRO29_EXT_CASE(491); RETRO29_EXT_CASE(492); RETRO29_EXT_CASE(493); RETRO29_EXT_CASE(494); RETRO29_EXT_CASE(495);
        RETRO29_EXT_CASE(496); RETRO29_EXT_CASE(497); RETRO29_EXT_CASE(498); RETRO29_EXT_CASE(499); RETRO29_EXT_CASE(500); RETRO29_EXT_CASE(501); RETRO29_EXT_CASE(502); RETRO29_EXT_CASE(503);
        RETRO29_EXT_CASE(504); RETRO29_EXT_CASE(505); RETRO29_EXT_CASE(506); RETRO29_EXT_CASE(507); RETRO29_EXT_CASE(508); RETRO29_EXT_CASE(509); RETRO29_EXT_CASE(510); RETRO29_EXT_CASE(511);
#undef RETRO29_EXT_CASE
#undef RETRO29_CASE
    default: return;
    }
}

const char* retro29ArtPackName(unsigned local_scene) {
    static const char* const names[96] = {
        "aurora-rain", "polar-veil", "jade-curtains", "violet-borealis",
        "red-light-sheets", "split-horizon", "crosswinds", "aurora-spines",
        "silk-river", "folded-cobalt", "silk-arc", "ember-stream",
        "satin-bend", "cyan-slipstream", "warped-scarves", "liquid-prism",
        "neon-district", "window-city", "circuit-night", "chrome-grid",
        "skyline-blocks", "night-wards", "quartz-avenue", "metro-circuit",
        "cell-garden", "lotus-grid", "seed-reefs", "pebble-orbit",
        "spore-mosaic", "mineral-bloom", "little-worlds", "pixel-anemone",
        "sunburst-temple", "mandala-flare", "star-compass", "prism-rosette",
        "radial-cathedral", "orbit-flower", "halo-fan", "chroma-sundial",
        "terraced-delta", "mountain-river", "dune-steps", "lunar-coast",
        "jade-canyon", "wave-cliffs", "mesa-evening", "glacial-basin",
        "twill-moire", "loom-of-light", "bias-weave", "crossed-satin",
        "interference-cloth", "ribbon-moire", "spectral-tartan", "prismatic-lattice",
        "hexagonal-garden", "triangle-atlas", "diamond-fret", "tiled-honeycomb",
        "stepped-rotunda", "prism-tessera", "cubic-mosaic", "rosette-tiles",
        "fireflies", "comet-dust", "pixel-meteor", "stardrift",
        "electric-pollen", "red-embers", "blue-sparks", "cosmic-seed",
        "oscilloscope-choir", "lissajous-threads", "sonic-fossils", "waveform-glass",
        "plasma-filaments", "interference-lace", "silver-vibration", "signal-bloom",
        "xor-loom", "bitwise-bloom", "byte-fractal", "phase-gates",
        "binary-reef", "logic-cascade", "chroma-bitfield", "parity-garden",
        "neon-causeway", "perspective-lattice", "infinite-arcade", "cyber-road",
        "star-tunnel", "horizon-machine", "vanishing-weave", "chrome-vault"
    };
    if (local_scene < 96U) return names[local_scene];
    if (local_scene < kRetro29ArtPackCount) return kExtendedNames[local_scene - 96U].data();
    return "unknown";
}

unsigned retro29ArtPackCount() { return kRetro29ArtPackCount; }

uint8_t retro29ArtPackTargetFps(unsigned local_scene) {
    return local_scene < kRetro29ArtPackCount ? 29U : 0U;
}

}  // namespace vl
