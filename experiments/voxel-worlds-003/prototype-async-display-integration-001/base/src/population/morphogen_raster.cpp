#include "visions/population/morphogen_raster.h"
#include "visions/population/common.h"

namespace visions { namespace population {
namespace {
constexpr int Width = 112, Height = 84;
unsigned referenceSample(const uint8_t* field, int x, int y) {
  const int qx = x * 7, qy = y * 7;
  const int sx = qx / 20, sy = qy / 20, fx = qx % 20, fy = qy % 20;
  const int nx = std::min(Width - 1, sx + 1), ny = std::min(Height - 1, sy + 1);
  const int top = field[sy * Width + sx] * (20 - fx) + field[sy * Width + nx] * fx;
  const int bottom = field[ny * Width + sx] * (20 - fx) + field[ny * Width + nx] * fx;
  return unsigned((top * (20 - fy) + bottom * fy + 200) / 400);
}
uint16_t appearance(unsigned concentration, int gradient, const Palette& palette) {
  const unsigned light = unsigned(std::max(55, std::min(255, 180 + gradient * 3)));
  return dim565(palette[12u + concentration * 242u / 255u], light);
}
// The vertical terms change only when crossing a source column. Factoring
// the exact bilinear numerator leaves one multiply per output sample, without
// rounding the vertical terms or changing the final +200 /400 rounding rule.
class RowCursor {
  const uint8_t *top_, *bottom_;
  int fy_, column_, phase_, pixel_, base_, slope_, right_;
  int vertical(int column) const { return top_[column] * (20 - fy_) + bottom_[column] * fy_; }
 public:
  RowCursor(const uint8_t* field, int x, int y) {
    const int qy = y * 7, row = qy / 20;
    fy_ = qy % 20;
    top_ = field + row * Width;
    bottom_ = field + std::min(Height - 1, row + 1) * Width;
    column_ = x * 7 / 20; phase_ = x * 7 % 20; pixel_ = x;
    const int left = vertical(column_);
    right_ = vertical(std::min(Width - 1, column_ + 1));
    base_ = left * 20; slope_ = right_ - left;
  }
  unsigned next() {
    const unsigned result = unsigned((base_ + slope_ * phase_ + 200) / 400);
    // Look-ahead samples at the final two pixels clamp to x=319 exactly.
    if (pixel_ < 319) {
      ++pixel_; phase_ += 7;
      if (phase_ >= 20) {
        phase_ -= 20; ++column_;
        const int left = right_;
        right_ = vertical(std::min(Width - 1, column_ + 1));
        base_ = left * 20; slope_ = right_ - left;
      }
    }
    return result;
  }
};
} // namespace
void morphogenRasterReference(const uint8_t* field, const Palette& palette,
                             int x, int y, int count, uint16_t* output) {
  for (int k = 0; k < count; ++k) {
    const int px = x + k;
    const unsigned concentration = referenceSample(field, px, y);
    const int gradient = int(referenceSample(field, std::min(319, px + 2), y))
                       - int(referenceSample(field, px, std::min(239, y + 2)));
    output[k] = appearance(concentration, gradient, palette);
  }
}
void morphogenRasterRolling(const uint8_t* field, const Palette& palette,
                           int x, int y, int count, uint16_t* output) {
  if (count == 0) return;
  RowCursor current(field, x, y), below(field, x, std::min(239, y + 2));
  unsigned first = current.next(), second = current.next();
  for (int k = 0; k < count; ++k) {
    const unsigned ahead = current.next();
    const int gradient = int(ahead) - int(below.next());
    output[k] = appearance(first, gradient, palette);
    first = second; second = ahead;
  }
}
}} // namespace visions::population
