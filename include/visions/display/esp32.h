#pragma once
#include "visions/display/pipeline.h"
#include "visions/compute.h"

#if defined(ARDUINO_ARCH_ESP32)
#include <LovyanGFX.hpp>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

namespace visions::display {
// Caller initializes a 320x240, 16-bit LCD first and allocates both buffers with
// MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA, padded to a multiple of four bytes.
// This adapter owns no pixel allocation.
class LovyanSink final : public Sink {
 public:
  explicit LovyanSink(lgfx::LGFX_Device& lcd) : lcd_(lcd) {}
  bool beginFrame() override;
  bool prepare(Rect rect, uint16_t* pixels) override;
  bool submit(Rect rect, uint16_t* pixels) override;
  bool wait() override;
  void endFrame() override;
 private:
  lgfx::LGFX_Device& lcd_;
  bool active_ = false;
  bool pending_ = false;
  uint16_t* pending_pixels_ = nullptr;
  size_t pending_count_ = 0;
  uint16_t* prepared_pixels_ = nullptr;
  Rect prepared_rect_;
};

// Experimental continuous-address alternative: set a fullscreen RAMWR window
// once, then emit successive full-width bands into it. Valid submissions start
// at y=0 and advance without gaps. One caller owns the transaction throughout;
// touch on its independent SPI bus is allowed, LCD commands between bands are
// not. This removes repeated address-window commands, not pixel wire bytes.
// Not selected by the default firmware path without an explicit comparison.
class LovyanStreamSink final : public Sink {
 public:
  explicit LovyanStreamSink(lgfx::LGFX_Device& lcd) : lcd_(lcd) {}
  bool beginFrame() override;
  bool prepare(Rect rect, uint16_t* pixels) override;
  bool submit(Rect rect, uint16_t* pixels) override;
  bool wait() override;
  void endFrame() override;
 private:
  lgfx::LGFX_Device& lcd_;
  int next_y_ = 0;
  bool active_ = false;
  bool pending_ = false;
  uint16_t* pending_pixels_ = nullptr;
  size_t pending_count_ = 0;
  uint16_t* prepared_pixels_ = nullptr;
  Rect prepared_rect_;
};

// One persistent worker, fixed stack, one outstanding job, no per-frame task or
// queue allocations. Core 0 renders the lower half of each block while caller
// (normally loop/core 1) renders the upper half. All display submission is caller
// only. Optional until measured on the physical CYD; sequential fallback is safe.
class Esp32Rows final : public RowExecutor, public ComputeExecutor {
 public:
  Esp32Rows() = default;
  ~Esp32Rows() override { end(); }
  Esp32Rows(const Esp32Rows&) = delete;
  Esp32Rows& operator=(const Esp32Rows&) = delete;
  bool begin(unsigned stack_bytes = 4096, unsigned priority = 1, int core = 0);
  void end();
  bool ready() const { return task_ != nullptr; }
  unsigned stackHighWaterBytes() const;
  RenderTimes render(const Scene&, const RenderContext&, Rect, uint16_t*, Clock) override;
  // Simulation and rendering share this task; neither operation may be nested.
  // Owner only, between compute ranges. Hook must only drain queued TX.
  void setComputeService(ServiceHook hook) { compute_service_ = hook; }
  void forRows(unsigned rows, Function function, void* context) override;
 private:
  ServiceHook compute_service_{};
  struct Job {
    const Scene* scene; const RenderContext* context; Rect rect; uint16_t* pixels; Clock clock;
    Function function = nullptr; void* compute_context = nullptr;
    unsigned row_begin = 0, row_end = 0;
  };
  static void run(void* self);
  void loop();
  TaskHandle_t task_ = nullptr;
  SemaphoreHandle_t done_ = nullptr;
  std::atomic<const Job*> job_{nullptr};
  std::atomic<bool> stopping_{false};
  std::atomic<bool> completed_{false};
  uint64_t worker_us_ = 0;
};

uint64_t esp32Micros(void* unused);
} // namespace visions::display
#endif
