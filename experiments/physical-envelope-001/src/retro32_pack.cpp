#include "retro32_pack.h"

namespace vl {
namespace {

// Hand-picked 16-colour ramps keep the pixels cheap: each inner loop writes
// one palette lookup after integer phase, mask, or norm arithmetic.
constexpr uint16_t kPalettes[8][16] = {
    {0x0000,0x0023,0x0047,0x088b,0x10ef,0x1953,0x21b7,0x323b,0x4abe,0x6b5f,0x8c00,0xad00,0xce20,0xe720,0xfec0,0xffff},
    {0x1000,0x2000,0x3001,0x4802,0x6003,0x7805,0x9007,0xa80a,0xc00d,0xd013,0xe019,0xf020,0xf827,0xfcae,0xfd95,0xffff},
    {0x0001,0x0004,0x0008,0x0010,0x0195,0x023b,0x02df,0x13bf,0x2c7f,0x4d5f,0x6e5f,0x8f5f,0xb07f,0xd1bf,0xeaff,0xffff},
    {0x2000,0x3800,0x5000,0x7000,0x9000,0xb000,0xd000,0xe800,0xf800,0xf9a0,0xfb40,0xfce0,0xfe80,0xff20,0xffb0,0xffff},
    {0x0000,0x0801,0x1002,0x2004,0x3008,0x4010,0x5818,0x701f,0x907f,0xb0ff,0xc97f,0xe1ff,0xfabf,0xff5f,0xffba,0xffff},
    {0x0000,0x0008,0x0010,0x0018,0x0218,0x0418,0x0618,0x0818,0x1018,0x2018,0x3818,0x5018,0x7018,0x9818,0xc018,0xf81f},
    {0x0000,0x0802,0x1004,0x1806,0x2008,0x300a,0x480c,0x600e,0x8010,0xa012,0xc014,0xd816,0xe818,0xf81a,0xfd1c,0xffff},
    {0x0800,0x1001,0x2002,0x3003,0x4004,0x5005,0x6806,0x8007,0x9808,0xb009,0xc80a,0xd80b,0xe80c,0xf00d,0xf80e,0xffff}
};

inline uint8_t tri4(uint32_t phase) {
    const uint32_t p = phase & 255U;
    const uint32_t reflect = 0U - (p >> 7);
    return static_cast<uint8_t>(((p ^ reflect) >> 3) & 15U);
}

inline uint8_t ramp4(uint32_t phase) {
    return static_cast<uint8_t>((phase >> 4) & 15U);
}

inline uint32_t absDistance(int a, int b) {
    const uint32_t bits = static_cast<uint32_t>(static_cast<int32_t>(a - b));
    const uint32_t sign = 0U - (bits >> 31);
    return (bits ^ sign) - sign;
}

inline uint16_t color(unsigned palette, uint32_t index) {
    return kPalettes[palette][index & 15U];
}

template <unsigned Scene>
void renderScene(uint16_t* dst, int x, int y, int w, int h, uint32_t tick) {
    const uint32_t time = tick;
    for (int row = 0; row < h; ++row) {
        const int gy = y + row;
        const uint32_t yy = static_cast<uint32_t>(gy);
        uint16_t* out = dst + row * w;

        if constexpr (Scene == 0) { // Ultraviolet cross-current: crossing tri ramps.
            uint32_t a = static_cast<uint32_t>(x + gy * 3) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy) - time * 3U;
            for (int col = 0; col < w; ++col, ++a, b += 2U)
                out[col] = color(1, tri4(a) + tri4(b));
        } else if constexpr (Scene == 1) { // Pixel-rainbow: three narrow phase ramps.
            uint32_t r = static_cast<uint32_t>(x * 3 + gy) + time;
            uint32_t g = static_cast<uint32_t>(x + gy * 2) - time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy * 3) + time * 3U;
            for (int col = 0; col < w; ++col, r += 3U, ++g, b += 2U)
                out[col] = color(6, (ramp4(r) + (ramp4(g) << 1U) + ramp4(b)) >> 1U);
        } else if constexpr (Scene == 2) { // Diamond sun: concentric Manhattan rings.
            const uint32_t dy = absDistance(gy, 116);
            uint32_t wave = static_cast<uint32_t>(x + gy * 2) + time * 2U;
            for (int col = 0; col < w; ++col, ++wave) {
                const uint32_t radius = absDistance(x + col, 156) + dy;
                out[col] = color(3, tri4(radius * 3U - time * 2U) + tri4(wave));
            }
        } else if constexpr (Scene == 3) { // Sawtooth ribbons: interleaved flat ramps.
            uint32_t a = static_cast<uint32_t>(x + gy * 4) + time * 3U;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy * 3) - time;
            for (int col = 0; col < w; ++col, ++a, b += 2U)
                out[col] = color(4, ramp4(a) ^ (ramp4(b) & 7U));
        } else if constexpr (Scene == 4) { // Bitplane loom: XOR strands crossing at two scales.
            const uint32_t rowBits = (yy + (time >> 1U)) >> 3U;
            uint32_t px = static_cast<uint32_t>(x) + time;
            uint32_t phase = static_cast<uint32_t>(x + gy * 3) + time * 2U;
            for (int col = 0; col < w; ++col, ++px, ++phase) {
                const uint32_t weave = ((px >> 2U) ^ (px >> 5U) ^ rowBits) & 15U;
                out[col] = color(2, weave ^ tri4(phase));
            }
        } else if constexpr (Scene == 5) { // Cobalt stairwell: stepped raster gates, no radial field.
            const uint32_t row = (yy + (time >> 1U)) >> 2U;
            uint32_t px = static_cast<uint32_t>(x) + time * 2U;
            uint32_t diagonal = static_cast<uint32_t>(x + gy * 3) + time;
            for (int col = 0; col < w; ++col, ++px, ++diagonal) {
                const uint32_t cell = ((px >> 3U) ^ (row * 3U) ^ (px >> 6U)) & 7U;
                const uint32_t gate = ((diagonal >> 5U) ^ (px >> 4U)) & 1U;
                out[col] = color(5, (cell << 1U) | gate);
            }
        } else if constexpr (Scene == 6) { // Acid honeycomb: staggered hex-like bit field.
            const uint32_t rowBand = (yy + (time >> 2U)) >> 3U;
            uint32_t pixelX = static_cast<uint32_t>(x) + time;
            uint32_t wave = static_cast<uint32_t>(x * 2 + gy * 3) + time;
            for (int col = 0; col < w; ++col, ++pixelX, wave += 2U) {
                const uint32_t colBand = pixelX >> 3U;
                const uint32_t cell = ((colBand + (rowBand & 1U)) ^ rowBand) & 7U;
                out[col] = color(2, cell + (tri4(wave) >> 1U));
            }
        } else if constexpr (Scene == 7) { // Ember barber-pole: two phase-cut diagonal bands.
            uint32_t a = static_cast<uint32_t>(x * 3 + gy * 2) - time * 2U;
            uint32_t b = static_cast<uint32_t>(x + gy * 5) + time;
            for (int col = 0; col < w; ++col, a += 3U, ++b)
                out[col] = color(3, (ramp4(a) + (tri4(b) >> 1U)) & 15U);
        } else if constexpr (Scene == 8) { // Aqua interference: three crossing phase ramps.
            uint32_t a = static_cast<uint32_t>(x + gy * 5) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy) - time;
            uint32_t c = static_cast<uint32_t>(x * 2 + gy * 3) + time * 3U;
            for (int col = 0; col < w; ++col, ++a, b += 3U, c += 2U)
                out[col] = color(0, (ramp4(a) + (ramp4(b) ^ (ramp4(c) >> 1U))) & 15U);
        } else if constexpr (Scene == 9) { // Rose raster: crossed phase-cut beams, no radial field.
            const uint32_t row = (yy + (time >> 2U)) >> 3U;
            uint32_t beam = static_cast<uint32_t>(x * 2 + gy * 5) + time * 2U;
            uint32_t cross = static_cast<uint32_t>(x * 5 - gy) - time;
            for (int col = 0; col < w; ++col, beam += 2U, cross += 5U) {
                const uint32_t rail = ((beam >> 4U) ^ (beam >> 7U) ^ (row << 1U)) & 15U;
                const uint32_t cut = ((cross >> 5U) ^ (row >> 1U)) & 7U;
                out[col] = color(6, rail ^ (cut << 1U));
            }
        } else if constexpr (Scene == 10) { // Lemon checkerflow: moving checker with ramp highlights.
            const uint32_t rowTile = (yy + (time >> 1U)) >> 3U;
            uint32_t pixelX = static_cast<uint32_t>(x) + time * 2U;
            uint32_t ribbon = static_cast<uint32_t>(x * 2 + gy * 3) - time;
            for (int col = 0; col < w; ++col, ++pixelX, ribbon += 2U) {
                const uint32_t colTile = pixelX >> 3U;
                out[col] = color(7, ((colTile ^ rowTile) & 7U) + (ramp4(ribbon) >> 1U));
            }
        } else if constexpr (Scene == 11) { // Violet zipper: clipped saw bands with a narrow seam.
            uint32_t a = static_cast<uint32_t>(x + gy * 2) + time * 3U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy * 2) - time;
            for (int col = 0; col < w; ++col, ++a, b += 3U) {
                const uint32_t seam = ((a ^ (b >> 1U)) >> 3U) & 3U;
                out[col] = color(1, ((ramp4(a) + ramp4(b)) >> 1U) ^ seam);
            }
        } else if constexpr (Scene == 12) { // Polar pinwheel: radial color bands and angular raster.
            const uint32_t dy = absDistance(gy, 120);
            uint32_t angle = static_cast<uint32_t>(x + gy * 3) + time * 2U;
            for (int col = 0; col < w; ++col, ++angle) {
                const uint32_t radius = absDistance(x + col, 160) + dy;
                out[col] = color(5, tri4(radius * 3U + time) + ((angle >> 4U) & 7U));
            }
        } else if constexpr (Scene == 13) { // Forest steps: two-bit stair masks on a flowing bed.
            const uint32_t rowStep = (yy + time) >> 2U;
            uint32_t pixelX = static_cast<uint32_t>(x) + (time >> 1U);
            uint32_t bed = static_cast<uint32_t>(x * 3 + gy) - time * 2U;
            for (int col = 0; col < w; ++col, ++pixelX, bed += 3U) {
                const uint32_t xStep = pixelX >> 2U;
                const uint32_t mask = (xStep ^ (rowStep << 1U) ^ (xStep >> 2U)) & 15U;
                out[col] = color(2, mask + (tri4(bed) >> 1U));
            }
        } else if constexpr (Scene == 14) { // Crimson x-ray: sparse negative plane cutouts.
            uint32_t a = static_cast<uint32_t>(x + gy * 3) + time;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy * 5) - time * 2U;
            for (int col = 0; col < w; ++col, ++a, b += 2U) {
                const uint32_t gate = (((a >> 4U) ^ (b >> 5U)) & 1U);
                const uint32_t field = ramp4(a) + (ramp4(b) >> 1U);
                out[col] = color(3, gate ? (field ^ 15U) : field);
            }
        } else if constexpr (Scene == 15) { // Glacier grids: offset row/column lattices.
            const uint32_t rowMask = (yy + (time >> 1U)) >> 3U;
            uint32_t pixelX = static_cast<uint32_t>(x) + time * 2U;
            uint32_t phase = static_cast<uint32_t>(x + gy * 5) + time;
            for (int col = 0; col < w; ++col, ++pixelX, ++phase) {
                const uint32_t colMask = pixelX >> 3U;
                out[col] = color(5, ((colMask ^ (rowMask * 3U)) & 7U) + tri4(phase));
            }
        } else if constexpr (Scene == 16) { // Solar raster fan: warm scan envelopes with moving bit rays.
            const uint32_t rowGlow = ramp4(static_cast<uint32_t>(gy * 5) + time * 2U);
            uint32_t flare = static_cast<uint32_t>(x * 3 + gy * 2) + time * 3U;
            uint32_t ray = static_cast<uint32_t>(x + gy * 5) - time;
            for (int col = 0; col < w; ++col, flare += 3U, ray += 1U) {
                const uint32_t spokes = ((flare >> 4U) ^ (flare >> 6U) ^ (ray >> 5U)) & 7U;
                const uint32_t scan = (static_cast<uint32_t>(x + col + (time >> 1U)) >> 3U) & 15U;
                out[col] = color(3, (rowGlow + scan + (spokes << 1U)) & 15U);
            }
        } else if constexpr (Scene == 17) { // Cyan scan-weft: horizontal bands crossed with fine diagonals.
            const uint32_t broad = static_cast<uint32_t>(gy * 6) + time * 2U;
            uint32_t fine = static_cast<uint32_t>(x * 3 + gy) - time;
            uint32_t slash = static_cast<uint32_t>(x - gy * 2) + time * 3U;
            for (int col = 0; col < w; ++col, fine += 3U, ++slash)
                out[col] = color(0, (tri4(broad) + (ramp4(fine) ^ (ramp4(slash) >> 1U))) & 15U);
        } else if constexpr (Scene == 18) { // Opal staircase: quantized diagonals fold on cell boundaries.
            const uint32_t rowBand = (yy + time) >> 2U;
            uint32_t pixelX = static_cast<uint32_t>(x) + time * 2U;
            uint32_t field = static_cast<uint32_t>(x + gy * 3) + time;
            for (int col = 0; col < w; ++col, ++pixelX, ++field) {
                const uint32_t colBand = pixelX >> 2U;
                const uint32_t cell = (colBand + (rowBand ^ (colBand >> 2U))) & 7U;
                out[col] = color(6, cell + (ramp4(field) >> 1U));
            }
        } else if constexpr (Scene == 19) { // Scarlet bitfan: offset Boolean planes and a rolling raster.
            const uint32_t row = (yy + (time >> 1U)) >> 3U;
            uint32_t plane = static_cast<uint32_t>(x * 3 + gy * 2) + time * 2U;
            uint32_t saw = static_cast<uint32_t>(x * 5 - gy * 3) - time;
            for (int col = 0; col < w; ++col, plane += 3U, saw += 5U) {
                const uint32_t fan = ((plane >> 5U) ^ (plane >> 7U) ^ row) & 15U;
                const uint32_t raster = ((saw >> 4U) ^ (row >> 1U)) & 7U;
                out[col] = color(1, fan ^ (raster << 1U));
            }
        } else if constexpr (Scene == 20) { // Amber lattice: checker cells on tri-wave curtains.
            const uint32_t row = (yy + (time >> 2U)) >> 3U;
            uint32_t pixelX = static_cast<uint32_t>(x) + time;
            uint32_t wave = static_cast<uint32_t>(x + gy * 3) + time * 2U;
            for (int col = 0; col < w; ++col, ++pixelX, ++wave) {
                const uint32_t colCell = pixelX >> 3U;
                const uint32_t check = (colCell ^ row) & 7U;
                out[col] = color(3, check + (tri4(wave) >> 1U));
            }
        } else if constexpr (Scene == 21) { // Mirror lake: a y-folded phase surface with bright seams.
            const uint32_t foldedY = (yy < 120U) ? yy : 239U - yy;
            uint32_t a = static_cast<uint32_t>(x + foldedY * 3U) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 2 - foldedY * 2U) - time;
            for (int col = 0; col < w; ++col, ++a, b += 2U) {
                const uint32_t seam = ((a ^ b) >> 5U) & 3U;
                out[col] = color(0, (tri4(a) + tri4(b) + seam) & 15U);
            }
        } else if constexpr (Scene == 22) { // Sapphire grain: bit-mixed noisy-looking bands without RNG.
            const uint32_t yBits = yy + (time >> 1U);
            uint32_t px = static_cast<uint32_t>(x) + time * 3U;
            uint32_t wave = static_cast<uint32_t>(x * 3 + gy * 2) - time;
            for (int col = 0; col < w; ++col, ++px, wave += 3U) {
                const uint32_t bits = ((px >> 2U) ^ (yBits >> 3U) ^ (px >> 5U)) & 15U;
                out[col] = color(5, bits ^ tri4(wave));
            }
        } else if constexpr (Scene == 23) { // Opal moire: low-cost line carriers form diamond beats.
            uint32_t a = static_cast<uint32_t>(x + gy * 3) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy * 2) - time;
            uint32_t c = static_cast<uint32_t>(x * 2 + gy * 5) + time * 3U;
            for (int col = 0; col < w; ++col, ++a, b += 3U, c += 2U) {
                const uint32_t beat = ((a ^ (b >> 1U) ^ (c >> 2U)) >> 3U) & 7U;
                out[col] = color(6, beat + ((ramp4(a) + ramp4(c)) >> 1U));
            }
        } else if constexpr (Scene == 24) { // Magenta phase lattice: packed 2-bit channels, no triangle sum.
            uint32_t p0 = static_cast<uint32_t>(x * 2 + gy * 3) + time * 2U;
            uint32_t p1 = static_cast<uint32_t>(x * 5 - gy) - time * 3U;
            uint32_t p2 = static_cast<uint32_t>(x + gy * 5) + time;
            for (int col = 0; col < w; ++col, p0 += 2U, p1 += 5U, ++p2) {
                const uint32_t red = (p0 >> 5U) & 3U;
                const uint32_t green = (p1 >> 6U) & 3U;
                const uint32_t blue = (p2 >> 7U) & 1U;
                out[col] = color(1, (red << 2U) | green | (blue << 3U));
            }
        } else if constexpr (Scene == 25) { // Sea glass: stepped teal bands and a moving diagonal glint.
            const uint32_t rowBand = (yy + time * 2U) >> 2U;
            uint32_t a = static_cast<uint32_t>(x * 3 + gy) + time;
            uint32_t b = static_cast<uint32_t>(x - gy * 4) - time * 2U;
            for (int col = 0; col < w; ++col, a += 3U, b += 1U) {
                const uint32_t band = (rowBand + (ramp4(a) >> 1U)) & 15U;
                out[col] = color(0, band ^ (ramp4(b) & 3U));
            }
        } else if constexpr (Scene == 26) { // Citrine pillars: tall mirrored raster columns.
            const uint32_t mirror = (static_cast<uint32_t>(gy < 120 ? gy : 239 - gy) * 5U) + time;
            uint32_t a = static_cast<uint32_t>(x * 2 + gy) - time * 2U;
            uint32_t b = static_cast<uint32_t>(x + gy * 3) + time;
            for (int col = 0; col < w; ++col, a += 2U, ++b)
                out[col] = color(7, (ramp4(a) + (ramp4(b) >> 1U) + (ramp4(mirror) >> 1U)) & 15U);
        } else if constexpr (Scene == 27) { // Blacklight checker: alternating masks expose a bright carrier.
            const uint32_t row = (yy + (time >> 1U)) >> 2U;
            uint32_t pixelX = static_cast<uint32_t>(x) + time * 3U;
            uint32_t carrier = static_cast<uint32_t>(x * 2 + gy * 5) + time;
            for (int col = 0; col < w; ++col, ++pixelX, carrier += 2U) {
                const uint32_t colCell = pixelX >> 2U;
                const uint32_t checker = (colCell ^ row) & 1U;
                const uint32_t wave = ramp4(carrier);
                out[col] = color(6, checker ? (wave ^ 15U) : wave);
            }
        } else if constexpr (Scene == 28) { // Split prism: three independent coarse color channels.
            uint32_t r = static_cast<uint32_t>(x * 3 + gy * 2) + time;
            uint32_t g = static_cast<uint32_t>(x + gy * 5) - time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy * 3) + time * 3U;
            for (int col = 0; col < w; ++col, r += 3U, ++g, b += 2U) {
                const uint32_t channel = (ramp4(r) & 12U) | ((ramp4(g) >> 2U) & 3U);
                out[col] = color(4, channel ^ (ramp4(b) & 7U));
            }
        } else if constexpr (Scene == 29) { // Shattered halo: diamond contour meets a binary mosaic.
            const uint32_t dy = absDistance(gy, 120);
            uint32_t phase = static_cast<uint32_t>(x + gy * 2) + time * 2U;
            for (int col = 0; col < w; ++col, ++phase) {
                const uint32_t radius = absDistance(x + col, 160) + dy;
                const uint32_t shard = ((static_cast<uint32_t>(x + col) >> 4U) ^ (yy >> 3U)) & 7U;
                out[col] = color(2, tri4(radius * 2U - time) + shard + (ramp4(phase) >> 1U));
            }
        } else if constexpr (Scene == 30) { // Frost lace: interlaced XOR loops with broad wave.
            const uint32_t rowWave = static_cast<uint32_t>(gy * 5) + time * 2U;
            uint32_t px = static_cast<uint32_t>(x) + time;
            uint32_t a = static_cast<uint32_t>(x + gy * 2) - time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 3 - gy) + time * 3U;
            for (int col = 0; col < w; ++col, ++px, ++a, b += 3U) {
                const uint32_t lace = ((px >> 3U) ^ (a >> 5U) ^ (b >> 6U)) & 15U;
                out[col] = color(5, lace ^ (tri4(rowWave) + (ramp4(a) >> 1U)));
            }
        } else if constexpr (Scene == 31) { // Redshift: broad ramp folded under a thin line comb.
            const uint32_t broad = static_cast<uint32_t>(gy * 3) + time;
            uint32_t a = static_cast<uint32_t>(x * 2 + gy * 3) - time * 3U;
            uint32_t b = static_cast<uint32_t>(x + gy * 5) + time * 2U;
            for (int col = 0; col < w; ++col, a += 2U, b += 1U) {
                const uint32_t lines = ((a ^ (b >> 1U)) >> 4U) & 3U;
                out[col] = color(3, (ramp4(broad) + ramp4(a) + lines) & 15U);
            }
        } else if constexpr (Scene == 32) { // Arctic bitplane veil: stepped bands with two Boolean light planes.
            const uint32_t row = (yy + time * 2U) >> 3U;
            uint32_t a = static_cast<uint32_t>(x * 3 + gy) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x * 5 - gy * 2) - time * 3U;
            uint32_t pixelX = static_cast<uint32_t>(x) + (time >> 1U);
            for (int col = 0; col < w; ++col, a += 3U, b += 5U, ++pixelX) {
                const uint32_t cell = pixelX >> 3U;
                const uint32_t plane = ((a >> 5U) ^ (b >> 6U) ^ (row >> 1U)) & 3U;
                const uint32_t band = ((cell ^ row) + (a >> 4U)) & 15U;
                out[col] = color(0, band ^ (plane << 2U));
            }
        } else if constexpr (Scene == 33) { // Candy fractures: bitwise crack paths over skewed ramps.
            uint32_t a = static_cast<uint32_t>(x * 3 + gy * 2) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x + gy * 5) - time;
            for (int col = 0; col < w; ++col, a += 3U, b += 1U) {
                const uint32_t crack = ((a >> 4U) ^ (b >> 5U) ^ (a >> 7U)) & 7U;
                out[col] = color(6, crack + (ramp4(a) >> 1U) + (ramp4(b) >> 2U));
            }
        } else if constexpr (Scene == 34) { // Emerald fanfold: compressed rows with diagonal phase fans.
            const uint32_t rowPhase = static_cast<uint32_t>((gy >> 1) * 3) + time * 2U;
            uint32_t a = static_cast<uint32_t>(x + gy * 3) + time;
            uint32_t b = static_cast<uint32_t>(x * 2 - gy * 2) - time * 3U;
            for (int col = 0; col < w; ++col, ++a, b += 2U)
                out[col] = color(2, (tri4(rowPhase) + ramp4(a) + (ramp4(b) >> 1U)) & 15U);
        } else { // 35, Midnight scanlines: 1bpp raster gates and a moving low ramp.
            const uint32_t rowGate = (yy + (time >> 2U)) >> 2U;
            uint32_t a = static_cast<uint32_t>(x * 3 + gy * 2) + time * 2U;
            uint32_t b = static_cast<uint32_t>(x + gy * 5) - time;
            for (int col = 0; col < w; ++col, a += 3U, ++b) {
                const uint32_t gate = ((a >> 5U) ^ rowGate) & 1U;
                const uint32_t index = (ramp4(b) >> 1U) + ((a >> 4U) & 3U);
                out[col] = color(7, gate ? (index + 8U) : index);
            }
        }
    }
}

using Renderer = void (*)(uint16_t*, int, int, int, int, uint32_t);
constexpr Renderer kRenderers[kRetro32PackCount] = {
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

constexpr const char* kNames[kRetro32PackCount] = {
    "ultraviolet-cross-current", "pixel-rainbow", "diamond-sun", "sawtooth-ribbons",
    "bitplane-loom", "cobalt-stair-raster", "acid-honeycomb", "ember-barber-pole",
    "aqua-interference", "rose-phase-raster", "lemon-checkerflow", "violet-zipper",
    "polar-pinwheel", "forest-steps", "crimson-xray", "glacier-grids",
    "solar-raster-fan", "cyan-scan-weft", "opal-staircase", "scarlet-bitfan",
    "amber-lattice", "mirror-lake", "sapphire-grain", "opal-moire",
    "magenta-phase-lattice", "sea-glass", "citrine-pillars", "blacklight-checker",
    "split-prism", "shattered-halo", "frost-lace", "redshift",
    "arctic-bitplane-veil", "candy-fractures", "emerald-fanfold", "midnight-scanlines"
};

}  // namespace

void renderRetro32Pack(uint16_t* dst, int x, int y, int w, int h,
                       uint32_t tick, unsigned local_scene) {
    if (!dst || w <= 0 || h <= 0 || w > 320 || h > 240 || x < 0 || y < 0 ||
        local_scene >= kRetro32PackCount || x > 320 - w || y > 240 - h) return;
    kRenderers[local_scene](dst, x, y, w, h, tick);
}

const char* retro32PackName(unsigned local_scene) {
    return local_scene < kRetro32PackCount ? kNames[local_scene] : "unknown";
}

uint8_t retro32PackTargetFps(unsigned local_scene) {
    return local_scene < kRetro32PackCount ? 32U : 0U;
}

}  // namespace vl
