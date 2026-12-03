#include "shader_flow_quality.h"

namespace cyd_shader_flow_quality {
namespace {

// Signed Q7 quarter-wave sine. Phase is one 8-bit turn. A quarter-wave LUT
// keeps the palette and phase machinery small while avoiding per-pixel FPU use.
static const int8_t kQuarterSine[65] = {
  0, 3, 6, 9, 12, 16, 19, 22, 25, 28, 31, 34, 37,
  40, 43, 46, 49, 51, 54, 57, 60, 63, 65, 68, 71, 73,
  76, 78, 81, 83, 85, 88, 90, 92, 94, 96, 98, 100, 102,
  104, 106, 107, 109, 111, 112, 113, 115, 116, 117, 118, 120, 121,
  122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127, 127
};

// Rainbow gradient arranged blue → cyan → green → amber → magenta → blue.
// A mild two-cycle brightness wave adds depth without a second palette lookup.
static const uint16_t kPalette[64] = {
  8856, 8795, 10749, 10590, 14686, 18781, 22843, 24856,
  24821, 24819, 24785, 24752, 28848, 32977, 39154, 43251,
  49428, 55604, 59731, 61777, 61775, 59724, 55593, 49414,
  43236, 39171, 35139, 33154, 33250, 35395, 39651, 43971,
  50340, 56772, 61093, 63365, 57221, 51013, 42692, 34340,
  28003, 21699, 15427, 13314, 11266, 9283, 7364, 7526,
  9768, 9931, 12111, 12177, 12180, 12117, 9942, 9782,
  7541, 7315, 7089, 4912, 4848, 6865, 6835, 6837
};

static inline int8_t sin8(uint8_t phase) {
  const uint8_t quadrant = phase >> 6;
  const uint8_t offset = phase & 63;
  if (quadrant == 0) return kQuarterSine[offset];
  if (quadrant == 1) return kQuarterSine[64 - offset];
  if (quadrant == 2) return static_cast<int8_t>(-kQuarterSine[offset]);
  return static_cast<int8_t>(-kQuarterSine[64 - offset]);
}

static inline uint16_t shade565(uint8_t palette_index, uint8_t gain) {
  const uint16_t color = kPalette[palette_index & 63];
  const uint16_t r = static_cast<uint16_t>((((color >> 11) & 31) * gain + 127) / 255);
  const uint16_t g = static_cast<uint16_t>((((color >> 5) & 63) * gain + 127) / 255);
  const uint16_t b = static_cast<uint16_t>(((color & 31) * gain + 127) / 255);
  return static_cast<uint16_t>((r << 11) | (g << 5) | b);
}

static inline uint8_t phaseFor(uint32_t frame, uint8_t speed) {
  return static_cast<uint8_t>(frame * static_cast<uint32_t>(speed));
}

static inline uint16_t silkWovenPixel(const Controls& controls, uint8_t t,
                                     int x, int y, int8_t bend_x,
                                     int8_t bend_y) {
  const uint8_t xx = static_cast<uint8_t>(x * 2);
  const uint8_t yy = static_cast<uint8_t>(y * 2);
  const int8_t fold_x = sin8(static_cast<uint8_t>(xx + yy * 2 + t * 2 + 41));
  const int8_t fold_y = sin8(static_cast<uint8_t>(yy - xx * 2 - t + 109));
  const uint8_t u = static_cast<uint8_t>(xx + (bend_x >> 3) + (fold_y >> 4));
  const uint8_t v = static_cast<uint8_t>(yy + (bend_y >> 3) + (fold_x >> 4));
  const int16_t a = sin8(static_cast<uint8_t>(u + v * 2 + t));
  const int16_t b = sin8(static_cast<uint8_t>(v * 3 - u + 71 + (t >> 1)));
  const int16_t field = (a * 2 + b) / 3;
  const uint8_t hue = static_cast<uint8_t>(
      ((field + 128) >> 2) + ((a + 128) >> 4) + ((b + 128) >> 5) + controls.hue);
  const uint8_t energy = static_cast<uint8_t>(92 + ((field + 127) * 150) / 254);
  const uint8_t gain = static_cast<uint8_t>(
      (static_cast<uint16_t>(energy) * controls.strength + 127) / 255);
  return shade565(hue, gain);
}

static inline uint16_t silkSoftPixel(const Controls& controls, uint8_t t, int x, int y,
                                    int8_t bend_x, int8_t bend_y) {
  const uint8_t xx = static_cast<uint8_t>(x * 2);
  const uint8_t yy = static_cast<uint8_t>(y * 2);
  const uint8_t u = static_cast<uint8_t>(xx + (bend_x >> 3));
  const uint8_t v = static_cast<uint8_t>(yy + (bend_y >> 3));
  const int16_t a = sin8(static_cast<uint8_t>(u + v * 2 + t));
  const int16_t b = sin8(static_cast<uint8_t>(v * 3 - u + 71 + (t >> 1)));
  const int16_t c = sin8(static_cast<uint8_t>(u * 2 + v * 3 - t * 2));
  const int16_t field = (a * 2 + b + c) / 4;
  const uint8_t hue = static_cast<uint8_t>(
      ((field + 128) >> 2) + ((c + 128) >> 4) + controls.hue);
  const uint8_t energy = static_cast<uint8_t>(92 + ((field + 127) * 150) / 254);
  const uint8_t gain = static_cast<uint8_t>((static_cast<uint16_t>(energy) * controls.strength + 127) / 255);
  return shade565(hue, gain);
}

static inline uint16_t silkFastPixel(const Controls& controls, uint8_t t, int x, int y,
                                    int8_t bend_x, int8_t bend_y) {
  const uint8_t xx = static_cast<uint8_t>(x * 2);
  const uint8_t yy = static_cast<uint8_t>(y * 2);
  const uint8_t u = static_cast<uint8_t>(xx + (bend_x >> 3));
  const uint8_t v = static_cast<uint8_t>(yy + (bend_y >> 3));
  const int16_t a = sin8(static_cast<uint8_t>(u + v * 2 + t));
  const int16_t b = sin8(static_cast<uint8_t>(v * 3 - u + 71 + (t >> 1)));
  const int16_t field = (a + b) / 2;
  const uint8_t hue = static_cast<uint8_t>(
      ((field + 128) >> 2) + ((a + 128) >> 4) + controls.hue);
  const uint8_t energy = static_cast<uint8_t>(92 + ((field + 127) * 150) / 254);
  const uint8_t gain = static_cast<uint8_t>(
      (static_cast<uint16_t>(energy) * controls.strength + 127) / 255);
  return shade565(hue, gain);
}

static inline uint16_t braidSoftPixel(const Controls& controls, uint8_t t,
                                      int x, int y, int8_t warp_a,
                                      int8_t warp_b) {
  const uint8_t xx = static_cast<uint8_t>(x * 2);
  const uint8_t yy = static_cast<uint8_t>(y * 2);
  const uint8_t pa = static_cast<uint8_t>(xx * 3 + yy * 2 + t + (warp_a >> 3));
  const uint8_t pb = static_cast<uint8_t>(xx * 2 - yy * 3 - (t >> 1) + (warp_b >> 3));
  const int16_t a = sin8(pa);
  const int16_t b = sin8(pb);
  const int16_t c = sin8(static_cast<uint8_t>(xx + yy + t * 2 + 83));
  const int16_t ab = a - b;
  const int16_t bc = b - c;
  const uint8_t crossing = static_cast<uint8_t>(255 - (ab < 0 ? -ab : ab));
  const uint8_t return_band = static_cast<uint8_t>(255 - (bc < 0 ? -bc : bc));
  const uint8_t energy = static_cast<uint8_t>((crossing * 2 + return_band) / 3);
  const uint8_t hue = static_cast<uint8_t>(
      ((a + 128) >> 2) + ((c + 128) >> 4) + controls.hue);
  const uint8_t gain = static_cast<uint8_t>(
      (static_cast<uint16_t>(54 + (energy * 194) / 255) *
       controls.strength + 127) / 255);
  return shade565(hue, gain);
}

static inline uint16_t braidFastPixel(const Controls& controls, uint8_t t,
                                      int x, int y, int8_t warp_a,
                                      int8_t warp_b) {
  const uint8_t xx = static_cast<uint8_t>(x * 2);
  const uint8_t yy = static_cast<uint8_t>(y * 2);
  const uint8_t pa = static_cast<uint8_t>(xx * 3 + yy * 2 + t + (warp_a >> 3));
  const uint8_t pb = static_cast<uint8_t>(xx * 2 - yy * 3 - (t >> 1) + (warp_b >> 3));
  const int16_t a = sin8(pa);
  const int16_t b = sin8(pb);
  const int16_t difference = a - b;
  const uint8_t crossing = static_cast<uint8_t>(
      255 - (difference < 0 ? -difference : difference));
  const uint8_t hue = static_cast<uint8_t>(
      ((a + 128) >> 2) + ((b + 128) >> 4) + controls.hue);
  const uint8_t gain = static_cast<uint8_t>(
      (static_cast<uint16_t>(54 + (crossing * 194) / 255) *
       controls.strength + 127) / 255);
  return shade565(hue, gain);
}

}  // namespace

void renderFrame(Effect effect, const Controls& controls, uint32_t frame,
                 uint16_t* dst) {
  renderRect(effect, controls, frame, 0, 0, kWidth, kHeight, dst);
}

void renderRect(Effect effect, const Controls& controls, uint32_t frame,
                int x0, int y0, int width, int height, uint16_t* dst) {
  if (!dst || width <= 0 || height <= 0 || x0 < 0 || y0 < 0 ||
      x0 >= kWidth || y0 >= kHeight || width > kWidth - x0 ||
      height > kHeight - y0) return;
  const uint8_t speed = controls.speed > 8 ? 8 : controls.speed;
  const uint8_t t = phaseFor(frame, speed);
  if (effect == kSilkWoven || effect == kSilkSoft || effect == kSilkFast) {
    static const int kAxisChunk = 64;
    int8_t x_axis[kAxisChunk];
    if (effect == kSilkWoven) {
      for (int block_x = x0; block_x < x0 + width; block_x += kAxisChunk) {
        const int block_width = (x0 + width - block_x < kAxisChunk)
            ? x0 + width - block_x : kAxisChunk;
        for (int i = 0; i < block_width; ++i) {
          const int x = block_x + i;
          const uint8_t xx = static_cast<uint8_t>(x * 2);
          x_axis[i] = sin8(static_cast<uint8_t>(xx * 3 - t * 2));
        }
        for (int y = y0; y < y0 + height; ++y) {
          const uint8_t yy = static_cast<uint8_t>(y * 2);
          const int8_t bend_x = sin8(static_cast<uint8_t>(yy * 3 + t));
          const int row_out = (y - y0) * width + (block_x - x0);
          for (int i = 0; i < block_width; ++i) {
            const int x = block_x + i;
            dst[row_out + i] = silkWovenPixel(controls, t, x, y, bend_x, x_axis[i]);
          }
        }
      }
    } else if (effect == kSilkSoft) {
      for (int block_x = x0; block_x < x0 + width; block_x += kAxisChunk) {
        const int block_width = (x0 + width - block_x < kAxisChunk)
            ? x0 + width - block_x : kAxisChunk;
        for (int i = 0; i < block_width; ++i) {
          const int x = block_x + i;
          const uint8_t xx = static_cast<uint8_t>(x * 2);
          x_axis[i] = sin8(static_cast<uint8_t>(xx * 3 - t * 2));
        }
        for (int y = y0; y < y0 + height; ++y) {
          const uint8_t yy = static_cast<uint8_t>(y * 2);
          const int8_t bend_x = sin8(static_cast<uint8_t>(yy * 3 + t));
          const int row_out = (y - y0) * width + (block_x - x0);
          for (int i = 0; i < block_width; ++i) {
            const int x = block_x + i;
            dst[row_out + i] = silkSoftPixel(controls, t, x, y, bend_x, x_axis[i]);
          }
        }
      }
    } else {
      for (int block_x = x0; block_x < x0 + width; block_x += kAxisChunk) {
        const int block_width = (x0 + width - block_x < kAxisChunk)
            ? x0 + width - block_x : kAxisChunk;
        for (int i = 0; i < block_width; ++i) {
          const int x = block_x + i;
          const uint8_t xx = static_cast<uint8_t>(x * 2);
          x_axis[i] = sin8(static_cast<uint8_t>(xx * 3 - t * 2));
        }
        for (int y = y0; y < y0 + height; ++y) {
          const uint8_t yy = static_cast<uint8_t>(y * 2);
          const int8_t bend_x = sin8(static_cast<uint8_t>(yy * 3 + t));
          const int row_out = (y - y0) * width + (block_x - x0);
          for (int i = 0; i < block_width; ++i) {
            const int x = block_x + i;
            dst[row_out + i] = silkFastPixel(controls, t, x, y, bend_x, x_axis[i]);
          }
        }
      }
    }
  } else if (effect == kBraidSoft || effect == kBraidFast) {
    static const int kAxisChunk = 64;
    int8_t x_axis[kAxisChunk];
    if (effect == kBraidSoft) {
      for (int block_x = x0; block_x < x0 + width; block_x += kAxisChunk) {
        const int block_width = (x0 + width - block_x < kAxisChunk)
            ? x0 + width - block_x : kAxisChunk;
        for (int i = 0; i < block_width; ++i) {
          const int x = block_x + i;
          const uint8_t xx = static_cast<uint8_t>(x * 2);
          x_axis[i] = sin8(static_cast<uint8_t>(xx * 3 + t * 2 + 37));
        }
        for (int y = y0; y < y0 + height; ++y) {
          const uint8_t yy = static_cast<uint8_t>(y * 2);
          const int8_t warp_a = sin8(static_cast<uint8_t>(yy * 3 - t));
          const int row_out = (y - y0) * width + (block_x - x0);
          for (int i = 0; i < block_width; ++i) {
            const int x = block_x + i;
            dst[row_out + i] = braidSoftPixel(controls, t, x, y, warp_a, x_axis[i]);
          }
        }
      }
    } else {
      for (int block_x = x0; block_x < x0 + width; block_x += kAxisChunk) {
        const int block_width = (x0 + width - block_x < kAxisChunk)
            ? x0 + width - block_x : kAxisChunk;
        for (int i = 0; i < block_width; ++i) {
          const int x = block_x + i;
          const uint8_t xx = static_cast<uint8_t>(x * 2);
          x_axis[i] = sin8(static_cast<uint8_t>(xx * 3 + t * 2 + 37));
        }
        for (int y = y0; y < y0 + height; ++y) {
          const uint8_t yy = static_cast<uint8_t>(y * 2);
          const int8_t warp_a = sin8(static_cast<uint8_t>(yy * 3 - t));
          const int row_out = (y - y0) * width + (block_x - x0);
          for (int i = 0; i < block_width; ++i) {
            const int x = block_x + i;
            dst[row_out + i] = braidFastPixel(controls, t, x, y, warp_a, x_axis[i]);
          }
        }
      }
    }
  } else {
    const int count = width * height;
    for (int i = 0; i < count; ++i) dst[i] = 0;
  }
}

}  // namespace cyd_shader_flow_quality

