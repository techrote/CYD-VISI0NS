#include "visions/app.h"
#include "visions/population/fluid.h"
#include "visions/display/native_rows.h"
#include "reference/fluid_serial.h"
namespace candidate = visions::population;
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <vector>

namespace { std::atomic<bool> observe_new{false}; std::atomic<size_t> new_calls{0}; }
void* operator new(size_t bytes) {
  if (observe_new.load(std::memory_order_relaxed)) new_calls.fetch_add(1, std::memory_order_relaxed);
  if (void* memory = std::malloc(bytes ? bytes : 1)) return memory;
  throw std::bad_alloc();
}
void* operator new[](size_t bytes) { return ::operator new(bytes); }
void* operator new(size_t bytes, const std::nothrow_t&) noexcept {
  try { return ::operator new(bytes); } catch (...) { return nullptr; }
}
void* operator new[](size_t bytes, const std::nothrow_t& tag) noexcept { return ::operator new(bytes, tag); }
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete[](void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, size_t) noexcept { std::free(memory); }
void operator delete[](void* memory, size_t) noexcept { std::free(memory); }
void operator delete(void* memory, const std::nothrow_t&) noexcept { std::free(memory); }
void operator delete[](void* memory, const std::nothrow_t&) noexcept { std::free(memory); }

namespace {
using namespace visions;
using namespace visions::population;
void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
uint64_t nanos() { return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }
FluidScene* makeCandidate(bool corrected) {
  return makeFluid(corrected);
}
class ReverseRows final : public ComputeExecutor {
 public:
  unsigned calls = 0;
  void forRows(unsigned rows, Function function, void* context) override {
    ++calls; unsigned end = rows, stride = calls % 7 + 1;
    while (end) { const unsigned begin = end > stride ? end - stride : 0; function(context, begin, end); end = begin; stride = stride % 7 + 1; }
  }
};
class CountRows final : public ComputeExecutor {
  ComputeExecutor& underlying_;
 public:
  unsigned calls = 0;
  explicit CountRows(ComputeExecutor& underlying) : underlying_(underlying) {}
  void forRows(unsigned rows, Function function, void* context) override { ++calls; underlying_.forRows(rows, function, context); }
};
void rawKernels() {
  ReverseRows reverse;
  for (int w : {1, 7, 64}) for (int h : {1, 9, 48}) {
    const size_t size = size_t(w * h);
    std::vector<float> u(size + 1, 8192), v(size + 1, 8192), au(size + 1, 8192), av(au), bu(au), bv(au), pa(au), pb(au);
    std::vector<uint8_t> dye(size + 1, 0xa5), a(size + 1, 0xa5), b(a);
    uint32_t rng = uint32_t(w * 7541 + h * 97);
    for (size_t i = 0; i < size; ++i) { u[i] = float(random32(rng) & 4095u) / 2048.0f - 1; v[i] = float(random32(rng) & 4095u) / 2048.0f - 1; dye[i] = uint8_t(random32(rng)); }
    reference::fluidAdvectVelocity(u.data(), v.data(), au.data(), av.data(), w, h, 0.75f, 0.995f);
    candidate::fluidAdvectVelocity(u.data(), v.data(), bu.data(), bv.data(), w, h, 0.75f, 0.995f, &reverse);
    require(au == bu && av == bv && au[size] == 8192, "Partitioned velocity advection changed results or guards");
    reference::fluidAdvectDye(dye.data(), u.data(), v.data(), a.data(), w, h, 0.75f, 0.987f);
    candidate::fluidAdvectDye(dye.data(), u.data(), v.data(), b.data(), w, h, 0.75f, 0.987f, &reverse);
    require(a == b && a[size] == 0xa5, "Partitioned first-order dye changed results or guards");
    reference::fluidAdvectDyeCorrected(dye.data(), u.data(), v.data(), a.data(), pa.data(), w, h, 0.75f, 0.987f);
    candidate::fluidAdvectDyeCorrected(dye.data(), u.data(), v.data(), b.data(), pb.data(), w, h, 0.75f, 0.987f, &reverse);
    require(a == b && pa == pb && pa[size] == 8192 && a[size] == 0xa5, "Partitioned corrected dye changed predictor or result");
    for (unsigned iterations : {0u, 1u, 7u, 20u}) {
      au = bu = u; av = bv = v; pa = pb = u;
      std::vector<float> da(size + 1, 8192), db(da), sa(da), sb(da);
      reference::fluidProject(au.data(), av.data(), pa.data(), da.data(), sa.data(), w, h, iterations);
      candidate::fluidProject(bu.data(), bv.data(), pb.data(), db.data(), sb.data(), w, h, iterations, &reverse);
      require(au == bu && av == bv && pa == pb && da == db && sa == sb, "Partitioned pressure work differs at an odd/even barrier");
      require(da[size] == 8192 && sa[size] == 8192 && pa[size] == 8192, "Projection wrote beyond exact rows");
    }
  }
}
constexpr size_t arena_bytes = 79872;
struct Cohort {
  std::vector<uint32_t> memory;
  Arena arena;
  std::unique_ptr<FluidScene> scene;
  std::vector<uint64_t> times;
  Cohort(bool baseline, bool corrected)
      : memory(arena_bytes / sizeof(uint32_t) + 4, 0xa5a5a5a5u),
        arena(memory.data(), arena_bytes),
        scene(baseline ? reference::makeFluid(corrected) : makeCandidate(corrected)) {
    require(bool(scene), "Scene allocation failed"); times.reserve(320);
  }
  void reset(uint32_t seed, unsigned preset) {
    arena.reset(); std::fill(memory.begin(), memory.end(), 0xa5a5a5a5u);
    require(scene->init(arena, seed, preset), "Exact arena initialization failed");
    require(arena.used() == arena_bytes, "Parallel model changed arena requirements");
  }
};
void phaseClockChecks() {
  unsigned checks = 0;
  for (uint32_t seed : {0u, 1u, 0x464c5549u, 0xffffffffu}) {
    const uint64_t first_phase_wrap = (uint64_t(0xffffffffu) - seed) / 193u;
    const uint64_t starts[] = {0, first_phase_wrap, 0xfffffffeull, 0xffffffffull, 0x100000000ull};
    for (uint64_t start : starts) {
      uint32_t clock = uint32_t((uint64_t(seed) + start * 193u) % 196608u);
      for (uint64_t n = start; n < start + 32; ++n) {
        require(clock < 196608u, "Third-rate clock left its bounded period");
        require(uint16_t(clock / 3u) == uint16_t((uint64_t(seed) + n * 193u) / 3u),
                "Third-rate clock differs from independent wide phase across counter/seed wrap");
        clock = fluidAdvanceThirdClock(clock); ++checks;
      }
    }
  }
  display::NativeRows worker; require(worker.begin(), "Worker missing for wrap regression");
  Palette palette; makePalette(5, palette);
  std::vector<uint16_t> a_pixels(kWidth*kHeight), b_pixels(a_pixels), old_pixels(a_pixels);
  for (bool corrected : {false,true}) for (uint32_t seed : {0xffffffffu,0xffffff37u}) {
    Cohort original(true,corrected), reduced(true,corrected), serial(false,corrected), shared(false,corrected);
    original.reset(seed,1); serial.reset(seed,1); shared.reset(seed,1);
    // Every seed use is a Q16 oscillator at full/half/third rate. Their
    // combined period is 393216; this untouched canonical seed cannot overflow.
    reduced.reset(seed % 393216u,1);
    require(reduced.memory==serial.memory, "Equivalent periodic seeds changed initialization");
    bool changed = false;
    for (unsigned step = 0; step < 8; ++step) {
      FrameContext frame; frame.frame=step;
      original.scene->update(frame); reduced.scene->update(frame); serial.scene->update(frame);
      frame.compute=&worker; shared.scene->update(frame);
      require(serial.memory==shared.memory && serial.scene->stateHash()==shared.scene->stateHash(),
              "Wrap-corrected serial/shared scene disagrees");
      require(reduced.memory==serial.memory, "Corrected scene differs from reduced-seed canonical oracle");
      if (uint64_t(seed)+uint64_t(step)*193u <= 0xffffffffull)
        require(original.memory==serial.memory, "Fix changed visual state before the historical phase overflow");
      changed = changed || original.memory!=serial.memory;
    }
    require(changed, "Former overflowing reference did not differ at its known discontinuity");
    RenderContext render{palette,{}};
    for (int y=0;y<kHeight;++y) {
      serial.scene->renderSpan(0,y,kWidth,a_pixels.data()+y*kWidth,render);
      original.scene->renderSpan(0,y,kWidth,old_pixels.data()+y*kWidth,render);
    }
    worker.render(*shared.scene,render,{0,0,kWidth,kHeight},b_pixels.data(),{});
    require(a_pixels==b_pixels && a_pixels!=old_pixels, "Expected corrected wrap rendering relationship failed");
  }
  std::cout << "{\"check\":\"third_clock_wrap\",\"wide_oracle_checks\":" << checks
    << ",\"scene_cases\":4,\"scene_updates_each\":8,\"serial_shared\":\"EXACT\",\"historical_wrap_change\":\"EXPECTED\",\"status\":\"PASS\"}\n";
}
void reportTiming(unsigned preset, bool corrected, const char* mode, std::vector<uint64_t> times) {
  std::sort(times.begin(), times.end());
  const auto us = [&](size_t i) { return double(times[i]) / 1000.0; };
  std::cout << "{\"check\":\"scene_replay\",\"model\":\"" << (corrected ? "maccormack" : "first-order")
    << "\",\"preset\":" << preset << ",\"mode\":\"" << mode << "\",\"samples\":" << times.size()
    << ",\"host_update_us\":{\"min\":" << us(0) << ",\"median\":" << us(times.size()/2)
    << ",\"p95\":" << us(times.size()*95/100) << ",\"max\":" << us(times.size()-1)
    << "},\"arena_bytes\":79872,\"exact_arena_and_state\":true,\"status\":\"PASS\"}\n";
}
void replay() {
  display::NativeRows worker, unavailable;
  require(worker.begin(), "Native worker unavailable for mandatory shared-worker cohort");
  ReverseRows reverse; CountRows shared(worker), fallback(unavailable);
  std::array<ComputeExecutor*, 5> executors{{nullptr, nullptr, &reverse, &shared, &fallback}};
  const char* modes[] = {"serial-reference", "serial-candidate", "reverse-partitions", "shared-worker", "unavailable-worker"};
  std::vector<uint16_t> reference(kWidth * kHeight), parallel(reference.size());
  Palette palette; makePalette(5, palette);
  unsigned exact_renders = 0;
  for (bool corrected : {false, true}) for (unsigned preset = 0; preset < 3; ++preset) {
    std::array<std::unique_ptr<Cohort>, 5> cohorts;
    for (unsigned i = 0; i < cohorts.size(); ++i) cohorts[i].reset(new Cohort(i == 0, corrected));
    require(cohorts[1]->scene->supportsParallelUpdate(), "Candidate did not declare parallel support");
    const unsigned before_reverse = reverse.calls, before_shared = shared.calls, before_fallback = fallback.calls;
    for (unsigned pass = 0; pass < 2; ++pass) {
      const uint32_t seed = cohorts[0]->scene->info().default_seed ^ (pass * 0x9e3779b9u);
      for (auto& cohort : cohorts) cohort->reset(seed, preset);
      const Parameters parameters[] = {{0.5f,0.5f},{0,0},{1,0},{0,1},{1,1}};
      for (unsigned step = 0; step < 160; ++step) {
        FrameContext frame; frame.frame = step; frame.time_ms = step * 1000u / 60u;
        frame.params = parameters[step / 32];
        // Rotate cohort order so the candidate is not always timed after the reference.
        for (unsigned order = 0; order < cohorts.size(); ++order) {
          const unsigned index = (order + step) % unsigned(cohorts.size());
          auto& cohort = *cohorts[index]; frame.compute = executors[index];
          observe_new = true; const uint64_t start = nanos();
          cohort.scene->update(frame); const uint64_t elapsed = nanos() - start;
          observe_new = false; cohort.times.push_back(elapsed);
        }
        for (unsigned i = 1; i < cohorts.size(); ++i) {
          require(cohorts[i]->memory == cohorts[0]->memory, "Parallel replay changed authoritative or scratch arena bytes");
          require(cohorts[i]->scene->stateHash() == cohorts[1]->scene->stateHash(), "Parallel replay changed state hash");
        }
        for (size_t i = arena_bytes / sizeof(uint32_t); i < cohorts[0]->memory.size(); ++i)
          require(cohorts[0]->memory[i] == 0xa5a5a5a5u, "Scene update exceeded the admitted arena");
        if (step % 16 == 0 || step == 159) {
          RenderContext context{palette, frame.params};
          observe_new = true;
          for (int y = 0; y < kHeight; ++y) cohorts[0]->scene->renderSpan(0, y, kWidth, reference.data() + y * kWidth, context);
          worker.render(*cohorts[3]->scene, context, {0,0,kWidth,kHeight}, parallel.data(), {});
          observe_new = false;
          require(reference == parallel, "Shared simulation/render worker changed RGB565 pixels"); ++exact_renders;
        }
      }
    }
    const unsigned expected = 320u * (corrected ? 25u : 24u);
    require(reverse.calls - before_reverse == expected && shared.calls - before_shared == expected && fallback.calls - before_fallback == expected,
            "A solver stage missed or added a synchronization barrier");
    for (unsigned i = 0; i < cohorts.size(); ++i) reportTiming(preset, corrected, modes[i], cohorts[i]->times);
    std::cout << "{\"check\":\"final_hashes\",\"model\":\"" << (corrected ? "maccormack" : "first-order")
      << "\",\"preset\":" << preset << ",\"state_hash\":\"" << std::hex << cohorts[1]->scene->stateHash()
      << "\",\"frame_hash\":\"" << hashBytes(reference.data(), reference.size() * sizeof(uint16_t))
      << "\"}" << std::dec << '\n';
  }
  require(new_calls.load() == 0, "Update or rendering allocated after worker/scene setup");
  worker.end();
  std::cout << "{\"check\":\"parallel_summary\",\"models\":2,\"presets_per_model\":3,\"lifecycle_seeds\":2,\"updates_per_case\":320,"
    "\"cohorts\":5,\"exact_full_frames\":" << exact_renders << ",\"update_render_new_calls\":0,\"status\":\"PASS\"}\n";
}
} // namespace
int main() {
  try { rawKernels(); phaseClockChecks(); replay(); return 0; }
  catch (const std::exception& error) { observe_new = false; std::cerr << "FAIL: " << error.what() << '\n'; return 1; }
}
