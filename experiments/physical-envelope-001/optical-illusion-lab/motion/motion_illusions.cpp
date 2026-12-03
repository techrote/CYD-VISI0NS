#include "motion_illusions.h"

namespace cyd_motion {
namespace {

static const uint8_t kSine[256] = {
  128, 131, 134, 137, 140, 144, 147, 150, 153, 156, 159, 162, 165, 168, 171, 174,
  177, 179, 182, 185, 188, 191, 193, 196, 199, 201, 204, 206, 209, 211, 213, 216,
  218, 220, 222, 224, 226, 228, 230, 232, 234, 235, 237, 239, 240, 241, 243, 244,
  245, 246, 248, 249, 250, 250, 251, 252, 253, 253, 254, 254, 254, 255, 255, 255,
  255, 255, 255, 255, 254, 254, 254, 253, 253, 252, 251, 250, 250, 249, 248, 246,
  245, 244, 243, 241, 240, 239, 237, 235, 234, 232, 230, 228, 226, 224, 222, 220,
  218, 216, 213, 211, 209, 206, 204, 201, 199, 196, 193, 191, 188, 185, 182, 179,
  177, 174, 171, 168, 165, 162, 159, 156, 153, 150, 147, 144, 140, 137, 134, 131,
  128, 125, 122, 119, 116, 112, 109, 106, 103, 100, 97, 94, 91, 88, 85, 82,
  79, 77, 74, 71, 68, 65, 63, 60, 57, 55, 52, 50, 47, 45, 43, 40,
  38, 36, 34, 32, 30, 28, 26, 24, 22, 21, 19, 17, 16, 15, 13, 12,
  11, 10, 8, 7, 6, 6, 5, 4, 3, 3, 2, 2, 2, 1, 1, 1,
  1, 1, 1, 1, 2, 2, 2, 3, 3, 4, 5, 6, 6, 7, 8, 10,
  11, 12, 13, 15, 16, 17, 19, 21, 22, 24, 26, 28, 30, 32, 34, 36,
  38, 40, 43, 45, 47, 50, 52, 55, 57, 60, 63, 65, 68, 71, 74, 77,
  79, 82, 85, 88, 91, 94, 97, 100, 103, 106, 109, 112, 116, 119, 122, 125
};

// Rounded Q8 reciprocal of the largest centered coordinate (1..160). The
// correction below recovers the exact 0..32 slope bucket without a divide.
static const uint16_t kReciprocal32[161] = {
  0, 8192, 4096, 2731, 2048, 1638, 1365, 1170, 1024, 910, 819, 745,
  683, 630, 585, 546, 512, 482, 455, 431, 410, 390, 372, 356,
  341, 328, 315, 303, 293, 282, 273, 264, 256, 248, 241, 234,
  228, 221, 216, 210, 205, 200, 195, 191, 186, 182, 178, 174,
  171, 167, 164, 161, 158, 155, 152, 149, 146, 144, 141, 139,
  137, 134, 132, 130, 128, 126, 124, 122, 120, 119, 117, 115,
  114, 112, 111, 109, 108, 106, 105, 104, 102, 101, 100, 99,
  98, 96, 95, 94, 93, 92, 91, 90, 89, 88, 87, 86,
  85, 84, 84, 83, 82, 81, 80, 80, 79, 78, 77, 77,
  76, 75, 74, 74, 73, 72, 72, 71, 71, 70, 69, 69,
  68, 68, 67, 67, 66, 66, 65, 65, 64, 64, 63, 63,
  62, 62, 61, 61, 60, 60, 59, 59, 59, 58, 58, 57,
  57, 56, 56, 56, 55, 55, 55, 54, 54, 54, 53, 53,
  53, 52, 52, 52, 51
};

// atan(ratio), where ratio is quantized to 0..32. Result is one eighth-turn
// in the 0..64 angular coordinate system.
static const uint8_t kAtanOctant[33] = {
  0, 1, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18,
  19, 20, 21, 22, 23, 24, 25, 25, 26, 27, 28, 29, 29, 30, 31, 31,
  32
};

struct FrameState {
  uint8_t contrast;
  uint8_t active;
  uint32_t phase;
  uint16_t cafePhaseQ4;
};

static inline int scaleSigned(int value, uint8_t amount) {
  return (value * static_cast<int>(amount)) / 255;
}

static inline uint8_t clamp8(int value) {
  if (value < 0) return 0;
  if (value > 255) return 255;
  return static_cast<uint8_t>(value);
}

static inline uint16_t to565(uint8_t luma) {
  const uint16_t r = static_cast<uint16_t>(luma >> 3);
  const uint16_t g = static_cast<uint16_t>(luma >> 2);
  const uint16_t b = static_cast<uint16_t>(luma >> 3);
  return static_cast<uint16_t>((r << 11) | (g << 5) | b);
}

static inline uint8_t rampLuma(uint8_t band, uint8_t contrast) {
  static const uint8_t levels[4] = {24, 72, 232, 184};
  const int delta = static_cast<int>(levels[band & 3]) - 128;
  return clamp8(128 + scaleSigned(delta, contrast));
}

static inline uint16_t radialAngle(int dx, int dy) {
  const int ax = dx < 0 ? -dx : dx;
  const int ay = dy < 0 ? -dy : dy;
  const int hi = ax > ay ? ax : ay;
  const int lo = ax > ay ? ay : ax;
  int ratio = hi == 0
      ? 0
      : static_cast<int>((lo * kReciprocal32[hi]) >> 8);
  if (hi > 0) {
    const int exactNumerator = lo * 32;
    if (ratio * hi > exactNumerator) --ratio;
    else if ((ratio + 1) * hi <= exactNumerator) ++ratio;
  }
  const uint8_t octant = kAtanOctant[ratio];
  const uint8_t quadrant = static_cast<uint8_t>(
      ax >= ay ? octant : 64 - octant);
  uint16_t angle;
  if (dx >= 0 && dy >= 0) angle = quadrant;
  else if (dx < 0 && dy >= 0) angle = static_cast<uint16_t>(128 - quadrant);
  else if (dx < 0 && dy < 0) angle = static_cast<uint16_t>(128 + quadrant);
  else angle = static_cast<uint16_t>(256 - quadrant);
  return angle;
}

static inline uint8_t radialLuma(int x, int y, const FrameState& s) {
  const int dx = x - 160;
  const int dy = y - 120;
  const int ax = dx < 0 ? -dx : dx;
  const int ay = dy < 0 ? -dy : dy;
  const int hi = ax > ay ? ax : ay;
  const int lo = ax > ay ? ay : ax;
  const uint16_t angle = radialAngle(dx, dy);
  const uint8_t movingAngle = static_cast<uint8_t>(angle + s.phase);
  const int radius = hi + ((lo * 3) >> 3);
  const uint8_t ring = static_cast<uint8_t>(radius / 12);
  const uint8_t band = static_cast<uint8_t>(((movingAngle >> 2) + ring) & 3);
  return rampLuma(band, s.contrast);
}

static inline uint8_t moireLuma(int x, int y, const FrameState& s) {
  const uint8_t carrier = static_cast<uint8_t>(x * 24 + y * 16);
  const uint32_t beatBase = static_cast<uint32_t>(x + (y >> 1));
  const uint8_t beat = static_cast<uint8_t>((beatBase * s.active) >> 8);
  const uint8_t p1 = static_cast<uint8_t>(carrier + beat + s.phase);
  const uint8_t p2 = static_cast<uint8_t>(carrier - beat - s.phase);
  const int a = static_cast<int>(kSine[p1]) - 128;
  const int b = static_cast<int>(kSine[p2]) - 128;
  const int delta = ((a + b) * static_cast<int>(s.contrast)) / 254;
  return clamp8(128 + delta);
}

static inline uint8_t cafeAt(int x, int row, bool mortar,
                             const FrameState& s) {
  const int tileX = x + ((row & 1) ? 10 : 0);
  if (mortar) {
    return clamp8(128 + scaleSigned(38, s.contrast));
  }
  const int tileColumn = tileX / 20;
  const int sign = ((tileColumn + row) & 1) ? 1 : -1;
  return clamp8(128 + scaleSigned(sign * 96, s.contrast));
}

static inline uint8_t cafeLuma(int x, int row, bool mortar,
                               const FrameState& s) {
  const int shift = static_cast<int>(s.cafePhaseQ4 >> 4);
  const uint8_t fraction = static_cast<uint8_t>(s.cafePhaseQ4 & 15);
  const int a = cafeAt(x + shift, row, mortar, s);
  const int b = cafeAt(x + shift + 1, row, mortar, s);
  return static_cast<uint8_t>((a * (16 - fraction) + b * fraction + 8) >> 4);
}

static FrameState makeState(const Controls& controls, uint32_t frame) {
  const uint8_t speed = controls.speed > 8 ? 8 : controls.speed;
  const uint8_t active = static_cast<uint8_t>(255 - controls.cancel);
  const uint8_t contrast = static_cast<uint8_t>(
      (static_cast<uint16_t>(controls.strength) * active + 127) / 255);
  const uint32_t phase = static_cast<uint32_t>(
      (static_cast<uint64_t>(frame) * speed * active) >> 8);
  FrameState result = {contrast, active, phase,
                       static_cast<uint16_t>(phase % (40u * 16u))};
  return result;
}

}  // namespace

uint16_t renderPixel(Effect effect, const Controls& controls, uint32_t frame,
                     int x, int y) {
  if (x < 0 || x >= kWidth || y < 0 || y >= kHeight) return to565(128);
  const FrameState s = makeState(controls, frame);
  uint8_t luma = 128;
  switch (effect) {
    case kLuminanceDrift: {
      const int rowCurve = y * 5 + ((y * (y >> 4)) >> 3);
      const uint8_t phase = static_cast<uint8_t>(x * 10 + rowCurve + s.phase);
      luma = rampLuma(static_cast<uint8_t>(phase >> 6), s.contrast);
      break;
    }
    case kRadialSequence:
      luma = radialLuma(x, y, s);
      break;
    case kCounterphaseMoire:
      luma = moireLuma(x, y, s);
      break;
    case kCafeWall:
      luma = cafeLuma(x, y / 20, (y % 20) < 2, s);
      break;
    default:
      break;
  }
  return to565(luma);
}

void renderFrame(Effect effect, const Controls& controls, uint32_t frame,
                 uint16_t* dst) {
  renderRect(effect, controls, frame, 0, 0, kWidth, kHeight, dst);
}

void renderRect(Effect effect, const Controls& controls, uint32_t frame,
                int x0, int y0, int width, int height, uint16_t* dst) {
  if (dst == 0 || width <= 0 || height <= 0 || x0 < 0 || y0 < 0 ||
      x0 >= kWidth || y0 >= kHeight || width > kWidth - x0 ||
      height > kHeight - y0) return;
  const FrameState s = makeState(controls, frame);
  int index = 0;
  switch (effect) {
    case kLuminanceDrift:
      for (int y = y0; y < y0 + height; ++y) {
        const int rowCurve = y * 5 + ((y * (y >> 4)) >> 3);
        for (int x = x0; x < x0 + width; ++x) {
          const uint8_t phase = static_cast<uint8_t>(x * 10 + rowCurve + s.phase);
          dst[index++] = to565(rampLuma(static_cast<uint8_t>(phase >> 6), s.contrast));
        }
      }
      break;
    case kRadialSequence:
      for (int y = y0; y < y0 + height; ++y) {
        for (int x = x0; x < x0 + width; ++x) {
          dst[index++] = to565(radialLuma(x, y, s));
        }
      }
      break;
    case kCounterphaseMoire:
      for (int y = y0; y < y0 + height; ++y) {
        for (int x = x0; x < x0 + width; ++x) {
          dst[index++] = to565(moireLuma(x, y, s));
        }
      }
      break;
    case kCafeWall:
      for (int y = y0; y < y0 + height; ++y) {
        const int row = y / 20;
        const bool mortar = (y % 20) < 2;
        for (int x = x0; x < x0 + width; ++x) {
          dst[index++] = to565(cafeLuma(x, row, mortar, s));
        }
      }
      break;
    default:
      for (; index < width * height; ++index) dst[index] = to565(128);
      break;
  }
}

bool buildRadialPhaseMap(uint8_t* dst, size_t bytes) {
  if (!dst || bytes < kRadialPhaseMapBytes) return false;
  for (int y = 0; y < kHeight; ++y) {
    for (int x = 0; x < kWidth; ++x) {
      const int dx = x - 160;
      const int dy = y - 120;
      const int ax = dx < 0 ? -dx : dx;
      const int ay = dy < 0 ? -dy : dy;
      const int hi = ax > ay ? ax : ay;
      const int lo = ax > ay ? ay : ax;
      const uint16_t angle = radialAngle(dx, dy);
      const int radius = hi + ((lo * 3) >> 3);
      const uint8_t base_band = static_cast<uint8_t>(
          ((angle >> 2) + (radius / 12)) & 3);
      const uint8_t packed = static_cast<uint8_t>(base_band | ((angle & 3) << 2));
      const size_t pixel = static_cast<size_t>(y) * kWidth + x;
      const size_t byte_index = pixel >> 1;
      if (pixel & 1U) {
        dst[byte_index] = static_cast<uint8_t>((dst[byte_index] & 0x0f) | (packed << 4));
      } else {
        dst[byte_index] = packed;
      }
    }
  }
  return true;
}

void renderRadialMapRect(const Controls& controls, uint32_t frame,
                         int x0, int y0, int width, int height,
                         const uint8_t* phase_map, uint16_t* dst) {
  if (!phase_map || !dst || width <= 0 || height <= 0 || x0 < 0 || y0 < 0 ||
      x0 >= kWidth || y0 >= kHeight || width > kWidth - x0 ||
      height > kHeight - y0) return;
  const FrameState s = makeState(controls, frame);
  const uint8_t phase8 = static_cast<uint8_t>(s.phase);
  const uint8_t phase_hi = static_cast<uint8_t>(phase8 >> 2);
  const uint8_t phase_lo = static_cast<uint8_t>(phase8 & 3);
  int out = 0;
  for (int y = y0; y < y0 + height; ++y) {
    for (int x = x0; x < x0 + width; ++x) {
      const size_t pixel = static_cast<size_t>(y) * kWidth + x;
      const uint8_t packed_byte = phase_map[pixel >> 1];
      const uint8_t packed = (pixel & 1U)
          ? static_cast<uint8_t>(packed_byte >> 4)
          : static_cast<uint8_t>(packed_byte & 0x0f);
      const uint8_t angle_lo = static_cast<uint8_t>(packed >> 2);
      const uint8_t carry = static_cast<uint8_t>((angle_lo + phase_lo) >> 2);
      const uint8_t band = static_cast<uint8_t>(
          ((packed & 3) + phase_hi + carry) & 3);
      dst[out++] = to565(rampLuma(band, s.contrast));
    }
  }
}

}  // namespace cyd_motion
