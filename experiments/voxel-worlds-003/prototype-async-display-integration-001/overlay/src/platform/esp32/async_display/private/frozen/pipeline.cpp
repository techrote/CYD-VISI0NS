#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT) || defined(VISIONS_ASYNC_DISPLAY_HOST_MODEL)
#include "async_display_kernel/display/pipeline.h"
#include <algorithm>
#include <cstring>
#include <limits>

namespace async_display_kernel::display {
namespace {
uint64_t elapsed(uint64_t start, Clock clock) { return clock.now() - start; }
bool overlaps(const void* a, size_t bytes_a, const void* b, size_t bytes_b) {
  const auto aa = reinterpret_cast<uintptr_t>(a);
  const auto bb = reinterpret_cast<uintptr_t>(b);
  return aa <= bb ? bb - aa < bytes_a : aa - bb < bytes_b;
}
bool empty(Rect r) { return r.width <= 0 || r.height <= 0; }
}

Rect clipped(Rect r) {
  if (empty(r)) return {};
  const int64_t left = std::max<int64_t>(0, r.x);
  const int64_t top = std::max<int64_t>(0, r.y);
  const int64_t right = std::min<int64_t>(kWidth, static_cast<int64_t>(r.x) + r.width);
  const int64_t bottom = std::min<int64_t>(kHeight, static_cast<int64_t>(r.y) + r.height);
  if (right <= left || bottom <= top) return {};
  return {static_cast<int>(left), static_cast<int>(top), static_cast<int>(right-left), static_cast<int>(bottom-top)};
}

const char* modeName(Mode mode) {
  switch (mode) {
    case Mode::Scanline: return "scanline";
    case Mode::Strips: return "strips";
    case Mode::Damage: return "damage";
    case Mode::DirtyTiles: return "dirty-tiles-exact";
  }
  return "invalid";
}

RenderTimes SerialRows::render(const Scene& scene, const RenderContext& context,
                              Rect rect, uint16_t* pixels, Clock clock) {
  const uint64_t start = clock.now();
  for (int row = 0; row < rect.height; ++row)
    scene.renderSpan(rect.x, rect.y + row, rect.width, pixels + row * rect.width, context);
  return {elapsed(start, clock), 0, 0};
}

bool Pipeline::configure(Config config, uint16_t* first, uint16_t* second,
                         size_t capacity_pixels, uint16_t* dirty_cache, size_t cache_pixels) {
  if (active_) return false;
  // A failed reconfiguration keeps the prior valid configuration intact.
  if (!first || (!second && config.mode != Mode::Scanline) || capacity_pixels == 0 || (capacity_pixels & 1u) ||
      capacity_pixels > std::numeric_limits<size_t>::max() / (2 * sizeof(uint16_t)) ||
      (reinterpret_cast<uintptr_t>(first) % alignof(uint16_t)) ||
      (reinterpret_cast<uintptr_t>(second) % alignof(uint16_t))) return false;
  const size_t bytes = capacity_pixels * sizeof(uint16_t);
  if (second && overlaps(first, bytes, second, bytes)) return false;
  size_t needed = 0;
  switch (config.mode) {
    case Mode::Scanline: needed = kWidth; break;
    case Mode::Strips:
    case Mode::Damage:
      if (!config.strip_rows || config.strip_rows > 32) return false;
      needed = static_cast<size_t>(kWidth) * config.strip_rows;
      break;
    case Mode::DirtyTiles:
      if (!config.tile_width || config.tile_width > 64 || !config.tile_height || config.tile_height > 32)
        return false;
      needed = static_cast<size_t>(config.tile_width) * config.tile_height;
      if (!dirty_cache || cache_pixels < static_cast<size_t>(kWidth) * kHeight ||
          reinterpret_cast<uintptr_t>(dirty_cache) % alignof(uint16_t)) return false;
      if (overlaps(first, bytes, dirty_cache, static_cast<size_t>(kWidth) * kHeight * sizeof(uint16_t)) ||
          overlaps(second, bytes, dirty_cache, static_cast<size_t>(kWidth) * kHeight * sizeof(uint16_t))) return false;
      break;
    default: return false;
  }
  if (needed > capacity_pixels) return false;
  config_ = config;
  buffers_[0] = first; buffers_[1] = second;
  capacity_pixels_ = capacity_pixels;
  cache_ = config.mode == Mode::DirtyTiles ? dirty_cache : nullptr;
  cache_valid_ = false;
  configured_ = true;
  return true;
}

bool Pipeline::present(const Scene& scene, const RenderContext& context, Sink& sink,
                      RowExecutor& rows, FrameStats& stats, Clock clock,
                      const SpanCompositor* compositor, ServiceHook service,
                      const Rect* damage, size_t damage_count) {
  stats = {};
  stats.timing_enabled = clock.function != nullptr;
  if (!configured_ || active_ || damage_count > 1024) return false;
  active_ = true;
  const uint64_t start = clock.now();
  uint64_t last_service = start;
  bool outstanding = false;
  uint64_t submission_started = 0;
  unsigned next_buffer = 0;
  bool ok = sink.beginFrame();
  if (!ok) { active_ = false; cache_valid_ = false; stats.present_us = elapsed(start, clock); return false; }

  auto serviceOnce = [&]() {
    if (!service.function) return;
    const uint64_t now = clock.now();
    stats.max_service_gap_us = std::max(stats.max_service_gap_us, now - last_service);
    service.function(service.context);
    stats.service_us += elapsed(now, clock);
    // Acquisition opportunities occur at callback entry. Including the prior
    // callback's own duration avoids hiding a slow input/telemetry service.
    last_service = now;
  };
  auto drain = [&]() {
    if (!outstanding) return true;
    const uint64_t t = clock.now();
    const bool drained = sink.wait();
    const uint64_t completed = clock.now();
    stats.wait_us += completed - t;
    stats.transfer_ownership_us += completed - submission_started;
    stats.completion_observed_us = completed - start;
    outstanding = false;
    return drained;
  };
  auto block = [&](Rect rect, bool compare) {
    uint16_t* pixels = buffers_[next_buffer];
    const uint64_t t = clock.now();
    const RenderTimes rt = rows.render(scene, context, rect, pixels, clock);
    stats.raster_us += elapsed(t, clock);
    stats.main_render_us += rt.main_us;
    stats.worker_render_us += rt.worker_us;
    stats.worker_join_us += rt.join_us;
    stats.generated_pixels += static_cast<uint32_t>(rect.width * rect.height);
    if (compositor) {
      const uint64_t c = clock.now();
      for (int row = 0; row < rect.height; ++row)
        compositor->compose(rect.x, rect.y + row, rect.width, pixels + row * rect.width);
      stats.compose_us += elapsed(c, clock);
    }
    bool changed = true;
    if (compare) {
      const uint64_t c = clock.now();
      if (cache_valid_) {
        changed = false;
        for (int row = 0; row < rect.height && !changed; ++row)
          changed = std::memcmp(cache_ + (rect.y + row) * kWidth + rect.x,
                                pixels + row * rect.width, static_cast<size_t>(rect.width) * sizeof(uint16_t)) != 0;
      }
      // Copy before submit: the transfer adapter may swap pixels in place.
      if (changed)
        for (int row = 0; row < rect.height; ++row)
          std::memcpy(cache_ + (rect.y + row) * kWidth + rect.x, pixels + row * rect.width,
                      static_cast<size_t>(rect.width) * sizeof(uint16_t));
      stats.compare_us += elapsed(c, clock);
    }
    if (changed) {
      if (config_.prepare_before_wait) {
        // Cache comparison/copy and composition remain in native byte order.
        // Only this free peer is converted while DMA owns the other buffer.
        const uint64_t p = clock.now();
        const bool prepared = sink.prepare(rect, pixels);
        stats.prepare_us += elapsed(p, clock);
        if (!prepared) return false;
      }
      // Rendering above overlapped the previous DMA. It touched only its peer
      // buffer. The old transfer must drain before a new one is accepted.
      if (!drain()) return false;
      const uint64_t s = clock.now();
      const bool accepted = sink.submit(rect, pixels);
      stats.submit_us += elapsed(s, clock);
      if (!accepted) return false;
      outstanding = true;
      submission_started = s;
      ++stats.submissions;
      stats.transmitted_pixels += static_cast<uint32_t>(rect.width * rect.height);
      if (config_.mode == Mode::Scanline) {
        // Deliberately preserve a blocking single-row reference. Its memory
        // and timing behaviour are independently comparable with DMA strips.
        if (!drain()) return false;
      } else {
        next_buffer ^= 1;
      }
    } else {
      ++stats.skipped_tiles;
    }
    serviceOnce();
    return true;
  };
  auto strips = [&](Rect region) {
    region = clipped(region);
    if (empty(region)) return true;
    const int strip = config_.mode == Mode::Scanline ? 1 : static_cast<int>(config_.strip_rows);
    for (int y = region.y; y < region.y + region.height; y += strip) {
      const Rect part{region.x, y, region.width, std::min(strip, region.y + region.height - y)};
      if (!block(part, false)) return false;
    }
    return true;
  };

  serviceOnce();
  if (config_.mode == Mode::DirtyTiles) {
    const int tw = static_cast<int>(config_.tile_width);
    const int th = static_cast<int>(config_.tile_height);
    for (int y = 0; y < kHeight && ok; y += th)
      for (int x = 0; x < kWidth && ok; x += tw)
        ok = block({x, y, std::min(tw, kWidth-x), std::min(th, kHeight-y)}, true);
  } else if (config_.mode == Mode::Damage && damage) {
    for (size_t i = 0; i < damage_count && ok; ++i) ok = strips(damage[i]);
  } else {
    ok = strips({0, 0, kWidth, kHeight});
  }
  const bool drained = drain();
  ok = ok && drained;
  sink.endFrame();
  serviceOnce();
  cache_valid_ = ok && config_.mode == Mode::DirtyTiles;
  stats.present_us = elapsed(start, clock);
  stats.completed = ok;
  active_ = false;
  return ok;
}
} // namespace async_display_kernel::display

#endif
