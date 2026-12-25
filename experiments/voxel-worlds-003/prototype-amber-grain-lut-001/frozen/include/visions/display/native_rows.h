#pragma once
#include "visions/display/pipeline.h"
#include "visions/compute.h"
#if !defined(ARDUINO)
namespace visions::display {
// Persistent native worker to exercise the same two-range ownership contract.
// Host throughput is not an ESP32 estimate. begin() failure falls back to serial.
class NativeRows final : public RowExecutor, public ComputeExecutor {
 public:
  NativeRows() = default;
  ~NativeRows() override;
  NativeRows(const NativeRows&) = delete;
  NativeRows& operator=(const NativeRows&) = delete;
  bool begin();
  void end();
  bool ready() const { return state_ != nullptr; }
  RenderTimes render(const Scene&, const RenderContext&, Rect, uint16_t*, Clock) override;
  // Shares the same worker. Calls must be sequential with render()/end().
  void forRows(unsigned rows, Function function, void* context) override;
 private:
  struct State;
  State* state_ = nullptr;
};
} // namespace visions::display
#endif
