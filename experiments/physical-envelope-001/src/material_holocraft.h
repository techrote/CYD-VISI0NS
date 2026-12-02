#ifndef CYD_VISI0NS_MATERIAL_HOLOCRAFT_H
#define CYD_VISI0NS_MATERIAL_HOLOCRAFT_H

#include <stddef.h>
#include <stdint.h>

namespace vl {

constexpr int kHoloCraftWidth = 320;
constexpr int kHoloCraftHeight = 240;

enum class HoloCraftComponent : uint8_t {
    Ship = 0,
    Obstacle = 1,
};

// Native-resolution rear/external spacecraft renderer. Each call accepts any
// in-bounds crop or strip and writes RGB565 directly into the supplied buffer.
// The implementation uses packed scanline planes; it owns no full-frame image.
void renderHoloCraft(uint16_t* dst, int x0, int y0, int width, int rows,
                     uint32_t tick);

// Standalone native-resolution flight-scene facsimile. progress advances the
// deterministic obstacle course; pilotOffset moves the ship horizontally in
// screen pixels (-96..96). Callers can map a touch control to pilotOffset.
void renderHoloCraftRunFrame(uint16_t* dst, int x0, int y0, int width, int rows,
                             uint32_t tick, uint32_t progress,
                             int pilotOffset);

// Draw one transparent component into an existing RGB565 tile. centerX/Y are
// its screen-space anchor; scaleQ8 is a direct geometric scale (256 = 1x) that
// can come from perspective depth projection; phase animates its energy. The
// shape is rasterized directly at native output resolution. Pixels outside it
// stay untouched for ship/obstacle layering. Centers beyond +/-2048 or scales
// outside 32..1024 are ignored.
void compositeHoloCraftComponent(uint16_t* dst, int x0, int y0, int width,
                                 int rows, int centerX, int centerY,
                                 uint16_t scaleQ8, uint32_t phase,
                                 HoloCraftComponent component);

// Project a world-space offset through a fixed pinhole camera (focal length
// 128 px, vanishing point 160x60). screenX/Y are center + offset*128/depth;
// scaleQ8 is round(32768/depth), clamped to 32..1024. Depth must be 32..4096;
// world offsets must be within +/-8192.
bool projectHoloCraftPoint(int worldX, int worldY, int depth,
                           int* screenX, int* screenY, uint16_t* scaleQ8);

size_t holoCraftStateBytes();

}  // namespace vl

#endif
