#pragma once
#include "visions/build.h"
#include "visions/compute.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <type_traits>

namespace visions {
constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr unsigned kPresetCount = 3;

// One scene arena, reset only after render workers and display DMA have drained.
// Scene state is trivial storage; no allocations are permitted inside update/render.
class Arena {
 public:
  Arena(void* memory, size_t capacity) : memory_(static_cast<uint8_t*>(memory)), capacity_(capacity) {}
  void reset() { used_ = 0; failed_ = false; }
  void* allocate(size_t bytes, size_t alignment = alignof(std::max_align_t)) {
    if (!memory_ || alignment == 0 || (alignment & (alignment - 1))) { failed_ = true; return nullptr; }
    const uintptr_t current = reinterpret_cast<uintptr_t>(memory_) + used_;
    const size_t padding = (alignment - (current & (alignment - 1))) & (alignment - 1);
    if (padding > capacity_ - used_ || bytes > capacity_ - used_ - padding) { failed_ = true; return nullptr; }
    void* result = memory_ + used_ + padding;
    used_ += padding + bytes;
    std::memset(result, 0, bytes);
    return result;
  }
  template<class T> T* array(size_t count) {
    static_assert(std::is_trivial<T>::value, "Arena holds trivial state only");
    if (count > SIZE_MAX / sizeof(T)) { failed_ = true; return nullptr; }
    return static_cast<T*>(allocate(count * sizeof(T), alignof(T)));
  }
  size_t used() const { return used_; }
  size_t capacity() const { return capacity_; }
  bool failed() const { return failed_; }
 private:
  uint8_t* memory_;
  size_t capacity_;
  size_t used_ = 0;
  bool failed_ = false;
};

struct Palette { uint16_t colors[256]; uint16_t operator[](unsigned i) const { return colors[i & 255u]; } };
struct Parameters { float x = 0.5f; float y = 0.5f; };
struct FrameContext {
  uint32_t frame = 0;
  uint32_t time_ms = 0;
  float dt = 1.0f / 60.0f;
  Parameters params;
  int16_t horizon_row = -1; // -1 keeps this scene's default framing.
  ComputeExecutor* compute=nullptr; // optional; most engines use their serial model unchanged.
  int16_t steering = 0; // Signed horizontal drag in pixels, relative to contact.
};
struct RenderContext {
  const Palette& palette;
  Parameters params;
  int16_t horizon_row = -1; // Optional view override; scenes without horizons ignore it.
};
struct ContentBounds { int x=0; int y=0; int width=0; int height=0; };
struct SceneInfo {
  const char* id;
  const char* name;
  const char* family;
  const char* description;
  const char* param_x;
  const char* param_y;
  const char* presets[kPresetCount];
  size_t state_bytes; // arena upper bound, excluding sizeof(scene object).
  uint32_t default_seed;
};
class Scene {
 public:
  virtual ~Scene() = default;
  virtual const SceneInfo& info() const = 0;
  virtual bool init(Arena& arena, uint32_t seed, unsigned preset) = 0;
  virtual void update(const FrameContext& frame) = 0;
  // Synchronous fixed-step group: preserve every supplied simulation context.
  // Overrides may skip intermediate cache reprojection when simulation never
  // reads it. No render/state/input observation may occur inside the group.
  virtual void updateBatch(const FrameContext* frames,unsigned count) {
    for(unsigned i=0;i<count;++i) update(frames[i]);
  }
  // A view-only control change. Camera scenes may rebuild their cached
  // projection here without advancing simulation; other scenes ignore it.
  virtual void setHorizonRow(int16_t, const Parameters&) {}
  // x/count are bounded to [0,320], y to [0,240). Must be pure and thread-safe.
  // dst is host-endian RGB565. Output ownership belongs to the pipeline.
  virtual void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const = 0;
  virtual uint64_t stateHash() const = 0;
  // Optional geometry hook. True promises that every non-background pixel is
  // inside this conservative rectangle. Outside it the output is spatially and
  // temporally constant for a fixed palette/lifecycle. The presenter must union
  // previous/current bounds, and force a full refresh after palette/UI/lifecycle
  // changes. Most scenes intentionally retain the default full-frame path.
  virtual bool contentBounds(ContentBounds&) const { return false; }
  virtual bool supportsParallelUpdate() const { return false; }
};
inline uint32_t random32(uint32_t& state) {
  if (!state) state = 0x6d2b79f5u;
  state ^= state << 13; state ^= state >> 17; state ^= state << 5; return state;
}
inline uint64_t hashBytes(const void* data, size_t n, uint64_t hash = 14695981039346656037ull) {
  const auto* p = static_cast<const uint8_t*>(data);
  for (size_t i = 0; i < n; ++i) { hash ^= p[i]; hash *= 1099511628211ull; }
  return hash;
}
inline uint16_t rgb565(unsigned r, unsigned g, unsigned b) {
  return static_cast<uint16_t>(((r & 248u) << 8) | ((g & 252u) << 3) | (b >> 3));
}
// Each workstream exports a stable metadata array and a nothrow scene factory.
const SceneInfo* populationSceneInfo(size_t& count);
Scene* createPopulationScene(size_t index);
const SceneInfo* kernelSceneInfo(size_t& count);
Scene* createKernelScene(size_t index);
} // namespace visions
