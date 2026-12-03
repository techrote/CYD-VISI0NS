#include "visions/app.h"
#include "visions/display/native_rows.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

using namespace visions;
using namespace visions::display;
namespace {
constexpr size_t Pixels = static_cast<size_t>(kWidth) * kHeight;
constexpr size_t StripPixels = static_cast<size_t>(kWidth) * 16;
const char* current_scene = "executor";
unsigned current_preset = 0;
size_t state_comparisons = 0, frame_comparisons = 0, lifecycle_checks = 0;
#define REQUIRE(condition) do { if (!(condition)) { \
  std::fprintf(stderr, "FAIL %s preset %u, line %d: %s\n", \
    current_scene, current_preset, __LINE__, #condition); std::abort(); \
} } while (false)

struct GuardedArena {
  std::vector<uint8_t> bytes = std::vector<uint8_t>(kSceneArenaCapacity + 64, 0xa7);
  uint8_t* data() { return bytes.data() + 32; }
  void check() const {
    for (size_t i = 0; i < 32; ++i) {
      REQUIRE(bytes[i] == 0xa7);
      REQUIRE(bytes[bytes.size() - 1 - i] == 0xa7);
    }
  }
};

// Independent instrumentation surrounds actual engine callbacks, proving that
// rows are visited once and no callback survives the synchronous return.
struct AuditedCompute final : ComputeExecutor {
  explicit AuditedCompute(NativeRows& executor) : worker(executor) {}
  NativeRows& worker;
  size_t calls = 0, rows = 0, caller_callbacks = 0, worker_callbacks = 0;
  std::array<std::atomic<unsigned>, 512> visits{};
  void forRows(unsigned count, Function function, void* context) override {
    REQUIRE(count <= visits.size());
    REQUIRE(function != nullptr);
    for (unsigned i = 0; i < count; ++i) visits[i].store(0);
    struct Job {
      Function function;
      void* context;
      unsigned count;
      std::atomic<unsigned>* visits;
      std::thread::id caller;
      std::atomic<unsigned> active{0}, main_count{0}, worker_count{0};
    } job{function, context, count, visits.data(), std::this_thread::get_id()};
    worker.forRows(count, [](void* opaque, unsigned begin, unsigned end) {
      auto& j = *static_cast<Job*>(opaque);
      REQUIRE(begin < end && end <= j.count);
      j.active.fetch_add(1);
      if (std::this_thread::get_id() == j.caller) j.main_count.fetch_add(1);
      else j.worker_count.fetch_add(1);
      for (unsigned row = begin; row < end; ++row)
        REQUIRE(j.visits[row].fetch_add(1) == 0);
      j.function(j.context, begin, end);
      j.active.fetch_sub(1);
    }, &job);
    REQUIRE(job.active.load() == 0);
    for (unsigned row = 0; row < count; ++row) REQUIRE(visits[row].load() == 1);
    if (count >= 2 && worker.ready()) {
      REQUIRE(job.main_count.load() > 0);
      REQUIRE(job.worker_count.load() > 0);
    } else REQUIRE(job.worker_count.load() == 0);
    ++calls; rows += count;
    caller_callbacks += job.main_count.load();
    worker_callbacks += job.worker_count.load();
  }
};

// The fake transfer borrows the strip until wait(). This catches buffer reuse
// while alternating simulation jobs, raster jobs and delayed presentation.
struct DelayedSink final : Sink {
  std::vector<uint16_t> image = std::vector<uint16_t>(Pixels);
  int fail_after = -1, accepted = 0;
  bool active = false;
  uint16_t* pending = nullptr;
  Rect pending_rect;
  uint64_t pending_hash = 0;
  bool beginFrame() override { REQUIRE(!active && !pending); active = true; return true; }
  bool submit(Rect rect, uint16_t* pixels) override {
    REQUIRE(active && !pending && pixels);
    if (accepted == fail_after) return false;
    ++accepted; pending = pixels; pending_rect = rect;
    pending_hash = hashBytes(pixels, static_cast<size_t>(rect.width) * rect.height * 2);
    return true;
  }
  bool wait() override {
    if (!pending) return true;
    REQUIRE(hashBytes(pending, static_cast<size_t>(pending_rect.width) * pending_rect.height * 2) == pending_hash);
    for (int row = 0; row < pending_rect.height; ++row)
      std::copy_n(pending + row * pending_rect.width, pending_rect.width,
        image.data() + (pending_rect.y + row) * kWidth + pending_rect.x);
    pending = nullptr; return true;
  }
  void endFrame() override { REQUIRE(active && !pending); active = false; }
};

struct Overlay final : SpanCompositor {
  explicit Overlay(const App& application) : app(application) {}
  const App& app;
  void compose(int x, int y, int count, uint16_t* pixels) const override {
    app.overlaySpan(x, y, count, pixels);
  }
};

struct Pair {
  GuardedArena serial_memory, shared_memory;
  App serial{serial_memory.data(), kSceneArenaCapacity};
  App shared{shared_memory.data(), kSceneArenaCapacity};
  std::vector<uint16_t> reference = std::vector<uint16_t>(Pixels);
  std::array<uint16_t, StripPixels + 16> first{}, second{};
  Pipeline pipeline;
  DelayedSink sink;
  Overlay overlay{shared};
  Pair() { first.fill(0x7a51); second.fill(0x7a51); }
  void configure(unsigned height) {
    Config config; config.strip_rows = height;
    REQUIRE(pipeline.configure(config, first.data() + 8, second.data() + 8, StripPixels));
  }
  void compareState() {
    REQUIRE(serial.healthy() && shared.healthy());
    REQUIRE(serial.model() == shared.model());
    REQUIRE(serial.frame() == shared.frame());
    REQUIRE(serial.arenaUsed() == shared.arenaUsed());
    REQUIRE(serial.scene()->stateHash() == shared.scene()->stateHash());
    REQUIRE(std::memcmp(serial_memory.data(), shared_memory.data(), serial.arenaUsed()) == 0);
    serial_memory.check(); shared_memory.check(); ++state_comparisons;
  }
  void select(size_t index, unsigned preset, uint32_t seed, SceneModel model = SceneModel::Default) {
    REQUIRE(serial.select(index, preset, seed, model));
    REQUIRE(shared.select(index, preset, seed, model));
    serial.setPaused(false); shared.setPaused(false);
    pipeline.invalidate(); compareState();
  }
  void parameters(float x, float y) { serial.setParameters(x, y); shared.setParameters(x, y); }
  void present(RowExecutor& renderer) {
    const auto context = serial.renderContext();
    for (int y = 0; y < kHeight; ++y) {
      auto* row = reference.data() + y * kWidth;
      serial.scene()->renderSpan(0, y, kWidth, row, context);
      serial.overlaySpan(0, y, kWidth, row);
    }
    const uint64_t state = shared.scene()->stateHash();
    const uint64_t arena = hashBytes(shared_memory.data(), shared.arenaUsed());
    FrameStats stats;
    REQUIRE(pipeline.present(*shared.scene(), shared.renderContext(), sink, renderer, stats, {}, &overlay));
    REQUIRE(stats.completed && stats.generated_pixels == Pixels && stats.transmitted_pixels == Pixels);
    REQUIRE(!sink.pending && !sink.active);
    REQUIRE(reference == sink.image);
    REQUIRE(shared.scene()->stateHash() == state);
    REQUIRE(hashBytes(shared_memory.data(), shared.arenaUsed()) == arena);
    for (size_t i = 0; i < 8; ++i) {
      REQUIRE(first[i] == 0x7a51 && second[i] == 0x7a51);
      REQUIRE(first[first.size() - 1 - i] == 0x7a51 && second[second.size() - 1 - i] == 0x7a51);
    }
    compareState(); ++frame_comparisons;
  }
};

void syntheticRows(AuditedCompute& audit) {
  struct Job { std::array<uint32_t, 512> input{}, output{}; } job;
  for (unsigned row = 0; row < job.input.size(); ++row)
    job.input[row] = row * 0x9e3779b9u + 0x12345678u;
  for (unsigned count : {0u, 1u, 2u, 3u, 7u, 16u, 83u, 84u, 85u, 239u, 240u, 241u}) {
    job.output.fill(0xdeadbeefu);
    audit.forRows(count, [](void* opaque, unsigned begin, unsigned end) {
      auto& j = *static_cast<Job*>(opaque);
      for (unsigned row = begin; row < end; ++row) {
        j.output[row] = (j.input[row] ^ 0xa5637b1du) + row * 17u;
        if (!(row & 7u)) std::this_thread::yield();
      }
    }, &job);
    for (unsigned row = 0; row < job.input.size(); ++row)
      REQUIRE(job.output[row] == (row < count ?
        (job.input[row] ^ 0xa5637b1du) + row * 17u : 0xdeadbeefu));
  }
}

void qualification() {
  NativeRows worker;
  AuditedCompute audit(worker);
  syntheticRows(audit); // An executor can be supplied before its worker starts.
  REQUIRE(worker.begin() && worker.begin());
  syntheticRows(audit);
  Pair pair;
  pair.shared.setComputeExecutor(&audit);
  pair.configure(7);
  size_t supported_presets = 0, alternate_presets = 0, supported_alternates = 0;
  for (size_t index = 0; index < sceneCount(); ++index) {
    current_scene = sceneInfo(index).id;
    const bool chemistry = std::strcmp(current_scene, "morphogen") == 0;
    const bool fluid = std::strcmp(current_scene, "fluid") == 0;
    const std::array<SceneModel, 2> models{{SceneModel::Default,
      chemistry ? SceneModel::Float : SceneModel::FirstOrder}};
    for (unsigned preset = 0; preset < kPresetCount; ++preset) {
      for (unsigned model_index = 0; model_index < (chemistry || fluid ? 2u : 1u); ++model_index) {
        const SceneModel model = models[model_index];
        current_preset = preset;
        const uint32_t seed = preset == 0 ? sceneInfo(index).default_seed :
          preset == 1 ? 0x89abcdefu : UINT32_MAX;
        pair.select(index, preset, seed, model);
        const bool supported = pair.shared.scene()->supportsParallelUpdate();
        if (model_index) { ++alternate_presets; supported_alternates += supported; }
        else supported_presets += supported;
        pair.serial.setPalette(preset * 2); pair.shared.setPalette(preset * 2);
        pair.serial.setHud(true); pair.shared.setHud(true);
        pair.present(worker);
        // Parameter extrema and mid-range are exercised along one trajectory,
        // rather than restarting each comparison from an identical frozen state.
        for (unsigned step = 0; step < 37; ++step) {
          const float parameter = step < 9 ? 0.0f : step < 23 ? 0.5f : 1.0f;
          pair.parameters(parameter, 1.0f - parameter);
          const size_t calls_before = audit.calls;
          pair.serial.step(); pair.shared.step(); pair.compareState();
          REQUIRE((audit.calls > calls_before) == supported);
          if (step == 0 || step == 8 || step == 22 || step == 36) {
            pair.configure(step == 8 ? 1u : step == 22 ? 16u : 7u);
            pair.present(worker);
          }
        }
        const size_t paused_calls = audit.calls;
        const uint32_t paused_frame = pair.serial.frame();
        const uint64_t paused_state = pair.serial.scene()->stateHash();
        pair.serial.setPaused(true); pair.shared.setPaused(true);
        pair.parameters(1.0f, 0.0f);
        pair.serial.step(); pair.shared.step(); pair.compareState();
        REQUIRE(audit.calls == paused_calls && pair.serial.frame() == paused_frame);
        REQUIRE(pair.serial.scene()->stateHash() == paused_state);
        pair.serial.setHud(false); pair.shared.setHud(false); pair.present(worker);
        pair.serial.setPaused(false); pair.shared.setPaused(false);

        // A failed presentation must drain its borrowed strip before the shared
        // worker is reused for another simulation and the old arena is replaced.
        pair.sink.fail_after = pair.sink.accepted + 2;
        FrameStats failed;
        REQUIRE(!pair.pipeline.present(*pair.shared.scene(), pair.shared.renderContext(),
          pair.sink, worker, failed, {}, &pair.overlay));
        REQUIRE(!failed.completed && !pair.sink.pending && !pair.sink.active);
        pair.sink.fail_after = -1;
        pair.select((index + 1) % sceneCount(), (preset + 1) % kPresetCount, 23063);
        pair.serial.step(); pair.shared.step(); pair.compareState(); pair.present(worker);
        pair.select(index, preset, seed, model);
        pair.parameters(0.25f, 0.75f);
        pair.serial.step(); pair.shared.step(); pair.compareState();
        REQUIRE(pair.serial.action(Action::Reset) && pair.shared.action(Action::Reset));
        REQUIRE(pair.serial.model() == model && pair.shared.model() == model);
        pair.compareState(); pair.present(worker); ++lifecycle_checks;

        if (chemistry || fluid) {
          // Model replacement must also finish before this same worker receives
          // its next simulation or rendering job. Parameters survive the switch.
          pair.parameters(0.25f, 0.75f);
          REQUIRE(pair.serial.action(Action::Model) && pair.shared.action(Action::Model));
          REQUIRE(pair.serial.model() != model && pair.shared.model() != model);
          REQUIRE(pair.serial.parameters().x == 0.25f && pair.serial.parameters().y == 0.75f);
          REQUIRE(pair.shared.parameters().x == 0.25f && pair.shared.parameters().y == 0.75f);
          pair.compareState(); pair.present(worker);
          const size_t before_alternate = audit.calls;
          const bool alternate_parallel = pair.shared.scene()->supportsParallelUpdate();
          pair.serial.step(); pair.shared.step(); pair.compareState(); pair.present(worker);
          REQUIRE((audit.calls > before_alternate) == alternate_parallel);
          REQUIRE(pair.serial.action(Action::Model) && pair.shared.action(Action::Model));
          REQUIRE(pair.serial.model() == model && pair.shared.model() == model);
          pair.compareState(); pair.present(worker); ++lifecycle_checks;
        }

        if (supported) {
          // Keep the executor pointer installed across worker shutdown/restart;
          // absent worker and absent executor must both preserve the same state.
          worker.end();
          pair.serial.step(); pair.shared.step(); pair.compareState(); pair.present(worker);
          REQUIRE(worker.begin());
          pair.shared.setComputeExecutor(nullptr);
          const size_t disabled_calls = audit.calls;
          pair.serial.step(); pair.shared.step(); pair.compareState();
          REQUIRE(audit.calls == disabled_calls);
          pair.shared.setComputeExecutor(&audit);
          pair.serial.step(); pair.shared.step(); pair.compareState(); pair.present(worker);
          ++lifecycle_checks;
        }
        // Invalid admission preserves a healthy live scene and its arena.
        REQUIRE(!pair.serial.select(sceneCount(), preset, seed));
        REQUIRE(!pair.shared.select(sceneCount(), preset, seed));
        pair.compareState();
      }
    }
  }
  REQUIRE(supported_presets > 0);
  pair.serial.release(); pair.shared.release();
  pair.serial.step(); pair.shared.step();
  REQUIRE(!pair.serial.scene() && !pair.shared.scene());
  pair.shared.setComputeExecutor(nullptr);
  worker.end(); worker.end();
  current_scene = "executor"; current_preset = 0;
  syntheticRows(audit);
  std::printf("PASS shared compute integration: %zu scenes, %zu presets, %zu parallel-update presets; "
    "%zu additional model presets (%zu parallel); "
    "%zu state/arena comparisons, %zu exact frame comparisons, %zu lifecycle checks; "
    "%zu executor calls, %zu rows, %zu caller callbacks, %zu worker callbacks. "
    "Evidence scope: native implementation; physical ESP32 NOT-RUN.\n",
    sceneCount(), sceneCount() * kPresetCount, supported_presets, alternate_presets, supported_alternates, state_comparisons,
    frame_comparisons, lifecycle_checks, audit.calls, audit.rows,
    audit.caller_callbacks, audit.worker_callbacks);
}
} // namespace

int main(int argc, char**) {
  if (argc != 1) {
    std::fputs("Usage: compute_integration_tests\nHost timing comparison: display_compute_benchmark --frames 127 --warmup 32\n", stderr);
    return 64;
  }
  qualification();
}
