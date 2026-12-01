#include "material_nature.h"
#include "material_exact_luts.h"

#include <stdlib.h>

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

uint8_t valueNoise(uint32_t xQ8, uint32_t yQ8, uint32_t seed) {
    const uint32_t ix = xQ8 >> 8;
    const uint32_t iy = yQ8 >> 8;
    const uint8_t fx = smooth8(static_cast<uint8_t>(xQ8));
    const uint8_t fy = smooth8(static_cast<uint8_t>(yQ8));
    const uint8_t a = hashCell(ix, iy, seed);
    const uint8_t b = hashCell(ix + 1u, iy, seed);
    const uint8_t c = hashCell(ix, iy + 1u, seed);
    const uint8_t d = hashCell(ix + 1u, iy + 1u, seed);
    return lerp8(lerp8(a, b, fx), lerp8(c, d, fx), fy);
}

uint8_t fbm(uint32_t xQ8, uint32_t yQ8, uint32_t seed) {
    const uint8_t a = valueNoise(xQ8, yQ8, seed);
    const uint8_t b = valueNoise(xQ8 * 2u + 0x1100u,
                                 yQ8 * 2u + 0x2d00u, seed ^ 0x68bc21ebu);
    const uint8_t c = valueNoise(xQ8 * 4u + 0x3500u,
                                 yQ8 * 4u + 0x0b00u, seed ^ 0x02e5be93u);
    return static_cast<uint8_t>((55u * a + 30u * b + 15u * c + 50u) / 100u);
}

uint8_t sampleGrid(const uint8_t* field, int x, int y) {
    const int gx = x >> 2;
    const int gy = y >> 2;
    const int fx = x & 3;
    const int fy = y & 3;
    const int at = gy * kGridW + gx;
    const int row = (at + kGridW < kGridCount) ? at + kGridW : at;
    const int right = (gx + 1 < kGridW) ? at + 1 : at;
    const int rightRow = (gx + 1 < kGridW && gy + 1 < kGridH) ? row + 1 : row;
    const int top = field[at] * (4 - fx) + field[right] * fx;
    const int bottom = field[row] * (4 - fx) + field[rightRow] * fx;
    return static_cast<uint8_t>((top * (4 - fy) + bottom * fy + 8) / 16);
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
    uint16_t color = blend(rgb565(5, 22, 31), rgb565(9, 59, 68), a / 2);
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
    uint16_t color = rgb565(67, 38, 20);
    color = blend(color, rgb565(121, 77, 37), (a * 2) / 3);
    color = blend(color, rgb565(192, 139, 78), (cluster / 3) + (facet > 23 ? 24 : 0));
    if ((grain & 31u) == 0u) color = scale(color, 104);
    if (facet < 3 || facet > 28) color = add(color, 14, 10, 3);
    const uint32_t shimmer = (tick / 18u + cluster + x / 17u + y / 23u) & 31u;
    if (shimmer == 0u && grain > 244u) color = add(color, 66, 58, 43);
    if (a > 218u && b < 78u) color = blend(color, rgb565(46, 31, 22), 85);
    return color;
}

struct IceRow {
    int cellY;
    int offset;
    int ly;
    int glint;
};
struct IceCell {
    uint8_t seed;
    int centreX;
    int dy;
};

IceRow iceRow(int y, uint32_t tick) {
    const int cellY = y / 28;
    const IceRow row = {cellY, (cellY & 1) ? 16 : 0, y % 28,
                       2 * y + static_cast<int>((tick >> 1) & 63u)};
    return row;
}

IceCell iceCell(int cellX, const IceRow& row) {
    const uint8_t seed = hashCell(static_cast<uint32_t>(cellX),
                                  static_cast<uint32_t>(row.cellY), 0x1ce33u);
    const int centreY = 13 + ((seed >> 6) & 3u) - 1;
    const IceCell cell = {seed, 15 + static_cast<int>((seed >> 4) & 3u) - 1,
                         absi(row.ly - centreY)};
    return cell;
}

uint16_t icePreparedPixel(int x, int lx, uint8_t a, uint8_t b,
                          const IceRow& row, const IceCell& cell) {
    const int tri = (lx * 2 + row.ly * 3 + cell.seed) % 32;
    const bool plane = tri < 10 || (tri >= 21 && ((lx + row.cellY) & 1));
    const int dx = absi(lx - cell.centreX);
    const int dy = cell.dy;
    const bool edge = (dx >= 14 && dy <= 9) ||
                      (dy >= 12 && dx <= 10) ||
                      (dy >= 8 && dx + dy / 2 >= 16);
    const int fractureLine = (lx * 3 + row.ly * 5 + (cell.seed & 31u)) % 32;
    const bool fracture = edge || fractureLine == 0 || fractureLine == 1;
    const bool centre = dx + dy < 4;
    // The 824 exact RGB565 entries preserve every intermediate quantisation
    // in blend/add. This removes repeated unpack/divide/repack work only.
    const unsigned palette = (plane ? 4u : 0u) + (fracture ? 2u : 0u) +
                             (centre ? 1u : 0u);
    uint16_t color = material_luts::kIceColour[palette * 103u + (a + b) / 5u];
    const int glint = (x + row.glint) & 63;
    if (glint < 2 && ((cell.seed + b) & 7u) == 0u) {
        const uint16_t bright = rgb565(218, 246, 255);
        color = centre ? add(bright, 26, 47, 63) : bright;
    }
    return color;
}

uint16_t icePixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick) {
    const IceRow row = iceRow(y, tick);
    const int shiftedX = x + row.offset;
    const IceCell cell = iceCell(shiftedX / 32, row);
    return icePreparedPixel(x, shiftedX % 32, a, b, row, cell);
}

uint8_t iceRowSample(const uint8_t* row, int gx, int fx, int fy) {
    const int top = row[gx] * (4 - fx) + row[gx + 1] * fx;
    const int bottom = row[gx + kGridW] * (4 - fx) + row[gx + kGridW + 1] * fx;
    return static_cast<uint8_t>((top * (4 - fy) + bottom * fy + 8) / 16);
}

void renderIceStrip(uint16_t* dst, int x0, int y0, int width, int rows,
                    uint32_t tick) {
    // Validated rectangles are strictly inside the 320x240 image. All four
    // grid neighbours exist. Cell hashes and row geometry are invariant over
    // each at-most-32-pixel span; no retained state or pixel cache is added.
    for (int row = 0; row < rows; ++row) {
        const int y = y0 + row;
        const IceRow context = iceRow(y, tick);
        const int gridOffset = (y >> 2) * kGridW;
        const uint8_t* fieldA = g_fieldA + gridOffset;
        const uint8_t* fieldB = g_fieldB + gridOffset;
        const int fy = y & 3;
        uint16_t* out = dst + row * width;
        int col = 0;
        while (col < width) {
            const int firstX = x0 + col;
            const int shifted = firstX + context.offset;
            const int localX = shifted & 31;
            const IceCell cell = iceCell(shifted >> 5, context);
            const int remaining = width - col;
            const int count = remaining < 32 - localX ? remaining : 32 - localX;
            for (int i = 0; i < count; ++i) {
                const int x = firstX + i;
                const int gx = x >> 2;
                const int fx = x & 3;
                const uint8_t a = iceRowSample(fieldA, gx, fx, fy);
                const uint8_t b = iceRowSample(fieldB, gx, fx, fy);
                out[col + i] = icePreparedPixel(x, localX + i, a, b, context, cell);
            }
            col += count;
        }
    }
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

uint16_t rustPixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick) {
    const uint8_t pit = hashCell(static_cast<uint32_t>(x / 4),
                                 static_cast<uint32_t>(y / 4), 0xc07705u);
    const uint8_t flake = hashCell(static_cast<uint32_t>(x / 2),
                                   static_cast<uint32_t>(y / 2), 0x0a57u);
    const uint32_t phase = (tick >> 3) & 255u;
    const uint8_t stain = valueNoise(static_cast<uint32_t>(x * 11 + 0x3000u),
                                     static_cast<uint32_t>(y * 2 + phase * 8u), 0x71a57u);
    uint16_t color = rgb565(26, 13, 9);
    const int coverage = clampi((static_cast<int>(a) - 45) * 2, 0, 255);
    color = blend(color, rgb565(86, 35, 17), coverage);
    color = blend(color, rgb565(153, 65, 23), clampi((static_cast<int>(a) - 104) * 2, 0, 155));
    color = blend(color, rgb565(191, 111, 39), (b > 166u ? b - 142u : b / 7u));

    // The warped field makes discrete corrosion plates; their narrow dark
    // boundaries and thin copper shoulders stop the surface reading as flat
    // orange grain. Slowly advancing phase makes the plate contrast breathe.
    const int plateDistance = absi(static_cast<int>(a) - 142);
    if (plateDistance <= 5) color = blend(color, rgb565(46, 22, 13), 126);
    else if (plateDistance <= 10) color = add(color, 27, 14, 5);

    // Water drains leave long uneven runs below a column-specific start point.
    const uint8_t columnSeed = hashCell(static_cast<uint32_t>(x / 15), 0u, 0xd71u);
    const int dripX = (x % 15) - (columnSeed % 15u);
    const int dripStart = 28 + ((columnSeed >> 3) & 63u);
    if (absi(dripX) <= 1 && y > dripStart && stain > 102u) {
        color = blend(color, rgb565(45, 21, 13), 126);
        if (absi(dripX) == 1) color = add(color, 24, 12, 4);
    }

    const int crack = absi(((x * 7 + y * 3 + static_cast<int>(a)) % 37) - 18);
    if (crack <= 0 && a > 160u && pit > 90u) color = blend(color, rgb565(37, 17, 10), 158);
    else if (crack == 1 && a > 160u && pit > 90u) color = add(color, 21, 10, 3);
    if (flake > 221u) color = add(color, 26, 17, 7);
    if (pit > 233u && a > 95u) color = scale(color, 84);
    const int streakX = static_cast<int>((pit + x / 23) % 11u);
    if (streakX == 0 && y > (stain / 2) && stain > 130u) color = scale(color, 132);
    const uint32_t glint = (tick / 21u + pit + x / 7u) & 63u;
    if (glint == 1u && b > 220u) color = add(color, 49, 27, 7);
    return color;
}

uint16_t plantPixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick) {
    const uint32_t phase = (tick >> 1) & 63u;
    uint16_t color = blend(rgb565(2, 10, 6), rgb565(7, 26, 10), a / 4);
    const int stemX[3] = {
        48 + sin64((static_cast<uint32_t>(y / 6) + phase + 5u) & 63u) * 7 / 127,
        160 + sin64((static_cast<uint32_t>(y / 6) + phase) & 63u) * 8 / 127,
        272 + sin64((static_cast<uint32_t>(y / 6) + phase + 19u) & 63u) * 7 / 127};
    const int row = y / 20;
    const int centerY = row * 20 + 10;
    const int side = (row & 1) ? 1 : -1;
    for (int vine = 0; vine < 3; ++vine) {
        const int stem = stemX[vine];
        const int sway = sin64((phase + static_cast<uint32_t>(vine * 13 + row * 2)) & 63u) * 2 / 127;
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
    const uint8_t mote = hashCell(static_cast<uint32_t>(x / 5),
                                  static_cast<uint32_t>(y / 5), 0x1eaful);
    if (mote > 251u && ((tick / 15u + mote) & 3u) == 0u) color = add(color, 28, 46, 7);
    return color;
}

uint16_t fungusPixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick) {
    uint16_t color = blend(rgb565(20, 9, 22), rgb565(67, 30, 62), a / 2);
    const int web = absi(static_cast<int>(a) - static_cast<int>(b));
    if (web < 7) color = add(color, 71, 60, 72);
    if (web < 3 && b > 100u) color = add(color, 32, 20, 47);

    const int centersX[3] = {63, 161, 257};
    const int baseY[3] = {153, 118, 162};
    const int radius[3] = {27, 34, 22};
    for (int i = 0; i < 3; ++i) {
        const int sway = sin64(((tick >> 2) + static_cast<uint32_t>(i * 17)) & 63u) * 2 / 127;
        const int dx = x - centersX[i] - sway;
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

uint16_t mitePixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick) {
    uint16_t color = blend(rgb565(3, 7, 20), rgb565(7, 28, 39), a / 3);
    const uint32_t phase = (tick >> 1) & 63u;
    const int cx = 160 + sin64(phase) * 8 / 127;
    const int cy = 121 + sin64((phase + 17u) & 63u) * 3 / 127;
    const int dx = (x - cx) * 3 / 4;
    const int dy = (y - cy) * 3 / 4;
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
            const int ax = (leg + 1) * 10;
            const int ay = (leg - 1) * 8;
            const int fx = ax + 27 + leg * 2;
            const int fy = ay + 31 + leg * 11;
            const int dRight = segmentDistance(dx, dy, ax, ay, fx, fy);
            const int dLeft = segmentDistance(dx, dy, -ax, ay, -fx, fy);
            if (dRight <= 1 || dLeft <= 1) color = rgb565(116, 151, 173);
            if (dRight == 0 || dLeft == 0) color = add(color, 33, 38, 42);
        }
        const int antennaRight = segmentDistance(dx, dy, 49, -4, 68, -23);
        const int antennaLeft = segmentDistance(dx, dy, 49, 4, 68, 23);
        if (antennaRight <= 1 || antennaLeft <= 1) color = rgb565(159, 194, 209);
    }

    const uint8_t mote = hashCell(static_cast<uint32_t>(x / 8),
                                  static_cast<uint32_t>(y / 8), 0x6d17eu);
    if (mote > 253u && ((tick / 17u + mote) & 7u) == 0u) color = add(color, 12, 30, 44);
    if (b > 245u && ((x + y) & 31) == 0) color = add(color, 8, 22, 29);
    return color;
}

uint16_t naturePixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick,
                     unsigned effect) {
    switch (effect) {
        case 0: return foamPixel(x, y, a, b, tick);
        case 1: return powderPixel(x, y, a, b, tick);
        case 2: return icePixel(x, y, a, b, tick);
        case 3: return wetStonePixel(x, y, a, b, tick);
        case 4: return rustPixel(x, y, a, b, tick);
        case 5: return plantPixel(x, y, a, b, tick);
        case 6: return fungusPixel(x, y, a, b, tick);
        case 7: return mitePixel(x, y, a, b, tick);
        default: return 0;
    }
}

}  // namespace

void prepareNatureFx(uint32_t tick, unsigned effect) {
    if (effect >= kNatureFxCount || !g_fieldA || !g_fieldB) return;
    if (g_prepared && g_cachedTick == tick && g_cachedEffect == effect) return;
    const uint32_t phase = tick & 0x000fffffu;
    const uint32_t px = (phase * 3u) & 0x000fffffu;
    const uint32_t py = (phase * 5u + 0x1123u) & 0x000fffffu;
    for (int gy = 0; gy < kGridH; ++gy) {
        const uint32_t y = static_cast<uint32_t>(gy * 4);
        for (int gx = 0; gx < kGridW; ++gx) {
            const uint32_t x = static_cast<uint32_t>(gx * 4);
            const int at = gy * kGridW + gx;
            const uint32_t seed = 0x5a17u + effect * 0x1f123bb5u;
            const uint8_t u = valueNoise(x * 18u + px + 0x4000u,
                                         y * 18u + py + 0x6000u, seed);
            const uint8_t v = valueNoise(x * 23u + py + 0x2000u,
                                         y * 23u + px + 0x8000u, seed ^ 0x9e3779b9u);
            int32_t wx = static_cast<int32_t>(x * 48u) +
                         (static_cast<int32_t>(u) - 128) * 5 +
                         static_cast<int32_t>(px >> 2) + 16384;
            int32_t wy = static_cast<int32_t>(y * 48u) +
                         (static_cast<int32_t>(v) - 128) * 5 +
                         static_cast<int32_t>(py >> 2) + 16384;
            if (wx < 0) wx = 0;
            if (wy < 0) wy = 0;
            g_fieldA[at] = fbm(static_cast<uint32_t>(wx), static_cast<uint32_t>(wy), seed);
            g_fieldB[at] = fbm(x * 61u + py + 0x7000u,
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
    if (effect == 2u) {
        renderIceStrip(dst, x0, y0, width, rows, tick);
        return;
    }
    for (int row = 0; row < rows; ++row) {
        uint16_t* out = dst + row * width;
        const int y = y0 + row;
        for (int col = 0; col < width; ++col) {
            const int x = x0 + col;
            const uint8_t a = sampleGrid(g_fieldA, x, y);
            const uint8_t b = sampleGrid(g_fieldB, x, y);
            out[col] = naturePixel(x, y, a, b, tick, effect);
        }
    }
}

const char* natureFxName(unsigned effect) {
    static const char* const names[kNatureFxCount] = {
        "foam", "powder", "ice", "wet-stone", "rust", "plant", "fungus", "mite"};
    return effect < kNatureFxCount ? names[effect] : "unknown";
}

size_t natureFxStateBytes() {
    return 2u * kGridCount + sizeof(g_cachedTick) +
           sizeof(g_cachedEffect) + sizeof(g_prepared);
}

}  // namespace vl
