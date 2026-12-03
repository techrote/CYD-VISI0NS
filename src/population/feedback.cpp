#include "visions/population/common.h"

namespace visions { namespace population {
namespace {
uint16_t bilinear565(const uint16_t* image, int qx, int qy) {
  const int x = qx >> 8, y = qy >> 8;
  if (unsigned(x) >= 159u || unsigned(y) >= 119u) return 0;
  const unsigned fx = unsigned(qx) & 255u, fy = unsigned(qy) & 255u;
  const uint16_t a = mix565(image[y * 160 + x], image[y * 160 + x + 1], fx);
  const uint16_t b = mix565(image[(y + 1) * 160 + x], image[(y + 1) * 160 + x + 1], fx);
  return mix565(a, b, fy);
}
class Feedback final : public Scene {
  uint16_t *image_ = nullptr, *next_ = nullptr;
  uint32_t phase_ = 0, frame_ = 0;
  unsigned preset_ = 0;
  static uint16_t add565(uint16_t a, uint16_t b) {
    const unsigned red = std::min(31u, unsigned(a >> 11) + (b >> 11));
    const unsigned green = std::min(63u, unsigned((a >> 5) & 63u) + ((b >> 5) & 63u));
    const unsigned blue = std::min(31u, unsigned(a & 31u) + (b & 31u));
    return uint16_t((red << 11) | (green << 5) | blue);
  }
  void stamp(int x, int y, uint16_t ink) {
    if (x < 1 || x > 158 || y < 1 || y > 118) return;
    if (preset_ == 2) {
      // Nearest-neighbour recursion has no interpolation loss. Use bounded
      // emissive replacement here so repeated passes do not bleach the
      // whole turbine to saturated white.
      next_[y * 160 + x] = mix565(next_[y * 160 + x], ink, 220);
      next_[y * 160 + x - 1] = mix565(next_[y * 160 + x - 1], ink, 45);
      next_[y * 160 + x + 1] = mix565(next_[y * 160 + x + 1], ink, 45);
      return;
    }
    next_[y * 160 + x] = add565(next_[y * 160 + x], ink);
    const uint16_t glow = dim565(ink, 75);
    next_[y * 160 + x - 1] = add565(next_[y * 160 + x - 1], glow);
    next_[y * 160 + x + 1] = add565(next_[y * 160 + x + 1], glow);
    next_[(y - 1) * 160 + x] = add565(next_[(y - 1) * 160 + x], glow);
    next_[(y + 1) * 160 + x] = add565(next_[(y + 1) * 160 + x], glow);
  }
  void emit() {
    for (int arm = 0; arm < 3; ++arm) {
      const uint32_t offset = uint32_t(arm * 21845);
      const uint16_t ink = arm == 0 ? rgb565(40, 125, 190) : arm == 1 ? rgb565(180, 35, 105) : rgb565(195, 115, 20);
      const int points = preset_ == 1 ? 80 : 48;
      for (int i = 0; i < points; ++i) {
        const uint32_t a = phase_ + offset + uint32_t(i * (preset_ == 1 ? 110 : 420));
        int x, y;
        if (preset_ == 0) {
          x = 80 + sine(a * 2u) / 1500 + sine(a * 3u + phase_) / 4500;
          y = 60 + sine(a * 3u + 16384u) / 1600;
        } else if (preset_ == 1) {
          x = 80 + sine(a + 16384u) / 950;
          y = 60 + sine(a) / 1300 + sine(phase_ * 2u) / 5000;
        } else {
          x = 80 + sine(a * 2u) / 1200;
          y = 60 + sine(a * 3u) / 1200;
        }
        stamp(x, y, ink);
      }
    }
  }
 public:
  const SceneInfo& info() const override { return kInfo[FeedbackIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    image_ = arena.array<uint16_t>(19200); next_ = arena.array<uint16_t>(19200);
    if (!image_ || !next_) return false;
    preset_ = preset % 3; phase_ = mix(seed) & 65535u; frame_ = 0;
    FrameContext f;
    for (int i = 0; i < 42; ++i) update(f);
    return true;
  }
  void update(const FrameContext& f) override {
    const unsigned retention = 3u + unsigned(unit(f.params.x) * 13.0f);
    const int turn = int((unit(f.params.y) - 0.5f) * 1000.0f) + (preset_ == 1 ? -135 : 170);
    const int scale = preset_ == 2 ? 4000 : 4045;
    const int c = sine(uint32_t(turn) + 16384u) * scale / 32768;
    const int s = sine(uint32_t(turn)) * scale / 32768;
    const int tx = preset_ == 1 ? sine(phase_ / 2u) / 300 : 0;
    const int ty = preset_ == 1 ? sine(phase_ / 3u + 16384u) / 500 : 0;
    for (int y = 0; y < 120; ++y) {
      int qx = -80 * c - (y - 60) * s + 80 * 4096 + tx * 16;
      int qy = -80 * s + (y - 60) * c + 60 * 4096 + ty * 16;
      for (int x = 0; x < 160; ++x) {
        uint16_t value;
        if (preset_ == 2) {
          const int sx = qx >> 12, sy = qy >> 12;
          value = unsigned(sx) < 160u && unsigned(sy) < 120u ? image_[sy * 160 + sx] : 0;
        } else value = bilinear565(image_, qx / 16, qy / 16);
        if ((frame_ + unsigned(x + y * 3)) % retention == 0) {
          const unsigned red = value >> 11, green = (value >> 5) & 63u, blue = value & 31u;
          value = uint16_t(((red ? red - 1 : 0) << 11) | ((green > 1 ? green - 2 : 0) << 5) | (blue ? blue - 1 : 0));
        }
        next_[y * 160 + x] = value;
        qx += c; qy += s;
      }
    }
    emit(); std::swap(image_, next_); phase_ += 115u; ++frame_;
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext&) const override {
    const int sy = y >> 1, ny = std::min(119, sy + 1);
    for (int k = 0; k < count; ++k) {
      const int px = x + k, sx = px >> 1, nx = std::min(159, sx + 1);
      uint16_t a = image_[sy * 160 + sx], b = image_[ny * 160 + sx];
      if (px & 1) { a = mix565(a, image_[sy * 160 + nx], 128); b = mix565(b, image_[ny * 160 + nx], 128); }
      dst[k] = y & 1 ? mix565(a, b, 128) : a;
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = hashBytes(image_, 38400); h = hashWord(h, phase_); return hashWord(h, frame_);
  }
};
}
Scene* makeFeedback() { return new(std::nothrow) Feedback; }
}} // namespace visions::population
