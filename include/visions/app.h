#pragma once
#include "visions/scene.h"
#include <cstddef>
#include <cstdint>

namespace visions {
constexpr size_t kSceneArenaCapacity = 144u * 1024u;
constexpr unsigned kPaletteCount = 8;
const char* paletteName(unsigned index);
void makePalette(unsigned index, Palette& palette);
size_t sceneCount();
const SceneInfo& sceneInfo(size_t index);
Scene* createScene(size_t index);
int findScene(const char* id);

enum class SceneModel : uint8_t { Default, Float, FirstOrder };
enum class Action : uint8_t { Previous, Next, Preset, Palette, Pause, Reset, Hud, Model };
struct InputSample {
  bool valid = false;
  bool down = false;
  int x = 0;
  int y = 0;
  uint32_t time_ms = 0;
};

// App has one scene and one arena; all lifecycle calls require a drained pipeline.
class App {
 public:
  App(void* memory, size_t capacity) : arena_(memory, capacity) {}
  ~App();
  App(const App&) = delete;
  App& operator=(const App&) = delete;
  bool select(size_t index, unsigned preset = 0, uint32_t seed = 0, SceneModel model = SceneModel::Default);
  void release();
  bool action(Action action);
  void step();
  unsigned stepBatch(unsigned count); // 0..4 fixed steps; invalid counts do not advance.
  void input(const InputSample& sample);
  void cancelInput() { touch_down_=false; touch_drag_=false; steering_=0; }
  void setParameters(float x, float y);
  bool setHorizonRow(int row);
  void setPaused(bool paused) { paused_ = paused; }
  void setHud(bool visible) { hud_ = visible; }
  void setPalette(unsigned index);
  void setComputeExecutor(ComputeExecutor* executor){compute_=executor;}
  Scene* scene() { return scene_; }
  const Scene* scene() const { return scene_; }
  const Palette& palette() const { return palette_; }
  RenderContext renderContext() const { return {palette_, params_, horizon_row_}; }
  Parameters parameters() const { return params_; }
  int horizonRow() const { return horizon_row_; }
  size_t index() const { return index_; }
  unsigned preset() const { return preset_; }
  SceneModel model() const {return model_;}
  const char* modelName() const;
  unsigned paletteIndex() const { return palette_index_; }
  uint32_t seed() const { return seed_; }
  uint32_t frame() const { return frame_; }
  uint32_t generation() const { return generation_; }
  size_t arenaUsed() const { return arena_.used(); }
  bool paused() const { return paused_; }
  bool hud() const { return hud_; }
  bool healthy() const { return scene_ != nullptr && !arena_.failed(); }
  const char* error() const { return error_; }
  void overlaySpan(int x, int y, int count, uint16_t* pixels) const;
 private:
  // Only paint the text bands. Tap targets extend into the scene.
  static constexpr int kHudMargin = 3;
  static constexpr int kGlyphHeight = 7;
  static constexpr int kLineGap = 2;
  static constexpr int kHeaderInk = 2*kHudMargin + 2*kGlyphHeight + kLineGap;
  static constexpr int kFooterInk = 2*kHudMargin + kGlyphHeight;
  static constexpr bool inHudBand(int y) {
    return y < kHeaderInk || y >= kHeight - kFooterInk;
  }
  static constexpr int kHeaderHeight = 44;
  static constexpr int kFooterHeight = 60;
  static constexpr int kArrowWidth = 64;
  static constexpr int kFooterWidth = kWidth / 4;
  static constexpr bool inControls(int y) {
    return y < kHeaderHeight || y >= kHeight - kFooterHeight;
  }
  Scene* scene_ = nullptr;
  ComputeExecutor* compute_=nullptr; // nonowning; executor must outlive updates.
  Arena arena_;
  Palette palette_{};
  int16_t steering_=0;
  Parameters params_{};
  int16_t horizon_row_ = -1;
  size_t index_ = 0;
  unsigned preset_ = 0;
  SceneModel model_=SceneModel::Default;
  unsigned palette_index_ = 0;
  uint32_t seed_ = 1;
  uint32_t frame_ = 0;
  uint32_t generation_ = 0;
  bool paused_ = false;
  bool hud_ = false;
  bool touch_down_ = false;
  bool touch_drag_ = false;
  int touch_start_x_ = 0;
  int touch_start_y_ = 0;
  uint32_t touch_start_ms_ = 0;
  const char* error_ = "";
};
} // namespace visions
