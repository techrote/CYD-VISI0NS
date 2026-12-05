#include "visions/presentation.h"

namespace visions {
PresentationDamage::List PresentationDamage::prepare(const App& app) {
  // An uncommitted attempt may have changed an arbitrary prefix of the panel.
  // Its intermediate bounds must not be forgotten if a later state is drawn.
  if(prepared_)valid_=false;
  pending_={};pending_.generation=app.generation();pending_.frame=app.frame();
  pending_.palette=app.paletteIndex();pending_.hud=app.hud();pending_.paused=app.paused();pending_.parameters=app.parameters();
  pending_.horizon_row=static_cast<int16_t>(app.horizonRow());
  ContentBounds bounds;
  if(app.scene()&&app.scene()->contentBounds(bounds)) {
    pending_.bounded=true;pending_.bounds=display::clipped({bounds.x,bounds.y,bounds.width,bounds.height});
  }
  prepared_=true;
  if(!valid_||pending_.generation!=previous_.generation||pending_.palette!=previous_.palette||pending_.hud!=previous_.hud||pending_.paused!=previous_.paused)
    return {}; // lifecycle, palette and overlay removal always get a full refresh.
  if(pending_.frame==previous_.frame&&pending_.parameters.x==previous_.parameters.x&&pending_.parameters.y==previous_.parameters.y&&pending_.horizon_row==previous_.horizon_row)
    return {rectangles_.data(),0};
  if(!pending_.bounded||!previous_.bounded)return {};
  tiles_.clear();tiles_.mark(previous_.bounds);tiles_.mark(pending_.bounds);
  size_t count=0;bool fallback=false;
  if(!tiles_.rectangles(rectangles_.data(),rectangles_.size(),count,fallback))return {};
  return {rectangles_.data(),count};
}
void PresentationDamage::commit() {
  if(prepared_){previous_=pending_;valid_=true;prepared_=false;}
}
} // namespace visions
