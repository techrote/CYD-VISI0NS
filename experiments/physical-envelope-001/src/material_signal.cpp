#include "material_signal.h"

#include <stdlib.h>

#include "material_noise_cache.h"

namespace vl {
namespace {

constexpr int kGridWidth = 81;
constexpr int kGridHeight = 61;
constexpr int kGridCount = kGridWidth * kGridHeight;

// Q0.7 sine table: interpolation is unnecessary for broad path motion, and
// this avoids floating point and libm work on the classic ESP32.
const int8_t kSine64[64] = {
    0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 127,
    127, 127, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
    0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122,
    -125, -127, -127, -127, -125, -122, -117, -112, -106, -98, -90, -81,
    -71, -60, -49, -37, -25, -12};

#if defined(ARDUINO_ARCH_ESP32)
uint8_t* g_fieldA = nullptr;
uint8_t* g_fieldB = nullptr;
#else
uint8_t g_hostFieldStorage[2 * kGridCount];
uint8_t* g_fieldA = g_hostFieldStorage;
uint8_t* g_fieldB = g_hostFieldStorage + kGridCount;
#endif
uint32_t g_preparedTick = 0;
unsigned g_preparedEffect = 0;
bool g_isPrepared = false;

const char* const kNames[kSignalFxCount] = {
    "neon", "led", "spark", "charged-metal", "circuitry", "rocket", "pipe", "chainlink"};

inline int absI(int value) { return value < 0 ? -value : value; }
inline int minI(int a, int b) { return a < b ? a : b; }
inline int maxI(int a, int b) { return a > b ? a : b; }
inline int clampI(int value, int low, int high) {
    return value < low ? low : (value > high ? high : value);
}
inline int modPositive(int value, int modulus) {
    const int result = value % modulus;
    return result < 0 ? result + modulus : result;
}
inline int sine64(int index) { return kSine64[static_cast<unsigned>(index) & 63u]; }
inline int tickPhase(uint32_t tick) { return static_cast<int>(tick & 0xffffu); }

inline int floorQ8(int value) {
    return value >= 0 ? (value >> 8) : -(((-value) + 255) >> 8);
}

inline uint8_t fadeQ8(int value) {
    const int q = clampI(value, 0, 255);
    const int q2 = q * q;
    return static_cast<uint8_t>(clampI((q2 * (768 - 2 * q) + 32768) >> 16, 0, 255));
}

inline uint32_t latticeHash(int x, int y, uint32_t salt) {
    uint32_t h = static_cast<uint32_t>(x) * 0x8da6b343u;
    h ^= static_cast<uint32_t>(y) * 0xd8163841u;
    h ^= salt + 0x9e3779b9u;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    h ^= h >> 16;
    return h;
}

inline uint8_t hashByte(int x, int y, uint32_t salt) {
    return static_cast<uint8_t>(latticeHash(x, y, salt) >> 24);
}

inline uint8_t lerpByte(uint8_t a, uint8_t b, int weightQ8) {
    const int w = clampI(weightQ8, 0, 255);
    return static_cast<uint8_t>((static_cast<int>(a) * (256 - w) +
                                 static_cast<int>(b) * w + 128) >> 8);
}

typedef NoiseCorners<uint8_t, int> NoiseCache;

struct FbmCache {
    NoiseCache octave[3];
};

uint8_t valueNoiseQ8(NoiseCache& cache, int xQ8, int yQ8, uint32_t salt) {
    const int x0 = floorQ8(xQ8);
    const int y0 = floorQ8(yQ8);
    const int fx = xQ8 - x0 * 256;
    const int fy = yQ8 - y0 * 256;
    const int sx = fadeQ8(fx);
    const int sy = fadeQ8(fy);
    noiseCorners(cache, x0, y0, [salt](int x, int y) { return hashByte(x, y, salt); });
    return lerpByte(lerpByte(cache.a, cache.b, sx), lerpByte(cache.c, cache.d, sx), sy);
}

uint8_t fbmQ8(FbmCache& cache, int xQ8, int yQ8, uint32_t salt) {
    const uint8_t a = valueNoiseQ8(cache.octave[0], xQ8, yQ8, salt);
    const uint8_t b = valueNoiseQ8(cache.octave[1], xQ8 * 2 + 4383, yQ8 * 2 + 947, salt ^ 0xa511e9b3u);
    const uint8_t c = valueNoiseQ8(cache.octave[2], xQ8 * 4 + 1357, yQ8 * 4 + 7673, salt ^ 0x63d83595u);
    return static_cast<uint8_t>((55 * static_cast<int>(a) + 30 * static_cast<int>(b) +
                                 15 * static_cast<int>(c) + 50) / 100);
}

inline int lerpInt(int a, int b, int weight, int denominator) {
    return (a * (denominator - weight) + b * weight + denominator / 2) / denominator;
}

inline uint8_t sampleField(const uint8_t* field, int x, int y) {
    const int gx = x >> 2;
    const int gy = y >> 2;
    const int fx = x & 3;
    const int fy = y & 3;
    const int at = gy * kGridWidth + gx;
    const int a = field[at];
    const int b = field[at + 1];
    const int c = field[at + kGridWidth];
    const int d = field[at + kGridWidth + 1];
    return static_cast<uint8_t>(lerpInt(lerpInt(a, b, fx, 4),
                                        lerpInt(c, d, fx, 4), fy, 4));
}

inline uint16_t rgb565(int r, int g, int b) {
    r = clampI(r, 0, 255);
    g = clampI(g, 0, 255);
    b = clampI(b, 0, 255);
    return static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

inline int expandR(uint16_t c) { return ((c >> 11) & 31) * 255 / 31; }
inline int expandG(uint16_t c) { return ((c >> 5) & 63) * 255 / 63; }
inline int expandB(uint16_t c) { return (c & 31) * 255 / 31; }

inline uint16_t scaleColor(uint16_t color, int scale, int denominator) {
    return rgb565(expandR(color) * scale / denominator,
                  expandG(color) * scale / denominator,
                  expandB(color) * scale / denominator);
}

inline uint16_t addColor(uint16_t color, int r, int g, int b) {
    return rgb565(expandR(color) + r, expandG(color) + g, expandB(color) + b);
}

inline uint16_t mixColor(uint16_t a, uint16_t b, int weight, int denominator) {
    return rgb565(lerpInt(expandR(a), expandR(b), weight, denominator),
                  lerpInt(expandG(a), expandG(b), weight, denominator),
                  lerpInt(expandB(a), expandB(b), weight, denominator));
}

inline int triangle(int phase, int period) {
    const int p = modPositive(phase, period);
    return p < period / 2 ? p * 510 / period : (period - p) * 510 / period;
}

inline int smoothBand(int distance, int radius) {
    if (radius <= 0) return 0;
    const int q = clampI((radius - distance) * 255 / radius, 0, 255);
    return q * q * (765 - 2 * q) / (255 * 255);
}

inline uint16_t darkBackground(uint8_t field, uint8_t detail) {
    return rgb565(1 + field / 48, 3 + field / 25, 8 + detail / 10);
}

inline int distToLine(int value, int center) { return absI(value - center); }

// Curves stay within 116 +/- 44, and every neon term (smoothBand, core and
// sweep) is zero once the pixel is >= 10 rows from all three curves. Adding a
// zero RGB triple is an exact identity for every RGB565 value (the 5/6-bit
// expand-and-truncate round trip is lossless), so such pixels equal the dark
// background colour.
const int kNeonBandTop = 116 - 44 - 10;
const int kNeonBandBottom = 116 + 44 + 10;

uint16_t renderNeon(int x, int y, uint32_t tick, uint8_t field, uint8_t detail) {
    if (y <= kNeonBandTop || y >= kNeonBandBottom) return darkBackground(field, detail);
    const int phase = tickPhase(tick);
    const int curveA = 116 + sine64((x / 5 + phase) & 63) * 36 / 127;
    const int curveB = 116 + sine64((x / 7 + phase + 24) & 63) * 26 / 127;
    const int curveC = 116 + sine64((x / 11 + phase + 42) & 63) * 44 / 127;
    const int da = distToLine(y, curveA);
    const int db = distToLine(y, curveB);
    const int dc = distToLine(y, curveC);
    if (da >= 10 && db >= 10 && dc >= 10) return darkBackground(field, detail);
    const int pulse = 72 + sine64((phase + x / 18) & 63) * 20 / 127;
    const int activeA = smoothBand(da, 10) * pulse / 100;
    const int activeB = smoothBand(db, 10) * (84 + detail / 16) / 100;
    const int activeC = smoothBand(dc, 10) * (80 + field / 14) / 100;
    uint16_t color = darkBackground(field, detail);
    color = addColor(color, activeA * 1, activeA * 5, activeA * 7);
    color = addColor(color, activeB * 7, activeB * 2, activeB * 6);
    color = addColor(color, activeC * 7, activeC * 4, activeC);
    const int coreA = da <= 2 ? (3 - da) * 13 : 0;
    const int coreB = db <= 2 ? (3 - db) * 11 : 0;
    const int coreC = dc <= 2 ? (3 - dc) * 10 : 0;
    color = addColor(color, coreB + coreC, coreA + coreC / 2, coreA + coreB / 2);
    const int sweep = (x * 3 - phase) & 255;
    if (sweep < 12 && minI(da, minI(db, dc)) <= 7) color = addColor(color, 22, 24, 30);
    return color;
}

uint16_t renderLed(int x, int y, uint32_t tick, uint8_t field, uint8_t detail) {
    const int localX = modPositive(x, 6);
    const int localY = modPositive(y, 6);
    const int cellX = x / 6;
    const int cellY = y / 6;
    const int distance = absI(localX - 3) + absI(localY - 3);
    const int phase = tickPhase(tick);
    const int waveY = 20 + sine64((cellX + phase / 5) & 63) * 10 / 127;
    const int rowDistance = absI(cellY - waveY);
    const uint8_t seed = hashByte(cellX, cellY, 0x28edc115u);
    const int shimmer = triangle(cellX * 3 - phase, 96);
    int intensity = rowDistance == 0 ? 184 : (rowDistance <= 2 ? 124 : 0);
    if (!intensity && rowDistance <= 5 && (seed & 3u) == 0u) intensity = 42;
    intensity = intensity * (162 + shimmer / 4) / 255;
    const int diode = distance <= 3 ? clampI(intensity - distance * 20, 0, 180) : 0;
    const int scan = modPositive(y - phase * 2, 36);
    uint16_t color = rgb565(1, 3 + field / 42, 10 + detail / 28);
    if (localX == 0 || localY == 0) color = addColor(color, 0, 2, 5);
    if (diode > 0) {
        const unsigned hue = static_cast<unsigned>((cellX / 4 + cellY / 7) % 5);
        if (hue < 2) color = addColor(color, diode / 4, diode, diode * 4 / 5);
        else if (hue < 4) color = addColor(color, diode, diode / 3, diode * 2 / 3);
        else color = addColor(color, diode, diode * 3 / 4, diode / 5);
        if (distance <= 1 && intensity > 95) color = addColor(color, 32, 42, 44);
    }
    if (scan < 2 && diode > 20) color = addColor(color, 9, 19, 24);
    return color;
}

struct SparkParticle {
    bool live;
    int centerX;
    int centerY;
    int radius;
    int twinkle;
};

// Particle parameters depend only on the 8-pixel lane and the tick.
void sparkLane(SparkParticle* particles, int cellX, uint32_t tick) {
    const int phase = tickPhase(tick);
    for (int particle = 0; particle < 4; ++particle) {
        const uint32_t seed = latticeHash(cellX, particle, 0x2758341bu);
        SparkParticle& p = particles[particle];
        p.live = (seed & 7u) < 6u;
        const int startY = static_cast<int>((seed >> 8) % 240u);
        const int speed = 1 + static_cast<int>((seed >> 20) & 1u);
        p.centerX = cellX * 8 + static_cast<int>(seed & 7u);
        p.centerY = modPositive(startY - phase * speed + particle * 67, 240);
        p.radius = 1 + static_cast<int>((seed >> 22) & 3u);
        p.twinkle = 58 + sine64((phase + static_cast<int>(seed & 63u)) & 63) * 32 / 127;
    }
}

uint16_t renderSpark(int x, int y, uint32_t tick, uint8_t field, uint8_t detail,
                     const SparkParticle* particles) {
    const int phase = tickPhase(tick);
    uint16_t color = rgb565(1 + field / 60, 3 + detail / 32, 8 + field / 18);
    // Four particles per 8-pixel x lane rise through the whole display; the
    // y position is not derived from the current pixel's y-cell, so motion
    // remains continuous across tile boundaries and never loses its source.
    for (int particle = 0; particle < 4; ++particle) {
        const SparkParticle& p = particles[particle];
        if (!p.live) continue;
        const int dx = absI(x - p.centerX);
        if (dx > p.radius) continue;  // both terms below need dx <= radius
        int signedDy = y - p.centerY;
        if (signedDy > 120) signedDy -= 240;
        else if (signedDy < -120) signedDy += 240;
        const int radius = p.radius;
        if (dx == 0 && signedDy >= 0 && signedDy <= radius + 5) {
            const int tail = 105 - signedDy * 13;
            color = addColor(color, maxI(0, tail + 35), maxI(0, tail * 3 / 4), maxI(0, tail / 4));
        }
        if (dx <= radius && absI(signedDy) <= radius) {
            color = addColor(color, p.twinkle + 45, p.twinkle + 38, p.twinkle + 12);
        }
    }
    const int emberPhase = modPositive(x * 3 - y * 2 + phase, 97);
    if (emberPhase < 2 && field > 125) color = addColor(color, 38, 22, 6);
    return color;
}

uint16_t renderChargedMetal(int x, int y, uint32_t tick, uint8_t field, uint8_t detail) {
    const int localX = modPositive(x, 24);
    const int localY = modPositive(y, 24);
    const bool seam = localX < 2 || localY < 2;
    const int brushed = 72 + ((x * 3 + y + detail / 8 + field / 16) & 31);
    uint16_t color = rgb565(brushed / 2, brushed * 2 / 3, brushed * 3 / 4);
    if (seam) color = rgb565(9, 18, 25);
    if ((localX == 3 || localX == 20) && (localY == 3 || localY == 20))
        color = addColor(color, 37, 48, 58);
    const int phase = static_cast<int>((tick & 0xffffu) * 3u);
    const int route = modPositive(x + (y / 4) * 3 - phase, 69);
    const uint32_t gate = latticeHash(x / 3, y / 3, (tick >> 2) & 0xffffu);
    const bool arc = route < 3 && (gate & 7u) < 3u && !seam;
    if (arc) color = addColor(color, 7, 66, 108);
    if (route < 7 && arc) color = addColor(color, 12, 31, 42);
    const int glint = modPositive(x * 2 + y - tickPhase(tick), 121);
    if (!seam && absI(glint - 1) < 2 && detail > 145) color = addColor(color, 35, 43, 50);
    return color;
}

uint16_t renderCircuitry(int x, int y, uint32_t tick, uint8_t field, uint8_t detail) {
    const int bx = x / 24;
    const int by = y / 24;
    const int lx = modPositive(x + (by & 1) * 6, 24);
    const int ly = modPositive(y + (bx & 1) * 6, 24);
    const bool vertical = lx < 2 && ly >= 5;
    const bool horizontal = ly < 2 && lx >= 5;
    const bool corner = (lx < 4 && ly < 4);
    uint16_t color = rgb565(2 + field / 65, 9 + field / 14, 9 + detail / 26);
    if (vertical || horizontal) color = rgb565(8, 44 + field / 5, 39 + detail / 6);
    if (corner) color = rgb565(16, 59 + detail / 4, 61 + field / 5);
    const int phase = tickPhase(tick);
    const int lanePhase = modPositive((bx + by * 2) * 18 + phase, 62);
    const int pulseX = 5 + lanePhase % 18;
    const int pulseY = 5 + (lanePhase * 7) % 18;
    const bool data = (vertical && absI(ly - pulseY) <= 1) ||
                      (horizontal && absI(lx - pulseX) <= 1);
    if (data) color = addColor(color, 23, 125, 97);
    if (corner && ((tick / 7u + static_cast<uint32_t>(bx + by)) & 3u) == 0u)
        color = addColor(color, 62, 22, 92);
    return color;
}

uint16_t renderRocket(int x, int y, uint32_t tick, uint8_t field, uint8_t detail) {
    const uint32_t phaseTick = tick & 0xffffu;
    // One complete ascent and firework fits a five-second gallery selection.
    const uint32_t phase = phaseTick % 150u;
    uint16_t color = rgb565(1 + field / 55, 2 + field / 43, 11 + detail / 20);
    const uint32_t grain = latticeHash(x >> 1, y >> 1, 0x004c1d27u);
    if ((grain & 0x1fffu) == 0u) color = rgb565(105, 122, 160);
    if (phase < 60u) {
        const int travel = static_cast<int>(phase) * 158 / 60;
        const int centerX = 160 + sine64(static_cast<int>(phase >> 2) & 63) * 7 / 127;
        const int noseY = 192 - travel;
        const int dx = absI(x - centerX);
        const int dy = y - noseY;
        if (dy >= -10 && dy <= 25 && dx <= (dy < -2 ? (10 + dy) / 2 : 5)) {
            if (dy < -4) color = rgb565(228, 216, 174);
            else if (dx <= 1) color = rgb565(224, 51, 39);
            else color = rgb565(152, 24, 30);
            if (modPositive(y + x, 5) == 0) color = addColor(color, 31, 20, 9);
        }
        const int flameWidth = 3 + static_cast<int>((phaseTick + static_cast<uint32_t>(x / 4)) & 7u);
        if (absI(x - centerX) < flameWidth && y >= noseY + 19 && y <= noseY + 55)
            color = y < noseY + 35 ? rgb565(255, 230, 112) : rgb565(240, 83, 24);
        const int trailX = 159 + sine64((x / 11 + static_cast<int>(phaseTick >> 2)) & 63) * 5 / 127;
        if (absI(x - trailX) < 2 && y > noseY + 42 && y < 238 && ((grain >> 8) & 7u) < 5u)
            color = rgb565(122, 39 + field / 8, 18);
    } else {
        const int age = static_cast<int>(phase - 60u);
        const int centerX = 160;
        const int centerY = 34;
        const int dx = x - centerX;
        const int dy = y - centerY;
        const int radius = age < 45 ? age * 2 : (90 - age) * 2;
        const int approxRadius = maxI(absI(dx), absI(dy)) + minI(absI(dx), absI(dy)) / 2;
        const int radial = absI(approxRadius - radius);
        const bool ray = dx == 0 || dy == 0 || absI(dx) == absI(dy) ||
                         absI(absI(dx) - absI(dy) * 2) <= 1 ||
                         absI(absI(dy) - absI(dx) * 2) <= 1;
        if (age < 90 && ((radial <= 3) || (ray && approxRadius <= radius))) {
            const unsigned hue = static_cast<unsigned>((absI(dx) + 2 * absI(dy) + 1024) & 3);
            const int arm = radial <= 3 ? 255 : (148 - approxRadius / 2);
            if (hue == 0) color = rgb565(arm, arm * 9 / 10, arm * 7 / 10);
            else if (hue == 1) color = rgb565(arm, arm * 2 / 5, arm / 5);
            else if (hue == 2) color = rgb565(arm / 4, arm * 4 / 5, arm);
            else color = rgb565(arm * 9 / 10, arm / 3, arm * 3 / 4);
        }
        const uint32_t starSeed = latticeHash(x / 5, y / 5, phase / 8u);
        if ((starSeed & 0x7ffu) < 3u && approxRadius < radius + 24)
            color = addColor(color, 74, 65, 42);
        if (age < 18 && approxRadius < 7) color = rgb565(255, 244, 206);
    }
    return color;
}

uint16_t renderPipe(int x, int y, uint32_t tick, uint8_t field, uint8_t detail) {
    uint16_t color = rgb565(2 + field / 68, 5 + field / 40, 10 + detail / 23);
    const int centers[3] = {47, 120, 193};
    const int radii[3] = {18, 24, 16};
    for (int pipe = 0; pipe < 3; ++pipe) {
        const int dy = y - centers[pipe] - sine64((x / 21 + pipe * 9 + (tickPhase(tick) >> 4)) & 63) * 2 / 127;
        const int distance = absI(dy);
        const int radius = radii[pipe];
        if (distance > radius + 4) continue;
        if (distance > radius) {
            const int glow = (radius + 5 - distance) * 2;
            color = addColor(color, 0, glow, glow * 2);
            continue;
        }
        const int side = radius - distance;
        int shade = 35 + side * 48 / radius;
        if (dy < 0 && distance >= radius - 7 && distance <= radius - 4) shade += 28;
        if (dy > 0 && distance < radius / 2) shade -= 17;
        uint16_t metal = rgb565(shade * 3 / 4, shade * 4 / 5, shade);
        const int collar = modPositive(x + pipe * 11, 96);
        if (collar < 9) {
            metal = mixColor(metal, rgb565(120, 145, 165), collar < 2 ? 72 : 42, 100);
            if (collar == 1 || collar == 6) metal = addColor(metal, 25, 32, 35);
        }
        const int glint = modPositive(x * 2 - tickPhase(tick) + pipe * 23, 150);
        if (distance < radius - 5 && glint < 5) metal = addColor(metal, 24, 30, 34);
        if (distance <= 1 && detail > 150) metal = addColor(metal, 13, 19, 23);
        color = metal;
    }
    return color;
}

uint16_t renderChainlink(int x, int y, uint32_t tick, uint8_t field, uint8_t detail) {
    const int spacing = 18;
    const int d1 = modPositive(x + y, spacing);
    const int d2 = modPositive(x - y, spacing);
    const int line1 = minI(d1, spacing - d1);
    const int line2 = minI(d2, spacing - d2);
    const bool wire = line1 <= 1 || line2 <= 1;
    const bool knot = line1 <= 1 && line2 <= 1;
    const int phase = tickPhase(tick);
    const int sway = sine64((y / 9 + (phase >> 5)) & 63) * 2 / 127;
    const int spec = modPositive(x + y + sway - phase, 93);
    uint16_t color = rgb565(2 + field / 27, 4 + field / 23, 10 + detail / 10);
    if (wire) {
        color = rgb565(63 + detail / 8, 78 + field / 7, 92 + detail / 6);
        if (spec < 4) color = addColor(color, 38, 48, 57);
        if (((x + y) & 1) == 0) color = scaleColor(color, 87, 100);
    }
    if (knot) color = rgb565(165, 186, 199);
    // Defocused backlight through the fence gives the lattice depth while the
    // mesh remains screen anchored and tile deterministic.
    const int halo = maxI(0, 96 - absI(x - (150 + sine64((y / 6) & 63) * 20 / 127)));
    if (!wire && halo > 70) color = addColor(color, 0, 2, (halo - 70) / 3);
    return color;
}

}  // namespace

const char* signalFxName(unsigned effect) {
    return effect < kSignalFxCount ? kNames[effect] : "unknown";
}

void prepareSignalFx(uint32_t tick, unsigned effect) {
    if (effect >= kSignalFxCount || !g_fieldA || !g_fieldB) return;
    if (g_isPrepared && g_preparedTick == tick && g_preparedEffect == effect) return;

    // A 16-bit phase keeps every scaled Q8 lattice coordinate well inside
    // signed 32-bit arithmetic. It wraps after 36.4 minutes at 30 ticks/s.
    const uint32_t phase = tick & 0xffffu;
    const int slow = static_cast<int>(phase >> 5);
    const int medium = static_cast<int>(phase >> 3);
    FbmCache aCache = {}, bCache = {};
    for (int gy = 0; gy < kGridHeight; ++gy) {
        for (int gx = 0; gx < kGridWidth; ++gx) {
            const int xQ8 = gx * 256;
            const int yQ8 = gy * 256;
            const int i = gy * kGridWidth + gx;
            int ax = xQ8 + slow;
            int ay = yQ8 - slow / 2;
            int bx = xQ8 / 2 - medium;
            int by = yQ8 / 2 + medium / 2;
            if (effect == 0u) { ax += yQ8 / 3; ay += slow / 3; }
            if (effect == 1u) { ax += gx * 37; ay += gy * 19; }
            if (effect == 2u) { ax += slow * 2; ay -= slow; }
            if (effect == 3u) { ax += gx * 11; by -= gy * 9; }
            if (effect == 4u) { ax += gx * 53; ay -= gy * 41; }
            if (effect == 5u) { ax += slow * 3; ay += medium; }
            if (effect == 6u) { bx += gx * 13; by += gy * 7; }
            if (effect == 7u) { ax += gx * 21; ay += gy * 17; }
            g_fieldA[i] = fbmQ8(aCache, ax, ay, 0x21d7634bu ^ (effect * 0x9e3779b9u));
            g_fieldB[i] = fbmQ8(bCache, bx + 2741, by + 5483, 0x4c91a35du ^ (effect * 0x85ebca6bu));
        }
    }
    g_preparedTick = tick;
    g_preparedEffect = effect;
    g_isPrepared = true;
}

void setSignalFxStorage(uint8_t* storage, size_t bytes) {
    if (!storage || bytes < static_cast<size_t>(2 * kGridCount)) {
        g_fieldA = nullptr;
        g_fieldB = nullptr;
    } else {
        g_fieldA = storage;
        g_fieldB = storage + kGridCount;
    }
    g_isPrepared = false;
}

void renderSignalFx(uint16_t* dst, int x0, int y0, int width, int rows,
                    uint32_t tick, unsigned effect) {
    if (!dst || effect >= kSignalFxCount || width <= 0 || rows <= 0 || x0 < 0 || y0 < 0 ||
        x0 + width > kSignalFxWidth || y0 + rows > kSignalFxHeight) {
        return;
    }
    prepareSignalFx(tick, effect);
    if (!g_fieldA || !g_fieldB) {
        for (int i = 0; i < width * rows; ++i) dst[i] = 0;
        return;
    }
    for (int row = 0; row < rows; ++row) {
        const int y = y0 + row;
        uint16_t* out = dst + row * width;
#define VL_SIGNAL_ROW(EXPR)                                         \
        for (int col = 0; col < width; ++col) {                     \
            const int x = x0 + col;                                 \
            const uint8_t field = sampleField(g_fieldA, x, y);      \
            const uint8_t detail = sampleField(g_fieldB, x, y);     \
            out[col] = (EXPR);                                      \
        }
        switch (effect) {
            case 0: VL_SIGNAL_ROW(renderNeon(x, y, tick, field, detail)) break;
            case 1: VL_SIGNAL_ROW(renderLed(x, y, tick, field, detail)) break;
            case 2: {
                SparkParticle particles[4];
                int lane = -1;
                for (int col = 0; col < width; ++col) {
                    const int x = x0 + col;
                    if ((x >> 3) != lane) {
                        lane = x >> 3;
                        sparkLane(particles, lane, tick);
                    }
                    const uint8_t field = sampleField(g_fieldA, x, y);
                    const uint8_t detail = sampleField(g_fieldB, x, y);
                    out[col] = renderSpark(x, y, tick, field, detail, particles);
                }
                break;
            }
            case 3: VL_SIGNAL_ROW(renderChargedMetal(x, y, tick, field, detail)) break;
            case 4: VL_SIGNAL_ROW(renderCircuitry(x, y, tick, field, detail)) break;
            case 5: VL_SIGNAL_ROW(renderRocket(x, y, tick, field, detail)) break;
            case 6: VL_SIGNAL_ROW(renderPipe(x, y, tick, field, detail)) break;
            default: VL_SIGNAL_ROW(renderChainlink(x, y, tick, field, detail)) break;
        }
#undef VL_SIGNAL_ROW
    }
}

size_t signalFxStateBytes() {
    return 2u * kGridCount + sizeof(g_preparedTick) +
           sizeof(g_preparedEffect) + sizeof(g_isPrepared);
}

}  // namespace vl
