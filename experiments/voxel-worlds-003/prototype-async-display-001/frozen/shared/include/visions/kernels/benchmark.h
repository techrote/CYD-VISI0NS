#pragma once
#include "visions/scene.h"
namespace visions::kernels {
// Includes 1,616 bytes for chronological and sorted timing samples. Aligned
// payload is 57,696 bytes; this reservation also covers input alignment.
constexpr size_t kBenchmarkArenaBytes = 65536;
struct BenchmarkResult {
  const char* id;
  const char* workload;
  const char* equivalence;
  unsigned work_units;
  unsigned repetitions;
  uint64_t median_ns;
  uint64_t p95_ns;
  uint64_t maximum_ns;
  uint64_t output_hash;
  const uint64_t* raw_ns; // callback lifetime only; chronological samples.
};
struct BenchmarkCallbacks {
  void* context;
  uint64_t (*now_ns)(void* context);
  void (*result)(void* context, const BenchmarkResult& result);
  void (*check)(void* context, const char* name, bool pass, double observed, double limit);
  void (*yield)(void* context); // optional; outside timed intervals.
};
// Fresh/reclaimed arena required. No output or allocation inside timing.
// 3..101 repetitions, four warmups, identical input resets. Timer overhead
// and preemption remain included; callback owner must identify its clock.
bool runBenchmark(Arena& arena, const BenchmarkCallbacks& callbacks, unsigned repetitions = 31);
}
