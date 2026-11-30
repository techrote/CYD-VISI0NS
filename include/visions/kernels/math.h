#pragma once
#include <cstddef>
#include <cstdint>

// Original portable mathematical operations: no SIMD, hidden allocation,
// mutable global cache or fast-math. Invalid dimensions are caller errors.
namespace visions::kernels {
constexpr double kTau = 6.283185307179586476925286766559;
constexpr size_t kSineSize = 1024;
extern const int16_t sineTable[kSineSize];
// Unsigned phase: 2^32 units per turn; unsigned overflow is intentional wrap.
inline int16_t sineNearest(uint32_t phase) { return sineTable[phase >> 22]; }
inline int16_t sineQ15(uint32_t phase) {
  const unsigned index = phase >> 22;
  const int32_t a = sineTable[index];
  const int32_t difference = int32_t(sineTable[(index + 1u) & 1023u]) - a;
  const int32_t product = difference * int32_t((phase >> 6) & 65535u);
  // Difference <= 202, so the product fits int32_t. Round symmetrically.
  const int32_t delta = product >= 0 ? (product + 32768) / 65536 : -((-product + 32768) / 65536);
  return static_cast<int16_t>(a + delta);
}
// Algebraically identical alternative: sign-derived bias avoids source-level
// control flow in the interpolation. Retained for matched target comparison.
inline int16_t sineQ15Branchless(uint32_t phase) {
  const unsigned index = phase >> 22;
  const int32_t a = sineTable[index];
  const int32_t difference = int32_t(sineTable[(index + 1u) & 1023u]) - a;
  const int32_t product = difference * int32_t((phase >> 6) & 65535u);
  const int32_t negative = static_cast<int32_t>(static_cast<uint32_t>(product) >> 31);
  return static_cast<int16_t>(a + (product + 32768 - negative * 65536) / 65536);
}
inline float sineFloat(uint32_t phase) { return float(sineQ15(phase)) / 32767.0f; }
uint32_t phaseFromTurns(double turns);
void sineLineReference(int16_t* destination, size_t count, uint32_t phase, uint32_t increment);
void sineLineLookup(int16_t* destination, size_t count, uint32_t phase, uint32_t increment);
void sineLineBranchless(int16_t* destination, size_t count, uint32_t phase, uint32_t increment);
void sineLineUnrolled(int16_t* destination, size_t count, uint32_t phase, uint32_t increment);
// Reset recursive rotation at row/block boundaries; qualified block <=320.
struct Rotation {
  float cosine, sine, cosine_step, sine_step;
  void reset(uint32_t phase, uint32_t increment);
  float next();
};
inline uint8_t saturate8(int value) {
  return static_cast<uint8_t>(value < 0 ? 0 : (value > 255 ? 255 : value));
}
inline uint16_t scale565(uint16_t pixel, unsigned gain) {
  // gain [0,256]. Exactly floor(channel*gain/256), no cross-channel carry.
  // Widen red to bit16 before multiplying: RGB565's six-bit gap is too narrow
  // for a Q8 gain and would leak red fractional bits into the blue channel.
  const uint32_t separated = ((uint32_t(pixel) & 0xf800u) << 5) | (pixel & 31u);
  const uint32_t rb = separated * gain >> 8;
  return static_cast<uint16_t>(((rb >> 5) & 0xf800u) | (rb & 31u) |
                               (((uint32_t(pixel) & 0x07e0u) * gain) >> 8 & 0x07e0u));
}
uint16_t scale565Reference(uint16_t pixel, unsigned gain);
uint16_t blend565(uint16_t a, uint16_t b, unsigned alpha);
// Exact alternative for alpha [0,255]: simultaneous red/blue lane products
// and bounded rounded division by 255, preserving the channel oracle.
uint16_t blend565Packed(uint16_t a, uint16_t b, unsigned alpha);
void decay565Reference(const uint16_t* input, uint16_t* output, size_t count, unsigned gain);
void decay565Packed(const uint16_t* input, uint16_t* output, size_t count, unsigned gain);
// Coordinates use Q8 pixels, clamped exterior; width and height > 0.
uint8_t bilinear8(const uint8_t* field, int width, int height, int x_q8, int y_q8);
uint8_t bilinear8Reference(const uint8_t* field, int width, int height, int x_q8, int y_q8);
// Exact row alternative: reuse vertically interpolated columns across enlarged
// pixels. Cache is span-local. Positive dimensions, products/Q8 extents fit int.
class Bilinear8Row {
 public:
  Bilinear8Row(const uint8_t* field, int width, int height, int y_q8)
      : width_(width), maximum_x_((width - 1) * 256) {
    const int maximum_y = (height - 1) * 256;
    const int clamped = y_q8 < 0 ? 0 : (y_q8 > maximum_y ? maximum_y : y_q8);
    const int row = clamped / 256;
    const int next = row + 1 < height ? row + 1 : row;
    top_ = field + row * width; bottom_ = field + next * width;
    fraction_y_ = static_cast<unsigned>(clamped & 255);
  }
  uint8_t sample(int x_q8) {
    const int clamped = x_q8 < 0 ? 0 : (x_q8 > maximum_x_ ? maximum_x_ : x_q8);
    const int column = clamped / 256;
    if (column != cached_column_) {
      left_ = column == cached_column_ + 1 ? right_ : vertical(column);
      right_ = vertical(column + 1 < width_ ? column + 1 : column);
      cached_column_ = column;
    }
    const unsigned fraction_x = static_cast<unsigned>(clamped & 255);
    return static_cast<uint8_t>((left_ * (256u - fraction_x) + right_ * fraction_x + 32768u) >> 16);
  }
 private:
  unsigned vertical(int column) const { return top_[column] * (256u - fraction_y_) + bottom_[column] * fraction_y_; }
  const uint8_t* top_;
  const uint8_t* bottom_;
  int width_, maximum_x_, cached_column_ = -2;
  unsigned fraction_y_, left_ = 0, right_ = 0;
};
void paletteExpand(const uint8_t* indices, uint16_t* output, size_t count, const uint16_t* palette);
// Jacobi four-neighbour diffusion: (4*C+N+S+E+W)/8, zero exterior.
// Disjoint input/output. Supports 1xN and Nx1.
void diffuse8Reference(const uint8_t* input, uint8_t* output, int width, int height);
void diffuse8Rows(const uint8_t* input, uint8_t* output, int width, int height);
// Conway B3/S23, zero exterior; input bytes are 0 or 1.
void life8Reference(const uint8_t* input, uint8_t* output, int width, int height);
void life8Rows(const uint8_t* input, uint8_t* output, int width, int height);
// True bit-plane computation, 32 cells at once. Disjoint input/output.
// Rows contain exactly words_per_row*32 cells; no frame-wide unpack/repack.
void lifePacked32(const uint32_t* input, uint32_t* output, int words_per_row, int height);
void packLife32(const uint8_t* input, uint32_t* output, int width, int height);
void unpackLife32(const uint32_t* input, uint8_t* output, int width, int height);
struct Particle { float x, y, vx, vy; };
void advectAoS(Particle* particles, size_t count, float dt);
void advectSoA(float* x, float* y, const float* vx, const float* vy, size_t count, float dt);
} // namespace visions::kernels
