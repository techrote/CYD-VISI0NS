#include "approx_candidates.h"

#include "../src/shader_tables.h"

namespace shader_caustics_approx {
namespace {
using shader_caustics::Controls;
using shader_caustics::Effect;
using shader_caustics::kHeight;
using shader_caustics::kPoolCaustics;
using shader_caustics::kTurbulentMarble;
using shader_caustics::kWidth;

static inline int absInt(int value) { return value < 0 ? -value : value; }

static inline uint8_t clamp8(int value) {
  if (value < 0) return 0;
  if (value > 255) return 255;
  return static_cast<uint8_t>(value);
}

static inline uint16_t colorize(Effect effect, const Controls& controls,
                                uint8_t source) {
  const uint8_t value = static_cast<uint8_t>(
      (static_cast<uint16_t>(source) * controls.strength + 127) / 255);
  const uint8_t index = static_cast<uint8_t>(value + controls.hue);
  return effect == kPoolCaustics
      ? shader_caustics::tables::kCausticPalette[index]
      : shader_caustics::tables::kMarblePalette[index];
}

static uint8_t phaseFor(const Controls& controls, uint32_t frame) {
  const uint8_t speed = controls.speed > 8 ? 8 : controls.speed;
  return static_cast<uint8_t>(controls.phase + frame * speed);
}

static void renderPoolTwoWave(const Controls& controls, uint8_t phase,
                              int x0, int y0, int width, int height,
                              uint16_t* dst) {
  int out = 0;
  for (int y = y0; y < y0 + height; ++y) {
    const int warp_y = static_cast<int>(shader_caustics::tables::kSine[
        static_cast<uint8_t>(y * 2 + phase * 2)]) - 128;
    uint8_t warp_x_index = static_cast<uint8_t>(x0 * 2 - phase * 3);
    uint8_t wave_a_index = static_cast<uint8_t>(x0 * 3 + phase + warp_y / 8);
    const int wave_b_base = y * 3 - phase;
    for (int i = 0; i < width; ++i) {
      const int warp_x = static_cast<int>(
          shader_caustics::tables::kSine[warp_x_index]) - 128;
      const uint8_t wave_b_index = static_cast<uint8_t>(wave_b_base + warp_x / 8);
      const int a = shader_caustics::tables::kSine[wave_a_index];
      const int b = shader_caustics::tables::kSine[wave_b_index];
      const int ua = a - 128;
      const int ub = b - 128;
      const int focus = absInt(ua * ub);
      const int crossing = absInt(a - b);
      // Two warped waves form broad convergence diamonds. Scaling retains a
      // useful blue-to-white palette range without a third sine fetch.
      const uint8_t source = clamp8(20 + (a + b) / 16 + focus / 96 + crossing / 6);
      dst[out++] = colorize(kPoolCaustics, controls, source);
      warp_x_index = static_cast<uint8_t>(warp_x_index + 2);
      wave_a_index = static_cast<uint8_t>(wave_a_index + 3);
    }
  }
}

static void renderMarbleNoCloud(const Controls& controls, uint8_t phase,
                                int x0, int y0, int width, int height,
                                uint16_t* dst) {
  int out = 0;
  for (int y = y0; y < y0 + height; ++y) {
    const int warp_x = (static_cast<int>(shader_caustics::tables::kSine[
        static_cast<uint8_t>(y * 2 + phase * 3)]) - 128) / 8;
    uint8_t warp_y_index = static_cast<uint8_t>(x0 * 3 - phase * 2);
    uint8_t diagonal_index = static_cast<uint8_t>(x0 + y + phase * 2);
    uint8_t fiber_base = static_cast<uint8_t>(
        x0 * 2 + y * 3 + warp_x * 4 + phase);
    uint8_t grain_base = static_cast<uint8_t>(
        x0 * 5 - y * 2 + warp_x * 2 + phase * 2);
    for (int i = 0; i < width; ++i) {
      const int warp_y = (static_cast<int>(shader_caustics::tables::kSine[
          warp_y_index]) - 128) / 8;
      const int warp_diagonal = (static_cast<int>(shader_caustics::tables::kSine[
          diagonal_index]) - 128) / 16;
      const uint8_t fiber_phase = static_cast<uint8_t>(
          fiber_base + warp_y * 3 + warp_diagonal * 6);
      const uint8_t grain_phase = static_cast<uint8_t>(grain_base - warp_y * 4);
      const int ridge = 127 - absInt(static_cast<int>(
          shader_caustics::tables::kSine[fiber_phase]) - 128);
      const int grain = shader_caustics::tables::kSine[grain_phase];
      // Keep the slow distorted ribbon and fine grain, omitting cloud feedback.
      const uint8_t source = clamp8(38 + ridge + grain / 3);
      dst[out++] = colorize(kTurbulentMarble, controls, source);
      warp_y_index = static_cast<uint8_t>(warp_y_index + 3);
      diagonal_index = static_cast<uint8_t>(diagonal_index + 1);
      fiber_base = static_cast<uint8_t>(fiber_base + 2);
      grain_base = static_cast<uint8_t>(grain_base + 5);
    }
  }
}

}  // namespace

void renderRect(Effect effect, const Controls& controls, uint32_t frame,
                int x, int y, int width, int height, uint16_t* dst) {
  if (!dst || width <= 0 || height <= 0 || x < 0 || y < 0 ||
      x >= kWidth || y >= kHeight || width > kWidth - x ||
      height > kHeight - y || effect > kTurbulentMarble) return;
  const uint8_t phase = phaseFor(controls, frame);
  if (effect == kPoolCaustics) {
    renderPoolTwoWave(controls, phase, x, y, width, height, dst);
  } else {
    renderMarbleNoCloud(controls, phase, x, y, width, height, dst);
  }
}

}  // namespace shader_caustics_approx
