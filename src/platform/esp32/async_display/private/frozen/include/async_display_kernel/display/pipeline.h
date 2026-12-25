#pragma once
#include "async_display_kernel/scene.h"
#include <cstddef>
#include <cstdint>

namespace async_display_kernel::display {

struct Rect { int x = 0; int y = 0; int width = 0; int height = 0; };
struct Clock {
  using Function = uint64_t (*)(void*);
  Function function = nullptr;
  void* context = nullptr;
  uint64_t now() const { return function ? function(context) : 0; }
};

// Exactly one submission may be outstanding. A successful submit borrows the
// pixels until wait() returns. It may convert byte order IN PLACE. A rejected
// submit borrows nothing. wait() releases all storage even when reporting an
// I/O failure. No display API may be called by a second task during a frame.
class Sink {
 public:
  virtual ~Sink() = default;
  virtual bool beginFrame() = 0;
  // Optional conversion of a free peer buffer before the preceding DMA drains.
  // Must not mutate any overlapping outstanding borrow or issue display work.
  // prepare() does not borrow the buffer; endFrame() discards prepared state.
  virtual bool prepare(Rect, uint16_t*) { return true; }
  virtual bool submit(Rect rect, uint16_t* pixels) = 0;
  virtual bool wait() = 0;
  virtual void endFrame() = 0;
};

struct RenderTimes {
  uint64_t main_us = 0;
  uint64_t worker_us = 0;
  uint64_t join_us = 0;
};

// A render call returns only after ALL writes are complete. No job survives
// the call. The scene and palette must stay immutable throughout the call.
class RowExecutor {
 public:
  virtual ~RowExecutor() = default;
  virtual RenderTimes render(const Scene& scene, const RenderContext& context,
                             Rect rect, uint16_t* pixels, Clock clock) = 0;
};

class SerialRows final : public RowExecutor {
 public:
  RenderTimes render(const Scene&, const RenderContext&, Rect, uint16_t*, Clock) override;
};

class SpanCompositor {
 public:
  virtual ~SpanCompositor() = default;
  virtual void compose(int x, int y, int count, uint16_t* pixels) const = 0;
};

struct ServiceHook {
  using Function = void (*)(void*);
  Function function = nullptr;
  void* context = nullptr;
  // May poll/enqueue input or yield. Must not change scene/palette, submit LCD
  // work, free buffers, reconfigure the pipeline, or enter another frame.
};

// Scanline is the blocking, single-buffer reference; all other modes overlap
// generation with transfer using two buffers.
enum class Mode : uint8_t { Scanline, Strips, Damage, DirtyTiles };
struct Config {
  Mode mode = Mode::Strips;
  unsigned strip_rows = 8;
  unsigned tile_width = 16;
  unsigned tile_height = 16;
#if defined(VISIONS_PREPARE_BEFORE_WAIT) && VISIONS_PREPARE_BEFORE_WAIT
  bool prepare_before_wait = true;
#else
  bool prepare_before_wait = false;
#endif
};

struct FrameStats {
  uint64_t raster_us = 0;      // wall time inside RowExecutor; includes join.
  uint64_t main_render_us = 0;
  uint64_t worker_render_us = 0; // overlaps main_render_us in parallel mode.
  uint64_t worker_join_us = 0;
  uint64_t compose_us = 0;
  uint64_t compare_us = 0;
  uint64_t prepare_us = 0;     // CPU conversion before prior DMA drain; may overlap it.
  uint64_t submit_us = 0;      // legacy conversion, or prepared DMA submission.
  uint64_t wait_us = 0;        // explicit wait call time, not whole DMA duration.
  uint64_t transfer_ownership_us = 0; // submit entry -> observed release; overlaps raster.
  uint64_t completion_observed_us = 0; // last wait return, relative to frame start.
  uint64_t present_us = 0;     // begin through final drain/end; not panel scanout.
  uint64_t service_us = 0;
  uint64_t max_service_gap_us = 0; // start-to-start; includes prior hook duration.
  uint32_t generated_pixels = 0;
  uint32_t transmitted_pixels = 0;
  uint32_t submissions = 0;
  uint32_t skipped_tiles = 0;
  bool timing_enabled = false;
  bool completed = false;
};

// Storage is supplied/admitted by the application. configure performs no
// allocation. Both buffers have capacity_pixels entries. They must be distinct,
// non-overlapping and remain alive until the Pipeline's frame has returned.
// capacity_pixels is even so short SPI writes may safely read a padded word.
// For blocking Scanline mode only, second may be null (640-byte minimum total).
// DirtyTiles additionally needs an exact 320*240 RGB565 cache; it is optional,
// and is never allocated implicitly. No hashes decide whether a tile changed.
class Pipeline {
 public:
  bool configure(Config, uint16_t* first, uint16_t* second, size_t capacity_pixels,
                 uint16_t* dirty_cache = nullptr, size_t cache_pixels = 0);
  void invalidate() { cache_valid_ = false; }
  const Config& config() const { return config_; }
  size_t scratchBytes() const { return capacity_pixels_ * (buffers_[1] ? 2 : 1) * sizeof(uint16_t); }
  size_t cacheBytes() const { return cache_ ? static_cast<size_t>(kWidth) * kHeight * sizeof(uint16_t) : 0; }
  // Damage mode: a null damage pointer means full refresh; a non-null pointer
  // with count=0 presents no pixels. Rectangles are clipped to the display.
  // A caller must include every changed pixel, including old/new overlay bounds.
  bool present(const Scene&, const RenderContext&, Sink&, RowExecutor&, FrameStats&,
               Clock = {}, const SpanCompositor* = nullptr, ServiceHook = {},
               const Rect* damage = nullptr, size_t damage_count = 0);
 private:
  Config config_;
  uint16_t* buffers_[2] = {nullptr, nullptr};
  size_t capacity_pixels_ = 0;
  uint16_t* cache_ = nullptr;
  bool configured_ = false;
  bool cache_valid_ = false;
  bool active_ = false;
};

const char* modeName(Mode);
// Safe clipping uses 64-bit endpoint arithmetic for arbitrary signed inputs.
Rect clipped(Rect);
} // namespace async_display_kernel::display
