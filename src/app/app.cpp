#include "visions/app.h"
#include "visions/population/reaction_diffusion.h"
#include "visions/population/fluid.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace visions {
size_t sceneCount() {
  size_t a=0,b=0; kernelSceneInfo(a); populationSceneInfo(b); return a+b;
}
const SceneInfo& sceneInfo(size_t index) {
  size_t n=0; const auto* k=kernelSceneInfo(n);
  if(index<n) return k[index];
  index-=n; const auto* p=populationSceneInfo(n);
  return p[index<n ? index : 0];
}
Scene* createScene(size_t index) {
  size_t n=0; kernelSceneInfo(n);
  return index<n ? createKernelScene(index) : createPopulationScene(index-n);
}
int findScene(const char* id) {
  if(!id) return -1;
  for(size_t i=0;i<sceneCount();++i) if(std::strcmp(id,sceneInfo(i).id)==0) return static_cast<int>(i);
  return -1;
}
App::~App() { delete scene_; }
void App::release() { delete scene_; scene_=nullptr; arena_.reset(); cancelInput(); ++generation_; }
bool App::select(size_t index,unsigned preset,uint32_t seed,SceneModel model) {
  if(index>=sceneCount() || preset>=kPresetCount) { error_="Invalid scene or preset"; return false; }
  const auto& meta=sceneInfo(index);
  const bool allowed=model==SceneModel::Default||
    (model==SceneModel::Float&&std::strcmp(meta.id,"morphogen")==0)||
    (model==SceneModel::FirstOrder&&std::strcmp(meta.id,"fluid")==0);
  if(!allowed){error_="Numerical model unavailable for scene";return false;}
  if(meta.state_bytes>arena_.capacity()) { error_="Scene exceeds arena capacity"; return false; }
  Scene* next=model==SceneModel::Float?population::makeMorphogenFloat():
    model==SceneModel::FirstOrder?population::makeFluid(false):createScene(index);
  if(!next) { error_="Scene object allocation failed"; return false; }
  // Once admission succeeds the old arena contents can be released. On unexpected
  // init failure leave a coherent error state rather than a dangling old scene.
  delete scene_; scene_=nullptr; arena_.reset();
  const uint32_t chosen_seed=seed ? seed : meta.default_seed;
  if(!next->init(arena_,chosen_seed,preset) || arena_.failed() || arena_.used()>meta.state_bytes) {
    delete next; arena_.reset(); error_="Scene initialization failed"; return false;
  }
  scene_=next; index_=index; preset_=preset; seed_=chosen_seed; frame_=0;model_=model;
  ++generation_;
  params_={0.5f,0.5f}; cancelInput(); error_="";
  if(horizon_row_ >= 32) scene_->setHorizonRow(horizon_row_, params_);
  makePalette(palette_index_,palette_);
  return true;
}
const char* App::modelName() const {
  if(scene_&&std::strcmp(scene_->info().id,"morphogen")==0)return model_==SceneModel::Float?"float":"q15";
  if(scene_&&std::strcmp(scene_->info().id,"fluid")==0)return model_==SceneModel::FirstOrder?"first-order":"maccormack";
  return "default";
}
bool App::action(Action a) {
  switch(a) {
    case Action::Previous: return select((index_+sceneCount()-1)%sceneCount());
    case Action::Next: return select((index_+1)%sceneCount());
    case Action::Preset: return select(index_,(preset_+1)%kPresetCount,seed_,model_);
    case Action::Palette: setPalette(palette_index_+1); return true;
    case Action::Pause: paused_=!paused_; return true;
    case Action::Reset: return select(index_,preset_,seed_,model_);
    case Action::Hud: hud_=!hud_; return true;
    case Action::Model: {
      if(!scene_)return false;
      const bool chemistry=std::strcmp(scene_->info().id,"morphogen")==0;
      if(!chemistry&&std::strcmp(scene_->info().id,"fluid")!=0)return false;
      const auto alternative=chemistry?SceneModel::Float:SceneModel::FirstOrder;
      const auto parameters=params_;
      if(!select(index_,preset_,seed_,model_==alternative?SceneModel::Default:alternative))return false;
      params_=parameters;return true;
    }
  }
  return false;
}
void App::setPalette(unsigned index) { palette_index_=index%kPaletteCount; makePalette(palette_index_,palette_); }
unsigned App::stepBatch(unsigned count) {
  if(!scene_ || paused_ || !count || count>4u) return 0;
  FrameContext frames[4];
  for(unsigned i=0;i<count;++i) {
    const uint32_t step=frame_+i;
    frames[i].frame=step;
    frames[i].time_ms=static_cast<uint32_t>((static_cast<uint64_t>(step)*1000u)/60u);
    frames[i].dt=1.0f/60.0f;frames[i].params=params_;
    frames[i].horizon_row=horizon_row_;frames[i].compute=compute_;frames[i].steering=steering_;
  }
  if(count)scene_->updateBatch(frames,count);
  frame_+=count;
  return count;
}
void App::setParameters(float x,float y) {
  if(std::isfinite(x) && std::isfinite(y)) params_={std::clamp(x,0.0f,1.0f),std::clamp(y,0.0f,1.0f)};
}
bool App::setHorizonRow(int row) {
  if(row!=-1&&(row<32||row>144))return false;
  if(horizon_row_==row)return true;
  horizon_row_=static_cast<int16_t>(row);
  if(scene_)scene_->setHorizonRow(horizon_row_,params_);
  return true;
}
void App::step() {
  if(!scene_ || paused_) return;
  FrameContext f;
  f.frame=frame_; f.time_ms=static_cast<uint32_t>((static_cast<uint64_t>(frame_)*1000u)/60u);
  f.dt=1.0f/60.0f; f.params=params_; f.horizon_row=horizon_row_;
  f.compute=compute_; f.steering=steering_;
  scene_->update(f); ++frame_;
}
void App::input(const InputSample& s) {
  if(!s.valid) return; // Invalid acquisition is not a release.
  const int x=std::clamp(s.x,0,kWidth-1), y=std::clamp(s.y,0,kHeight-1);
  if(s.down) {
    if(!touch_down_) { touch_down_=true; touch_drag_=false; touch_start_x_=x; touch_start_y_=y; touch_start_ms_=s.time_ms; }
    // A small wobble on a button should not discard the tap. Anchor the
    // action to the first contact and cancel a swipe, even if it returns.
    const bool button = hud_ && inControls(touch_start_y_);
    const int dx=std::abs(x-touch_start_x_), dy=std::abs(y-touch_start_y_);
    // Give the bottom edge extra vertical slack without allowing wider swipes.
    const bool footer = button && touch_start_y_>=kHeight-kFooterHeight;
    const int tolerance = footer ? 20 : (button ? 14 : 8);
    if(dx+dy>tolerance || (footer && dx>14)) touch_drag_=true;
    // A drag starting on visible scenery still controls the scene.
    if(touch_drag_ && (!hud_ || !inHudBand(touch_start_y_))) {
      if(scene_ && std::strcmp(scene_->info().id,"stormglass-v2l")==0) {
        steering_=static_cast<int16_t>(x-touch_start_x_);
        if(dy>8) setParameters(params_.x,static_cast<float>(kHeight-1-y)/(kHeight-1));
        return;
      }
      setParameters(static_cast<float>(x)/(kWidth-1),static_cast<float>(kHeight-1-y)/(kHeight-1));
    }
    return;
  }
  if(!touch_down_) return;
  touch_down_=false;
  steering_=0;
  if(touch_drag_) return;
  if(s.time_ms-touch_start_ms_>=650) { action(Action::Pause); return; }
  if(!hud_) { hud_=true; return; }
  if(touch_start_y_<kHeaderHeight) {
    if(touch_start_x_<kArrowWidth) action(Action::Previous);
    else if(touch_start_x_>=kWidth-kArrowWidth) action(Action::Next);
    else action(Action::Preset);
  } else if(touch_start_y_>=kHeight-kFooterHeight) {
    const int button=touch_start_x_/kFooterWidth;
    action(button==0?Action::Palette:button==1?Action::Pause:button==2?Action::Reset:Action::Hud);
  } else hud_=false;
}
} // namespace visions
