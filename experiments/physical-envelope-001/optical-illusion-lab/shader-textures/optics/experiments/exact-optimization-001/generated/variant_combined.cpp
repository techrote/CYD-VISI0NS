#include "shader_textures.h"

namespace optics_combined {
using namespace shader_textures;
namespace {

// Full signed wave table removes quadrant reconstruction from each lookup.
static const int8_t kSinFull[256] = {
  0, 6, 13, 19, 25, 31, 37, 43, 49, 55, 61, 66, 72, 77, 82, 86,
  91, 95, 99, 103, 107, 110, 113, 116, 118, 120, 122, 124, 125, 126, 127, 127,
  127, 127, 126, 125, 124, 122, 120, 118, 116, 113, 110, 107, 103, 99, 95, 91,
  86, 82, 77, 72, 66, 61, 55, 49, 43, 37, 31, 25, 19, 13, 6, 0,
  0, 6, 13, 19, 25, 31, 37, 43, 49, 55, 61, 66, 72, 77, 82, 86,
  91, 95, 99, 103, 107, 110, 113, 116, 118, 120, 122, 124, 125, 126, 127, 127,
  127, 127, 126, 125, 124, 122, 120, 118, 116, 113, 110, 107, 103, 99, 95, 91,
  86, 82, 77, 72, 66, 61, 55, 49, 43, 37, 31, 25, 19, 13, 6, 0,
  0, -6, -13, -19, -25, -31, -37, -43, -49, -55, -61, -66, -72, -77, -82, -86,
  -91, -95, -99, -103, -107, -110, -113, -116, -118, -120, -122, -124, -125, -126, -127, -127,
  -127, -127, -126, -125, -124, -122, -120, -118, -116, -113, -110, -107, -103, -99, -95, -91,
  -86, -82, -77, -72, -66, -61, -55, -49, -43, -37, -31, -25, -19, -13, -6, 0,
  0, -6, -13, -19, -25, -31, -37, -43, -49, -55, -61, -66, -72, -77, -82, -86,
  -91, -95, -99, -103, -107, -110, -113, -116, -118, -120, -122, -124, -125, -126, -127, -127,
  -127, -127, -126, -125, -124, -122, -120, -118, -116, -113, -110, -107, -103, -99, -95, -91,
  -86, -82, -77, -72, -66, -61, -55, -49, -43, -37, -31, -25, -19, -13, -6, 0,
};

static inline int8_t sin8(uint8_t phase) {
  return kSinFull[phase];
}

static inline int absInt(int value) {
  return value < 0 ? -value : value;
}

static inline uint8_t clamp8(int value) {
  return value < 0 ? 0U : (value > 255 ? 255U : static_cast<uint8_t>(value));
}

static inline uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue) {
  return static_cast<uint16_t>(((red & 0xf8U) << 8) |
                               ((green & 0xfcU) << 3) |
                               (blue >> 3));
}

static inline uint8_t roundedDiv255(uint16_t numerator) {
  const uint32_t n = numerator;
  return static_cast<uint8_t>((n + 1U + (n >> 8)) >> 8);
}

static inline uint16_t hsv565(uint8_t hue, uint8_t value) {
  const uint16_t scaled_hue = static_cast<uint16_t>(hue) * 6U;
  const uint8_t sector = static_cast<uint8_t>(scaled_hue >> 8);
  const uint8_t fraction = static_cast<uint8_t>(scaled_hue);
  const uint8_t rising = roundedDiv255(static_cast<uint16_t>(
      static_cast<uint16_t>(value) * fraction + 127U));
  const uint8_t falling = roundedDiv255(static_cast<uint16_t>(
      static_cast<uint16_t>(value) * (255U - fraction) + 127U));
  switch (sector) {
    case 0: return rgb565(value, rising, 0);
    case 1: return rgb565(falling, value, 0);
    case 2: return rgb565(0, value, rising);
    case 3: return rgb565(0, falling, value);
    case 4: return rgb565(rising, 0, value);
    default: return rgb565(value, 0, falling);
  }
}

static inline uint8_t temporalPhase(uint32_t frame, uint8_t speed) {
  const uint8_t bounded_speed = speed > 8U ? 8U : speed;
  return static_cast<uint8_t>(
      (static_cast<uint64_t>(frame) * bounded_speed) >> 2);
}

static inline uint16_t liquidCrystal(int x, int y, uint8_t phase,
                                    const Controls& controls) {
  const int8_t a = sin8(static_cast<uint8_t>(x * 3 + y * 2 + phase));
  const int8_t b = sin8(static_cast<uint8_t>(x * 2 - y * 3 + phase * 2));
  const int8_t warp = sin8(static_cast<uint8_t>(
      x + y * 2 + phase * 3 + static_cast<int>(a) / 2 - static_cast<int>(b) / 2));
  const int8_t macro = sin8(static_cast<uint8_t>(x + y + phase));
  const int interference = static_cast<int>(a) + static_cast<int>(b) +
                           static_cast<int>(warp) / 2;
  const int energy = (absInt(interference) * 3 + absInt(warp)) / 4;
  const uint8_t value = clamp8(36 + (energy * controls.amount + 127) / 255 +
                               (static_cast<int>(macro) * controls.amount) / 512);
  const uint8_t hue = static_cast<uint8_t>(
      controls.hue + phase * 2 + (static_cast<int>(a) + static_cast<int>(b)) / 2 +
      static_cast<int>(warp) / 2 + static_cast<int>(macro) / 2);
  return hsv565(hue, value);
}

static inline uint16_t thinFilmMoire(int x, int y, uint8_t phase,
                                     const Controls& controls) {
  const int8_t bend = sin8(static_cast<uint8_t>(x + y * 2 + phase * 3));
  const uint8_t carrier_a = static_cast<uint8_t>(
      x * 4 + y * 5 + phase + static_cast<int>(bend) / 2);
  const int8_t turbulence = sin8(static_cast<uint8_t>(y * 2 - x + phase * 2));
  const uint8_t carrier_b = static_cast<uint8_t>(
      x * 4 + y * 5 + (x + 2 * y) / 10 +
      static_cast<int>(turbulence) / 3 + phase * 2);
  const int8_t a = sin8(carrier_a);
  const int8_t b = sin8(carrier_b);
  const int8_t beat = sin8(static_cast<uint8_t>(
      static_cast<int>(carrier_a) - static_cast<int>(carrier_b) + 32 +
      static_cast<int>(a) / 2));
  const int8_t ripple = sin8(static_cast<uint8_t>(
      x * 2 + y + phase + static_cast<int>(b) / 3));
  const int8_t macro = sin8(static_cast<uint8_t>(x + y * 3 + phase));
  const int film = static_cast<int>(a) + static_cast<int>(b) +
                   static_cast<int>(beat) / 2 + static_cast<int>(ripple) / 3 +
                   static_cast<int>(macro) / 2;
  const int energy = (absInt(static_cast<int>(a) + static_cast<int>(b)) * 2 +
                      absInt(beat) + absInt(ripple) + absInt(macro) / 2) / 4;
  const uint8_t value = clamp8(28 + (energy * controls.amount + 127) / 255 +
                               (static_cast<int>(macro) * controls.amount) / 768);
  const uint8_t hue = static_cast<uint8_t>(
      controls.hue + phase + film / 2 + static_cast<int>(beat) / 3 +
      (static_cast<int>(carrier_a) - static_cast<int>(carrier_b)) / 3 +
      static_cast<int>(macro) / 3);
  return hsv565(hue, value);
}

static inline uint16_t pixel(Effect effect, int x, int y, uint8_t phase,
                             const Controls& controls) {
  if (effect == Effect::LiquidCrystal) return liquidCrystal(x, y, phase, controls);
  return thinFilmMoire(x, y, phase, controls);
}

}  // namespace

void renderRows(Effect effect, uint16_t* destination, int first_row,
                int row_count, const Controls& controls, uint32_t frame) {
  if (!destination || row_count <= 0 || first_row < 0 ||
      first_row >= kHeight || row_count > kHeight - first_row) return;
  const uint8_t phase = temporalPhase(frame, controls.speed);
  int out = 0;
  for (int y = first_row; y < first_row + row_count; ++y) {
    for (int x = 0; x < kWidth; ++x) {
      destination[out++] = pixel(effect, x, y, phase, controls);
    }
  }
}

uint16_t renderPixel(Effect effect, int x, int y, const Controls& controls,
                     uint32_t frame) {
  if (x < 0 || x >= kWidth || y < 0 || y >= kHeight) return 0;
  return pixel(effect, x, y, temporalPhase(frame, controls.speed), controls);
}

}  // namespace optics_combined
