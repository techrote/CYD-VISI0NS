#include "visions/display/esp32.h"
#include "visions/display/byte_order.h"
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_timer.h>

namespace visions::display {
namespace {
bool sameRect(Rect a, Rect b) {
  return a.x==b.x && a.y==b.y && a.width==b.width && a.height==b.height;
}
bool borrowedOverlap(const uint16_t* a, size_t na, const uint16_t* b, size_t nb) {
  if (!a || !b) return false;
  const uintptr_t aa=reinterpret_cast<uintptr_t>(a), bb=reinterpret_cast<uintptr_t>(b);
  return aa<=bb ? bb-aa<na*sizeof(uint16_t) : aa-bb<nb*sizeof(uint16_t);
}
}

uint64_t esp32Micros(void*) { return static_cast<uint64_t>(esp_timer_get_time()); }

bool LovyanSink::beginFrame() {
  if (active_ || lcd_.width() != kWidth || lcd_.height() != kHeight || lcd_.getColorDepth() != 16) return false;
  lcd_.startWrite();
  active_ = true;
  return true;
}


bool LovyanSink::prepare(Rect rect, uint16_t* pixels) {
  const Rect valid=clipped(rect);
  const size_t count=static_cast<size_t>(rect.width>0 ? rect.width : 0)*(rect.height>0 ? rect.height : 0);
  if (!active_ || prepared_pixels_ || !pixels || (reinterpret_cast<uintptr_t>(pixels)&3u) ||
      !lgfx::heap_capable_dma(pixels) || !sameRect(valid,rect) || !count ||
      borrowedOverlap(pixels,count,pending_pixels_,pending_count_)) return false;

  swapRgb565Scalar(pixels,count);
  prepared_pixels_=pixels; prepared_rect_=rect;
  return true;
}

bool LovyanSink::submit(Rect rect, uint16_t* pixels) {
  const Rect valid = clipped(rect);
  if (!active_ || pending_ || !pixels || (reinterpret_cast<uintptr_t>(pixels) & 3u) || !lgfx::heap_capable_dma(pixels) ||
      valid.x != rect.x || valid.y != rect.y || valid.width != rect.width || valid.height != rect.height ||
      rect.width <= 0 || rect.height <= 0) return false;
  const size_t count = static_cast<size_t>(rect.width) * rect.height;
  if (prepared_pixels_ && (prepared_pixels_!=pixels || !sameRect(prepared_rect_,rect))) return false;
  if (!prepared_pixels_) swapRgb565Scalar(pixels,count);
  prepared_pixels_=nullptr;
  pending_pixels_=pixels; pending_count_=count;
  lcd_.pushImageDMA(rect.x, rect.y, rect.width, rect.height,
                   reinterpret_cast<const lgfx::swap565_t*>(pixels));
  pending_ = true;
  return true;
}

bool LovyanSink::wait() {
  if (pending_) { lcd_.waitDMA(); pending_ = false; pending_pixels_=nullptr; pending_count_=0; }
  return true; // LovyanGFX exposes completion but no transfer-error result here.
}

void LovyanSink::endFrame() {
  wait();
  prepared_pixels_=nullptr;
  if (active_) { lcd_.endWrite(); active_ = false; }
}

bool LovyanStreamSink::beginFrame() {
  if (active_ || lcd_.width() != kWidth || lcd_.height() != kHeight || lcd_.getColorDepth() != 16) return false;
  lcd_.startWrite();
  lcd_.setAddrWindow(0, 0, kWidth, kHeight);
  next_y_ = 0;
  active_ = true;
  return true;
}


bool LovyanStreamSink::prepare(Rect rect, uint16_t* pixels) {
  const Rect valid=clipped(rect);
  const size_t count=static_cast<size_t>(rect.width>0 ? rect.width : 0)*(rect.height>0 ? rect.height : 0);
  if (!active_ || prepared_pixels_ || !pixels || (reinterpret_cast<uintptr_t>(pixels)&3u) ||
      !lgfx::heap_capable_dma(pixels) || !sameRect(valid,rect) || !count ||
      borrowedOverlap(pixels,count,pending_pixels_,pending_count_)) return false;
  if (rect.x!=0 || rect.width!=kWidth || rect.y!=next_y_) return false;
  swapRgb565Scalar(pixels,count);
  prepared_pixels_=pixels; prepared_rect_=rect;
  return true;
}

bool LovyanStreamSink::submit(Rect rect, uint16_t* pixels) {
  if (!active_ || pending_ || !pixels || (reinterpret_cast<uintptr_t>(pixels) & 3u) || !lgfx::heap_capable_dma(pixels) ||
      rect.x != 0 || rect.width != kWidth || rect.y != next_y_ || rect.height <= 0 || rect.height > kHeight - next_y_)
    return false;
  const size_t count = static_cast<size_t>(rect.width) * rect.height;
  if (prepared_pixels_ && (prepared_pixels_!=pixels || !sameRect(prepared_rect_,rect))) return false;
  if (!prepared_pixels_) swapRgb565Scalar(pixels,count);
  prepared_pixels_=nullptr;
  pending_pixels_=pixels; pending_count_=count;
  lcd_.writePixelsDMA(reinterpret_cast<const lgfx::swap565_t*>(pixels), static_cast<int32_t>(count));
  next_y_ += rect.height;
  pending_ = true;
  return true;
}

bool LovyanStreamSink::wait() {
  if (pending_) { lcd_.waitDMA(); pending_ = false; pending_pixels_=nullptr; pending_count_=0; }
  return true;
}

void LovyanStreamSink::endFrame() {
  wait();
  prepared_pixels_=nullptr;
  if (active_) { lcd_.endWrite(); active_ = false; }
}

bool Esp32Rows::begin(unsigned stack_bytes, unsigned priority, int core) {
  if (task_) return true;
  if (stack_bytes < 2048 || stack_bytes > 32768 || priority >= configMAX_PRIORITIES || core < 0 || core >= portNUM_PROCESSORS)
    return false;
  done_ = xSemaphoreCreateBinary();
  if (!done_) return false;
  stopping_.store(false, std::memory_order_relaxed);
  completed_.store(false, std::memory_order_relaxed);
  job_.store(nullptr, std::memory_order_relaxed);
  if (xTaskCreatePinnedToCore(run, "visions-rows", stack_bytes, this, priority, &task_, core) != pdPASS) {
    task_ = nullptr;
    vSemaphoreDelete(done_); done_ = nullptr;
    return false;
  }
  return true;
}

void Esp32Rows::end() {
  // Called only between synchronous render() calls, never from the worker.
  if (task_) {
    stopping_.store(true, std::memory_order_release);
    xTaskNotifyGive(task_);
    xSemaphoreTake(done_, portMAX_DELAY);
    vTaskDelete(task_); task_ = nullptr;
  }
  if (done_) { vSemaphoreDelete(done_); done_ = nullptr; }
}

unsigned Esp32Rows::stackHighWaterBytes() const {
  // ESP-IDF's FreeRTOS port reports this API in bytes (unlike upstream words).
  return task_ ? static_cast<unsigned>(uxTaskGetStackHighWaterMark(task_)) : 0;
}

void Esp32Rows::run(void* self) { static_cast<Esp32Rows*>(self)->loop(); }
void Esp32Rows::loop() {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    if (stopping_.load(std::memory_order_acquire)) break;
    const Job* job = job_.load(std::memory_order_acquire);
    if (job) {
      const uint64_t start = job->clock.now();
      if (job->function) job->function(job->compute_context, job->row_begin, job->row_end);
      else for (int row = 0; row < job->rect.height; ++row)
        job->scene->renderSpan(job->rect.x, job->rect.y + row, job->rect.width,
                               job->pixels + row * job->rect.width, *job->context);
      worker_us_ = job->clock.now() - start;
    }
    completed_.store(true, std::memory_order_release);
    xSemaphoreGive(done_);
  }
  xSemaphoreGive(done_);
  // Parent deletes this task after the acknowledgement. No shared accesses
  // occur after that acknowledgement, even if it preempts this suspend call.
  vTaskSuspend(nullptr);
}

RenderTimes Esp32Rows::render(const Scene& scene, const RenderContext& context,
                             Rect rect, uint16_t* pixels, Clock clock) {
  if (!task_ || rect.height < 2) { SerialRows serial; return serial.render(scene, context, rect, pixels, clock); }
  const int split = (rect.height + 1) / 2;
  const Job job{&scene, &context, {rect.x, rect.y + split, rect.width, rect.height - split},
                pixels + split * rect.width, clock};
  completed_.store(false, std::memory_order_relaxed);
  job_.store(&job, std::memory_order_release);
  xTaskNotifyGive(task_);
  const uint64_t start = clock.now();
  for (int row = 0; row < split; ++row)
    scene.renderSpan(rect.x, rect.y + row, rect.width, pixels + row * rect.width, context);
  const uint64_t finish = clock.now();
  xSemaphoreTake(done_, portMAX_DELAY);
  // The release/acquire pair explicitly publishes both pixel writes and timing;
  // the semaphore supplies blocking/wakeup, without a spin loop.
  (void)completed_.load(std::memory_order_acquire);
  const uint64_t join = clock.now() - finish;
  job_.store(nullptr, std::memory_order_release);
  return {finish - start, worker_us_, join};
}
void Esp32Rows::forRows(unsigned rows, Function function, void* context) {
  if (!rows || !function) return;
  if (!task_ || rows < 2) { function(context,0,rows); return; }
  const unsigned split = rows / 2 + rows % 2;
  const Job job{nullptr,nullptr,{},nullptr,{},function,context,split,rows};
  completed_.store(false,std::memory_order_relaxed);
  job_.store(&job,std::memory_order_release);
  xTaskNotifyGive(task_);
  if (!compute_service_.function) {
    function(context,0,split);
  } else {
    // Keep the worker on one uninterrupted job. Refill the unbuffered
    // UART on the owner during long projections (160 columns per core).
    constexpr unsigned chunk = 32;
    for (unsigned first=0; first<split; ) {
      const unsigned next = split-first > chunk ? first+chunk : split;
      function(context,first,next);
      compute_service_.function(compute_service_.context);
      first = next;
    }
  }
  xSemaphoreTake(done_,portMAX_DELAY);
  (void)completed_.load(std::memory_order_acquire);
  job_.store(nullptr,std::memory_order_release);
}
} // namespace visions::display
#endif
