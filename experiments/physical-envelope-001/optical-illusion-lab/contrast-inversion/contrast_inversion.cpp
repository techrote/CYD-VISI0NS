#include "contrast_inversion.h"

namespace contrast_inversion {
namespace {

static inline uint8_t smoothstep255(uint8_t x) {
    const uint32_t xx = (static_cast<uint32_t>(x) * x + 127u) / 255u;
    const uint32_t tail = 765u - 2u * x;
    return static_cast<uint8_t>((xx * tail + 127u) / 255u);
}

static inline uint8_t triangle64(int value) {
    int u = value % 64;
    if (u < 0) u += 64;
    const int rising = (u < 32) ? u : (63 - u);
    return static_cast<uint8_t>(rising * 8);
}

static inline uint8_t triangle128(int value) {
    int u = value % 128;
    if (u < 0) u += 128;
    const int rising = (u < 64) ? u : (127 - u);
    return static_cast<uint8_t>(rising * 4);
}

static inline uint8_t sourceLuminance(int x, int y) {
    // Crossed triangular carriers make broad diamonds; a fine orthogonal
    // lattice supplies a stable reference for the inversion fade.
    const int diagonal = triangle64(x + y + 7);
    const int counter = triangle64(x - y + 19);
    const int broad = triangle128(x + 2 * y + 31);
    int value = (diagonal + counter + broad) / 3;
    if ((x & 31) < 2 || (y & 31) < 2) value = value > 64 ? value - 64 : 0;
    return static_cast<uint8_t>(value);
}

static inline uint8_t interpolateStrength(uint8_t strength, uint8_t envelope) {
    return static_cast<uint8_t>((static_cast<uint16_t>(strength) * envelope + 127u) / 255u);
}

static void renderInvertMixRow(const Controls& controls, int y, uint16_t* row) {
    const uint8_t mix = effectiveStrength(controls);
    for (int x = 0; x < kWidth; ++x) {
        row[x] = gray565(invertMix(sourceLuminance(x, y), mix));
    }
}

static void renderScintillatingGridRow(const Controls& controls, int y, uint16_t* row) {
    const uint8_t strength = effectiveStrength(controls);
    // Canonical scintillating-grid polarity: black field, gray rails, white disks.
    const uint8_t line = static_cast<uint8_t>((static_cast<uint16_t>(strength) * 118u + 127u) / 255u);
    const uint8_t dot = strength;
    const uint8_t background = 0;
    const int gy = y % 40;
    const int dy = (gy <= 20) ? gy : 40 - gy;
    const bool horizontal = gy < 3;
    for (int x = 0; x < kWidth; ++x) {
        const int gx = x % 40;
        const int dx = (gx <= 20) ? gx : 40 - gx;
        const bool vertical = gx < 3;
        const bool onGrid = horizontal || vertical;
        const bool highlight = (dx * dx + dy * dy) <= 9;
        const uint8_t value = highlight ? dot : (onGrid ? line : background);
        row[x] = gray565(value);
    }
}

static void renderSimultaneousContrastRow(const Controls& controls, int y, uint16_t* row) {
    const uint8_t strength = effectiveStrength(controls);
    const int delta = (static_cast<int>(strength) * 82 + 127) / 255;
    const uint8_t darkSurround = static_cast<uint8_t>(128 - delta);
    const uint8_t lightSurround = static_cast<uint8_t>(128 + delta);
    const int ay = (y >= 120) ? y - 120 : 120 - y;
    for (int x = 0; x < kWidth; ++x) {
        uint8_t value = (x < 160) ? darkSurround : lightSurround;
        const bool inTargetColumn = (x >= 49 && x <= 111) || (x >= 209 && x <= 271);
        if (ay <= 31 && inTargetColumn) value = 128;
        row[x] = gray565(value);
    }
}

static void renderCornsweetRow(const Controls& controls, int y, uint16_t* row) {
    (void)y;
    const uint8_t strength = effectiveStrength(controls);
    const int peak = (static_cast<int>(strength) * 72 + 127) / 255;
    for (int x = 0; x < kWidth; ++x) {
        const bool left = x < 160;
        const int distance = left ? (159 - x) : (x - 160);
        int value = 128;
        if (distance < 20) {
            const int falloff = (20 - distance);
            const int delta = (peak * falloff + 10) / 20;
            value += left ? delta : -delta;
        }
        row[x] = gray565(static_cast<uint8_t>(value));
    }
}

}  // namespace

uint16_t gray565(uint8_t luminance) {
    const uint16_t r = (static_cast<uint16_t>(luminance) * 31u + 127u) / 255u;
    const uint16_t g = (static_cast<uint16_t>(luminance) * 63u + 127u) / 255u;
    const uint16_t b = r;
    return static_cast<uint16_t>((r << 11) | (g << 5) | b);
}

void unpack565(uint16_t pixel, uint8_t* red, uint8_t* green, uint8_t* blue) {
    const uint8_t r5 = static_cast<uint8_t>((pixel >> 11) & 31u);
    const uint8_t g6 = static_cast<uint8_t>((pixel >> 5) & 63u);
    const uint8_t b5 = static_cast<uint8_t>(pixel & 31u);
    *red = static_cast<uint8_t>((r5 * 255u + 15u) / 31u);
    *green = static_cast<uint8_t>((g6 * 255u + 31u) / 63u);
    *blue = static_cast<uint8_t>((b5 * 255u + 15u) / 31u);
}

uint8_t effectiveStrength(const Controls& controls) {
    if (controls.motion == MotionMode::Static) return controls.strength;
    const uint16_t phase = controls.phase & 511u;
    const uint8_t triangle = static_cast<uint8_t>(phase <= 255u ? phase : 511u - phase);
    uint8_t envelope = smoothstep255(triangle);
    if (controls.motion == MotionMode::Cancel) envelope = static_cast<uint8_t>(255u - envelope);
    return interpolateStrength(controls.strength, envelope);
}

uint8_t invertMix(uint8_t luminance, uint8_t mix) {
    const uint16_t keep = 255u - mix;
    const uint16_t inverted = mix;
    const uint16_t sum = static_cast<uint16_t>(luminance) * keep +
                         static_cast<uint16_t>(255u - luminance) * inverted;
    return static_cast<uint8_t>((sum + 127u) / 255u);
}

void renderRow(Effect effect, const Controls& controls, int y, uint16_t* destination_row) {
    if (!destination_row || y < 0 || y >= kHeight) return;
    switch (effect) {
        case Effect::InvertMix:
            renderInvertMixRow(controls, y, destination_row);
            break;
        case Effect::ScintillatingGrid:
            renderScintillatingGridRow(controls, y, destination_row);
            break;
        case Effect::SimultaneousContrast:
            renderSimultaneousContrastRow(controls, y, destination_row);
            break;
        case Effect::CornsweetEdge:
            renderCornsweetRow(controls, y, destination_row);
            break;
        default:
            for (int i = 0; i < kWidth; ++i) destination_row[i] = gray565(0);
            break;
    }
}

void render(Effect effect, const Controls& controls, uint16_t* destination) {
    if (!destination) return;
    for (int y = 0; y < kHeight; ++y) {
        renderRow(effect, controls, y, destination + y * kWidth);
    }
}

}  // namespace contrast_inversion
