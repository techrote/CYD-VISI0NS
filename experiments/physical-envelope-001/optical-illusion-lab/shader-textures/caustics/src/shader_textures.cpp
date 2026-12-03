#include "shader_textures.h"

#include "shader_tables.h"

namespace shader_caustics {
namespace {

static inline int absInt(int value) {
  return value < 0 ? -value : value;
}

static inline uint8_t clamp8(int value) {
  if (value < 0) return 0;
  if (value > 255) return 255;
  return static_cast<uint8_t>(value);
}

static inline uint16_t paletteColor(Effect effect, uint8_t value,
                                    uint8_t hue) {
  const uint8_t index = static_cast<uint8_t>(value + hue);
  return effect == kPoolCaustics
      ? tables::kCausticPalette[index]
      : tables::kMarblePalette[index];
}

static inline uint8_t causticIndex(int x, int y, uint8_t phase) {
  const int warp_y = static_cast<int>(tables::kSine[
      static_cast<uint8_t>(y * 2 + phase * 2)]) - 128;
  const int warp_x = static_cast<int>(tables::kSine[
      static_cast<uint8_t>(x * 2 - phase * 3)]) - 128;
  const uint8_t pa = static_cast<uint8_t>(x * 3 + phase + warp_y / 8);
  const uint8_t pb = static_cast<uint8_t>(y * 3 - phase + warp_x / 8);
  const int a = tables::kSine[pa];
  const int b = tables::kSine[pb];
  const uint8_t pc = static_cast<uint8_t>(x * 2 + y * 2 + phase + (a - b) / 8);
  const int c = tables::kSine[pc];
  const int ua = a - 128;
  const int ub = b - 128;
  const int uc = c - 128;
  const int pair_focus = absInt(ua * ub) + absInt(ub * uc) + absInt(uc * ua);
  const int contour = absInt(a - b) + absInt(b - c) + absInt(c - a);
  return clamp8(16 + (a + b + c) / 48 + pair_focus / 256 + contour / 24);
}

static inline uint8_t marbleIndex(int x, int y, uint8_t phase) {
  const int warp_x = (static_cast<int>(tables::kSine[
      static_cast<uint8_t>(y * 2 + phase * 3)]) - 128) / 8;
  const int warp_y = (static_cast<int>(tables::kSine[
      static_cast<uint8_t>(x * 3 - phase * 2)]) - 128) / 8;
  const int warp_diagonal = (static_cast<int>(tables::kSine[
      static_cast<uint8_t>(x + y + phase * 2)]) - 128) / 16;
  const uint8_t fiber_phase = static_cast<uint8_t>(
      x * 2 + y * 3 + warp_x * 4 + warp_y * 3 + warp_diagonal * 6 + phase);
  const uint8_t grain_phase = static_cast<uint8_t>(
      x * 5 - y * 2 + warp_x * 2 - warp_y * 4 + phase * 2);
  const uint8_t cloud_phase = static_cast<uint8_t>(
      static_cast<int>(fiber_phase) * 3 + grain_phase + phase);
  const int ridge = 127 - absInt(static_cast<int>(tables::kSine[fiber_phase]) - 128);
  const int grain = static_cast<int>(tables::kSine[grain_phase]);
  const int cloud = absInt(static_cast<int>(tables::kSine[cloud_phase]) - 128);
  return clamp8(18 + ridge + grain / 3 + cloud / 2);
}

}  // namespace

void renderRect(Effect effect, const Controls& controls, uint32_t frame,
                int x0, int y0, int width, int height, uint16_t* dst) {
  if (!dst || width <= 0 || height <= 0 || x0 < 0 || y0 < 0 ||
      x0 >= kWidth || y0 >= kHeight || width > kWidth - x0 ||
      height > kHeight - y0 || effect > kTurbulentMarble) return;
  const uint8_t speed = controls.speed > 8 ? 8 : controls.speed;
  const uint8_t phase = static_cast<uint8_t>(controls.phase + frame * speed);
  int out = 0;
  for (int y = y0; y < y0 + height; ++y) {
    for (int x = x0; x < x0 + width; ++x) {
      const uint8_t source = effect == kPoolCaustics
          ? causticIndex(x, y, phase)
          : marbleIndex(x, y, phase);
      const uint8_t value = static_cast<uint8_t>(
          (static_cast<uint16_t>(source) * controls.strength + 127) / 255);
      dst[out++] = paletteColor(effect, value, controls.hue);
    }
  }
}

}  // namespace shader_caustics
