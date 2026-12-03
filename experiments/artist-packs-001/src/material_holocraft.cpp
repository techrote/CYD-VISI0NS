#include "material_holocraft.h"

namespace vl {
namespace {

constexpr int kMaskBytes = (kHoloCraftWidth + 7) / 8;
constexpr int kTwoBitBytes = (kHoloCraftWidth + 3) / 4;

struct Point { int16_t x, y; };
struct Segment { Point a, b; };

// Independent low-poly rear silhouette: central fuselage, broad swept wings,
// and the pair of lower stabilizers. Coordinates are native 320x240 pixels.
constexpr Point kFuselage[] = {
    {160, 34}, {177, 51}, {187, 88}, {198, 146}, {184, 190},
    {170, 221}, {150, 221}, {136, 190}, {122, 146}, {133, 88}, {143, 51}};
constexpr Point kLeftWing[] = {
    {136, 78}, {101, 74}, {34, 105}, {48, 141}, {91, 170}, {128, 177}, {145, 136}};
constexpr Point kRightWing[] = {
    {184, 78}, {219, 74}, {286, 105}, {272, 141}, {229, 170}, {192, 177}, {175, 136}};
constexpr Point kLeftStabilizer[] = {
    {132, 153}, {103, 171}, {93, 210}, {137, 201}, {151, 181}};
constexpr Point kRightStabilizer[] = {
    {188, 153}, {217, 171}, {227, 210}, {183, 201}, {169, 181}};

constexpr Segment kHullLines[] = {
    {{160, 36}, {160, 220}},
    {{144, 57}, {132, 103}}, {{132, 103}, {125, 146}},
    {{176, 57}, {188, 103}}, {{188, 103}, {195, 146}},
    {{133, 86}, {72, 109}}, {{72, 109}, {49, 126}},
    {{187, 86}, {248, 109}}, {{248, 109}, {271, 126}},
    {{60, 145}, {119, 166}}, {{260, 145}, {201, 166}},
    {{142, 74}, {160, 93}}, {{178, 74}, {160, 93}},
    {{130, 128}, {160, 151}}, {{190, 128}, {160, 151}},
    {{122, 147}, {160, 175}}, {{198, 147}, {160, 175}},
    {{137, 188}, {160, 202}}, {{183, 188}, {160, 202}},
    {{108, 178}, {134, 197}}, {{212, 178}, {186, 197}},
    {{48, 112}, {93, 100}}, {{93, 100}, {128, 91}},
    {{52, 139}, {91, 150}}, {{91, 150}, {123, 164}},
    {{272, 112}, {227, 100}}, {{227, 100}, {192, 91}},
    {{268, 139}, {229, 150}}, {{229, 150}, {197, 164}},
    {{93, 165}, {106, 156}}, {{106, 156}, {120, 165}}, {{120, 165}, {116, 181}},
    {{227, 165}, {214, 156}}, {{214, 156}, {200, 165}}, {{200, 165}, {204, 181}},
    {{148, 183}, {160, 174}}, {{160, 174}, {172, 183}}, {{172, 183}, {176, 199}},
};

constexpr Segment kLeftArcs[] = {
    {{46, 100}, {29, 88}}, {{29, 88}, {37, 75}},
    {{37, 75}, {17, 63}}, {{17, 63}, {28, 50}},
    {{59, 163}, {43, 176}}, {{43, 176}, {35, 191}},
};

// Compact, independent crystalline obstacle suitable for later trench scenes.
// It has a faceted body, energy seams, a pulsing core and short broken arcs.
constexpr Point kObstacleBody[] = {
    {0, -27}, {13, -15}, {18, 4}, {10, 20}, {0, 29},
    {-10, 20}, {-18, 4}, {-13, -15}};
constexpr Segment kObstacleLines[] = {
    {{0, -27}, {0, 29}}, {{-13, -15}, {13, -15}},
    {{-18, 4}, {18, 4}}, {{-10, 20}, {10, 20}},
    {{-13, -15}, {0, 4}}, {{13, -15}, {0, 4}},
    {{-18, 4}, {0, 20}}, {{18, 4}, {0, 20}},
};
constexpr Segment kObstacleArcs[] = {
    {{-22, -12}, {-29, -19}}, {{-29, -19}, {-27, -27}},
    {{22, -7}, {29, -14}}, {{29, -14}, {27, -22}},
    {{-22, 12}, {-29, 19}}, {{-29, 19}, {-26, 26}},
    {{22, 13}, {29, 19}}, {{29, 19}, {27, 27}},
};

constexpr uint16_t rgb565(unsigned r, unsigned g, unsigned b) {
    return static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

inline void setBit(uint8_t* plane, int x) {
    plane[x >> 3] = static_cast<uint8_t>(plane[x >> 3] | (0x80u >> (x & 7)));
}

inline bool getBit(const uint8_t* plane, int x) {
    return (plane[x >> 3] & (0x80u >> (x & 7))) != 0;
}

inline void set2bpp(uint8_t* plane, int x, uint8_t value) {
    const int shift = 6 - ((x & 3) * 2);
    const uint8_t mask = static_cast<uint8_t>(3u << shift);
    plane[x >> 2] = static_cast<uint8_t>((plane[x >> 2] & ~mask) |
                                         ((value & 3u) << shift));
}

inline uint8_t get2bpp(const uint8_t* plane, int x) {
    const int shift = 6 - ((x & 3) * 2);
    return static_cast<uint8_t>((plane[x >> 2] >> shift) & 3u);
}

inline int absI(int value) { return value < 0 ? -value : value; }
inline int maxI(int a, int b) { return a > b ? a : b; }
inline int minI(int a, int b) { return a < b ? a : b; }

inline int approximateLength(int x, int y) {
    const int ax = absI(x), ay = absI(y);
    return maxI(ax, ay) + minI(ax, ay) / 2;
}

inline bool nearSegment(int x, int y, const Segment& s, int radius) {
    const int dx = s.b.x - s.a.x;
    const int dy = s.b.y - s.a.y;
    const int px = x - s.a.x;
    const int py = y - s.a.y;
    const int length2 = dx * dx + dy * dy;
    const int dot = px * dx + py * dy;
    if (dot <= 0) return approximateLength(px, py) <= radius;
    if (dot >= length2) return approximateLength(x - s.b.x, y - s.b.y) <= radius;
    const int cross = absI(px * dy - py * dx);
    const int scale = maxI(absI(dx), absI(dy)) + minI(absI(dx), absI(dy)) / 2;
    return cross <= radius * scale;
}

template <size_t N>
bool inConvexPolygon(int x, int y, const Point (&points)[N]) {
    int side = 0;
    for (size_t i = 0; i < N; ++i) {
        const Point& a = points[i];
        const Point& b = points[(i + 1) % N];
        const int cross = (x - a.x) * (b.y - a.y) - (y - a.y) * (b.x - a.x);
        if (cross == 0) continue;
        const int current = cross > 0 ? 1 : -1;
        if (side != 0 && current != side) return false;
        side = current;
    }
    return side != 0;
}

template <size_t N>
bool nearPolygonEdge(int x, int y, const Point (&points)[N], int radius) {
    for (size_t i = 0; i < N; ++i) {
        const Segment edge = {points[i], points[(i + 1) % N]};
        if (nearSegment(x, y, edge, radius)) return true;
    }
    return false;
}

bool validTile(uint16_t* dst, int x0, int y0, int width, int rows) {
    return dst && width > 0 && rows > 0 && x0 >= 0 && y0 >= 0 &&
           x0 <= kHoloCraftWidth - width && y0 <= kHoloCraftHeight - rows;
}

bool validCenter(int centerX, int centerY) {
    // Generous off-screen allowance while keeping translated integer geometry safe.
    return centerX >= -2048 && centerX <= 2048 &&
           centerY >= -2048 && centerY <= 2048;
}

uint8_t engineIntensity(int x, int y, int cx, int cy, int rx, int ry,
                        uint32_t tick, unsigned engine) {
    const int dx = x - cx;
    const int dy = y - cy;
    const int metric = dx * dx * ry * ry + dy * dy * rx * rx;
    const int radius = rx * rx * ry * ry;
    const unsigned pulse = (tick + engine * 11u) & 31u;
    if (metric <= radius) {
        if (metric <= radius / 8) return 3;
        if (metric <= radius / 2) return pulse < 20u ? 3 : 2;
        return 1;
    }
    if (dy >= 0 && dy <= 28) {
        const int plumeHalfWidth = 2 + dy / 4 + static_cast<int>((pulse + engine) & 1u);
        if (absI(dx) <= plumeHalfWidth) {
            if (dy < 6) return 3;
            if (dy < 16) return 2;
            if (((static_cast<uint32_t>(x + 3 * y) + (tick >> 1)) & 7u) < 5u) return 1;
        }
    }
    return 0;
}

uint8_t arcIntensity(int x, int y, uint32_t tick) {
    uint8_t value = 0;
    for (size_t i = 0; i < sizeof(kLeftArcs) / sizeof(kLeftArcs[0]); ++i) {
        const unsigned pulse = (tick + static_cast<uint32_t>(i) * 5u) & 31u;
        if (pulse >= 25u) continue;
        const Segment& left = kLeftArcs[i];
        const Segment right = {{static_cast<int16_t>(319 - left.a.x), left.a.y},
                               {static_cast<int16_t>(319 - left.b.x), left.b.y}};
        if (nearSegment(x, y, left, 2) || nearSegment(x, y, right, 2)) {
            const uint8_t level = pulse < 4u ? 3 : (pulse < 13u ? 2 : 1);
            if (level > value) value = level;
        }
    }
    return value;
}

uint8_t obstacleCore(int x, int y, uint32_t tick) {
    const int dx = x;
    const int dy = y + 2;
    const int metric = dx * dx * 3 + dy * dy;
    const unsigned pulse = (tick + static_cast<uint32_t>((x + y) & 7)) & 31u;
    if (metric <= 10) return 3;
    if (metric <= 40) return pulse < 20u ? 3 : 2;
    if (metric <= 105) return pulse < 13u ? 2 : 1;
    return 0;
}

void compositeShip(uint16_t* dst, int x0, int y0, int width, int rows,
                   int centerX, int centerY, uint16_t scaleQ8,
                   uint32_t tick) {
    for (int row = 0; row < rows; ++row) {
        // Four 1bpp and three 2bpp layers: 400 bytes of packed scanline scratch.
        uint8_t hull[kMaskBytes] = {};
        uint8_t wire[kMaskBytes] = {};
        uint8_t accent[kMaskBytes] = {};
        uint8_t hue[kMaskBytes] = {};
        uint8_t panel[kTwoBitBytes] = {};
        uint8_t arc[kTwoBitBytes] = {};
        uint8_t engine[kTwoBitBytes] = {};
        const int y = y0 + row;
        const int localY = ((y - centerY) * 256) / scaleQ8 + 127;

        for (int col = 0; col < width; ++col) {
            const int x = x0 + col;
            const int localX = ((x - centerX) * 256) / scaleQ8 + 160;
            const bool main = inConvexPolygon(localX, localY, kFuselage);
            const bool leftWing = inConvexPolygon(localX, localY, kLeftWing);
            const bool rightWing = inConvexPolygon(localX, localY, kRightWing);
            const bool leftTail = inConvexPolygon(localX, localY, kLeftStabilizer);
            const bool rightTail = inConvexPolygon(localX, localY, kRightStabilizer);
            const bool ship = main || leftWing || rightWing || leftTail || rightTail;
            if (ship) {
                setBit(hull, col);
                const int span = absI(localX - 160);
                uint8_t level = span < 9 ? 3 : (span < 18 ? 2 : 1);
                if (!main && (leftWing || rightWing))
                    level = (localY < 118 || span > 92) ? 1 : 2;
                if ((localY >= 63 && localY <= 65) || (localY >= 118 && localY <= 120) ||
                    (localY >= 174 && localY <= 176)) {
                    if (level > 1) --level;
                }
                set2bpp(panel, col, level);
                // Swept fins and stabilizers lean blue; the fuselage stays cyan.
                if (!main && (leftWing || rightWing || leftTail || rightTail))
                    setBit(hue, col);
            }

            bool wireOn = nearPolygonEdge(localX, localY, kFuselage, 1) ||
                          nearPolygonEdge(localX, localY, kLeftWing, 1) ||
                          nearPolygonEdge(localX, localY, kRightWing, 1) ||
                          nearPolygonEdge(localX, localY, kLeftStabilizer, 1) ||
                          nearPolygonEdge(localX, localY, kRightStabilizer, 1);
            for (size_t i = 0; i < sizeof(kHullLines) / sizeof(kHullLines[0]); ++i) {
                if (nearSegment(localX, localY, kHullLines[i], 1)) {
                    wireOn = true;
                    break;
                }
            }
            if (!wireOn) {
                wireOn = nearSegment(localX, localY, Segment{{160, 34}, {143, 51}}, 1) ||
                         nearSegment(localX, localY, Segment{{160, 34}, {177, 51}}, 1) ||
                         nearSegment(localX, localY, Segment{{34, 105}, {91, 170}}, 1) ||
                         nearSegment(localX, localY, Segment{{286, 105}, {229, 170}}, 1);
            }
            if (wireOn) setBit(wire, col);
            if (wireOn && (((static_cast<uint32_t>(localX + localY) +
                              (tick >> 1)) & 15u) < 2u))
                setBit(accent, col);

            set2bpp(arc, col, arcIntensity(localX, localY, tick));
            uint8_t engineLevel = engineIntensity(localX, localY, 106, 173, 8, 9, tick, 0);
            const uint8_t centerLevel = engineIntensity(localX, localY, 160, 194, 10, 11, tick, 1);
            const uint8_t rightLevel = engineIntensity(localX, localY, 214, 173, 8, 9, tick, 2);
            if (centerLevel > engineLevel) engineLevel = centerLevel;
            if (rightLevel > engineLevel) engineLevel = rightLevel;
            set2bpp(engine, col, engineLevel);
        }

        static const uint16_t kHullCyan[4] = {0x0000u, 0x00a4u, 0x11ebu, 0x22aeu};
        static const uint16_t kHullBlue[4] = {
            0x0000u, rgb565(2, 12, 46), rgb565(3, 39, 91), rgb565(8, 89, 137)};
        static const uint16_t kArcBlue[4] = {
            0x0000u, rgb565(2, 20, 73), rgb565(4, 68, 147), rgb565(24, 136, 227)};
        static const uint16_t kArcViolet[4] = {
            0x0000u, rgb565(12, 17, 68), rgb565(33, 69, 151), rgb565(103, 137, 240)};
        static const uint16_t kEngineBlue[4] = {
            0x0000u, rgb565(8, 48, 205), rgb565(20, 151, 251), rgb565(185, 240, 255)};
        static const uint16_t kEngineCyan[4] = {0x0000u, 0x03b5u, 0x35f8u, 0xdfffu};
        static const uint16_t kEngineViolet[4] = {
            0x0000u, rgb565(74, 39, 202), rgb565(104, 143, 255), rgb565(224, 232, 255)};

        for (int col = 0; col < width; ++col) {
            const int x = x0 + col;
            const int localX = ((x - centerX) * 256) / scaleQ8 + 160;
            const uint8_t arcLevel = get2bpp(arc, col);
            const uint8_t engineLevel = get2bpp(engine, col);
            uint16_t color = 0;
            bool covered = false;
            if (arcLevel) {
                color = localX < 160 ? kArcBlue[arcLevel] : kArcViolet[arcLevel];
                covered = true;
            }
            if (getBit(hull, col)) {
                const uint8_t level = get2bpp(panel, col);
                color = getBit(hue, col) ? kHullBlue[level] : kHullCyan[level];
                covered = true;
            }
            if (getBit(wire, col)) {
                color = (localX < 65 || localX > 255) ? rgb565(108, 139, 255) : 0x1f9fu;
                covered = true;
            }
            if (getBit(accent, col)) {
                color = (localX < 65 || localX > 255) ? rgb565(157, 132, 255) : 0xafffu;
                covered = true;
            }
            if (engineLevel) {
                const uint16_t* palette = localX < 133 ? kEngineBlue :
                                          (localX > 187 ? kEngineViolet : kEngineCyan);
                color = palette[engineLevel];
                covered = true;
            }
            if (covered) dst[row * width + col] = color;
        }
    }
}

void compositeObstacle(uint16_t* dst, int x0, int y0, int width, int rows,
                       int centerX, int centerY, uint16_t scaleQ8,
                       uint32_t tick) {
    static const uint16_t kBodyPalette[4] = {
        0x0000u, rgb565(5, 16, 57), rgb565(9, 49, 104), rgb565(18, 94, 143)};
    static const uint16_t kWirePalette[4] = {
        0x0000u, rgb565(14, 71, 168), rgb565(18, 173, 230), rgb565(119, 221, 255)};
    static const uint16_t kCorePalette[4] = {
        0x0000u, rgb565(47, 65, 216), rgb565(66, 194, 255), rgb565(225, 247, 255)};

    for (int row = 0; row < rows; ++row) {
        uint8_t hull[kMaskBytes] = {};
        uint8_t wire[kMaskBytes] = {};
        uint8_t accent[kMaskBytes] = {};
        uint8_t hue[kMaskBytes] = {};
        uint8_t panel[kTwoBitBytes] = {};
        uint8_t arc[kTwoBitBytes] = {};
        uint8_t engine[kTwoBitBytes] = {};
        const int y = y0 + row;

        for (int col = 0; col < width; ++col) {
            const int x = x0 + col;
            const int dx = ((x - centerX) * 256) / scaleQ8;
            const int dy = ((y - centerY) * 256) / scaleQ8;
            if (inConvexPolygon(dx, dy, kObstacleBody)) {
                setBit(hull, col);
                const int span = absI(dx) + absI(dy) / 2;
                set2bpp(panel, col, span < 10 ? 3 : (span < 20 ? 2 : 1));
                if (dx > 0) setBit(hue, col);
            }
            bool wireOn = nearPolygonEdge(dx, dy, kObstacleBody, 1);
            for (size_t i = 0; i < sizeof(kObstacleLines) / sizeof(kObstacleLines[0]); ++i) {
                if (nearSegment(dx, dy, kObstacleLines[i], 1)) {
                    wireOn = true;
                    break;
                }
            }
            if (wireOn) setBit(wire, col);
            if (wireOn && (((static_cast<uint32_t>(dx + 2 * dy) +
                              (tick >> 1)) & 15u) < 2u))
                setBit(accent, col);

            uint8_t arcLevel = 0;
            for (size_t i = 0; i < sizeof(kObstacleArcs) / sizeof(kObstacleArcs[0]); ++i) {
                if (((tick + static_cast<uint32_t>(i) * 7u) & 31u) < 19u &&
                    nearSegment(dx, dy, kObstacleArcs[i], 1)) {
                    const uint8_t level = ((tick + static_cast<uint32_t>(i)) & 31u) < 7u ? 3 : 1;
                    if (level > arcLevel) arcLevel = level;
                }
            }
            set2bpp(arc, col, arcLevel);
            set2bpp(engine, col, obstacleCore(dx, dy, tick));
        }

        for (int col = 0; col < width; ++col) {
            uint16_t color = 0;
            bool covered = false;
            const uint8_t arcLevel = get2bpp(arc, col);
            const uint8_t coreLevel = get2bpp(engine, col);
            if (arcLevel) {
                color = getBit(hue, col) ? rgb565(59, 87, 195) : rgb565(5, 83, 171);
                covered = true;
            }
            if (getBit(hull, col)) {
                const uint8_t level = get2bpp(panel, col);
                color = kBodyPalette[level];
                if (getBit(hue, col) && level == 1) color = rgb565(34, 21, 75);
                covered = true;
            }
            if (getBit(wire, col)) {
                color = getBit(hue, col) ? rgb565(91, 124, 255) : kWirePalette[2];
                covered = true;
            }
            if (getBit(accent, col)) {
                color = getBit(hue, col) ? rgb565(178, 146, 255) : kWirePalette[3];
                covered = true;
            }
            if (coreLevel) {
                color = kCorePalette[coreLevel];
                covered = true;
            }
            if (covered) dst[row * width + col] = color;
        }
    }
}

void drawStarfield(uint16_t* dst, int x0, int y0, int width, int rows) {
    for (int row = 0; row < rows; ++row) {
        const int y = y0 + row;
        for (int col = 0; col < width; ++col) {
            const int x = x0 + col;
            uint16_t color = 0;
            const uint32_t starCell = static_cast<uint32_t>((x >> 4) * 0x45d9f3bu) ^
                                      static_cast<uint32_t>((y >> 4) * 0x119de1f3u);
            const uint32_t star = starCell ^ (starCell >> 16) ^ 0x68bc21ebu;
            if ((star & 0x7ffu) == 0u &&
                (x & 15) == static_cast<int>((star >> 11) & 15u) &&
                (y & 15) == static_cast<int>((star >> 15) & 15u))
                color = 0x0129u;
            dst[row * width + col] = color;
        }
    }
}

void drawTrenchGrid(uint16_t* dst, int x0, int y0, int width, int rows,
                    uint32_t tick, uint32_t progress) {
    struct Beam { int y, left, right; };
    constexpr unsigned kBeamCount = 7;
    Beam beams[kBeamCount] = {};
    for (unsigned i = 0; i < kBeamCount; ++i) {
        const int depth = 360 - static_cast<int>((progress + i * 43u) % 320u);
        int left = 0, leftY = 0, right = 0, rightY = 0;
        uint16_t scale = 0;
        if (!projectHoloCraftPoint(-92, 100, depth, &left, &leftY, &scale) ||
            !projectHoloCraftPoint(92, 100, depth, &right, &rightY, &scale))
            continue;
        if (leftY != rightY || leftY < 61 || leftY >= kHoloCraftHeight) continue;
        beams[i] = {leftY, left, right};
    }

    const uint16_t kOuterRail = rgb565(5, 25, 72);
    const uint16_t kInnerRail = rgb565(4, 45, 110);
    const uint16_t kCenterRail = rgb565(3, 30, 85);
    const uint16_t kBeamDim = rgb565(5, 62, 126);
    const uint16_t kBeamBright = rgb565(9, 126, 190);
    const uint16_t kBeamPulse = rgb565(70, 190, 240);
    static const uint16_t kTunnelSurface[4][4] = {
        {rgb565(2, 5, 17), rgb565(3, 8, 27), rgb565(4, 11, 35), rgb565(5, 15, 45)},
        {rgb565(1, 8, 28), rgb565(2, 12, 40), rgb565(3, 16, 51), rgb565(4, 20, 61)},
        {rgb565(2, 12, 39), rgb565(3, 17, 52), rgb565(4, 22, 66), rgb565(5, 27, 79)},
        {rgb565(3, 17, 54), rgb565(4, 22, 68), rgb565(5, 28, 83), rgb565(7, 33, 98)},
    };

    for (int row = 0; row < rows; ++row) {
        const int y = y0 + row;
        if (y < 61) continue;
        const int half = 6 + (y - 60) * 152 / 180;
        const int leftOuter = 160 - half;
        const int rightOuter = 160 + half;
        const int inner = half * 3 / 4;
        const int center = half / 3;
        const unsigned shade = static_cast<unsigned>((
            (y - 61) / 42 + (progress >> 5)) & 3u);
        int beamIndex = -1;
        for (unsigned i = 0; i < kBeamCount; ++i)
            if (beams[i].y == y) { beamIndex = static_cast<int>(i); break; }
        const bool outerGap = ((static_cast<uint32_t>(y) + (progress >> 3)) % 47u) > 43u;

        for (int col = 0; col < width; ++col) {
            const int x = x0 + col;
            const int lateral = absI(x - 160);
            uint16_t color = 0;
            if (lateral <= half) {
                unsigned surface = static_cast<unsigned>(lateral * 4 / half);
                if (surface > 3u) surface = 3u;
                color = kTunnelSurface[surface][shade];
            }
            if (!outerGap && (absI(x - leftOuter) <= 1 || absI(x - rightOuter) <= 1))
                color = kOuterRail;
            if (absI(x - (160 - inner)) <= 1 || absI(x - (160 + inner)) <= 1)
                color = kInnerRail;
            if (absI(x - (160 - center)) <= 1 || absI(x - (160 + center)) <= 1)
                color = kCenterRail;
            if (beamIndex >= 0 && x >= beams[beamIndex].left && x <= beams[beamIndex].right) {
                color = kBeamDim;
                const int span = beams[beamIndex].right - beams[beamIndex].left;
                const int pulseX = beams[beamIndex].left +
                    static_cast<int>((tick + progress / 3u) % static_cast<uint32_t>(maxI(1, span)));
                if (absI(x - pulseX) <= 2) color = kBeamPulse;
                else if (((static_cast<uint32_t>(x + y) + (progress >> 2)) & 31u) < 4u)
                    color = kBeamBright;
            }
            if (color) dst[row * width + col] = color;
        }
    }
}

}  // namespace

void compositeHoloCraftComponent(uint16_t* dst, int x0, int y0, int width,
                                 int rows, int centerX, int centerY,
                                 uint16_t scaleQ8, uint32_t phase,
                                 HoloCraftComponent component) {
    if (!validTile(dst, x0, y0, width, rows) || !validCenter(centerX, centerY) ||
        scaleQ8 < 32u || scaleQ8 > 1024u) return;
    if (component == HoloCraftComponent::Ship)
        compositeShip(dst, x0, y0, width, rows, centerX, centerY, scaleQ8, phase);
    else if (component == HoloCraftComponent::Obstacle)
        compositeObstacle(dst, x0, y0, width, rows, centerX, centerY, scaleQ8, phase);
}

void renderHoloCraft(uint16_t* dst, int x0, int y0, int width, int rows,
                     uint32_t tick) {
    if (!validTile(dst, x0, y0, width, rows)) return;
    drawStarfield(dst, x0, y0, width, rows);
    compositeHoloCraftComponent(dst, x0, y0, width, rows, 160, 127, 256u, tick,
                                HoloCraftComponent::Ship);
}

void renderHoloCraftRunFrame(uint16_t* dst, int x0, int y0, int width,
                             int rows, uint32_t tick, uint32_t progress,
                             int pilotOffset) {
    if (!validTile(dst, x0, y0, width, rows) ||
        pilotOffset < -96 || pilotOffset > 96) return;
    drawStarfield(dst, x0, y0, width, rows);
    drawTrenchGrid(dst, x0, y0, width, rows, tick, progress);

    compositeHoloCraftComponent(dst, x0, y0, width, rows, 160 + pilotOffset,
                                127, 256u, tick, HoloCraftComponent::Ship);

    // Two hazards advance on independent deterministic depth tracks. The
    // screen anchor and Q8 scale both come from the same pinhole projection.
    // They overlay the craft because the projected hazards lie ahead of it.
    static const int kLaneWorldX[2] = {-34, 36};
    for (unsigned i = 0; i < 2; ++i) {
        const uint32_t phaseProgress = progress + i * 157u;
        const int depth = 360 - static_cast<int>(phaseProgress % 320u);
        const int sway = static_cast<int>(((tick >> 3) + i * 5u) % 9u) - 4;
        int screenX = 0, screenY = 0;
        uint16_t scaleQ8 = 0;
        if (!projectHoloCraftPoint(kLaneWorldX[i] + sway, 24, depth,
                                   &screenX, &screenY, &scaleQ8)) continue;
        compositeHoloCraftComponent(dst, x0, y0, width, rows, screenX, screenY,
                                    scaleQ8, tick + i * 11u,
                                    HoloCraftComponent::Obstacle);
    }
}

bool projectHoloCraftPoint(int worldX, int worldY, int depth,
                           int* screenX, int* screenY, uint16_t* scaleQ8) {
    if (!screenX || !screenY || !scaleQ8 || depth < 32 || depth > 4096 ||
        worldX < -8192 || worldX > 8192 || worldY < -8192 || worldY > 8192)
        return false;
    constexpr int kFocalLength = 128;
    const int projectedScale = (kFocalLength * 256 + depth / 2) / depth;
    *screenX = 160 + (worldX * kFocalLength) / depth;
    *screenY = 60 + (worldY * kFocalLength) / depth;
    *scaleQ8 = static_cast<uint16_t>(maxI(32, minI(1024, projectedScale)));
    return true;
}

size_t holoCraftStateBytes() { return 0; }

}  // namespace vl
