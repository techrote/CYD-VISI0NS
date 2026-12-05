#pragma once
#include "visions/scene.h"

namespace visions { namespace population { namespace lmn_detail {
// A/B siblings share the forwarding path and report the selected kernel ID.
class NamedScene final : public Scene {
 public:
  NamedScene(Scene* inner, const SceneInfo& info) : inner_(inner), info_(info) {}
  ~NamedScene() override { delete inner_; }
  const SceneInfo& info() const override { return info_; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override { return inner_->init(arena, seed, preset); }
  void update(const FrameContext& frame) override { inner_->update(frame); }
  void updateBatch(const FrameContext* frames,unsigned count) override { inner_->updateBatch(frames,count); }
  void setHorizonRow(int16_t row, const Parameters& p) override { inner_->setHorizonRow(row, p); }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& context) const override {
    inner_->renderSpan(x, y, count, dst, context);
  }
  uint64_t stateHash() const override { return inner_->stateHash(); }
  bool supportsParallelUpdate() const override { return inner_->supportsParallelUpdate(); }
 private:
  Scene* inner_;
  const SceneInfo& info_;
};
inline Scene* named(Scene* inner, const SceneInfo& info) {
  if (!inner) return nullptr;
  Scene* result = new (std::nothrow) NamedScene(inner, info);
  if (!result) delete inner;
  return result;
}
constexpr SceneInfo metadata(SceneInfo result, const char* id, const char* name) {
  result.id = id;
  result.name = name;
  return result;
}
}}}
