#include "visions/display/native_rows.h"
#if !defined(ARDUINO)
#include <condition_variable>
#include <mutex>
#include <thread>

namespace visions::display {
struct NativeRows::State {
  std::mutex mutex;
  std::condition_variable pending_cv;
  std::condition_variable complete_cv;
  std::thread thread;
  const Scene* scene = nullptr;
  const RenderContext* context = nullptr;
  Rect rect;
  uint16_t* pixels = nullptr;
  Clock clock;
  uint64_t worker_us = 0;
  bool pending = false;
  bool complete = false;
  bool stop = false;
  void run() {
    std::unique_lock<std::mutex> lock(mutex);
    for (;;) {
      pending_cv.wait(lock, [&] { return pending || stop; });
      if (stop) return;
      // Job fields are immutable until complete is published under the mutex.
      lock.unlock();
      const uint64_t start = clock.now();
      for (int row = 0; row < rect.height; ++row)
        scene->renderSpan(rect.x, rect.y + row, rect.width, pixels + row * rect.width, *context);
      const uint64_t duration = clock.now() - start;
      lock.lock();
      worker_us = duration;
      pending = false;
      complete = true;
      complete_cv.notify_one();
    }
  }
};
NativeRows::~NativeRows() { end(); }
bool NativeRows::begin() {
  if (state_) return true;
  State* created = nullptr;
  try {
    created = new State;
    created->thread = std::thread([created] { created->run(); });
  } catch (...) {
    delete created;
    return false;
  }
  state_ = created;
  return true;
}
void NativeRows::end() {
  if (!state_) return;
  {
    std::lock_guard<std::mutex> lock(state_->mutex);
    state_->stop = true;
  }
  state_->pending_cv.notify_one();
  state_->thread.join();
  delete state_; state_ = nullptr;
}
RenderTimes NativeRows::render(const Scene& scene, const RenderContext& context,
                              Rect rect, uint16_t* pixels, Clock clock) {
  if (!state_ || rect.height < 2) { SerialRows serial; return serial.render(scene, context, rect, pixels, clock); }
  const int split = (rect.height + 1) / 2;
  {
    std::lock_guard<std::mutex> lock(state_->mutex);
    state_->scene = &scene; state_->context = &context;
    state_->rect = {rect.x, rect.y + split, rect.width, rect.height - split};
    state_->pixels = pixels + split * rect.width; state_->clock = clock;
    state_->complete = false; state_->pending = true;
  }
  state_->pending_cv.notify_one();
  const uint64_t start = clock.now();
  for (int row = 0; row < split; ++row)
    scene.renderSpan(rect.x, rect.y + row, rect.width, pixels + row * rect.width, context);
  const uint64_t finish = clock.now();
  std::unique_lock<std::mutex> lock(state_->mutex);
  state_->complete_cv.wait(lock, [&] { return state_->complete; });
  return {finish - start, state_->worker_us, clock.now() - finish};
}
} // namespace visions::display
#endif
