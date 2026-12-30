#include "retro31_art_pack.h"

#include <array>
#include <cstddef>

namespace vl {
namespace {

// Twelve intentionally different low-bit RGB565 ramps.  Each renderer makes
// one indexed lookup per pixel; no per-pixel colour conversion is required.
constexpr uint16_t kPalette[16][16] = {
    {0x0000,0x0008,0x0011,0x011a,0x021f,0x123f,0x247f,0x35bf,0x471f,0x5e7f,0x75df,0x8d3f,0xa4bf,0xc65f,0xe71f,0xffff},
    {0x1000,0x2000,0x3800,0x5001,0x6802,0x8003,0x9805,0xb007,0xc80a,0xe00e,0xf015,0xf81b,0xfc42,0xfca9,0xfd72,0xffff},
    {0x0000,0x0003,0x0008,0x0010,0x0194,0x0239,0x02be,0x139f,0x2c7f,0x4d5f,0x6e5f,0x8f7f,0xb09f,0xd1df,0xeb3f,0xffff},
    {0x0000,0x0800,0x1800,0x3000,0x5000,0x7000,0x9000,0xb000,0xd000,0xe800,0xf000,0xf800,0xf940,0xfb00,0xfe00,0xffff},
    {0x0000,0x0005,0x0010,0x0815,0x1020,0x1845,0x208a,0x30cf,0x4115,0x519a,0x621f,0x72bf,0x8b5f,0xa3ff,0xc73f,0xffff},
    {0x0000,0x1001,0x2002,0x3004,0x4008,0x5010,0x6818,0x8020,0x9848,0xb070,0xc098,0xd8c0,0xe8e8,0xf110,0xf938,0xffff},
    {0x0000,0x0802,0x1004,0x1806,0x2008,0x300a,0x480c,0x600e,0x8010,0xa012,0xc014,0xd816,0xe818,0xf81a,0xfd1c,0xffff},
    {0x0000,0x000f,0x001f,0x021f,0x043f,0x065f,0x0a7f,0x14bf,0x251f,0x3d7f,0x55df,0x6e3f,0x86bf,0xa75f,0xcfff,0xffff},
    {0x0000,0x0801,0x1802,0x3004,0x4808,0x6010,0x7818,0x901f,0xa87f,0xc0ff,0xd17f,0xe1ff,0xf2bf,0xfedf,0xff78,0xffff},
    {0x0000,0x0004,0x0008,0x0010,0x0218,0x0438,0x0658,0x0878,0x1098,0x20b8,0x38d8,0x50f8,0x7118,0x9938,0xc158,0xffff},
    {0x1000,0x2000,0x3001,0x4802,0x6003,0x7805,0x9007,0xa80a,0xc00d,0xd013,0xe019,0xf020,0xf827,0xfcae,0xfd95,0xffff},
    {0x0000,0x0801,0x1002,0x2004,0x3008,0x4010,0x5818,0x701f,0x907f,0xb0ff,0xc97f,0xe1ff,0xfabf,0xff5f,0xffba,0xffff},
    {0x0800,0x1801,0x3002,0x4804,0x6007,0x7810,0x9018,0xa821,0xc02b,0xd837,0xe846,0xf05b,0xf876,0xfc99,0xfec2,0xffff},
    {0x0000,0x0002,0x0005,0x0809,0x1010,0x1819,0x2822,0x402b,0x5834,0x703d,0x9050,0xa86a,0xc088,0xd8aa,0xf0d2,0xffff},
    {0x0000,0x0020,0x0840,0x1060,0x1880,0x20a0,0x30c0,0x40e0,0x5900,0x7120,0x8960,0xa1a0,0xb9e0,0xd240,0xeac0,0xffff},
    {0x0000,0x0803,0x1007,0x2010,0x3019,0x4822,0x602b,0x7834,0x9040,0xa84d,0xc05c,0xd86e,0xe880,0xf09a,0xf8ba,0xffff}
};

constexpr const char* kFamilyNames[16] = {
    "wave", "curtain", "moire", "mosaic", "spectrum", "kaleidoscope", "raster", "beam",
    "cellular", "mask", "interference", "contour", "topography", "textile", "facet", "comet"
};

constexpr std::array<std::array<char, 32>, kRetro31ArtPackCount> makeNames() {
    std::array<std::array<char, 32>, kRetro31ArtPackCount> result{};
    for (unsigned family = 0; family < 16U; ++family) {
        for (unsigned variant = 0; variant < 32U; ++variant) {
            const unsigned index = family * 32U + variant;
            unsigned cursor = 0;
            const char* prefix = kFamilyNames[family];
            while (*prefix != '\0') result[index][cursor++] = *prefix++;
            result[index][cursor++] = '-';
            result[index][cursor++] = 'v';
            result[index][cursor++] = static_cast<char>('0' + variant / 10U);
            result[index][cursor++] = static_cast<char>('0' + variant % 10U);
            result[index][cursor] = '\0';
        }
    }
    return result;
}

constexpr auto kNames = makeNames();

inline uint8_t tri4(uint32_t phase) {
    const uint32_t p = phase & 255U;
    const uint32_t reflect = 0U - (p >> 7U);
    return static_cast<uint8_t>(((p ^ reflect) >> 3U) & 15U);
}

inline uint8_t saw4(uint32_t phase) {
    return static_cast<uint8_t>((phase >> 4U) & 15U);
}

inline uint32_t abs32(int32_t value) {
    const uint32_t bits = static_cast<uint32_t>(value);
    const uint32_t sign = 0U - (bits >> 31U);
    return (bits ^ sign) - sign;
}

inline uint16_t color(unsigned palette, uint32_t index) {
    return kPalette[palette][index & 15U];
}

inline uint32_t latticeHash(uint32_t x, uint32_t y, uint32_t tick) {
    // A cheap, deterministic coordinate hash; its low bits make cell motifs.
    uint32_t h = (x * 13U) + (y * 29U) + ((x << 3U) ^ (y << 1U));
    h ^= h >> 4U;
    h += (tick >> 2U) * 7U;
    h ^= h >> 7U;
    return h;
}

void renderWaves(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t sx = 2U + ((v * 3U) & 7U);
    const uint32_t sy = 1U + ((v * 5U) & 7U);
    const uint32_t tx = 1U + (v & 3U);
    const uint32_t ux = 1U + ((v >> 1U) & 3U);
    for (int row = 0; row < h; ++row) {
        const int gy = y + row;
        uint16_t* out = dst + row * w;
        uint32_t a = static_cast<uint32_t>(x) * sx + static_cast<uint32_t>(gy) * sy + tick * tx * 8U + v * 13U;
        uint32_t b = static_cast<uint32_t>(x) * ux - static_cast<uint32_t>(gy) * (1U + (v & 3U)) - tick * (2U + (v & 1U)) * 8U + v * 7U;
        uint32_t c = static_cast<uint32_t>(x) * (3U + (v & 1U)) + static_cast<uint32_t>(gy) * (2U + ((v >> 1U) & 3U)) + tick * (1U + ((v >> 2U) & 3U)) + v * 19U;
        for (int col = 0; col < w; ++col, a += sx, b += ux, c += 3U + (v & 1U)) {
            const uint32_t p = tri4(a >> 2U);
            const uint32_t q = tri4(b >> 2U);
            const uint32_t r = saw4(c);
            const uint32_t fine = ((c >> 5U) ^ (a >> 4U) ^ (b >> 5U)) & 3U;
            out[col] = color(pal, (p + (q >> 1U) + (r >> 3U) + fine) & 15U);
        }
    }
}

void renderCurtains(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t bandShift = 2U + (v & 3U);
    const uint32_t fineShift = 1U + ((v >> 1U) & 3U);
    const uint32_t slope = 1U + ((v * 3U) & 7U);
    const uint32_t speed = 1U + ((v >> 2U) & 3U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        const uint32_t drape = tri4(((gy * (3U + (v & 3U))) + tick * speed * 8U + v * 23U) >> 2U);
        const uint32_t fold = (gy + (tick >> fineShift) + v * 3U) >> bandShift;
        uint16_t* out = dst + row * w;
        uint32_t xPhase = static_cast<uint32_t>(x) * slope + gy * (slope + 2U) + tick * (speed + 1U) * 8U + v * 31U;
        uint32_t weave = static_cast<uint32_t>(x) + (tick >> 1U);
        for (int col = 0; col < w; ++col, xPhase += slope, ++weave) {
            const uint32_t pleat = tri4(xPhase >> 2U);
            const uint32_t seam = ((weave >> fineShift) ^ fold ^ (xPhase >> 5U)) & 3U;
            out[col] = color(pal, (drape + (pleat >> 1U) + seam) & 15U);
        }
    }
}

void renderMoire(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t sx = 1U + (v & 7U);
    const uint32_t sy = 2U + ((v * 5U) & 7U);
    const uint32_t shiftA = 3U + (v & 3U);
    const uint32_t shiftB = 4U + ((v >> 1U) & 3U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        uint32_t a = static_cast<uint32_t>(x) * sx + gy * sy + tick * (1U + (v & 3U)) + v * 11U;
        uint32_t b = static_cast<uint32_t>(x) * (sy + 1U) - gy * (sx + 2U) - tick * (2U + ((v >> 2U) & 3U)) + v * 17U;
        uint32_t c = static_cast<uint32_t>(x) * (sx + sy) + gy * (sx + 1U) + tick + v * 23U;
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col, a += sx, b += sy + 1U, c += sx + sy) {
            const uint32_t planeA = (a >> shiftA) ^ (a >> (shiftA + 3U));
            const uint32_t planeB = (b >> shiftB) ^ (c >> (shiftB + 1U));
            const uint32_t beat = (planeA & planeB) ^ (planeA >> 2U) ^ (planeB >> 3U);
            const uint32_t broad = tri4(a >> 2U) + (tri4(b >> 2U) >> 1U);
            out[col] = color(pal, (broad + (beat >> 1U)) & 15U);
        }
    }
}

void renderMosaics(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t shiftX = 4U + (v & 1U);
    const uint32_t shiftY = 4U + ((v >> 1U) & 1U);
    const uint32_t maskX = (1U << shiftX) - 1U;
    const uint32_t maskY = (1U << shiftY) - 1U;
    const uint32_t cxOffset = tick * (1U + (v & 3U));
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        const uint32_t cy = gy >> shiftY;
        const uint32_t ly = gy & maskY;
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col);
            const uint32_t movingX = gx + cxOffset;
            const uint32_t cx = movingX >> shiftX;
            const uint32_t lx = movingX & maskX;
            const uint32_t hash = latticeHash(cx + (v >> 2U) * 7U,
                                               cy + (v >> 2U) * 3U, tick);
            const uint32_t centerX = (hash >> 1U) & maskX;
            const uint32_t centerY = (hash >> 5U) & maskY;
            const uint32_t dx = abs32(static_cast<int32_t>(lx) - static_cast<int32_t>(centerX));
            const uint32_t dy = abs32(static_cast<int32_t>(ly) - static_cast<int32_t>(centerY));
            const uint32_t diamond = dx + dy;
            const uint32_t border = ((lx == 0U) | (ly == 0U) | (lx == maskX) | (ly == maskY)) ? 15U : 0U;
            const uint32_t material = ((hash >> 9U) & 7U) +
                                      (diamond >> (shiftX - 2U)) + border;
            out[col] = color(pal, material);
        }
    }
}

void renderChannels(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t ax = 1U + (v & 7U), ay = 2U + ((v * 3U) & 7U);
    const uint32_t bx = 2U + ((v >> 1U) & 7U), by = 1U + ((v * 5U) & 7U);
    const uint32_t cx = 1U + ((v * 3U) & 7U), cy = 3U + ((v >> 2U) & 7U);
    const uint32_t sa = 1U + (v & 3U), sb = 1U + ((v >> 1U) & 3U), sc = 1U + ((v >> 2U) & 3U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        uint32_t r = static_cast<uint32_t>(x) * ax + gy * ay + tick * sa + v * 17U;
        uint32_t g = static_cast<uint32_t>(x) * bx - gy * by - tick * sb + v * 29U;
        uint32_t b = static_cast<uint32_t>(x) * cx + gy * cy + tick * sc + v * 7U;
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col, r += ax, g += bx, b += cx) {
            const uint32_t red = (r >> (6U + (v & 3U))) & 7U;
            const uint32_t green = (g >> (7U + ((v >> 1U) & 3U))) & 7U;
            const uint32_t blue = (b >> (8U + ((v >> 2U) & 3U))) & 7U;
            const uint32_t fine = ((r >> 5U) ^ (g >> 6U) ^ (b >> 7U)) & 3U;
            out[col] = color(pal, ((red << 1U) + (green << 1U) + blue + fine) & 15U);
        }
    }
}

void renderKaleidos(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t scaleA = 1U + (v & 3U);
    const uint32_t scaleB = 1U + ((v >> 1U) & 3U);
    const uint32_t shift = 1U + ((v >> 2U) & 2U);
    for (int row = 0; row < h; ++row) {
        const int gy = y + row;
        const uint32_t fy = abs32(gy - (112 + static_cast<int>(v & 15U)));
        uint16_t* out = dst + row * w;
        uint32_t a = static_cast<uint32_t>(fy * scaleA + tick * (1U + (v & 1U)));
        uint32_t b = static_cast<uint32_t>((fy + (fy >> shift)) * scaleB - tick * (1U + ((v >> 1U) & 3U)));
        for (int col = 0; col < w; ++col) {
            const uint32_t fx = abs32((x + col) - (144 + static_cast<int>((v * 7U) & 31U)));
            const uint32_t u = fx + (fy >> 1U);
            const uint32_t z = fy + (fx >> 1U);
            const uint32_t p = tri4((a + fx * (scaleB + 1U)) >> 2U);
            const uint32_t q = tri4((b + z * (scaleA + 1U)) >> 2U);
            const uint32_t seam = ((u ^ (z >> 1U)) >> (3U + (v & 3U))) & 7U;
            out[col] = color(pal, ((p + (q ^ seam)) + ((u >> 4U) & 3U)) & 15U);
        }
    }
}

void renderRaster(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t shiftX = 2U + (v & 3U);
    const uint32_t shiftY = 2U + ((v >> 1U) & 3U);
    const uint32_t slope = 1U + ((v * 5U) & 7U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        const uint32_t rowBand = (gy + (tick >> (1U + (v & 3U)))) >> shiftY;
        const uint32_t scan = tri4(gy * (slope + 2U) + tick * (1U + ((v >> 2U) & 3U)) + v * 13U);
        uint16_t* out = dst + row * w;
        uint32_t phase = static_cast<uint32_t>(x) * slope + gy * (slope + 1U) + tick + v * 23U;
        for (int col = 0; col < w; ++col, phase += slope) {
            const uint32_t gx = static_cast<uint32_t>(x + col);
            const uint32_t column = (gx + (tick >> 1U)) >> shiftX;
            const uint32_t gate = ((column ^ (rowBand << 1U) ^ (column >> 2U)) & 7U);
            const uint32_t fine = (phase >> (3U + (v & 3U))) & 7U;
            out[col] = color(pal, (scan + gate + fine) & 15U);
        }
    }
}

void renderBeams(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const int cx = 156 + static_cast<int>((v * 11U) & 31U);
    const int cy = 106 + static_cast<int>((v * 7U) & 31U);
    const uint32_t slope = 1U + (v & 7U);
    const uint32_t shift = 2U + ((v >> 1U) & 2U);
    for (int row = 0; row < h; ++row) {
        const int dy = y + row - cy;
        uint16_t* out = dst + row * w;
        const int signedSlope = dy * static_cast<int>(slope);
        const int step = signedSlope < 0
            ? -static_cast<int>((0U - static_cast<uint32_t>(signedSlope)) >> shift)
            : static_cast<int>(static_cast<uint32_t>(signedSlope) >> shift);
        for (int col = 0; col < w; ++col) {
            const int dx = x + col - cx;
            const uint32_t horizontal = abs32(dy);
            const uint32_t diagA = abs32(dx - step);
            const uint32_t diagB = abs32(dx + step);
            const uint32_t cross = (diagA < (3U + (v & 3U))) | ((diagB < (3U + ((v >> 1U) & 3U))) << 1U);
            const uint32_t depth = (abs32(dx) + horizontal) >> (2U + (v & 3U));
            const uint32_t pulse = tri4((diagA * (1U + (v & 3U))) + (diagB << 1U) +
                                        tick * (16U + ((v >> 2U) & 3U) * 8U));
            out[col] = color(pal, ((depth + pulse) ^ (cross * 9U)) & 15U);
        }
    }
}

void renderCells(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t shift = 4U + (v & 1U);
    const uint32_t mask = (1U << shift) - 1U;
    const uint32_t move = 1U + ((v >> 1U) & 3U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        const uint32_t cy = gy >> shift;
        const uint32_t ly = gy & mask;
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col);
            const uint32_t movedX = gx + tick * move;
            const uint32_t cx = movedX >> shift;
            const uint32_t lx = movedX & mask;
            const uint32_t hash = latticeHash(cx + v * 7U, cy + v * 3U, tick);
            const uint32_t bit = (hash >> ((lx ^ (ly << 1U)) & 15U)) & 1U;
            const uint32_t neighbor = ((cx + cy + (tick >> 3U)) ^ (lx >> 2U) ^ (ly >> 2U)) & 7U;
            const uint32_t edge = ((lx == 0U) | (ly == 0U) | (lx == mask) | (ly == mask)) ? 8U : 0U;
            const uint32_t macro = (hash >> 8U) & 7U;
            out[col] = color(pal, (macro + neighbor + (bit << 2U) + edge) & 15U);
        }
    }
}

void renderMasks(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t bitShift = 2U + (v & 3U);
    const uint32_t rowShift = 2U + ((v >> 1U) & 3U);
    const uint32_t slope = 1U + ((v * 3U) & 7U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        const uint32_t rowPlane = (gy + (tick >> 1U)) >> rowShift;
        uint16_t* out = dst + row * w;
        uint32_t phase = static_cast<uint32_t>(x) * slope + gy * (slope + 3U) + tick * (1U + (v & 3U)) + v * 19U;
        for (int col = 0; col < w; ++col, phase += slope) {
            const uint32_t gx = static_cast<uint32_t>(x + col) + tick;
            const uint32_t planeA = (gx >> (bitShift + 2U)) ^ (gx >> (bitShift + 4U));
            const uint32_t planeB = rowPlane ^ (rowPlane >> 2U) ^ (phase >> 5U);
            const uint32_t planeC = (gx + (gy << 1U) + (phase >> 3U)) >> (bitShift + 3U);
            const uint32_t cut = (planeA & planeB) ^ (planeB >> 1U) ^ (planeC & (planeA >> 1U));
            const uint32_t macro = tri4((phase + gy * (3U + (v & 3U))) >> 2U);
            const uint32_t base = (macro + saw4(gx * (2U + (v & 3U)) - gy)) & 15U;
            out[col] = color(pal, ((cut & 3U) == 0U) ? (base ^ 15U) : (base ^ cut));
        }
    }
}

void renderInterference(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t ax = 1U + (v & 3U), ay = 2U + ((v * 5U) & 7U);
    const uint32_t bx = 2U + ((v >> 1U) & 7U), by = 1U + ((v * 3U) & 7U);
    const uint32_t cx = 1U + ((v * 7U) & 7U), cy = 3U + ((v >> 2U) & 7U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        uint32_t a = static_cast<uint32_t>(x) * ax + gy * ay + tick + v * 13U;
        uint32_t b = static_cast<uint32_t>(x) * bx - gy * by - tick * 2U + v * 29U;
        uint32_t c = static_cast<uint32_t>(x) * cx + gy * cy + tick * 3U + v * 7U;
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col, a += ax, b += bx, c += cx) {
            const uint32_t low = tri4(a >> 2U);
            const uint32_t mid = tri4(b >> 2U);
            const uint32_t high = saw4(c);
            const uint32_t beat = ((a >> 5U) ^ (b >> 6U) ^ (c >> 7U)) & 7U;
            out[col] = color(pal, (low + (mid ^ (high >> 1U)) + beat) & 15U);
        }
    }
}

void renderContours(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const int cx = 130 + static_cast<int>((v * 13U) & 63U);
    const int cy = 91 + static_cast<int>((v * 9U) & 63U);
    const uint32_t stretch = 1U + (v & 3U);
    const uint32_t skew = 1U + ((v >> 1U) & 3U);
    for (int row = 0; row < h; ++row) {
        const int dy = y + row - cy;
        const uint32_t vy = abs32(dy) * stretch;
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const int dx = x + col - cx;
            const uint32_t vx = abs32(dx) * skew;
            const uint32_t outer = (vx > vy) ? vx : vy;
            const uint32_t inner = (vx < vy) ? vx : vy;
            const uint32_t superRadius = outer + (inner >> 1U);
            const uint32_t texture = ((static_cast<uint32_t>(dx + dy) >> (2U + (v & 3U))) ^ (static_cast<uint32_t>(dx - dy) >> (3U + ((v >> 1U) & 3U)))) & 7U;
            const uint32_t ring = tri4(superRadius + tick * (1U + ((v >> 2U) & 3U)));
            out[col] = color(pal, (ring + texture + ((superRadius >> 4U) & 3U)) & 15U);
        }
    }
}

void renderTopography(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t ax = 1U + (v & 7U), ay = 2U + ((v * 3U) & 7U);
    const uint32_t bx = 2U + ((v >> 1U) & 7U), by = 1U + ((v * 5U) & 7U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        uint32_t a = static_cast<uint32_t>(x) * ax + gy * ay + tick * 8U + v * 17U;
        uint32_t b = static_cast<uint32_t>(x) * bx - gy * by - tick * 4U + v * 29U;
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col, a += ax, b += bx) {
            const uint32_t height = (tri4(a >> 3U) + tri4(b >> 4U)) >> 1U;
            const uint32_t strata = ((a >> 6U) ^ (b >> 7U) ^ (a >> 9U)) & 3U;
            const uint32_t ridge = (((a >> 5U) + (b >> 6U)) & 7U) == 0U ? 5U : 0U;
            out[col] = color(pal, (height + strata + ridge) & 15U);
        }
    }
}

void renderTextile(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t shiftX = 3U + (v & 3U);
    const uint32_t shiftY = 3U + ((v >> 2U) & 3U);
    const uint32_t slope = 1U + ((v * 5U) & 7U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        const uint32_t rowThread = (gy + (tick >> 1U) + v * 3U) >> shiftY;
        uint32_t phase = static_cast<uint32_t>(x) * slope + gy * (slope + 3U) + tick * 8U + v * 23U;
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col, phase += slope) {
            const uint32_t gx = static_cast<uint32_t>(x + col) + tick;
            const uint32_t columnThread = gx >> shiftX;
            const uint32_t warp = tri4(phase >> 2U);
            const uint32_t overUnder = (columnThread ^ rowThread ^ (columnThread >> 2U)) & 7U;
            const uint32_t crossing = ((gx & ((1U << shiftX) - 1U)) == 0U ? 4U : 0U) |
                                      ((gy & ((1U << shiftY) - 1U)) == 0U ? 8U : 0U);
            out[col] = color(pal, (overUnder + (warp >> 1U) + crossing) & 15U);
        }
    }
}

void renderFacets(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t slopeX = 1U + (v & 7U);
    const uint32_t slopeY = 1U + ((v >> 2U) & 7U);
    const uint32_t coarseX = 4U + ((v >> 1U) & 3U);
    const uint32_t coarseY = 4U + ((v >> 3U) & 3U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        uint32_t u = static_cast<uint32_t>(x) * slopeX + gy * (slopeY + 1U) + tick * 2U + v * 13U;
        uint32_t q = static_cast<uint32_t>(x) * (slopeX + 3U) - gy * slopeY - tick * 3U + v * 19U;
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col, u += slopeX, q += slopeX + 3U) {
            const uint32_t planeA = (u >> coarseX) ^ (u >> (coarseX + 3U));
            const uint32_t planeB = (q >> coarseY) ^ (q >> (coarseY + 2U));
            const uint32_t facet = (planeA ^ (planeB << 1U) ^ ((planeA + planeB) >> 2U)) & 7U;
            const uint32_t sheen = tri4((u + (q << 1U)) >> 3U);
            out[col] = color(pal, (facet + (sheen >> 1U)) & 15U);
        }
    }
}

void renderComets(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned v, unsigned pal) {
    const uint32_t slope = 1U + (v & 7U);
    const uint32_t speed = 1U + ((v >> 2U) & 7U);
    const uint32_t centerX = 80U + ((v * 29U) & 127U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        const uint32_t head = tri4(gy * (slope + 2U) + tick * 16U * speed + v * 13U);
        const int headX = static_cast<int>(centerX + head * (2U + (v & 3U))) - static_cast<int>((tick * speed) & 63U);
        const int laneY = static_cast<int>((gy * slope) >> 2U);
        const int diagonalX = headX + static_cast<int>((gy * (slope + 3U)) >> 3U) - laneY;
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const int gx = x + col;
            const uint32_t tail = abs32(gx - headX);
            const uint32_t slash = abs32(gx - diagonalX);
            const uint32_t streak = tri4((tail * (1U + (v & 3U)) + tick * 12U * speed) >> 2U);
            const uint32_t sparks = ((static_cast<uint32_t>(gx) >> (2U + (v & 3U))) ^
                                     (gy >> (2U + ((v >> 1U) & 3U))) ^ (tick >> 1U)) & 3U;
            const uint32_t glow = tail < (5U + (v & 7U)) ? 7U : 0U;
            out[col] = color(pal, (streak + (slash >> 4U) + sparks + glow) & 15U);
        }
    }
}

bool validRect(const uint16_t* dst, int x, int y, int w, int h, unsigned scene) {
    return dst != nullptr && scene < kRetro31ArtPackCount && x >= 0 && y >= 0 && w > 0 && h > 0 &&
           x <= 320 && y <= 240 && w <= 320 - x && h <= 240 - y;
}

}  // namespace

void renderRetro31ArtPack(uint16_t* dst, int x, int y, int w, int h,
                          uint32_t tick, unsigned local_scene) {
    if (!validRect(dst, x, y, w, h, local_scene)) return;
    const unsigned family = local_scene >> 5U;
    const unsigned variant = local_scene & 31U;
    switch (family) {
        case 0: renderWaves(dst, x, y, w, h, tick, variant, 0); break;
        case 1: renderCurtains(dst, x, y, w, h, tick, variant, 1); break;
        case 2: renderMoire(dst, x, y, w, h, tick, variant, 2); break;
        case 3: renderMosaics(dst, x, y, w, h, tick, variant, 3); break;
        case 4: renderChannels(dst, x, y, w, h, tick, variant, 4); break;
        case 5: renderKaleidos(dst, x, y, w, h, tick, variant, 5); break;
        case 6: renderRaster(dst, x, y, w, h, tick, variant, 6); break;
        case 7: renderBeams(dst, x, y, w, h, tick, variant, 7); break;
        case 8: renderCells(dst, x, y, w, h, tick, variant, 8); break;
        case 9: renderMasks(dst, x, y, w, h, tick, variant, 9); break;
        case 10: renderInterference(dst, x, y, w, h, tick, variant, 10); break;
        case 11: renderContours(dst, x, y, w, h, tick, variant, 11); break;
        case 12: renderTopography(dst, x, y, w, h, tick, variant, 12); break;
        case 13: renderTextile(dst, x, y, w, h, tick, variant, 13); break;
        case 14: renderFacets(dst, x, y, w, h, tick, variant, 14); break;
        case 15: renderComets(dst, x, y, w, h, tick, variant, 15); break;
        default: break;
    }
}

const char* retro31ArtPackName(unsigned index) {
    return index < kRetro31ArtPackCount ? kNames[index].data() : "unknown";
}

unsigned retro31ArtPackCount() { return kRetro31ArtPackCount; }

uint8_t retro31ArtPackTargetFps(unsigned index) {
    return index < kRetro31ArtPackCount ? 31U : 0U;
}

}  // namespace vl
