#pragma once
#include "visions/display/pipeline.h"
#include <array>

namespace visions::display {
// Conservative source-owned damage, independent of pixel colour or a backing
// framebuffer. A scene/shell marks every changed old and new bound. At most 40
// bytes of persistent mask storage; no allocations. Useful for sparse geometry
// and paused UI, not an automatic detector for fully evolving fields.
class TileDamage {
 public:
  static constexpr int Tile=16, Columns=(kWidth+Tile-1)/Tile, Rows=(kHeight+Tile-1)/Tile;
  static constexpr size_t Words=(Columns*Rows+31)/32;
  void clear(){bits_.fill(0);}
  void markAll();
  void mark(Rect);
  bool empty()const;
  bool marked(unsigned column,unsigned row)const;
  // Horizontal runs merge vertically when their extents match. If output is
  // too small, one bounding rectangle conservatively covers all marked tiles.
  // Never clear the mask until the corresponding presentation succeeds.
  // An empty mask produces a valid zero-count list. A nonempty mask requires
  // at least one output slot; false means caller must request full refresh.
  bool rectangles(Rect* output,size_t capacity,size_t& count,bool& bounding_fallback)const;
 private:
  Rect bounds()const;
  std::array<uint32_t,Words> bits_{};
};
static_assert(sizeof(TileDamage)==40,"CYD tile mask budget changed");
} // namespace visions::display
