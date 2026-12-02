#include "material_nature.h"

#include <stdlib.h>

#include "material_noise_cache.h"

namespace vl {
namespace {

constexpr int kGridW = 81;
constexpr int kGridH = 61;
constexpr int kGridCount = kGridW * kGridH;
#if defined(ARDUINO_ARCH_ESP32)
uint8_t* g_fieldA = nullptr;
uint8_t* g_fieldB = nullptr;
#else
uint8_t g_hostFieldStorage[2 * kGridCount];
uint8_t* g_fieldA = g_hostFieldStorage;
uint8_t* g_fieldB = g_hostFieldStorage + kGridCount;
#endif
uint32_t g_cachedTick = 0xffffffffu;
uint8_t g_cachedEffect = 0xffu;
bool g_prepared = false;

const int8_t kSine64[64] = {
    0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 127,
    127, 127, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
    0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122,
    -125, -127, -127, -127, -125, -122, -117, -112, -106, -98, -90, -81,
    -71, -60, -49, -37, -25, -12};

inline int clampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
inline int absi(int v) { return v < 0 ? -v : v; }
inline int sin64(uint32_t i) { return kSine64[i & 63u]; }

inline uint32_t mixHash(uint32_t v) {
    v ^= v >> 16;
    v *= 0x7feb352du;
    v ^= v >> 15;
    v *= 0x846ca68bu;
    v ^= v >> 16;
    return v;
}

inline uint8_t hashCell(uint32_t x, uint32_t y, uint32_t seed) {
    const uint32_t h = mixHash(x * 0x9e3779b9u ^ y * 0x85ebca6bu ^ seed);
    return static_cast<uint8_t>(h >> 24);
}

inline uint8_t smooth8(uint8_t f) {
    const uint32_t n = static_cast<uint32_t>(f) * f * (765u - 2u * f);
    return static_cast<uint8_t>((n + 32512u) / 65025u);
}

inline uint8_t lerp8(uint8_t a, uint8_t b, uint8_t f) {
    const int delta = static_cast<int>(b) - static_cast<int>(a);
    return static_cast<uint8_t>(clampi(static_cast<int>(a) + delta * f / 255, 0, 255));
}

typedef NoiseCorners<uint8_t, uint32_t> NoiseCache;

struct FbmCache {
    NoiseCache octave[3];
};

uint8_t valueNoise(NoiseCache& cache, uint32_t xQ8, uint32_t yQ8, uint32_t seed) {
    const uint32_t ix = xQ8 >> 8;
    const uint32_t iy = yQ8 >> 8;
    const uint8_t fx = smooth8(static_cast<uint8_t>(xQ8));
    const uint8_t fy = smooth8(static_cast<uint8_t>(yQ8));
    noiseCorners(cache, ix, iy, [seed](uint32_t x, uint32_t y) { return hashCell(x, y, seed); });
    return lerp8(lerp8(cache.a, cache.b, fx), lerp8(cache.c, cache.d, fx), fy);
}

uint8_t fbm(FbmCache& cache, uint32_t xQ8, uint32_t yQ8, uint32_t seed) {
    const uint8_t a = valueNoise(cache.octave[0], xQ8, yQ8, seed);
    const uint8_t b = valueNoise(cache.octave[1], xQ8 * 2u + 0x1100u,
                                 yQ8 * 2u + 0x2d00u, seed ^ 0x68bc21ebu);
    const uint8_t c = valueNoise(cache.octave[2], xQ8 * 4u + 0x3500u,
                                 yQ8 * 4u + 0x0b00u, seed ^ 0x02e5be93u);
    return static_cast<uint8_t>((55u * a + 30u * b + 15u * c + 50u) / 100u);
}

// Exact row form of sampleGrid for in-bounds rows: the vertical weights are
// applied per grid column once per row, then each pixel applies the horizontal
// weights. All products are integers before the single final division, so the
// result equals sampleGrid() bit-for-bit. In-bounds output (x < 320, y < 240)
// never reaches the padded grid's clamp branches.
int16_t g_rowA[kGridW];
int16_t g_rowB[kGridW];

void prepareRowColumns(int y, int gx0, int gx1) {
    const int gy = y >> 2;
    const int fy = y & 3;
    const uint8_t* a0 = g_fieldA + gy * kGridW;
    const uint8_t* b0 = g_fieldB + gy * kGridW;
    for (int gx = gx0; gx <= gx1; ++gx) {
        g_rowA[gx] = static_cast<int16_t>(a0[gx] * (4 - fy) + a0[gx + kGridW] * fy);
        g_rowB[gx] = static_cast<int16_t>(b0[gx] * (4 - fy) + b0[gx + kGridW] * fy);
    }
}

inline uint8_t rowSample(const int16_t* columns, int x) {
    const int gx = x >> 2;
    const int fx = x & 3;
    return static_cast<uint8_t>((columns[gx] * (4 - fx) + columns[gx + 1] * fx + 8) / 16);
}

inline uint16_t rgb565(int r, int g, int b) {
    return static_cast<uint16_t>(((clampi(r, 0, 255) >> 3) << 11) |
                                 ((clampi(g, 0, 255) >> 2) << 5) |
                                 (clampi(b, 0, 255) >> 3));
}
inline int red8(uint16_t c) { return ((c >> 11) & 31) * 255 / 31; }
inline int green8(uint16_t c) { return ((c >> 5) & 63) * 255 / 63; }
inline int blue8(uint16_t c) { return (c & 31) * 255 / 31; }

inline uint16_t blend(uint16_t a, uint16_t b, int amount) {
    amount = clampi(amount, 0, 255);
    return rgb565((red8(a) * (255 - amount) + red8(b) * amount) / 255,
                  (green8(a) * (255 - amount) + green8(b) * amount) / 255,
                  (blue8(a) * (255 - amount) + blue8(b) * amount) / 255);
}

inline uint16_t scale(uint16_t c, int amount) {
    amount = clampi(amount, 0, 255);
    return rgb565(red8(c) * amount / 255,
                  green8(c) * amount / 255,
                  blue8(c) * amount / 255);
}

inline uint16_t add(uint16_t a, int r, int g, int b) {
    return rgb565(red8(a) + r, green8(a) + g, blue8(a) + b);
}

inline int approximateLength(int x, int y) {
    const int ax = absi(x), ay = absi(y);
    const int hi = ax > ay ? ax : ay;
    const int lo = ax > ay ? ay : ax;
    return hi + (lo * 3) / 8;
}

inline bool ellipse(int dx, int dy, int rx, int ry) {
    if (absi(dx) > rx || absi(dy) > ry) return false;
    return dx * dx * ry * ry + dy * dy * rx * rx <= rx * rx * ry * ry;
}

int segmentDistance(int x, int y, int x1, int y1, int x2, int y2) {
    const int dx = x2 - x1;
    const int dy = y2 - y1;
    const int denom = dx * dx + dy * dy;
    if (denom <= 0) return approximateLength(x - x1, y - y1);
    int t = ((x - x1) * dx + (y - y1) * dy) * 256 / denom;
    t = clampi(t, 0, 256);
    const int px = x1 + dx * t / 256;
    const int py = y1 + dy * t / 256;
    return approximateLength(x - px, y - py);
}

// Base colour as a pure function of the field byte `a`. For foam, powder,
// rust, plant, fungus and mite the opening blend chain depends on `a` only, so
// it is memoised in one 256-entry table (512 bytes) that is rebuilt when the
// selected effect changes. Entries are produced by the exact same blend()
// expressions, so every pixel is unchanged. On the target the table is one
// heap allocation made on first use (static DRAM is nearly full); if that
// allocation fails, pixels evaluate baseColour() directly with equal output.
#if defined(ARDUINO_ARCH_ESP32) && !defined(VLAB_FORCE_NO_LUT)
uint16_t* g_baseStorage = nullptr;
#elif !defined(VLAB_FORCE_NO_LUT)
uint16_t g_hostBaseStorage[256];
uint16_t* g_baseStorage = g_hostBaseStorage;
#else
uint16_t* g_baseStorage = nullptr;
#endif
const uint16_t* g_baseByA = nullptr;  // null: use baseColour(g_baseEffect, a)
uint8_t g_baseEffect = 0xffu;

uint16_t baseColour(unsigned effect, uint8_t a) {
    switch (effect) {
        case 0: return blend(rgb565(5, 22, 31), rgb565(9, 59, 68), a / 2);
        case 1: return blend(rgb565(67, 38, 20), rgb565(121, 77, 37), (a * 2) / 3);
        case 4: {
            uint16_t color = rgb565(26, 13, 9);
            const int coverage = clampi((static_cast<int>(a) - 45) * 2, 0, 255);
            color = blend(color, rgb565(86, 35, 17), coverage);
            return blend(color, rgb565(153, 65, 23), clampi((static_cast<int>(a) - 104) * 2, 0, 155));
        }
        case 5: return blend(rgb565(2, 10, 6), rgb565(7, 26, 10), a / 4);
        case 6: return blend(rgb565(20, 9, 22), rgb565(67, 30, 62), a / 2);
        case 7: return blend(rgb565(3, 7, 20), rgb565(7, 28, 39), a / 3);
        default: return 0;
    }
}

void selectBaseTable(unsigned effect) {
#if defined(ARDUINO_ARCH_ESP32) && !defined(VLAB_FORCE_NO_LUT)
    if (!g_baseStorage) g_baseStorage = static_cast<uint16_t*>(malloc(256 * sizeof(uint16_t)));
#endif
    if (g_baseEffect == effect && (g_baseByA || !g_baseStorage)) return;
    if (g_baseStorage) {
        for (int a = 0; a < 256; ++a) g_baseStorage[a] = baseColour(effect, static_cast<uint8_t>(a));
    }
    g_baseByA = g_baseStorage;
    g_baseEffect = static_cast<uint8_t>(effect);
}

inline uint16_t baseFor(uint8_t a) {
    return g_baseByA ? g_baseByA[a] : baseColour(g_baseEffect, a);
}

uint16_t foamPixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick) {
    const uint32_t rise = (tick >> 2) & 255u;
    const int yy = (y + static_cast<int>(rise)) % 240;
    const int cellX = x / 20;
    const int cellY = yy / 20;
    const int lx = x - cellX * 20;
    const int ly = yy - cellY * 20;
    const uint8_t seed = hashCell(static_cast<uint32_t>(cellX),
                                  static_cast<uint32_t>(cellY), 0x51a7u);
    const int cx = 6 + (seed & 7u);
    const int cy = 6 + ((seed >> 3) & 7u);
    const int d = approximateLength(lx - cx, ly - cy);
    const int radius = 5 + ((seed >> 6) & 3u);
    uint16_t color = baseFor(a);
    color = blend(color, rgb565(76, 134, 130), b / 3);
    if (d < radius - 2) color = blend(color, rgb565(102, 155, 148), 135);
    if (absi(d - radius) <= 1) color = add(color, 34, 57, 51);
    if (lx < cx - radius / 2 && ly < cy - radius / 2 && d < radius) {
        color = add(color, 54, 74, 72);
    }
    const int smallD = approximateLength(lx - (19 - cx), ly - (19 - cy));
    const int smallR = 2 + ((seed >> 4) & 1u);
    if (absi(smallD - smallR) <= 1) color = add(color, 26, 43, 41);
    const int micro = ((x + 2 * yy + static_cast<int>((tick >> 1) & 31u)) & 31);
    if (micro == 0 && (seed & 3u) == 0u) color = add(color, 18, 31, 32);
    return color;
}

uint16_t powderPixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick) {
    const uint8_t cluster = hashCell(static_cast<uint32_t>(x / 3),
                                     static_cast<uint32_t>(y / 3), 0x706f77u);
    const uint8_t grain = hashCell(static_cast<uint32_t>(x / 2),
                                   static_cast<uint32_t>(y / 2), 0x0c1ea7u);
    const int facet = (x * 13 + y * 7 + static_cast<int>(cluster)) & 31;
    uint16_t color = baseFor(a);
    color = blend(color, rgb565(192, 139, 78), (cluster / 3) + (facet > 23 ? 24 : 0));
    if ((grain & 31u) == 0u) color = scale(color, 104);
    if (facet < 3 || facet > 28) color = add(color, 14, 10, 3);
    const uint32_t shimmer = (tick / 18u + cluster + x / 17u + y / 23u) & 31u;
    if (shimmer == 0u && grain > 244u) color = add(color, 66, 58, 43);
    if (a > 218u && b < 78u) color = blend(color, rgb565(46, 31, 22), 85);
    return color;
}

uint16_t icePixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick) {
    const int cellY = y / 28;
    const int rowOffset = (cellY & 1) ? 16 : 0;
    const int shiftedX = x + rowOffset;
    const int cellX = shiftedX / 32;
    const int lx = shiftedX % 32;
    const int ly = y % 28;
    const uint8_t seed = hashCell(static_cast<uint32_t>(cellX),
                                  static_cast<uint32_t>(cellY), 0x1ce33u);
    const int centreX = 15 + ((seed >> 4) & 3u) - 1;
    const int centreY = 13 + ((seed >> 6) & 3u) - 1;
    const int tri = (lx * 2 + ly * 3 + seed) % 32;
    const bool plane = tri < 10 || (tri >= 21 && ((lx + cellY) & 1));
    uint16_t color = plane ? rgb565(35, 105, 154) : rgb565(17, 69, 121);
    color = blend(color, rgb565(112, 182, 210), (a + b) / 5);
    const int dx = absi(lx - centreX);
    const int dy = absi(ly - centreY);
    const bool edge = (dx >= 14 && dy <= 9) ||
                      (dy >= 12 && dx <= 10) ||
                      (dy >= 8 && dx + dy / 2 >= 16);
    const int fractureLine = (lx * 3 + ly * 5 + (seed & 31u)) % 32;
    const bool fracture = edge || fractureLine == 0 || fractureLine == 1;
    if (fracture) color = add(color, 54, 92, 105);
    const int glint = ((x + 2 * y + static_cast<int>((tick >> 1) & 63u)) & 63);
    if (glint < 2 && ((seed + b) & 7u) == 0u) color = rgb565(218, 246, 255);
    if (dx + dy < 4) color = add(color, 26, 47, 63);
    return color;
}

uint16_t wetStonePixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick) {
    const int row = y / 23;
    const int xx = (x + ((row & 1) ? 16 : 0)) % 32;
    const int yy = y % 23;
    const int cellX = (x + ((row & 1) ? 16 : 0)) / 32;
    const uint8_t stone = hashCell(static_cast<uint32_t>(cellX),
                                  static_cast<uint32_t>(row), 0x570aeu);
    uint16_t color = rgb565(18, 25, 31);
    const bool mortar = xx < 2 || yy < 2;
    if (!mortar) {
        color = blend(rgb565(43, 49, 55), rgb565(88, 91, 87), (stone + a) / 3);
        const int wet = (b * 2 + stone) / 3;
        color = blend(color, rgb565(21, 53, 69), wet / 3);
        const int sweep = (x * 2 + y + static_cast<int>((tick >> 1) & 127u)) & 127;
        if (sweep < 2 && wet > 154) color = add(color, 66, 98, 119);
        if (absi(sweep - 3) <= 1 && wet > 205) color = add(color, 28, 44, 53);
        if (((x + y * 3) & 63) == 0 && stone > 235) color = add(color, 24, 31, 37);
    }
    return color;
}

struct RustRow {
    int y;
    uint32_t tick;
    uint32_t stainIy;
    uint8_t stainFy;
    int pitBlock;
    uint8_t pit;
    int flakeBlock;
    uint8_t flake;
    int columnBlock;
    uint8_t columnSeed;
    uint32_t stainIx;
    uint8_t stainA, stainB, stainC, stainD;
    bool stainCached;
};

void beginRustRow(RustRow& r, int y, uint32_t tick) {
    const uint32_t phase = (tick >> 3) & 255u;
    const uint32_t yQ8 = static_cast<uint32_t>(y * 2 + phase * 8u);
    r.y = y;
    r.tick = tick;
    r.stainIy = yQ8 >> 8;
    r.stainFy = smooth8(static_cast<uint8_t>(yQ8));
    r.pitBlock = r.flakeBlock = r.columnBlock = -1;
    r.pit = r.flake = r.columnSeed = 0;
    r.stainIx = 0;
    r.stainA = r.stainB = r.stainC = r.stainD = 0;
    r.stainCached = false;
}

// valueNoise(x * 11 + 0x3000, y * 2 + phase * 8, 0x71a57) with the four
// lattice hashes reused while the cell column is unchanged.
uint8_t rustStain(RustRow& r, int x) {
    const uint32_t xQ8 = static_cast<uint32_t>(x * 11 + 0x3000u);
    const uint32_t ix = xQ8 >> 8;
    if (!r.stainCached || ix != r.stainIx) {
        r.stainIx = ix;
        r.stainCached = true;
        r.stainA = hashCell(ix, r.stainIy, 0x71a57u);
        r.stainB = hashCell(ix + 1u, r.stainIy, 0x71a57u);
        r.stainC = hashCell(ix, r.stainIy + 1u, 0x71a57u);
        r.stainD = hashCell(ix + 1u, r.stainIy + 1u, 0x71a57u);
    }
    const uint8_t fx = smooth8(static_cast<uint8_t>(xQ8));
    return lerp8(lerp8(r.stainA, r.stainB, fx), lerp8(r.stainC, r.stainD, fx), r.stainFy);
}

uint16_t rustPixel(RustRow& r, int x, uint8_t a, uint8_t b) {
    const int y = r.y;
    const uint32_t tick = r.tick;
    if ((x >> 2) != r.pitBlock) {
        r.pitBlock = x >> 2;
        r.pit = hashCell(static_cast<uint32_t>(x / 4), static_cast<uint32_t>(y / 4), 0xc07705u);
    }
    if ((x >> 1) != r.flakeBlock) {
        r.flakeBlock = x >> 1;
        r.flake = hashCell(static_cast<uint32_t>(x / 2), static_cast<uint32_t>(y / 2), 0x0a57u);
    }
    const uint8_t pit = r.pit;
    const uint8_t flake = r.flake;
    uint16_t color = baseFor(a);
    color = blend(color, rgb565(191, 111, 39), (b > 166u ? b - 142u : b / 7u));

    // The warped field makes discrete corrosion plates; their narrow dark
    // boundaries and thin copper shoulders stop the surface reading as flat
    // orange grain. Slowly advancing phase makes the plate contrast breathe.
    const int plateDistance = absi(static_cast<int>(a) - 142);
    if (plateDistance <= 5) color = blend(color, rgb565(46, 22, 13), 126);
    else if (plateDistance <= 10) color = add(color, 27, 14, 5);

    // Water drains leave long uneven runs below a column-specific start point.
    if (x / 15 != r.columnBlock) {
        r.columnBlock = x / 15;
        r.columnSeed = hashCell(static_cast<uint32_t>(x / 15), 0u, 0xd71u);
    }
    const uint8_t columnSeed = r.columnSeed;
    const int dripX = (x % 15) - (columnSeed % 15u);
    const int dripStart = 28 + ((columnSeed >> 3) & 63u);
    if (absi(dripX) <= 1 && y > dripStart && rustStain(r, x) > 102u) {
        color = blend(color, rgb565(45, 21, 13), 126);
        if (absi(dripX) == 1) color = add(color, 24, 12, 4);
    }

    const int crack = absi(((x * 7 + y * 3 + static_cast<int>(a)) % 37) - 18);
    if (crack <= 0 && a > 160u && pit > 90u) color = blend(color, rgb565(37, 17, 10), 158);
    else if (crack == 1 && a > 160u && pit > 90u) color = add(color, 21, 10, 3);
    if (flake > 221u) color = add(color, 26, 17, 7);
    if (pit > 233u && a > 95u) color = scale(color, 84);
    const int streakX = static_cast<int>((pit + x / 23) % 11u);
    if (streakX == 0) {
        const uint8_t stain = rustStain(r, x);
        if (y > (stain / 2) && stain > 130u) color = scale(color, 132);
    }
    const uint32_t glint = (tick / 21u + pit + x / 7u) & 63u;
    if (glint == 1u && b > 220u) color = add(color, 49, 27, 7);
    return color;
}

struct PlantRow {
    int y;
    uint32_t tick;
    int stemX[3];
    int sway[3];
    int row;
    int centerY;
    int side;
    int moteBlock;
    uint8_t mote;
};

void beginPlantRow(PlantRow& p, int y, uint32_t tick) {
    const uint32_t phase = (tick >> 1) & 63u;
    p.y = y;
    p.tick = tick;
    p.stemX[0] = 48 + sin64((static_cast<uint32_t>(y / 6) + phase + 5u) & 63u) * 7 / 127;
    p.stemX[1] = 160 + sin64((static_cast<uint32_t>(y / 6) + phase) & 63u) * 8 / 127;
    p.stemX[2] = 272 + sin64((static_cast<uint32_t>(y / 6) + phase + 19u) & 63u) * 7 / 127;
    p.row = y / 20;
    p.centerY = p.row * 20 + 10;
    p.side = (p.row & 1) ? 1 : -1;
    for (int vine = 0; vine < 3; ++vine)
        p.sway[vine] = sin64((phase + static_cast<uint32_t>(vine * 13 + p.row * 2)) & 63u) * 2 / 127;
    p.moteBlock = -1;
    p.mote = 0;
}

// A vine can only touch pixels with |x - stem| <= 28: the leaf needs
// |u| <= 16 and |v| <= 8, and 65 * |dx| = |7 * 8u + 4 * 8v| (before
// truncation) bounds |dx| <= 18 with |side * (7 + sway)| <= 9; the leaflet
// bounds |x - stem| <= 19 and the stem marks need |x - stem| <= 1.
const int kPlantVineReach = 32;

uint16_t plantPixel(PlantRow& p, int x, uint8_t a, uint8_t b) {
    const int y = p.y;
    const uint32_t tick = p.tick;
    uint16_t color = baseFor(a);
    const int row = p.row;
    const int centerY = p.centerY;
    const int side = p.side;
    for (int vine = 0; vine < 3; ++vine) {
        const int stem = p.stemX[vine];
        if (absi(x - stem) > kPlantVineReach) continue;
        const int sway = p.sway[vine];
        const int dx = x - stem - side * (7 + sway);
        const int dy = y - centerY;
        const int u = (side * dx * 7 - dy * 4) / 8;
        const int v = (side * dx * 4 + dy * 7) / 8;
        const int au = absi(u), av = absi(v);
        const int halfWidth = au < 16 ? (7 * (16 - au)) / 16 + 1 : 0;
        if (au <= 16 && av <= halfWidth) {
            const int leafLight = 88 + b / 6 + clampi((16 - au) * 3, 0, 42);
            const uint16_t leaf = ((row + vine) & 3) == 0
                                      ? rgb565(59, 137, 39)
                                      : rgb565(29, 93, 28);
            color = blend(color, leaf, leafLight);
            if (av <= 1) color = add(color, 28, 42, 9);
            if (au > 13) color = add(color, 12, 18, 4);
        }

        // A smaller alternate leaflet grows from the lower side of each node,
        // so the three main stalks form fuller branching sprays.
        const int side2 = -side;
        const int dx2 = x - stem + side * 4;
        const int dy2 = y - (centerY + 6);
        const int u2 = (side2 * dx2 * 7 - dy2 * 4) / 8;
        const int v2 = (side2 * dx2 * 4 + dy2 * 7) / 8;
        const int au2 = absi(u2), av2 = absi(v2);
        const int halfWidth2 = au2 < 13 ? (5 * (13 - au2)) / 13 + 1 : 0;
        if (au2 <= 13 && av2 <= halfWidth2) {
            color = blend(color, rgb565(21, 71, 26), 134 + b / 8);
            if (av2 <= 1) color = add(color, 17, 28, 7);
        }
        if (absi(x - stem) <= 1) color = blend(color, rgb565(78, 113, 39), 180);
        if (absi(x - stem) <= 0 && ((y + vine) & 7) == 0) color = add(color, 35, 46, 14);
        if (absi(x - stem) <= 1 && (y - centerY + 10) % 20 == 10) {
            color = rgb565(154, 176, 69);
        }
    }
    if (x / 5 != p.moteBlock) {
        p.moteBlock = x / 5;
        p.mote = hashCell(static_cast<uint32_t>(x / 5), static_cast<uint32_t>(y / 5), 0x1eaful);
    }
    const uint8_t mote = p.mote;
    if (mote > 251u && ((tick / 15u + mote) & 3u) == 0u) color = add(color, 28, 46, 7);
    return color;
}

uint16_t fungusPixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick,
                     const int* swayByCap) {
    uint16_t color = baseFor(a);
    const int web = absi(static_cast<int>(a) - static_cast<int>(b));
    if (web < 7) color = add(color, 71, 60, 72);
    if (web < 3 && b > 100u) color = add(color, 32, 20, 47);

    const int centersX[3] = {63, 161, 257};
    const int baseY[3] = {153, 118, 162};
    const int radius[3] = {27, 34, 22};
    for (int i = 0; i < 3; ++i) {
        const int dx = x - centersX[i] - swayByCap[i];
        const int ry = radius[i] / 2;
        const int capDy = y - (baseY[i] - ry);
        if (absi(dx) <= radius[i] && capDy <= ry && capDy >= -ry &&
            ellipse(dx, capDy, radius[i], ry)) {
            const bool rim = absi(capDy + ry / 3) <= 1;
            color = blend(color, rgb565(193, 154, 169), 180);
            if (rim) color = add(color, 38, 30, 43);
            if (capDy < -ry / 2) color = scale(color, 176);
        }
        if (absi(dx) <= 5 && y >= baseY[i] && y <= baseY[i] + 40) {
            color = blend(color, rgb565(207, 188, 174), 194);
            if (absi(dx) <= 1) color = add(color, 20, 19, 17);
        }
        const int knot = approximateLength(dx, y - (baseY[i] + 25));
        if (absi(knot - 8) <= 1 && ((i + (tick >> 3)) & 7u) == 0u) {
            color = add(color, 56, 28, 66);
        }
    }
    const uint32_t pulse = (tick / 9u + a / 7u + x / 21u) & 63u;
    if (pulse < 3u && web < 11) color = add(color, 32, 17, 48);
    return color;
}

struct MiteSegment {
    int x1, y1, x2, y2;
    int minX, maxX, minY, maxY;  // bounding box expanded by one pixel
};

MiteSegment miteSegment(int x1, int y1, int x2, int y2) {
    MiteSegment s;
    s.x1 = x1; s.y1 = y1; s.x2 = x2; s.y2 = y2;
    s.minX = (x1 < x2 ? x1 : x2) - 1;
    s.maxX = (x1 > x2 ? x1 : x2) + 1;
    s.minY = (y1 < y2 ? y1 : y2) - 1;
    s.maxY = (y1 > y2 ? y1 : y2) + 1;
    return s;
}

// segmentDistance() projects onto the segment, so the projected point lies in
// the segment's bounding box, and approximateLength() >= max(|dx|, |dy|).
// A point outside the box expanded by one pixel therefore has distance >= 2,
// which fails both the <= 1 and == 0 tests: skipping it is exact.
inline int miteDistance(const MiteSegment& s, int dx, int dy) {
    if (dx < s.minX || dx > s.maxX || dy < s.minY || dy > s.maxY) return 2;
    return segmentDistance(dx, dy, s.x1, s.y1, s.x2, s.y2);
}

struct MiteFrame {
    uint32_t tick;
    uint32_t phase;
    int cx, cy;
    MiteSegment right[3];
    MiteSegment left[3];
    MiteSegment antennaRight;
    MiteSegment antennaLeft;
};

void beginMiteFrame(MiteFrame& m, uint32_t tick) {
    m.tick = tick;
    m.phase = (tick >> 1) & 63u;
    m.cx = 160 + sin64(m.phase) * 8 / 127;
    m.cy = 121 + sin64((m.phase + 17u) & 63u) * 3 / 127;
    for (int leg = 0; leg < 3; ++leg) {
        const int ax = (leg + 1) * 10;
        const int ay = (leg - 1) * 8;
        const int fx = ax + 27 + leg * 2;
        const int fy = ay + 31 + leg * 11;
        m.right[leg] = miteSegment(ax, ay, fx, fy);
        m.left[leg] = miteSegment(-ax, ay, -fx, fy);
    }
    m.antennaRight = miteSegment(49, -4, 68, -23);
    m.antennaLeft = miteSegment(49, 4, 68, 23);
}

uint16_t mitePixel(const MiteFrame& m, int x, int y, uint8_t a, uint8_t b,
                   int* moteBlock, uint8_t* moteValue) {
    const uint32_t tick = m.tick;
    uint16_t color = baseFor(a);
    const uint32_t phase = m.phase;
    const int dx = (x - m.cx) * 3 / 4;
    const int dy = (y - m.cy) * 3 / 4;
    const int adx = absi(dx), ady = absi(dy);
    const bool body = ellipse(dx, dy, 36, 21) ||
                      ellipse(dx - 27, dy - 1, 17, 15) ||
                      ellipse(dx - 46, dy + 1, 10, 10);
    if (body) {
        const uint32_t colourPhase = (static_cast<uint32_t>((dx - dy * 2) * 2) + phase) & 63u;
        const int waveR = sin64(colourPhase);
        const int waveG = sin64((colourPhase + 21u) & 63u);
        const int waveB = sin64((colourPhase + 42u) & 63u);
        const uint16_t chitin = rgb565(68 + (waveR + 127) * 90 / 254,
                                       24 + (waveG + 127) * 90 / 254,
                                       70 + (waveB + 127) * 116 / 254);
        color = blend(color, chitin, 220);
        if (((adx + ady * 2 + static_cast<int>(phase)) % 13) <= 1) color = scale(color, 130);
        if (ellipse(dx - 26, dy - 1, 12, 11)) color = add(color, 24, 20, 35);
        if (ellipse(dx - 45, dy - 10, 2, 2) || ellipse(dx - 45, dy + 10, 2, 2)) {
            color = rgb565(232, 248, 255);
        }
        const int glint = (dx * 2 + dy + static_cast<int>(tick / 3u)) & 63;
        if (glint < 2 && dy < 0) color = add(color, 68, 75, 78);
    }

    if (adx < 69 && ady < 71) {
        for (int leg = 0; leg < 3; ++leg) {
            const int dRight = miteDistance(m.right[leg], dx, dy);
            const int dLeft = miteDistance(m.left[leg], dx, dy);
            if (dRight <= 1 || dLeft <= 1) color = rgb565(116, 151, 173);
            if (dRight == 0 || dLeft == 0) color = add(color, 33, 38, 42);
        }
        const int antennaRight = miteDistance(m.antennaRight, dx, dy);
        const int antennaLeft = miteDistance(m.antennaLeft, dx, dy);
        if (antennaRight <= 1 || antennaLeft <= 1) color = rgb565(159, 194, 209);
    }

    if (x / 8 != *moteBlock) {
        *moteBlock = x / 8;
        *moteValue = hashCell(static_cast<uint32_t>(x / 8), static_cast<uint32_t>(y / 8), 0x6d17eu);
    }
    const uint8_t mote = *moteValue;
    if (mote > 253u && ((tick / 17u + mote) & 7u) == 0u) color = add(color, 12, 30, 44);
    if (b > 245u && ((x + y) & 31) == 0) color = add(color, 8, 22, 29);
    return color;
}

}  // namespace

void prepareNatureFx(uint32_t tick, unsigned effect) {
    if (effect >= kNatureFxCount || !g_fieldA || !g_fieldB) return;
    if (g_prepared && g_cachedTick == tick && g_cachedEffect == effect) return;
    const uint32_t phase = tick & 0x000fffffu;
    const uint32_t px = (phase * 3u) & 0x000fffffu;
    const uint32_t py = (phase * 5u + 0x1123u) & 0x000fffffu;
    NoiseCache uCache = {}, vCache = {};
    FbmCache aCache = {}, bCache = {};
    for (int gy = 0; gy < kGridH; ++gy) {
        const uint32_t y = static_cast<uint32_t>(gy * 4);
        for (int gx = 0; gx < kGridW; ++gx) {
            const uint32_t x = static_cast<uint32_t>(gx * 4);
            const int at = gy * kGridW + gx;
            const uint32_t seed = 0x5a17u + effect * 0x1f123bb5u;
            const uint8_t u = valueNoise(uCache, x * 18u + px + 0x4000u,
                                         y * 18u + py + 0x6000u, seed);
            const uint8_t v = valueNoise(vCache, x * 23u + py + 0x2000u,
                                         y * 23u + px + 0x8000u, seed ^ 0x9e3779b9u);
            int32_t wx = static_cast<int32_t>(x * 48u) +
                         (static_cast<int32_t>(u) - 128) * 5 +
                         static_cast<int32_t>(px >> 2) + 16384;
            int32_t wy = static_cast<int32_t>(y * 48u) +
                         (static_cast<int32_t>(v) - 128) * 5 +
                         static_cast<int32_t>(py >> 2) + 16384;
            if (wx < 0) wx = 0;
            if (wy < 0) wy = 0;
            g_fieldA[at] = fbm(aCache, static_cast<uint32_t>(wx), static_cast<uint32_t>(wy), seed);
            g_fieldB[at] = fbm(bCache, x * 61u + py + 0x7000u,
                               y * 61u + px + 0x5000u, seed ^ 0x02e5be93u);
        }
    }
    g_cachedTick = tick;
    g_cachedEffect = static_cast<uint8_t>(effect);
    g_prepared = true;
}

void setNatureFxStorage(uint8_t* storage, size_t bytes) {
    if (!storage || bytes < static_cast<size_t>(2 * kGridCount)) {
        g_fieldA = nullptr;
        g_fieldB = nullptr;
    } else {
        g_fieldA = storage;
        g_fieldB = storage + kGridCount;
    }
    g_prepared = false;
}

void renderNatureFx(uint16_t* dst, int x0, int y0, int width, int rows,
                    uint32_t tick, unsigned effect) {
    if (!dst || effect >= kNatureFxCount || width <= 0 || rows <= 0 ||
        x0 < 0 || y0 < 0 || x0 > kNatureFxWidth || y0 > kNatureFxHeight ||
        width > kNatureFxWidth - x0 || rows > kNatureFxHeight - y0) return;
    prepareNatureFx(tick, effect);
    if (!g_fieldA || !g_fieldB) {
        for (int i = 0; i < width * rows; ++i) dst[i] = 0;
        return;
    }
    const int gx0 = x0 >> 2;
    const int gx1 = (x0 + width - 1) >> 2;
    const int lastColumn = gx1 + 1 < kGridW ? gx1 + 1 : kGridW - 1;
    selectBaseTable(effect);
    MiteFrame mite;
    int fungusSway[3] = {0, 0, 0};
    if (effect == 7u) beginMiteFrame(mite, tick);
    if (effect == 6u) {
        for (int i = 0; i < 3; ++i)
            fungusSway[i] = sin64(((tick >> 2) + static_cast<uint32_t>(i * 17)) & 63u) * 2 / 127;
    }
    for (int row = 0; row < rows; ++row) {
        uint16_t* out = dst + row * width;
        const int y = y0 + row;
        prepareRowColumns(y, gx0, lastColumn);
        switch (effect) {
            case 0:
                for (int col = 0; col < width; ++col) {
                    const int x = x0 + col;
                    out[col] = foamPixel(x, y, rowSample(g_rowA, x), rowSample(g_rowB, x), tick);
                }
                break;
            case 1:
                for (int col = 0; col < width; ++col) {
                    const int x = x0 + col;
                    out[col] = powderPixel(x, y, rowSample(g_rowA, x), rowSample(g_rowB, x), tick);
                }
                break;
            case 2:
                for (int col = 0; col < width; ++col) {
                    const int x = x0 + col;
                    out[col] = icePixel(x, y, rowSample(g_rowA, x), rowSample(g_rowB, x), tick);
                }
                break;
            case 3:
                for (int col = 0; col < width; ++col) {
                    const int x = x0 + col;
                    out[col] = wetStonePixel(x, y, rowSample(g_rowA, x), rowSample(g_rowB, x), tick);
                }
                break;
            case 4: {
                RustRow rust;
                beginRustRow(rust, y, tick);
                for (int col = 0; col < width; ++col) {
                    const int x = x0 + col;
                    out[col] = rustPixel(rust, x, rowSample(g_rowA, x), rowSample(g_rowB, x));
                }
                break;
            }
            case 5: {
                PlantRow plant;
                beginPlantRow(plant, y, tick);
                for (int col = 0; col < width; ++col) {
                    const int x = x0 + col;
                    out[col] = plantPixel(plant, x, rowSample(g_rowA, x), rowSample(g_rowB, x));
                }
                break;
            }
            case 6:
                for (int col = 0; col < width; ++col) {
                    const int x = x0 + col;
                    out[col] = fungusPixel(x, y, rowSample(g_rowA, x), rowSample(g_rowB, x), tick,
                                           fungusSway);
                }
                break;
            default: {
                int moteBlock = -1;
                uint8_t mote = 0;
                for (int col = 0; col < width; ++col) {
                    const int x = x0 + col;
                    out[col] = mitePixel(mite, x, y, rowSample(g_rowA, x), rowSample(g_rowB, x),
                                         &moteBlock, &mote);
                }
                break;
            }
        }
    }
}

const char* natureFxName(unsigned effect) {
    static const char* const names[kNatureFxCount] = {
        "foam", "powder", "ice", "wet-stone", "rust", "plant", "fungus", "mite"};
    return effect < kNatureFxCount ? names[effect] : "unknown";
}

size_t natureFxStateBytes() {
    // Field state only (unchanged report). The 324-byte row-column scratch and
    // 513-byte base-colour table are static and appear in the linker RAM total.
    return 2u * kGridCount + sizeof(g_cachedTick) +
           sizeof(g_cachedEffect) + sizeof(g_prepared);
}

}  // namespace vl
