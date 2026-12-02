#include "material_vapour.h"

#include "material_noise_cache.h"

namespace vl {
namespace {

const int kWidth = 320;
const int kHeight = 240;
const int kStep = 2;
const int kGridWidth = kWidth / kStep + 1;
const int kGridHeight = kHeight / kStep + 1;
const int kPortraitWidth = 240;
const int kPortraitHeight = 320;
const int kPortraitGridWidth = kPortraitWidth / kStep + 1;
const int kPortraitGridHeight = kPortraitHeight / kStep + 1;
static_assert(kPortraitGridWidth * kPortraitGridHeight == kGridWidth * kGridHeight,
              "portrait vapour grid must reuse the existing scalar field");
const uint8_t kInvalidEffect = 255;

struct FieldPair {
    uint8_t mass;
    uint8_t detail;
};

static FieldPair g_field[kGridWidth * kGridHeight];
static uint32_t g_tick = 0xffffffffu;
static uint8_t g_effect = kInvalidEffect;
static bool g_preparedPortrait = false;

static uint32_t latticeHash(int32_t x, int32_t y, uint32_t salt) {
    uint32_t h = static_cast<uint32_t>(x) * 0x8da6b343u;
    h ^= static_cast<uint32_t>(y) * 0xd8163841u;
    h ^= salt * 0xcb1ab31fu;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    h ^= h >> 16;
    return h;
}

static uint16_t hash16(int32_t x, int32_t y, uint32_t salt) {
    return static_cast<uint16_t>(latticeHash(x, y, salt) >> 16);
}

static int32_t floorCell(int32_t q8, int32_t* fraction) {
    int32_t cell = q8 / 256;
    int32_t frac = q8 % 256;
    if (frac < 0) {
        --cell;
        frac += 256;
    }
    *fraction = frac;
    return cell;
}

static uint16_t lerp16(uint16_t a, uint16_t b, int32_t t256) {
    int32_t delta = static_cast<int32_t>(b) - static_cast<int32_t>(a);
    int32_t value = static_cast<int32_t>(a) + (delta * t256 + (delta >= 0 ? 128 : -128)) / 256;
    if (value < 0) value = 0;
    if (value > 65535) value = 65535;
    return static_cast<uint16_t>(value);
}

static int32_t smoother256(int32_t t) {
    const int32_t t2 = (t * t + 128) >> 8;
    int32_t out = (t2 * (768 - 2 * t) + 128) >> 8;
    if (out < 0) out = 0;
    if (out > 256) out = 256;
    return out;
}

typedef NoiseCorners<uint16_t, int32_t> NoiseCache;

struct Fbm3Cache {
    NoiseCache octave[3];
};

static uint16_t valueNoise(NoiseCache& cache, int32_t xq, int32_t yq, uint32_t salt) {
    int32_t fx, fy;
    const int32_t ix = floorCell(xq, &fx);
    const int32_t iy = floorCell(yq, &fy);
    fx = smoother256(fx);
    fy = smoother256(fy);
    noiseCorners(cache, ix, iy, [salt](int32_t x, int32_t y) { return hash16(x, y, salt); });
    return lerp16(lerp16(cache.a, cache.b, fx), lerp16(cache.c, cache.d, fx), fy);
}

static uint16_t fbm3(Fbm3Cache& cache, int32_t xq, int32_t yq, uint32_t salt) {
    const uint16_t a = valueNoise(cache.octave[0], xq, yq, salt + 0x31u);
    const uint16_t b = valueNoise(cache.octave[1], xq * 2 + 4380, yq * 2 + 947, salt + 0x6du);
    const uint16_t c = valueNoise(cache.octave[2], xq * 4 + 1357, yq * 4 + 7654, salt + 0xa7u);
    return static_cast<uint16_t>((static_cast<uint32_t>(a) * 141u +
                                  static_cast<uint32_t>(b) * 77u +
                                  static_cast<uint32_t>(c) * 38u + 128u) >> 8);
}

// One set of caches per field build: two warp lookups and two fBm fields.
struct FieldCaches {
    NoiseCache warpX;
    NoiseCache warpY;
    Fbm3Cache mass;
    Fbm3Cache detail;
};

static int32_t centeredWarp(uint16_t noise) {
    return (static_cast<int32_t>(noise) - 32768) / 32;
}

static uint8_t toByte(uint16_t value) {
    return static_cast<uint8_t>(value >> 8);
}

static uint8_t lerp8(uint8_t a, uint8_t b, uint8_t amount) {
    const int32_t delta = static_cast<int32_t>(b) - static_cast<int32_t>(a);
    int32_t out = static_cast<int32_t>(a) + (delta * amount + (delta >= 0 ? 127 : -127)) / 255;
    if (out < 0) out = 0;
    if (out > 255) out = 255;
    return static_cast<uint8_t>(out);
}

static uint8_t smoothstep8(int low, int high, uint8_t value) {
    if (high <= low) return value >= high ? 255 : 0;
    int32_t t = (static_cast<int32_t>(value) - low) * 255 / (high - low);
    if (t <= 0) return 0;
    if (t >= 255) return 255;
    const int32_t t2 = (t * t + 127) / 255;
    return static_cast<uint8_t>((t2 * (765 - 2 * t) + 127) / 255);
}

static uint8_t saturate8(int32_t value) {
    if (value < 0) return 0;
    if (value > 255) return 255;
    return static_cast<uint8_t>(value);
}

static uint8_t mul8(uint8_t a, uint8_t b) {
    return static_cast<uint8_t>((static_cast<uint16_t>(a) * b + 127u) / 255u);
}

static int32_t sinQ8(uint32_t phase) {
    phase &= 1023u;
    const uint32_t quadrant = phase >> 8;
    uint32_t x = phase & 255u;
    if (quadrant == 1u || quadrant == 3u) x = 256u - x;
    const int32_t curved = static_cast<int32_t>((4u * x * (256u - x) + 128u) >> 8);
    return quadrant >= 2u ? -curved : curved;
}

static uint8_t plumeEnvelope(int x, int center, int halfWidth) {
    const int dx = x >= center ? x - center : center - x;
    const int feather = 7;
    if (dx <= halfWidth) return 255;
    if (dx >= halfWidth + feather) return 0;
    return static_cast<uint8_t>((halfWidth + feather - dx) * 255 / feather);
}

static FieldPair sampleGrid(int x, int y) {
    const int gx = x / kStep;
    const int gy = y / kStep;
    const int fx = (x % kStep) * 128;
    const int fy = (y % kStep) * 128;
    const FieldPair p00 = g_field[gy * kGridWidth + gx];
    const FieldPair p10 = g_field[gy * kGridWidth + gx + 1];
    const FieldPair p01 = g_field[(gy + 1) * kGridWidth + gx];
    const FieldPair p11 = g_field[(gy + 1) * kGridWidth + gx + 1];
    const uint8_t a = lerp8(p00.mass, p10.mass, static_cast<uint8_t>(fx));
    const uint8_t b = lerp8(p01.mass, p11.mass, static_cast<uint8_t>(fx));
    const uint8_t c = lerp8(p00.detail, p10.detail, static_cast<uint8_t>(fx));
    const uint8_t d = lerp8(p01.detail, p11.detail, static_cast<uint8_t>(fx));
    return FieldPair{lerp8(a, b, static_cast<uint8_t>(fy)),
                     lerp8(c, d, static_cast<uint8_t>(fy))};
}

static FieldPair sampleGridPortrait(int x, int y) {
    const int gx = x / kStep;
    const int gy = y / kStep;
    const int fx = (x % kStep) * 128;
    const int fy = (y % kStep) * 128;
    const FieldPair p00 = g_field[gy * kPortraitGridWidth + gx];
    const FieldPair p10 = g_field[gy * kPortraitGridWidth + gx + 1];
    const FieldPair p01 = g_field[(gy + 1) * kPortraitGridWidth + gx];
    const FieldPair p11 = g_field[(gy + 1) * kPortraitGridWidth + gx + 1];
    const uint8_t a = lerp8(p00.mass, p10.mass, static_cast<uint8_t>(fx));
    const uint8_t b = lerp8(p01.mass, p11.mass, static_cast<uint8_t>(fx));
    const uint8_t c = lerp8(p00.detail, p10.detail, static_cast<uint8_t>(fx));
    const uint8_t d = lerp8(p01.detail, p11.detail, static_cast<uint8_t>(fx));
    return FieldPair{lerp8(a, b, static_cast<uint8_t>(fy)),
                     lerp8(c, d, static_cast<uint8_t>(fy))};
}

static FieldPair sampleGridPortraitQ8(int32_t xq, int32_t yq) {
    const int32_t maxX = (kPortraitWidth - 1) * 256;
    const int32_t maxY = (kPortraitHeight - 1) * 256;
    if (xq < 0) xq = 0;
    if (yq < 0) yq = 0;
    if (xq > maxX) xq = maxX;
    if (yq > maxY) yq = maxY;
    const int gx = static_cast<int>(xq / (kStep * 256));
    const int gy = static_cast<int>(yq / (kStep * 256));
    const int fx = static_cast<int>((xq % (kStep * 256)) >> 1);
    const int fy = static_cast<int>((yq % (kStep * 256)) >> 1);
    const FieldPair p00 = g_field[gy * kPortraitGridWidth + gx];
    const FieldPair p10 = g_field[gy * kPortraitGridWidth + gx + 1];
    const FieldPair p01 = g_field[(gy + 1) * kPortraitGridWidth + gx];
    const FieldPair p11 = g_field[(gy + 1) * kPortraitGridWidth + gx + 1];
    const uint8_t a = lerp8(p00.mass, p10.mass, static_cast<uint8_t>(fx));
    const uint8_t b = lerp8(p01.mass, p11.mass, static_cast<uint8_t>(fx));
    const uint8_t c = lerp8(p00.detail, p10.detail, static_cast<uint8_t>(fx));
    const uint8_t d = lerp8(p01.detail, p11.detail, static_cast<uint8_t>(fx));
    return FieldPair{lerp8(a, b, static_cast<uint8_t>(fy)),
                     lerp8(c, d, static_cast<uint8_t>(fy))};
}

static uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xf8u) << 8) | ((g & 0xfcu) << 3) | (b >> 3));
}

static uint16_t packSmokePortraitPixel(int x, int y, uint8_t mass,
                                       uint8_t detail, uint32_t tick,
                                       bool fullScreen, bool noPan) {
    uint8_t env = 255;
    if (!fullScreen) {
        const uint32_t phase = tick & 0x00ffffffu;
        const int rise = kPortraitHeight - y;
        const int32_t sway = sinQ8(static_cast<uint32_t>(y * 6) + phase * 3u);
        const int center = kPortraitWidth / 2 +
                           static_cast<int>(sway * (6 + rise * 16 / kPortraitHeight) / 256);
        const int halfWidth = 9 + rise * 42 / kPortraitHeight;
        const uint8_t edge = plumeEnvelope(x, center, halfWidth);
        const uint8_t footFade = smoothstep8(0, 34,
            static_cast<uint8_t>(rise > 255 ? 255 : rise));
        env = mul8(edge, footFade);
    }

    const uint8_t combined = static_cast<uint8_t>((static_cast<uint16_t>(mass) * 168u +
                                                    static_cast<uint16_t>(detail) * 87u) / 255u);
    uint8_t body = mul8(smoothstep8(102, 177, combined), env);
    body = static_cast<uint8_t>(body * 198u / 255u);
    const uint8_t core = mul8(mul8(smoothstep8(176, 228, mass), env), 145);
    uint8_t rim = static_cast<uint8_t>(smoothstep8(132, 164, mass) *
                                       (255u - smoothstep8(178, 207, mass)) / 255u);
    rim = mul8(mul8(rim, smoothstep8(95, 205, detail)), env);
    rim = static_cast<uint8_t>(rim * 172u / 255u);

    uint8_t sootDot = 0;
    if (!noPan) {
        const uint32_t sootDrift = tick / 3u;
        const uint8_t sootY = static_cast<uint8_t>((static_cast<uint32_t>(y) + sootDrift) % 7u);
        const uint32_t soot = latticeHash(x / 7,
            static_cast<int32_t>((static_cast<uint32_t>(y) + sootDrift) / 7u), 0x5a17u);
        const int sx = static_cast<int>(x % 7) - static_cast<int>((soot >> 4) % 7u);
        const int sy = static_cast<int>(sootY) - static_cast<int>((soot >> 12) % 7u);
        sootDot = ((soot & 255u) < 24u && sx * sx + sy * sy <= 1)
                      ? mul8(env, smoothstep8(100, 180, combined)) : 0;
    }

    uint8_t r = 5, g = 9, b = 17;
    r = lerp8(r, 29, body); g = lerp8(g, 36, body); b = lerp8(b, 48, body);
    r = lerp8(r, 11, core); g = lerp8(g, 15, core); b = lerp8(b, 21, core);
    r = saturate8(r + static_cast<int32_t>(rim) * 36 / 255);
    g = saturate8(g + static_cast<int32_t>(rim) * 45 / 255);
    b = saturate8(b + static_cast<int32_t>(rim) * 56 / 255);
    r = lerp8(r, 5, sootDot); g = lerp8(g, 6, sootDot); b = lerp8(b, 9, sootDot);
    return rgb565(r, g, b);
}

static uint8_t steamEnvelopePortrait(int x, int y, uint32_t tick,
                                     bool twoStreams) {
    const uint32_t phase = tick & 0x00ffffffu;
    const int rise = kPortraitHeight - y;
    const int32_t waveA = sinQ8(static_cast<uint32_t>(y * 4) + phase * 7u);
    const int centerA = 80 + static_cast<int>(waveA * 13 / 256);
    const int widthA = 7 + rise * 15 / kPortraitHeight;
    uint8_t envelope = plumeEnvelope(x, centerA, widthA);
    if (twoStreams) {
        const int32_t waveB = sinQ8(static_cast<uint32_t>(y * 3) + phase * 5u + 487u);
        const int centerB = 160 + static_cast<int>(waveB * 15 / 256);
        const int widthB = 6 + rise * 13 / kPortraitHeight;
        const uint8_t other = plumeEnvelope(x, centerB, widthB);
        if (other > envelope) envelope = other;
    }
    const uint8_t fade = smoothstep8(0, 27,
        static_cast<uint8_t>(rise > 255 ? 255 : rise));
    return mul8(envelope, fade);
}

static uint16_t packSteamPortraitPixel(int x, int y, uint8_t mass,
                                       uint8_t detail, uint32_t tick,
                                       bool twoStreams, bool fullScreen,
                                       bool noPan) {
    const uint8_t env = fullScreen ? 255 : steamEnvelopePortrait(x, y, tick, twoStreams);
    const uint8_t combined = static_cast<uint8_t>((static_cast<uint16_t>(mass) * 145u +
                                                    static_cast<uint16_t>(detail) * 110u) / 255u);
    uint8_t body = mul8(smoothstep8(86, 169, combined), env);
    body = static_cast<uint8_t>(body * 211u / 255u);
    uint8_t rim = static_cast<uint8_t>(smoothstep8(142, 174, mass) *
                                       (255u - smoothstep8(183, 218, mass)) / 255u);
    rim = mul8(mul8(rim, smoothstep8(105, 225, detail)), env);
    rim = static_cast<uint8_t>(rim * 224u / 255u);
    const uint8_t heart = mul8(mul8(smoothstep8(193, 237, detail),
                                    smoothstep8(111, 191, mass)), env);

    uint8_t glint = 0;
    if (!noPan) {
        const uint32_t driftY = static_cast<uint32_t>(y) + tick / 2u;
        const uint32_t drop = latticeHash(x / 19,
            static_cast<int32_t>(driftY / 23u), 0xc07deu);
        const int dx = static_cast<int>(x % 19u) - static_cast<int>((drop >> 4) % 19u);
        const int dy = static_cast<int>(driftY % 23u) - static_cast<int>((drop >> 12) % 23u);
        glint = ((drop & 2047u) < 72u && dx * dx + dy * dy <= 1) ? env : 0;
        const uint8_t twinkle = static_cast<uint8_t>(128 + sinQ8(tick * 31u + (drop >> 21)) / 2);
        glint = mul8(glint, twinkle);
    }

    uint8_t r = 5, g = 10, b = 21;
    r = lerp8(r, 103, body); g = lerp8(g, 124, body); b = lerp8(b, 145, body);
    r = saturate8(r + static_cast<int32_t>(rim) * 57 / 255);
    g = saturate8(g + static_cast<int32_t>(rim) * 67 / 255);
    b = saturate8(b + static_cast<int32_t>(rim) * 76 / 255);
    r = lerp8(r, 221, heart); g = lerp8(g, 235, heart); b = lerp8(b, 246, heart);
    r = lerp8(r, 242, glint); g = lerp8(g, 252, glint); b = lerp8(b, 255, glint);
    return rgb565(r, g, b);
}

// ---------------------------------------------------------------------------
// Landscape exact-output fast path.
//
// For landscape smoke and steam the envelope `env` is zero outside one (smoke)
// or two (steam) horizontal plume spans per row. With env == 0 every colour
// term (body, core, rim, heart, soot, glint) is exactly zero, so the pixel is
// the constant background colour and the field sample is never observed.
// The fast path therefore (a) computes only the grid cells that a visible
// span samples and (b) writes the background colour outside the spans. Inside
// a span the pixel is evaluated with the same integer expressions as the
// reference packers, with row-invariant terms and the per-block lattice hash
// hoisted out of the pixel loop. Output is bit-identical to the reference.
// ---------------------------------------------------------------------------

struct Span {
    int lo;  // inclusive, -1 when empty
    int hi;  // inclusive
};

const uint16_t kSmokeBackground = 0x0042;  // rgb565(5, 9, 17)
const uint16_t kSteamBackground = 0x0042;  // rgb565(5, 10, 21)
static_assert(kSmokeBackground == ((5 & 0xf8u) << 8 | (9 & 0xfcu) << 3 | (17 >> 3)),
              "smoke background must match the reference packer");
static_assert(kSteamBackground == ((5 & 0xf8u) << 8 | (10 & 0xfcu) << 3 | (21 >> 3)),
              "steam background must match the reference packer");

// Pixels x with |x - center| < halfWidth + feather may have a non-zero edge.
static Span plumeSpan(int center, int halfWidth) {
    const int reach = halfWidth + 7 - 1;
    int lo = center - reach;
    int hi = center + reach;
    if (lo < 0) lo = 0;
    if (hi > kWidth - 1) hi = kWidth - 1;
    if (lo > hi) return Span{-1, -1};
    return Span{lo, hi};
}

struct SmokeRow {
    int center;
    int halfWidth;
    uint8_t footFade;
    Span span;
};

static SmokeRow smokeRow(int y, uint32_t tick) {
    const uint32_t phase = tick & 0x00ffffffu;
    const int rise = 240 - y;
    const int32_t sway = sinQ8(static_cast<uint32_t>(y * 6) + phase * 3u);
    SmokeRow row;
    row.center = 160 + static_cast<int>(sway * (8 + rise * 5 / 80) / 256);
    row.halfWidth = 11 + rise * 56 / 240;
    row.footFade = smoothstep8(0, 34, static_cast<uint8_t>(rise > 255 ? 255 : rise));
    row.span = row.footFade ? plumeSpan(row.center, row.halfWidth) : Span{-1, -1};
    return row;
}

struct SteamRow {
    int centerA, widthA, centerB, widthB;
    uint8_t fade;
    Span spans[2];  // disjoint, ordered by x; unused entries have lo == -1
};

static SteamRow steamRow(int y, uint32_t tick) {
    const uint32_t phase = tick & 0x00ffffffu;
    const int rise = 240 - y;
    const int32_t waveA = sinQ8(static_cast<uint32_t>(y * 4) + phase * 7u);
    const int32_t waveB = sinQ8(static_cast<uint32_t>(y * 3) + phase * 5u + 487u);
    SteamRow row;
    row.centerA = 108 + static_cast<int>(waveA * 16 / 256);
    row.centerB = 213 + static_cast<int>(waveB * 19 / 256);
    row.widthA = 8 + rise * 20 / 240;
    row.widthB = 7 + rise * 17 / 240;
    row.fade = smoothstep8(0, 27, static_cast<uint8_t>(rise > 255 ? 255 : rise));
    row.spans[0] = Span{-1, -1};
    row.spans[1] = Span{-1, -1};
    if (!row.fade) return row;
    Span a = plumeSpan(row.centerA, row.widthA);
    Span b = plumeSpan(row.centerB, row.widthB);
    if (a.lo < 0) { a = b; b = Span{-1, -1}; }
    if (b.lo >= 0 && b.lo < a.lo) { const Span t = a; a = b; b = t; }
    if (b.lo >= 0 && b.lo <= a.hi + 1) {
        if (b.hi > a.hi) a.hi = b.hi;
        b = Span{-1, -1};
    }
    row.spans[0] = a;
    row.spans[1] = b;
    return row;
}

static void computeLandscapeCell(FieldCaches& caches, int gx, int gy, unsigned effect,
                                 int32_t tA, int32_t tB) {
    const int y = gy * kStep;
    const int x = gx * kStep;
    int32_t xq, yq, wxq, wyq;
    uint32_t salt;
    if (effect == 0u) {
        xq = x * 256 / 13;
        yq = y * 256 / 10 + tA;
        wxq = x * 256 / 27;
        wyq = y * 256 / 25 + tB;
        salt = 0x534d4f4bu;
    } else {
        xq = x * 256 / 7;
        yq = y * 256 / 8 + tA;
        wxq = x * 256 / 19;
        wyq = y * 256 / 21 + tB;
        salt = 0x53544541u;
    }
    const int32_t warpX = centeredWarp(valueNoise(caches.warpX, wxq, wyq, salt + 0x17u));
    const int32_t warpY = centeredWarp(valueNoise(caches.warpY, wxq + 1793, wyq - 941, salt + 0x2bu));
    const uint16_t mass = fbm3(caches.mass, xq + warpX, yq + warpY, salt + 0x39u);
    int32_t dxq, dyq;
    if (effect == 0u) {
        dxq = x * 256 / 4 + warpY / 2;
        dyq = y * 256 / 4 + tA * 2 + warpX / 2;
    } else {
        dxq = x * 256 / 3 + warpY;
        dyq = y * 256 / 5 + tA * 2 + warpX;
    }
    const uint16_t detail = fbm3(caches.detail, dxq, dyq, salt + 0x73u);
    FieldPair& out = g_field[gy * kGridWidth + gx];
    out.mass = toByte(mass);
    out.detail = toByte(detail);
}

// Grid-column interval [lo, hi] for a pixel span, matching sampleGrid's reads
// that carry non-zero interpolation weight.
static void markSpan(int16_t* lo, int16_t* hi, const Span& span) {
    if (span.lo < 0) return;
    const int glo = span.lo / kStep;
    const int ghi = (span.hi + 1) / kStep;
    if (*lo < 0 || glo < *lo) *lo = static_cast<int16_t>(glo);
    if (ghi > *hi) *hi = static_cast<int16_t>(ghi);
}

static void computeCellRange(FieldCaches& caches, int gy, int lo, int hi, unsigned effect,
                             int32_t tA, int32_t tB) {
    for (int gx = lo; gx <= hi; ++gx) computeLandscapeCell(caches, gx, gy, effect, tA, tB);
}

static void prepareLandscapeSparse(uint32_t tick, unsigned effect) {
    const uint32_t phase = tick & 0x00ffffffu;
    const int32_t tA = static_cast<int32_t>(phase * (effect == 0u ? 9u : 14u));
    const int32_t tB = static_cast<int32_t>(phase * (effect == 0u ? 5u : 9u));
    // Two independent grid-column intervals per grid row (one per stream).
    int16_t lo[2][kGridHeight];
    int16_t hi[2][kGridHeight];
    for (int gy = 0; gy < kGridHeight; ++gy) {
        lo[0][gy] = lo[1][gy] = -1;
        hi[0][gy] = hi[1][gy] = -1;
    }
    for (int y = 0; y < kHeight; ++y) {
        const int gy = y / kStep;
        const bool odd = (y % kStep) != 0;
        if (effect == 0u) {
            const SmokeRow row = smokeRow(y, tick);
            markSpan(&lo[0][gy], &hi[0][gy], row.span);
            if (odd) markSpan(&lo[0][gy + 1], &hi[0][gy + 1], row.span);
        } else {
            const SteamRow row = steamRow(y, tick);
            // Stream identity is positional: spans[0] is the left-most span.
            for (int s = 0; s < 2; ++s) {
                markSpan(&lo[s][gy], &hi[s][gy], row.spans[s]);
                if (odd) markSpan(&lo[s][gy + 1], &hi[s][gy + 1], row.spans[s]);
            }
        }
    }
    FieldCaches caches = {};
    for (int gy = 0; gy < kGridHeight; ++gy) {
        int aLo = lo[0][gy], aHi = hi[0][gy];
        int bLo = lo[1][gy], bHi = hi[1][gy];
        if (aLo < 0) { aLo = bLo; aHi = bHi; bLo = -1; }
        if (bLo >= 0 && bLo < aLo) { int t = aLo; aLo = bLo; bLo = t; t = aHi; aHi = bHi; bHi = t; }
        if (bLo >= 0 && bLo <= aHi + 1) { if (bHi > aHi) aHi = bHi; bLo = -1; }
        if (aLo >= 0) computeCellRange(caches, gy, aLo, aHi, effect, tA, tB);
        if (bLo >= 0) computeCellRange(caches, gy, bLo, bHi, effect, tA, tB);
    }
}

static void renderSmokeRow(uint16_t* out, int x0, int width, int y, uint32_t tick) {
    const SmokeRow row = smokeRow(y, tick);
    for (int col = 0; col < width; ++col) out[col] = kSmokeBackground;
    if (row.span.lo < 0) return;
    int lo = row.span.lo < x0 ? x0 : row.span.lo;
    int hi = row.span.hi > x0 + width - 1 ? x0 + width - 1 : row.span.hi;
    const uint32_t sootRow = static_cast<uint32_t>(y) + tick / 3u;
    const int sootY = static_cast<int>(sootRow % 7u);
    const int32_t sootCellY = static_cast<int32_t>(sootRow / 7u);
    int block = -1;
    uint32_t soot = 0;
    bool sootLive = false;
    int sootDy2 = 0;
    for (int x = lo; x <= hi; ++x) {
        const FieldPair f = sampleGrid(x, y);
        const uint8_t mass = f.mass;
        const uint8_t detail = f.detail;
        const uint8_t edge = plumeEnvelope(x, row.center, row.halfWidth);
        const uint8_t env = mul8(edge, row.footFade);
        const uint8_t combined = static_cast<uint8_t>((static_cast<uint16_t>(mass) * 168u +
                                                        static_cast<uint16_t>(detail) * 87u) / 255u);
        uint8_t body = mul8(smoothstep8(102, 177, combined), env);
        body = static_cast<uint8_t>(body * 198u / 255u);
        const uint8_t core = mul8(mul8(smoothstep8(176, 228, mass), env), 145);
        uint8_t rim = static_cast<uint8_t>(smoothstep8(132, 164, mass) *
                                           (255u - smoothstep8(178, 207, mass)) / 255u);
        rim = mul8(mul8(rim, smoothstep8(95, 205, detail)), env);
        rim = static_cast<uint8_t>(rim * 172u / 255u);

        const int bx = x / 7;
        if (bx != block) {
            block = bx;
            soot = latticeHash(bx, sootCellY, 0x5a17u);
            const int sy = sootY - static_cast<int>((soot >> 12) % 7u);
            sootDy2 = sy * sy;
            sootLive = (soot & 255u) < 24u && sootDy2 <= 1;
        }
        uint8_t sootDot = 0;
        if (sootLive) {
            const int sx = static_cast<int>(x % 7) - static_cast<int>((soot >> 4) % 7u);
            if (sx * sx + sootDy2 <= 1) sootDot = mul8(env, smoothstep8(100, 180, combined));
        }

        uint8_t r = 5, g = 9, b = 17;
        r = lerp8(r, 29, body);
        g = lerp8(g, 36, body);
        b = lerp8(b, 48, body);
        r = lerp8(r, 11, core);
        g = lerp8(g, 15, core);
        b = lerp8(b, 21, core);
        r = saturate8(r + static_cast<int32_t>(rim) * 36 / 255);
        g = saturate8(g + static_cast<int32_t>(rim) * 45 / 255);
        b = saturate8(b + static_cast<int32_t>(rim) * 56 / 255);
        r = lerp8(r, 5, sootDot);
        g = lerp8(g, 6, sootDot);
        b = lerp8(b, 9, sootDot);
        out[x - x0] = rgb565(r, g, b);
    }
}

static void renderSteamSpan(uint16_t* out, int x0, int lo, int hi, int y,
                            uint32_t tick, const SteamRow& row) {
    const uint32_t driftY = static_cast<uint32_t>(y) + tick / 2u;
    const int32_t dropCellY = static_cast<int32_t>(driftY / 23u);
    const int dropY = static_cast<int>(driftY % 23u);
    int block = -1;
    uint32_t drop = 0;
    bool dropLive = false;
    int dropDy2 = 0;
    uint8_t twinkle = 0;
    for (int x = lo; x <= hi; ++x) {
        const FieldPair f = sampleGrid(x, y);
        const uint8_t mass = f.mass;
        const uint8_t detail = f.detail;
        uint8_t e = plumeEnvelope(x, row.centerA, row.widthA);
        const uint8_t e2 = plumeEnvelope(x, row.centerB, row.widthB);
        if (e2 > e) e = e2;
        const uint8_t env = mul8(e, row.fade);
        const uint8_t combined = static_cast<uint8_t>((static_cast<uint16_t>(mass) * 145u +
                                                        static_cast<uint16_t>(detail) * 110u) / 255u);
        uint8_t body = mul8(smoothstep8(86, 169, combined), env);
        body = static_cast<uint8_t>(body * 211u / 255u);
        uint8_t rim = static_cast<uint8_t>(smoothstep8(142, 174, mass) *
                                           (255u - smoothstep8(183, 218, mass)) / 255u);
        rim = mul8(mul8(rim, smoothstep8(105, 225, detail)), env);
        rim = static_cast<uint8_t>(rim * 224u / 255u);
        const uint8_t heart = mul8(mul8(smoothstep8(193, 237, detail),
                                        smoothstep8(111, 191, mass)), env);

        const int bx = x / 19;
        if (bx != block) {
            block = bx;
            drop = latticeHash(bx, dropCellY, 0xc07deu);
            const int dy = dropY - static_cast<int>((drop >> 12) % 23u);
            dropDy2 = dy * dy;
            dropLive = (drop & 2047u) < 72u && dropDy2 <= 1;
            twinkle = static_cast<uint8_t>(128 + sinQ8(tick * 31u + (drop >> 21)) / 2);
        }
        uint8_t glint = 0;
        if (dropLive) {
            const int dx = static_cast<int>(x % 19) - static_cast<int>((drop >> 4) % 19u);
            if (dx * dx + dropDy2 <= 1) glint = mul8(env, twinkle);
        }

        uint8_t r = 5, g = 10, b = 21;
        r = lerp8(r, 103, body);
        g = lerp8(g, 124, body);
        b = lerp8(b, 145, body);
        r = saturate8(r + static_cast<int32_t>(rim) * 57 / 255);
        g = saturate8(g + static_cast<int32_t>(rim) * 67 / 255);
        b = saturate8(b + static_cast<int32_t>(rim) * 76 / 255);
        r = lerp8(r, 221, heart);
        g = lerp8(g, 235, heart);
        b = lerp8(b, 246, heart);
        r = lerp8(r, 242, glint);
        g = lerp8(g, 252, glint);
        b = lerp8(b, 255, glint);
        out[x - x0] = rgb565(r, g, b);
    }
}

static void renderSteamRow(uint16_t* out, int x0, int width, int y, uint32_t tick) {
    const SteamRow row = steamRow(y, tick);
    for (int col = 0; col < width; ++col) out[col] = kSteamBackground;
    for (int s = 0; s < 2; ++s) {
        const Span span = row.spans[s];
        if (span.lo < 0) continue;
        const int lo = span.lo < x0 ? x0 : span.lo;
        const int hi = span.hi > x0 + width - 1 ? x0 + width - 1 : span.hi;
        if (lo <= hi) renderSteamSpan(out, x0, lo, hi, y, tick, row);
    }
}

static void buildPortraitField(uint32_t tick, unsigned effect) {
    FieldCaches caches = {};
    const uint32_t phase = tick & 0x00ffffffu;
    const int32_t tA = static_cast<int32_t>(phase * (effect == 0u ? 9u : 14u));
    const int32_t tB = static_cast<int32_t>(phase * (effect == 0u ? 5u : 9u));
    for (int gy = 0; gy < kPortraitGridHeight; ++gy) {
        const int y = gy * kStep;
        for (int gx = 0; gx < kPortraitGridWidth; ++gx) {
            const int x = gx * kStep;
            int32_t xq, yq, wxq, wyq;
            uint32_t salt;
            if (effect == 0u) {
                xq = x * 256 / 13;
                yq = y * 256 / 10 + tA;
                wxq = x * 256 / 27;
                wyq = y * 256 / 25 + tB;
                salt = 0x534d4f4bu;
            } else {
                xq = x * 256 / 7;
                yq = y * 256 / 8 + tA;
                wxq = x * 256 / 19;
                wyq = y * 256 / 21 + tB;
                salt = 0x53544541u;
            }
            const int32_t warpX = centeredWarp(valueNoise(caches.warpX, wxq, wyq, salt + 0x17u));
            const int32_t warpY = centeredWarp(valueNoise(caches.warpY, wxq + 1793, wyq - 941, salt + 0x2bu));
            const uint16_t mass = fbm3(caches.mass, xq + warpX, yq + warpY, salt + 0x39u);
            int32_t dxq, dyq;
            if (effect == 0u) {
                dxq = x * 256 / 4 + warpY / 2;
                dyq = y * 256 / 4 + tA * 2 + warpX / 2;
            } else {
                dxq = x * 256 / 3 + warpY;
                dyq = y * 256 / 5 + tA * 2 + warpX;
            }
            const uint16_t detail = fbm3(caches.detail, dxq, dyq, salt + 0x73u);
            FieldPair& out = g_field[gy * kPortraitGridWidth + gx];
            out.mass = toByte(mass);
            out.detail = toByte(detail);
        }
    }
}

} // namespace

void prepareVapourFx(uint32_t tick, unsigned effect) {
    if (effect > 1u) return;
    if (!g_preparedPortrait && g_tick == tick && g_effect == effect) return;
    prepareLandscapeSparse(tick, effect);
    g_tick = tick;
    g_effect = static_cast<uint8_t>(effect);
    g_preparedPortrait = false;
}

void renderVapourFx(uint16_t* dst, int x0, int y0, int width, int rows,
                    uint32_t tick, unsigned effect) {
    if (!dst || effect > 1u || width <= 0 || rows <= 0 ||
        width > kWidth || rows > kHeight || x0 < 0 || y0 < 0 ||
        x0 > kWidth - width || y0 > kHeight - rows) return;
    if (g_preparedPortrait || g_tick != tick || g_effect != effect)
        prepareVapourFx(tick, effect);
    for (int row = 0; row < rows; ++row) {
        uint16_t* out = dst + row * width;
        if (effect == 0u) renderSmokeRow(out, x0, width, y0 + row, tick);
        else renderSteamRow(out, x0, width, y0 + row, tick);
    }
}

void prepareVapourFxPortrait(uint32_t tick, unsigned effect) {
    if (effect > 1u || (g_preparedPortrait && g_tick == tick &&
                        g_effect == effect)) return;
    buildPortraitField(tick, effect);
    g_tick = tick;
    g_effect = static_cast<uint8_t>(effect);
    g_preparedPortrait = true;
}

static void renderVapourFxPortraitImpl(uint16_t* dst, int x0, int y0,
                                      int width, int rows, uint32_t tick,
                                      unsigned effect, bool singleStream,
                                      bool fullScreen, bool noPan = false) {
    if (!dst || effect > 1u || width <= 0 || rows <= 0 ||
        width > kPortraitWidth || rows > kPortraitHeight || x0 < 0 || y0 < 0 ||
        x0 > kPortraitWidth - width || y0 > kPortraitHeight - rows) return;
    prepareVapourFxPortrait(noPan ? 0U : tick, effect);
    const uint32_t phase = tick & 1023u;
    for (int row = 0; row < rows; ++row) {
        const int y = y0 + row;
        const int32_t rowWarpX = noPan
            ? sinQ8(static_cast<uint32_t>(y * 5) + phase * 3u) : 0;
        const int32_t rowWarpY = noPan
            ? sinQ8(static_cast<uint32_t>(y * 3) - phase * 5u) : 0;
        uint16_t* out = dst + row * width;
        for (int col = 0; col < width; ++col) {
            const int x = x0 + col;
            FieldPair f;
            if (noPan) {
                const int32_t xWarp = sinQ8(static_cast<uint32_t>(x * 5 - y * 2) + phase * 4u);
                const int32_t yWarp = sinQ8(static_cast<uint32_t>(x * 3 + y * 4) - phase * 6u);
                int edge = x;
                if (kPortraitWidth - 1 - x < edge) edge = kPortraitWidth - 1 - x;
                if (y < edge) edge = y;
                if (kPortraitHeight - 1 - y < edge) edge = kPortraitHeight - 1 - y;
                const int32_t edgeFade = edge >= 8 ? 256 : edge * 32;
                const int32_t dxq = (rowWarpX + xWarp) * 3 * edgeFade / 256;
                const int32_t dyq = (rowWarpY - yWarp) * 3 * edgeFade / 256;
                f = sampleGridPortraitQ8(x * 256 + dxq, y * 256 + dyq);
            } else {
                f = sampleGridPortrait(x, y);
            }
            out[col] = effect == 0u
                ? packSmokePortraitPixel(x, y, f.mass, f.detail, tick, fullScreen,
                                         noPan)
                : packSteamPortraitPixel(x, y, f.mass, f.detail, tick,
                                         !singleStream, fullScreen, noPan);
        }
    }
}

void renderVapourFxPortrait(uint16_t* dst, int x0, int y0, int width,
                            int rows, uint32_t tick, unsigned effect) {
    renderVapourFxPortraitImpl(dst, x0, y0, width, rows, tick, effect, false, false);
}

void renderVapourFxPortraitFullscreen(uint16_t* dst, int x0, int y0, int width,
                                      int rows, uint32_t tick, unsigned effect) {
    renderVapourFxPortraitImpl(dst, x0, y0, width, rows, tick, effect, false, true);
}

void renderVapourFxPortraitFullscreenNoPan(uint16_t* dst, int x0, int y0,
                                           int width, int rows, uint32_t tick,
                                           unsigned effect) {
    renderVapourFxPortraitImpl(dst, x0, y0, width, rows, tick, effect, false,
                               true, true);
}

void renderSteamPortraitSingleStream(uint16_t* dst, int x0, int y0, int width,
                                     int rows, uint32_t tick) {
    renderVapourFxPortraitImpl(dst, x0, y0, width, rows, tick, 1U, true, false);
}

const char* vapourFxName(unsigned effect) {
    return effect == 0u ? "Smoke" : (effect == 1u ? "Steam" : "invalid");
}

size_t vapourFxStateBytes() {
    return sizeof(g_field) + sizeof(g_tick) + sizeof(g_effect);
}

} // namespace vl
