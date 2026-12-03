#pragma once

#include <cstddef>
#include <cstdint>

namespace vl {

// Self-contained, heap-free full-color compositor workloads on the logical
// 320x240 canvas. Coordinates may describe a crop or tile outside the canvas;
// its pixels are generated deterministically from absolute x/y and frame.
enum class CompositeScene : uint8_t {
    // Two complete procedural RGB565 fields; the second is composited over the
    // first at constant alpha 8/16 (two layers, one blend per pixel).
    DualField,
    // Procedural base and second field; a moving feathered radial mask selects
    // each pixel's alpha from 0 through 16 (two layers, one blend per pixel).
    MaskedField,
    // Four ordered layers: procedural base, moving ribbon, moving disk and
    // moving grid. Each overlay has per-pixel alpha 0..16 (three blends/pixel).
    Layered,
    // Procedural base plus moving binary masked sprites stored as ARGB1555.
    // This is a distinct format/quality comparison, not equivalent RGB565 alpha.
    Binary1555,
    // Coarse RGB222 color with four defined 2-bit coverage codes; code 1 is
    // half blend, code 2 is opaque color, code 3 is forced black.
    Coverage2222,
    // RGB222 with A0 transparent, A1 1/3, A2 2/3 and A3 opaque coverage.
    Alpha2222,
    // RGB222 coverage overlay with A3 applying a bitwise RGB565 complement.
    Coverage2222Invert
};

constexpr size_t kCompositeSceneCount = 7;

const char *compositeName(CompositeScene scene);

// Pixel-exact scalar RGB565 reference compositor. Invalid dimensions or a null
// destination are a no-op. For positive dimensions, dst must hold at least
// size_t(w)*size_t(h) pixels; product overflow is guarded. No allocation or
// global initialization is used.
void renderCompositeReference(uint16_t *dst, int x, int y, int w, int h,
                              CompositeScene scene, uint32_t frame);

// Packed-lane RGB565 competitor with transparent-layer culling. When
// wire_order is true, each completed RGB565 pixel is byte-swapped for the
// matching LovyanGFX wire-order source type. The destination remains
// caller-owned and row-major.
void renderCompositeFast(uint16_t *dst, int x, int y, int w, int h,
                         CompositeScene scene, uint32_t frame,
                         bool wire_order);

// Blend precomputed RGB565 surfaces using one 0..16 alpha per pixel. Values
// above 16 clamp to 16. This is the exact floor-rounded channel contract used
// by blend565/blendPacked565. For pixels > 0, inputs and destination must be
// valid; exact dst==a or dst==b aliasing is supported, partial overlap is not.
void blendAlpha565Reference(const uint16_t *a, const uint16_t *b,
                            uint16_t *dst, const uint8_t *alpha,
                            size_t pixels);
void blendAlpha565Fast(const uint16_t *a, const uint16_t *b,
                       uint16_t *dst, const uint8_t *alpha,
                       size_t pixels);

// Binary ARGB1555 source-over-selection kernels. Source uses alpha in bit 15,
// R in bits 14:10, G in 9:5, B in 4:0. Opaque source green expands from 5 to
// RGB565's 6 bits by replication: (g5 << 1) | (g5 >> 4). Transparent pixels
// copy base unchanged. Exact dst==base aliasing is supported; partial overlap
// is not. This binary transparency result is intentionally not numerically
// equivalent to the 0..16 RGB565 blending effects above.
void composite1555Reference(const uint16_t *base, const uint16_t *source,
                            uint16_t *dst, size_t pixels);
void composite1555Fast(const uint16_t *base, const uint16_t *source,
                       uint16_t *dst, size_t pixels);

// RGB222 coverage selector. Layout is R7:6 G5:4 B3:2 A1:0. Alpha 0 copies
// base, 1 blends at 8/16, 2 selects expanded RGB565 color, and 3 forces black.
// Green expands 2->6 bits by multiplying by 21; red/blue expand 2->5 bits by
// bit replication. Exact dst==base aliasing is supported; partial overlap is
// not. This is a coarse-palette/coverage benchmark with its own quality tradeoff.
void composite2222Reference(const uint16_t *base, const uint8_t *source,
                            uint16_t *dst, size_t pixels);
void composite2222Fast(const uint16_t *base, const uint8_t *source,
                       uint16_t *dst, size_t pixels);

// Four-level RGB2222 alpha variant with the same byte layout and color
// expansion. Alpha 0 copies base, 1 uses exact floor-rounded 1/3 source, 2
// exact floor-rounded 2/3 source, and 3 selects opaque source color.
void composite2222FourReference(const uint16_t *base, const uint8_t *source,
                                uint16_t *dst, size_t pixels);
void composite2222FourFast(const uint16_t *base, const uint8_t *source,
                           uint16_t *dst, size_t pixels);

// RGB222 coverage operation variant: alpha 0 copies base, 1 blends at 8/16,
// 2 selects expanded RGB565 source color, and 3 returns base XOR 0xffff.
void composite2222InvertReference(const uint16_t *base, const uint8_t *source,
                                  uint16_t *dst, size_t pixels);
void composite2222InvertFast(const uint16_t *base, const uint8_t *source,
                             uint16_t *dst, size_t pixels);

} // namespace vl
