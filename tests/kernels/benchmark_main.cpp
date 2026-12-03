#include "visions/kernels/benchmark.h"
#include <chrono>
#include <cstdio>
#include <vector>

namespace {
uint64_t now(void*) {
  return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
    std::chrono::steady_clock::now().time_since_epoch()).count());
}
void report(void*, const visions::kernels::BenchmarkResult& r) {
  std::printf("{\"kind\":\"kernel_benchmark\",\"scope\":\"HOST_NATIVE\",\"id\":\"%s\",\"workload\":\"%s\",\"equivalence\":\"%s\",\"work_units\":%u,\"repetitions\":%u,\"median_ns\":%llu,\"p95_ns\":%llu,\"maximum_ns\":%llu,\"output_hash\":\"%016llx\",\"raw_ns\":[", r.id, r.workload, r.equivalence, r.work_units, r.repetitions, (unsigned long long)r.median_ns, (unsigned long long)r.p95_ns, (unsigned long long)r.maximum_ns, (unsigned long long)r.output_hash);
  for (unsigned i = 0; i < r.repetitions; ++i) std::printf("%s%llu", i ? "," : "", (unsigned long long)r.raw_ns[i]);
  std::puts("]}");
}
void gate(void*, const char* id, bool pass, double observed, double limit) {
  std::printf("{\"kind\":\"kernel_check\",\"id\":\"%s\",\"pass\":%s,\"observed\":%.12g,\"limit\":%.12g}\n", id, pass ? "true" : "false", observed, limit);
}
}
int main() {
  std::vector<uint8_t> storage(visions::kernels::kBenchmarkArenaBytes);
  visions::Arena arena(storage.data(), storage.size());
  std::puts("{\"kind\":\"kernel_identity\",\"scope\":\"HOST_NATIVE\",\"clock\":\"steady_clock nanoseconds\",\"target_timing\":\"NOT-RUN\",\"warmups\":4}");
  const visions::kernels::BenchmarkCallbacks callbacks{nullptr, now, report, gate, nullptr};
  const bool pass = visions::kernels::runBenchmark(arena, callbacks);
  std::printf("{\"kind\":\"kernel_summary\",\"pass\":%s,\"arena_bytes\":%zu}\n", pass ? "true" : "false", arena.used());
  return pass ? 0 : 1;
}
