#include "visions/population/common.h"

namespace visions { namespace population {
namespace {
struct Segment { int16_t x0, y0, x1, y1; uint8_t hue, brightness; uint16_t reserved; };
class Kaleido final : public Scene {
  Segment* lines_ = nullptr;
  unsigned count_ = 0, preset_ = 0;
  uint32_t phase_ = 0;
  void build(float complexity) {
    count_ = 0;
    const int sides = preset_ == 0 ? 7 : preset_ == 1 ? 11 : 9;
    const int rings = 3 + int(complexity * 3.0f);
    int16_t previous_x[11] = {}, previous_y[11] = {};
    for (int ring = 0; ring < rings; ++ring) {
      int16_t xs[11], ys[11];
      const int radius = 25 + ring * 21 + sine(phase_ + uint32_t(ring * 7000)) / 6500;
      const uint32_t rotation = (ring & 1) ? 0u - phase_ * 2u : phase_;
      for (int p = 0; p < sides; ++p) {
        const uint32_t a = rotation + uint32_t(p * 65536 / sides + ring * 1300);
        int rx = sine(a + 16384u) * radius / 2048;
        int ry = sine(a) * radius / 2048;
        if (preset_ == 1) { rx = rx * (36 + sine(phase_ / 2u) / 1800) / 32; }
        if (preset_ == 2) { ry = ry * (30 + sine(phase_ + uint32_t(ring * 4500)) / 2500) / 32; }
        xs[p] = int16_t(160 * 16 + rx * 5 / 4);
        ys[p] = int16_t(120 * 16 + ry);
      }
      auto append = [&](int x0, int y0, int x1, int y1, int hue, int light) {
        if (count_ < 192) lines_[count_++] = {int16_t(x0), int16_t(y0), int16_t(x1), int16_t(y1), uint8_t(hue), uint8_t(light), 0};
      };
      const int skip = preset_ == 2 ? 4 : 2 + ring % 2;
      for (int p = 0; p < sides; ++p) {
        const int next = (p + skip) % sides;
        append(xs[p], ys[p], xs[next], ys[next], 105 + ring * 25, 255);
        if (preset_ != 0 || ring == rings - 1) {
          const int q = (p + 1) % sides;
          append(xs[p], ys[p], xs[q], ys[q], 145 + ring * 18, 210);
        }
        if (preset_ == 1 && ring > 0) append(xs[p], ys[p], previous_x[p], previous_y[p], 115 + ring * 21, 170);
        previous_x[p] = xs[p]; previous_y[p] = ys[p];
      }
    }
  }
 public:
  const SceneInfo& info() const override { return kInfo[KaleidoIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    lines_ = arena.array<Segment>(192);
    if (!lines_) return false;
    preset_ = preset % 3; phase_ = mix(seed) & 65535u; build(0.5f); return true;
  }
  void update(const FrameContext& frame) override {
    phase_ += uint32_t(18.0f + 130.0f * unit(frame.params.x)); build(unit(frame.params.y));
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    // A constant dark ground permits geometry-bounded presentation while the
    // luminous line weights carry the depth. It is independent of X/Y.
    std::fill(dst, dst + count, dim565(r.palette[18], 10u));
    const int row = y * 16;
    for (unsigned i = 0; i < count_; ++i) {
      const Segment& s = lines_[i];
      const int ymin = std::min(s.y0, s.y1), ymax = std::max(s.y0, s.y1);
      if (row + 18 < ymin || row - 18 > ymax) continue;
      int lo, hi;
      if (ymax - ymin < 8) { lo = std::min(s.x0, s.x1); hi = std::max(s.x0, s.x1); }
      else {
        const int ya = std::max(ymin, std::min(ymax, row - 8));
        const int yb = std::max(ymin, std::min(ymax, row + 8));
        const int a = s.x0 + (ya - s.y0) * (s.x1 - s.x0) / (s.y1 - s.y0);
        const int b = s.x0 + (yb - s.y0) * (s.x1 - s.x0) / (s.y1 - s.y0);
        lo = std::min(a, b); hi = std::max(a, b);
      }
      const int first = std::max(x, (lo - 22) / 16), last = std::min(x + count - 1, (hi + 22) / 16);
      const uint16_t ink = dim565(r.palette[s.hue], s.brightness);
      for (int px = first; px <= last; ++px) {
        const int qx = px * 16;
        const int distance = qx < lo ? lo - qx : qx > hi ? qx - hi : 0;
        const unsigned alpha = unsigned(std::max(0, 250 - distance * 10));
        dst[px - x] = mix565(dst[px - x], ink, alpha);
      }
    }
  }
  uint64_t stateHash() const override {
    return hashWord(hashBytes(lines_, count_ * sizeof(Segment)), phase_);
  }
  bool contentBounds(ContentBounds& out) const override {
    if (!count_) { out = {}; return true; }
    int min_x = 32767, min_y = 32767, max_x = -32768, max_y = -32768;
    for (unsigned i = 0; i < count_; ++i) {
      const Segment& s = lines_[i];
      min_x = std::min(min_x, int(std::min(s.x0, s.x1))); max_x = std::max(max_x, int(std::max(s.x0, s.x1)));
      min_y = std::min(min_y, int(std::min(s.y0, s.y1))); max_y = std::max(max_y, int(std::max(s.y0, s.y1)));
    }
    // Endpoints are Q4. Forty Q4 units conservatively include the renderer's
    // 22-unit horizontal footprint, 18-unit row selection and rounding.
    const int x0 = std::max(0, std::min(320, (min_x - 40) / 16));
    const int y0 = std::max(0, std::min(240, (min_y - 40) / 16));
    const int x1 = std::max(0, std::min(320, (max_x + 55) / 16));
    const int y1 = std::max(0, std::min(240, (max_y + 55) / 16));
    out = {x0, y0, std::max(0, x1 - x0), std::max(0, y1 - y0)};
    return true;
  }
};
}
Scene* makeKaleido() { return new(std::nothrow) Kaleido; }
}} // namespace visions::population
