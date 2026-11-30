#include "composite_kernels.h"

namespace vl {
namespace {

inline uint8_t wrap8(int64_t value) {
    return static_cast<uint8_t>(value);
}

inline uint8_t triangle8(uint8_t value) {
    const unsigned v = value;
    return static_cast<uint8_t>(v < 128U ? v * 2U : (255U - v) * 2U);
}

inline uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue) {
    return static_cast<uint16_t>(((static_cast<uint16_t>(red >> 3) & 31U) << 11) |
                                 ((static_cast<uint16_t>(green >> 2) & 63U) << 5) |
                                 (static_cast<uint16_t>(blue >> 3) & 31U));
}

inline uint16_t fieldA(int64_t x, int64_t y, uint32_t frame) {
    const uint32_t px = wrap8(x);
    const uint32_t py = wrap8(y);
    const uint32_t phase = frame & 255U;
    const uint8_t red = triangle8(static_cast<uint8_t>(px + phase * 3U + py * 2U));
    const uint8_t green = triangle8(static_cast<uint8_t>(py * 2U - phase * 2U + px * 3U));
    const uint8_t blue = triangle8(static_cast<uint8_t>(px + py * 3U + phase * 5U + 41U));
    return rgb565(red, green, blue);
}

inline uint16_t fieldB(int64_t x, int64_t y, uint32_t frame) {
    const uint32_t px = wrap8(x);
    const uint32_t py = wrap8(y);
    const uint32_t phase = frame & 255U;
    const uint8_t red = triangle8(static_cast<uint8_t>(px * 3U - py + phase * 5U + 53U));
    const uint8_t green = triangle8(static_cast<uint8_t>(px + py * 5U - phase * 3U + 97U));
    const uint8_t blue = triangle8(static_cast<uint8_t>(px * 7U + py * 3U + phase * 2U + 191U));
    return rgb565(red, green, blue);
}

inline uint16_t blendPixelReference(uint16_t a, uint16_t b, uint8_t alpha) {
    const uint32_t wb = alpha > 16U ? 16U : alpha;
    const uint32_t wa = 16U - wb;
    const uint32_t ca = a;
    const uint32_t cb = b;
    const uint32_t red = ((((ca >> 11) & 31U) * wa + ((cb >> 11) & 31U) * wb) >> 4) & 31U;
    const uint32_t green = ((((ca >> 5) & 63U) * wa + ((cb >> 5) & 63U) * wb) >> 4) & 63U;
    const uint32_t blue = (((ca & 31U) * wa + (cb & 31U) * wb) >> 4) & 31U;
    return static_cast<uint16_t>((red << 11) | (green << 5) | blue);
}

inline uint16_t blendPixelPacked(uint16_t a, uint16_t b, uint8_t alpha) {
    const uint32_t wb = alpha > 16U ? 16U : alpha;
    const uint32_t wa = 16U - wb;
    const uint32_t ca = a;
    const uint32_t cb = b;
    const uint32_t rb = (((ca & 0xf81fU) * wa + (cb & 0xf81fU) * wb) >> 4) & 0xf81fU;
    const uint32_t green = (((ca & 0x07e0U) * wa + (cb & 0x07e0U) * wb) >> 4) & 0x07e0U;
    return static_cast<uint16_t>(rb | green);
}

inline uint16_t expandArgb1555(uint16_t source) {
    const uint16_t red = static_cast<uint16_t>((source >> 10) & 31U);
    const uint16_t green5 = static_cast<uint16_t>((source >> 5) & 31U);
    const uint16_t green6 = static_cast<uint16_t>((green5 << 1) | (green5 >> 4));
    const uint16_t blue = static_cast<uint16_t>(source & 31U);
    return static_cast<uint16_t>((red << 11) | (green6 << 5) | blue);
}

template <bool Packed>
inline uint16_t composite1555Pixel(uint16_t base, uint16_t source) {
    const uint16_t color = expandArgb1555(source);
    if (Packed) {
        const uint32_t mask = 0U - static_cast<uint32_t>(source >> 15);
        return static_cast<uint16_t>((static_cast<uint32_t>(base) & ~mask) |
                                     (static_cast<uint32_t>(color) & mask));
    }
    return (source & 0x8000U) ? color : base;
}

inline uint16_t expandRgb222(uint8_t source) {
    const uint16_t red2 = static_cast<uint16_t>((source >> 6) & 3U);
    const uint16_t green2 = static_cast<uint16_t>((source >> 4) & 3U);
    const uint16_t blue2 = static_cast<uint16_t>((source >> 2) & 3U);
    const uint16_t red5 = static_cast<uint16_t>((red2 << 3) | (red2 << 1) | (red2 >> 1));
    const uint16_t green6 = static_cast<uint16_t>(green2 * 21U);
    const uint16_t blue5 = static_cast<uint16_t>((blue2 << 3) | (blue2 << 1) | (blue2 >> 1));
    return static_cast<uint16_t>((red5 << 11) | (green6 << 5) | blue5);
}

template <bool Packed>
inline uint16_t composite2222Pixel(uint16_t base, uint8_t source) {
    const uint8_t alpha = static_cast<uint8_t>(source & 3U);
    const uint16_t color = expandRgb222(source);
    if (Packed) {
        const uint16_t half = blendPixelPacked(base, color, 8);
        const uint32_t half_mask = 0U - static_cast<uint32_t>(alpha == 1U);
        const uint32_t color_mask = 0U - static_cast<uint32_t>(alpha == 2U);
        const uint32_t base_mask = 0U - static_cast<uint32_t>(alpha == 0U);
        return static_cast<uint16_t>((static_cast<uint32_t>(base) & base_mask) |
                                     (static_cast<uint32_t>(half) & half_mask) |
                                     (static_cast<uint32_t>(color) & color_mask));
    }
    if (alpha == 0U) return base;
    if (alpha == 1U) return blendPixelReference(base, color, 8);
    if (alpha == 2U) return color;
    return 0;
}

template <bool Fast>
inline uint16_t composite2222FourPixel(uint16_t base, uint8_t source) {
    const uint8_t alpha = static_cast<uint8_t>(source & 3U);
    if (alpha == 0U) return base;
    const uint16_t color = expandRgb222(source);
    if (alpha == 3U) return color;
    const uint32_t weight_source = alpha;
    const uint32_t weight_base = 3U - weight_source;
    const uint32_t base_red = (base >> 11) & 31U;
    const uint32_t base_green = (base >> 5) & 63U;
    const uint32_t base_blue = base & 31U;
    const uint32_t color_red = (color >> 11) & 31U;
    const uint32_t color_green = (color >> 5) & 63U;
    const uint32_t color_blue = color & 31U;
    uint32_t red, green, blue;
    if (Fast) {
        red = (base_red * weight_base + color_red * weight_source) / 3U;
        green = (base_green * weight_base + color_green * weight_source) / 3U;
        blue = (base_blue * weight_base + color_blue * weight_source) / 3U;
    } else if (alpha == 1U) {
        red = (base_red * 2U + color_red) / 3U;
        green = (base_green * 2U + color_green) / 3U;
        blue = (base_blue * 2U + color_blue) / 3U;
    } else {
        red = (base_red + color_red * 2U) / 3U;
        green = (base_green + color_green * 2U) / 3U;
        blue = (base_blue + color_blue * 2U) / 3U;
    }
    return static_cast<uint16_t>((red << 11) | (green << 5) | blue);
}

template <bool Packed>
inline uint16_t blendPixel(uint16_t a, uint16_t b, uint8_t alpha) {
    return Packed ? blendPixelPacked(a, b, alpha) : blendPixelReference(a, b, alpha);
}

template <bool Packed>
inline uint16_t composite2222InvertPixel(uint16_t base, uint8_t source) {
    const uint8_t alpha = static_cast<uint8_t>(source & 3U);
    if (alpha == 0U) return base;
    if (alpha == 3U) return static_cast<uint16_t>(base ^ 0xffffU);
    const uint16_t color = expandRgb222(source);
    if (alpha == 1U) return blendPixel<Packed>(base, color, 8);
    return color;
}

inline int64_t abs64(int64_t value) {
    return value < 0 ? -value : value;
}

inline uint8_t radialAlpha(int64_t x, int64_t y, uint32_t frame,
                           uint32_t motion, int inner_radius,
                           int outer_radius) {
    const uint8_t phase = static_cast<uint8_t>((frame + motion) & 255U);
    const int center_x = 160 + (static_cast<int>(triangle8(static_cast<uint8_t>(phase * 3U + 17U))) - 127) / 2;
    const int center_y = 120 + (static_cast<int>(triangle8(static_cast<uint8_t>(phase * 5U + 93U))) - 127) / 3;
    const int64_t dx = x - center_x;
    const int64_t dy = y - center_y;
    const int64_t outer = outer_radius;
    // The early bounds also keep the squared-distance sum small for arbitrary
    // integer crop origins, including origins outside the logical canvas.
    if (abs64(dx) >= outer || abs64(dy) >= outer) return 0;
    const int32_t dx32 = static_cast<int32_t>(dx);
    const int32_t dy32 = static_cast<int32_t>(dy);
    const int32_t outer32 = static_cast<int32_t>(outer_radius);
    const int32_t distance2 = dx32 * dx32 + dy32 * dy32;
    const int32_t inner2 = static_cast<int32_t>(inner_radius) * static_cast<int32_t>(inner_radius);
    const int32_t outer2 = outer32 * outer32;
    if (distance2 <= inner2) return 16;
    if (distance2 >= outer2) return 0;
    const int32_t numerator = (outer2 - distance2) * 16;
    return static_cast<uint8_t>(numerator / (outer2 - inner2));
}

inline uint8_t ribbonAlpha(int64_t x, int64_t y, uint32_t frame) {
    const uint32_t phase = (frame & 255U) * 3U;
    const uint8_t coordinate = static_cast<uint8_t>(wrap8(x) + wrap8(y) * 2U + phase);
    const int distance = coordinate > 128U ? static_cast<int>(coordinate) - 128
                                            : 128 - static_cast<int>(coordinate);
    const int half_width = 56;
    if (distance >= half_width) return 0;
    return static_cast<uint8_t>(((half_width - distance) * 16) / half_width);
}

inline int modulo32(int64_t value) {
    return static_cast<int>(static_cast<uint64_t>(value) & 31U);
}

inline int gridDistance(int64_t coordinate, int phase) {
    const int offset = modulo32(coordinate + phase);
    return offset < 16 ? offset : 32 - offset;
}

inline uint8_t gridAlpha(int64_t x, int64_t y, uint32_t frame) {
    const int phase = static_cast<int>((frame * 3U) & 31U);
    const int dx = gridDistance(x, phase);
    const int dy = gridDistance(y, (phase * 5 + 7) & 31);
    const int distance = dx < dy ? dx : dy;
    if (distance >= 4) return 0;
    return static_cast<uint8_t>((4 - distance) * 4);
}

inline uint16_t diskColor(int64_t x, int64_t y, uint32_t frame) {
    const uint8_t phase = static_cast<uint8_t>(frame & 255U);
    const uint8_t glow = triangle8(wrap8(x + y * 2 + phase * 4));
    const uint8_t red = static_cast<uint8_t>(176U + (glow >> 2));
    const uint8_t green = static_cast<uint8_t>(32U + (triangle8(wrap8(y * 3 - phase * 2)) >> 1));
    const uint8_t blue = static_cast<uint8_t>(176U + (triangle8(wrap8(x - y + phase * 3)) >> 2));
    return rgb565(red, green, blue);
}

inline uint16_t gridColor(int64_t x, int64_t y, uint32_t frame) {
    return fieldB(x + 71, y - 29, frame + 109U);
}

inline uint8_t binarySpriteOpaque(int64_t x, int64_t y, uint32_t frame) {
    // A broad moving diagonal ribbon supplies about half-screen binary mask
    // coverage; the moving disk reads as an independent sprite over it.
    const uint32_t phase = frame & 255U;
    const uint8_t diagonal = static_cast<uint8_t>(wrap8(x) + wrap8(y) * 3U + phase * 5U);
    const int stripe = static_cast<int>(diagonal & 63U);
    const int stripe_distance = stripe < 32 ? stripe : 64 - stripe;
    if (stripe_distance < 14) return 1;

    const int center_x = 160 + (static_cast<int>(triangle8(static_cast<uint8_t>(phase * 3U + 37U))) - 127) / 2;
    const int center_y = 120 + (static_cast<int>(triangle8(static_cast<uint8_t>(phase * 5U + 181U))) - 127) / 3;
    const int64_t dx = x - center_x;
    const int64_t dy = y - center_y;
    const int radius = 23;
    if (abs64(dx) >= radius || abs64(dy) >= radius) return 0;
    const int32_t dx32 = static_cast<int32_t>(dx);
    const int32_t dy32 = static_cast<int32_t>(dy);
    return (dx32 * dx32 + dy32 * dy32 < radius * radius) ? 1 : 0;
}

inline uint16_t binarySpriteWord(int64_t x, int64_t y, uint32_t frame,
                                 bool opaque) {
    const uint32_t px = wrap8(x);
    const uint32_t py = wrap8(y);
    const uint32_t phase = frame & 255U;
    const uint16_t red5 = static_cast<uint16_t>(triangle8(static_cast<uint8_t>(px * 3U + py + phase * 5U + 31U)) >> 3);
    const uint16_t green5 = static_cast<uint16_t>(triangle8(static_cast<uint8_t>(px + py * 5U - phase * 3U + 113U)) >> 3);
    const uint16_t blue5 = static_cast<uint16_t>(triangle8(static_cast<uint8_t>(px * 7U + py * 2U + phase * 3U + 197U)) >> 3);
    const uint16_t alpha = opaque ? 0x8000U : 0U;
    return static_cast<uint16_t>(alpha | (red5 << 10) | (green5 << 5) | blue5);
}

inline uint8_t coverage2222Alpha(int64_t x, int64_t y, uint32_t frame) {
    const uint32_t phase = frame & 255U;
    const uint8_t diagonal = static_cast<uint8_t>(wrap8(x) + wrap8(y) * 3U + phase * 2U);
    const int stripe = static_cast<int>(diagonal & 63U);
    const int stripe_distance = stripe < 32 ? stripe : 64 - stripe;
    if (stripe_distance < 6) return static_cast<uint8_t>(((wrap8(x) + wrap8(y) + phase) & 1U) ? 2U : 3U);
    if (stripe_distance < 10) return 1;

    const int center_x = 160 + (static_cast<int>(triangle8(static_cast<uint8_t>(phase * 3U + 67U))) - 127) / 2;
    const int center_y = 120 + (static_cast<int>(triangle8(static_cast<uint8_t>(phase * 5U + 29U))) - 127) / 3;
    const int64_t dx = x - center_x;
    const int64_t dy = y - center_y;
    const int radius = 24;
    if (abs64(dx) >= radius || abs64(dy) >= radius) return 0;
    const int32_t dx32 = static_cast<int32_t>(dx);
    const int32_t dy32 = static_cast<int32_t>(dy);
    const int32_t distance2 = dx32 * dx32 + dy32 * dy32;
    if (distance2 < 18 * 18) return static_cast<uint8_t>(((wrap8(x) + wrap8(y) + phase) & 1U) ? 2U : 3U);
    if (distance2 < radius * radius) return 1;
    return 0;
}

inline uint8_t coverage2222Color(int64_t x, int64_t y, uint32_t frame) {
    const uint32_t px = wrap8(x);
    const uint32_t py = wrap8(y);
    const uint32_t phase = frame & 255U;
    const uint8_t red2 = static_cast<uint8_t>(((px >> 5) + (phase >> 5)) & 3U);
    const uint8_t green2 = static_cast<uint8_t>(((py >> 5) + (phase >> 6) + 1U) & 3U);
    const uint8_t blue2 = static_cast<uint8_t>(((px + py + phase) >> 6) & 3U);
    return static_cast<uint8_t>((red2 << 6) | (green2 << 4) | (blue2 << 2));
}

template <CompositeScene Scene, bool Packed>
inline uint16_t compositePixel(int64_t x, int64_t y, uint32_t frame) {
    if (Scene == CompositeScene::DualField) {
        return blendPixel<Packed>(fieldA(x, y, frame), fieldB(x, y, frame), 8);
    }
    if (Scene == CompositeScene::MaskedField) {
        const uint16_t base = fieldA(x, y, frame);
        const uint8_t alpha = radialAlpha(x, y, frame, 0, 29, 58);
        if (Packed && alpha == 0) return base;
        const uint16_t overlay = fieldB(x, y, frame);
        if (Packed && alpha == 16) return overlay;
        return blendPixel<Packed>(base, overlay, alpha);
    }

    if (Scene == CompositeScene::Binary1555) {
        const uint16_t base = fieldA(x, y, frame);
        const bool opaque = binarySpriteOpaque(x, y, frame) != 0;
        if (Packed && !opaque) return base;
        const uint16_t source = binarySpriteWord(x, y, frame, opaque);
        return composite1555Pixel<Packed>(base, source);
    }

    if (Scene == CompositeScene::Coverage2222) {
        const uint16_t base = fieldA(x, y, frame);
        const uint8_t alpha = coverage2222Alpha(x, y, frame);
        if (Packed && alpha == 0) return base;
        const uint8_t source = static_cast<uint8_t>(coverage2222Color(x, y, frame) | alpha);
        return composite2222Pixel<Packed>(base, source);
    }

    if (Scene == CompositeScene::Alpha2222) {
        const uint16_t base = fieldA(x, y, frame);
        const uint8_t alpha = coverage2222Alpha(x, y, frame);
        if (Packed && alpha == 0) return base;
        const uint8_t source = static_cast<uint8_t>(coverage2222Color(x, y, frame) | alpha);
        return composite2222FourPixel<Packed>(base, source);
    }

    if (Scene == CompositeScene::Coverage2222Invert) {
        const uint16_t base = fieldA(x, y, frame);
        const uint8_t alpha = coverage2222Alpha(x, y, frame);
        if (Packed && alpha == 0) return base;
        const uint8_t source = static_cast<uint8_t>(coverage2222Color(x, y, frame) | alpha);
        return composite2222InvertPixel<Packed>(base, source);
    }

    // Layered scene: opaque procedural base followed by a ribbon, disk, and
    // grid. The overlays remain ordered so overlaps exercise successive
    // quantized RGB565 blends instead of a combined floating alpha equation.
    uint16_t pixel = fieldA(x, y, frame);
    const uint8_t ribbon_alpha = ribbonAlpha(x, y, frame);
    if (!Packed || ribbon_alpha != 0) {
        const uint16_t ribbon = fieldB(x, y, frame + 31U);
        if (Packed && ribbon_alpha == 16) pixel = ribbon;
        else pixel = blendPixel<Packed>(pixel, ribbon, ribbon_alpha);
    }
    const uint8_t disk_alpha = radialAlpha(x, y, frame, 73U, 16, 34);
    if (!Packed || disk_alpha != 0) {
        const uint16_t disk = diskColor(x, y, frame);
        if (Packed && disk_alpha == 16) pixel = disk;
        else pixel = blendPixel<Packed>(pixel, disk, disk_alpha);
    }
    const uint8_t grid_alpha = gridAlpha(x, y, frame);
    if (!Packed || grid_alpha != 0) {
        const uint16_t grid = gridColor(x, y, frame);
        if (Packed && grid_alpha == 16) pixel = grid;
        else pixel = blendPixel<Packed>(pixel, grid, grid_alpha);
    }
    return pixel;
}

template <CompositeScene Scene, bool Packed, bool WireOrder>
void renderRows(uint16_t *dst, int x, int y, int w, int h, uint32_t frame) {
    for (int row = 0; row < h; ++row) {
        const int64_t py = static_cast<int64_t>(y) + row;
        uint16_t *out = dst + static_cast<size_t>(row) * static_cast<size_t>(w);
        for (int col = 0; col < w; ++col) {
            const int64_t px = static_cast<int64_t>(x) + col;
            uint16_t pixel = compositePixel<Scene, Packed>(px, py, frame);
            if (WireOrder) pixel = static_cast<uint16_t>((pixel >> 8) | (pixel << 8));
            out[col] = pixel;
        }
    }
}

template <bool Packed, bool WireOrder>
void renderComposite(uint16_t *dst, int x, int y, int w, int h,
                     CompositeScene scene, uint32_t frame) {
    if (dst == nullptr || w <= 0 || h <= 0) return;
    if (static_cast<size_t>(w) > static_cast<size_t>(-1) / static_cast<size_t>(h)) return;
    switch (scene) {
    case CompositeScene::DualField:
        renderRows<CompositeScene::DualField, Packed, WireOrder>(dst, x, y, w, h, frame);
        break;
    case CompositeScene::MaskedField:
        renderRows<CompositeScene::MaskedField, Packed, WireOrder>(dst, x, y, w, h, frame);
        break;
    case CompositeScene::Layered:
        renderRows<CompositeScene::Layered, Packed, WireOrder>(dst, x, y, w, h, frame);
        break;
    case CompositeScene::Binary1555:
        renderRows<CompositeScene::Binary1555, Packed, WireOrder>(dst, x, y, w, h, frame);
        break;
    case CompositeScene::Coverage2222:
        renderRows<CompositeScene::Coverage2222, Packed, WireOrder>(dst, x, y, w, h, frame);
        break;
    case CompositeScene::Alpha2222:
        renderRows<CompositeScene::Alpha2222, Packed, WireOrder>(dst, x, y, w, h, frame);
        break;
    case CompositeScene::Coverage2222Invert:
        renderRows<CompositeScene::Coverage2222Invert, Packed, WireOrder>(dst, x, y, w, h, frame);
        break;
    default:
        break;
    }
}

} // namespace

const char *compositeName(CompositeScene scene) {
    switch (scene) {
    case CompositeScene::DualField: return "dual-field";
    case CompositeScene::MaskedField: return "masked-field";
    case CompositeScene::Layered: return "layered-four-layer";
    case CompositeScene::Binary1555: return "binary-argb1555";
    case CompositeScene::Coverage2222: return "rgb222-half";
    case CompositeScene::Alpha2222: return "rgba2222-four";
    case CompositeScene::Coverage2222Invert: return "rgb222-invert";
    }
    return "unknown";
}

void renderCompositeReference(uint16_t *dst, int x, int y, int w, int h,
                              CompositeScene scene, uint32_t frame) {
    renderComposite<false, false>(dst, x, y, w, h, scene, frame);
}

void renderCompositeFast(uint16_t *dst, int x, int y, int w, int h,
                         CompositeScene scene, uint32_t frame,
                         bool wire_order) {
    if (wire_order) renderComposite<true, true>(dst, x, y, w, h, scene, frame);
    else renderComposite<true, false>(dst, x, y, w, h, scene, frame);
}

void blendAlpha565Reference(const uint16_t *a, const uint16_t *b,
                            uint16_t *dst, const uint8_t *alpha,
                            size_t pixels) {
    if (pixels == 0) return;
    for (size_t i = 0; i < pixels; ++i) {
        dst[i] = blendPixelReference(a[i], b[i], alpha[i]);
    }
}

void blendAlpha565Fast(const uint16_t *a, const uint16_t *b,
                       uint16_t *dst, const uint8_t *alpha,
                       size_t pixels) {
    if (pixels == 0) return;
    for (size_t i = 0; i < pixels; ++i) {
        dst[i] = blendPixelPacked(a[i], b[i], alpha[i]);
    }
}

void composite1555Reference(const uint16_t *base, const uint16_t *source,
                            uint16_t *dst, size_t pixels) {
    if (pixels == 0) return;
    for (size_t i = 0; i < pixels; ++i) {
        dst[i] = composite1555Pixel<false>(base[i], source[i]);
    }
}

void composite1555Fast(const uint16_t *base, const uint16_t *source,
                       uint16_t *dst, size_t pixels) {
    if (pixels == 0) return;
    for (size_t i = 0; i < pixels; ++i) {
        dst[i] = composite1555Pixel<true>(base[i], source[i]);
    }
}

void composite2222Reference(const uint16_t *base, const uint8_t *source,
                            uint16_t *dst, size_t pixels) {
    if (pixels == 0) return;
    for (size_t i = 0; i < pixels; ++i) {
        dst[i] = composite2222Pixel<false>(base[i], source[i]);
    }
}

void composite2222Fast(const uint16_t *base, const uint8_t *source,
                       uint16_t *dst, size_t pixels) {
    if (pixels == 0) return;
    for (size_t i = 0; i < pixels; ++i) {
        dst[i] = composite2222Pixel<true>(base[i], source[i]);
    }
}

void composite2222FourReference(const uint16_t *base, const uint8_t *source,
                                uint16_t *dst, size_t pixels) {
    if (pixels == 0) return;
    for (size_t i = 0; i < pixels; ++i) {
        dst[i] = composite2222FourPixel<false>(base[i], source[i]);
    }
}

void composite2222FourFast(const uint16_t *base, const uint8_t *source,
                           uint16_t *dst, size_t pixels) {
    if (pixels == 0) return;
    for (size_t i = 0; i < pixels; ++i) {
        dst[i] = composite2222FourPixel<true>(base[i], source[i]);
    }
}

void composite2222InvertReference(const uint16_t *base, const uint8_t *source,
                                  uint16_t *dst, size_t pixels) {
    if (pixels == 0) return;
    for (size_t i = 0; i < pixels; ++i) {
        dst[i] = composite2222InvertPixel<false>(base[i], source[i]);
    }
}

void composite2222InvertFast(const uint16_t *base, const uint8_t *source,
                             uint16_t *dst, size_t pixels) {
    if (pixels == 0) return;
    for (size_t i = 0; i < pixels; ++i) {
        dst[i] = composite2222InvertPixel<true>(base[i], source[i]);
    }
}

} // namespace vl
