#pragma once
#include "visions/app.h"
#include "visions/display/damage.h"
#include <array>

namespace visions {
// Optional presentation policy. A null rectangle list requests a full image;
// a non-null empty list means the committed image is still correct. This class
// never guesses sparsity from a scene name and never needs a pixel cache.
class PresentationDamage {
 public:
  struct List {const display::Rect* rectangles=nullptr;size_t count=0;};
  List prepare(const App& app);
  void commit();
  void invalidate(){valid_=false;prepared_=false;}
 private:
  struct Snapshot {
    uint32_t generation=0,frame=0;
    unsigned palette=0;
    bool hud=false,paused=false,bounded=false;
    Parameters parameters{};
    int16_t horizon_row=-1;
    display::Rect bounds{};
  } previous_,pending_;
  std::array<display::Rect,16> rectangles_{};
  display::TileDamage tiles_;
  bool valid_=false,prepared_=false;
};
} // namespace visions
