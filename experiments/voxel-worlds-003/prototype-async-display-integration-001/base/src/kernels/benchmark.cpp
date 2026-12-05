#include "visions/kernels/benchmark.h"
#include "visions/kernels/math.h"
#include "visions/display/byte_order.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace visions::kernels {
namespace {
constexpr int W = 128, H = 96, Cells = W * H, Strip = 320 * 8, Particles = 512;
constexpr unsigned MaxRepetitions = 101;
struct Workspace {
  uint8_t *in, *out;
  uint32_t *bits, *next_bits;
  uint16_t *colors, *next_colors, *palette;
  int16_t *oscillator, *axis_x, *axis_y;
  Particle* particles;
  float *x, *y, *vx, *vy;
  uint64_t *raw, *sorted;
  bool allocate(Arena& a) {
    in = a.array<uint8_t>(Cells); out = a.array<uint8_t>(Cells);
    bits = a.array<uint32_t>(Cells / 32); next_bits = a.array<uint32_t>(Cells / 32);
    colors = a.array<uint16_t>(Strip); next_colors = a.array<uint16_t>(Strip);
    palette = a.array<uint16_t>(256); oscillator = a.array<int16_t>(320);
    axis_x = a.array<int16_t>(320); axis_y = a.array<int16_t>(8);
    particles = a.array<Particle>(Particles);
    x = a.array<float>(Particles); y = a.array<float>(Particles);
    vx = a.array<float>(Particles); vy = a.array<float>(Particles);
    // Reuse the reclaimed scene arena rather than the command-task stack.
    // Admission and zero initialization precede all gates and timed intervals.
    raw = a.array<uint64_t>(MaxRepetitions);
    sorted = a.array<uint64_t>(MaxRepetitions);
    return !a.failed();
  }
};
enum Case { FloatOsc, LookupOsc, BranchlessOsc, UnrolledOsc, RotateOsc, DirectField, SeparableField,
            DiffuseReference, DiffuseRows, LifeReference, LifeRows, LifePacked,
            DecayReference, DecayLanes, ParticleAoS, ParticleSoA, IndexedExpand,
            BilinearScalar, BilinearCached, SwapScalar, SwapPairs, BlendScalar, BlendLanes, CaseCount };
struct Description { const char* id; const char* workload; const char* equivalence; unsigned units; };
constexpr Description cases[CaseCount] = {
  {"oscillator_float", "320 pixel oscillator", "Q15 double oracle <=1.1 code", 320},
  {"oscillator_lut", "320 pixel oscillator", "Q15 double oracle <=1.1 code", 320},
  {"oscillator_branchless", "320 pixel oscillator", "exact lookup output", 320},
  {"oscillator_unrolled", "320 pixel oscillator", "exact lookup output", 320},
  {"oscillator_rotation", "320 pixel oscillator", "320 sample block <=3 Q15 codes", 320},
  {"field_direct_float", "320x8 three-wave strip", "matched field <=1 intensity code", Strip},
  {"field_separable_lut", "320x8 three-wave strip", "matched field <=1 intensity code", Strip},
  {"diffusion_scalar", "128x96 Jacobi field", "exact byte output", Cells},
  {"diffusion_rows", "128x96 Jacobi field", "exact byte output", Cells},
  {"life_scalar", "128x96 B3/S23 field", "exact cell output", Cells},
  {"life_rolling_columns", "128x96 B3/S23 field", "exact cell output", Cells},
  {"life_native_bits", "128x96 B3/S23 packed field", "exact cells; pack/unpack excluded", Cells},
  {"feedback_scalar", "320x8 RGB565 decay strip", "exact RGB565 output", Strip},
  {"feedback_separated_lanes", "320x8 RGB565 decay strip", "exact RGB565 output", Strip},
  {"particles_aos", "512 particle positions", "exact float output", Particles},
  {"particles_soa", "512 particle positions", "exact float output", Particles},
  {"indexed_expand", "320x8 indexed to RGB565", "exact palette mapping", Strip},
  {"reconstruct_bilinear_scalar", "81x61 to 320x8 intensity strip", "exact byte reconstruction", Strip},
  {"reconstruct_bilinear_cached", "81x61 to 320x8 intensity strip", "exact byte reconstruction", Strip},
  {"rgb565_swap_scalar", "320x8 RGB565 swap; aligned4", "exact independent byte-order oracle", Strip},
  {"rgb565_swap_pairs", "320x8 RGB565 swap; aligned4", "exact independent byte-order oracle", Strip},
  {"rgb565_blend_scalar", "320x8 RGB565/indexed crossfade", "exact channel-rounded alpha91", Strip},
  {"rgb565_blend_lanes", "320x8 RGB565/indexed crossfade", "exact channel-rounded alpha91", Strip}
};
constexpr uint32_t Phase = 0x59a3d0c1u, Step = 43813331u;
void oscillatorFloat(int16_t* output) {
  uint32_t phase = Phase;
  for (int x = 0; x < 320; ++x, phase += Step)
    output[x] = static_cast<int16_t>(std::lround(std::sin(float(phase) * float(kTau / 4294967296.0)) * 32767.0f));
}
void oscillatorRotate(int16_t* output) {
  Rotation rotation; rotation.reset(Phase, Step);
  for (int x = 0; x < 320; ++x)
    output[x] = static_cast<int16_t>(std::lround(std::max(-32767.0f, std::min(32767.0f, rotation.next() * 32767.0f))));
}
constexpr uint32_t SX = 45197137u, SY = 67108864u, SD = 23488102u;
void fieldDirect(Workspace& w) {
  constexpr float factor = float(kTau / 4294967296.0);
  for (int y = 0; y < 8; ++y) for (int x = 0; x < 320; ++x) {
    const float a = std::sin(float(uint32_t(x) * SX + Phase) * factor);
    const float b = std::sin(float(uint32_t(y) * SY - Phase) * factor);
    const float c = std::sin(float(uint32_t(x + y) * SD + Phase * 2u) * factor);
    w.out[y * 320 + x] = saturate8(128 + static_cast<int>((a + b + c) * 32767.0f) / 768);
  }
}
void fieldSeparable(Workspace& w) {
  sineLineUnrolled(w.axis_x, 320, Phase, SX); sineLineUnrolled(w.axis_y, 8, 0u - Phase, SY);
  for (int y = 0; y < 8; ++y) {
    uint32_t diagonal = uint32_t(y) * SD + Phase * 2u;
    for (int x = 0; x < 320; ++x, diagonal += SD)
      w.out[y * 320 + x] = saturate8(128 + (w.axis_x[x] + w.axis_y[y] + sineQ15(diagonal)) / 768);
  }
}
void seedInput(Workspace& w, Case which) {
  uint32_t rng = 0x71ad2e6bu;
  const bool binary = which == LifeReference || which == LifeRows || which == LifePacked;
  for (int i = 0; i < Cells; ++i) w.in[i] = static_cast<uint8_t>(random32(rng) & (binary ? 1u : 255u));
  if (binary) packLife32(w.in, w.bits, W, H);
  for (int i = 0; i < Strip; ++i) w.colors[i] = static_cast<uint16_t>(random32(rng));
  for (unsigned i = 0; i < 256; ++i) w.palette[i] = rgb565(i, 255 - i, (i * 5) & 255u);
}
void resetParticles(Workspace& w) {
  for (int i = 0; i < Particles; ++i) {
    w.x[i] = float(i % 32) * 0.03125f; w.y[i] = float(i / 32) * 0.0625f;
    w.vx[i] = float(i % 7 - 3) * 0.125f; w.vy[i] = float(i % 11 - 5) * 0.0625f;
    w.particles[i] = {w.x[i], w.y[i], w.vx[i], w.vy[i]};
  }
}
void resetIteration(Workspace& w, Case which) {
  if (which == ParticleAoS || which == ParticleSoA) resetParticles(w);
  if (which == SwapScalar || which == SwapPairs) std::memcpy(w.next_colors, w.colors, Strip * sizeof(uint16_t));
}
void execute(Workspace& w, Case which) {
  switch (which) {
    case FloatOsc: oscillatorFloat(w.oscillator); break;
    case LookupOsc: sineLineLookup(w.oscillator, 320, Phase, Step); break;
    case BranchlessOsc: sineLineBranchless(w.oscillator, 320, Phase, Step); break;
    case UnrolledOsc: sineLineUnrolled(w.oscillator, 320, Phase, Step); break;
    case RotateOsc: oscillatorRotate(w.oscillator); break;
    case DirectField: fieldDirect(w); break;
    case SeparableField: fieldSeparable(w); break;
    case DiffuseReference: diffuse8Reference(w.in, w.out, W, H); break;
    case DiffuseRows: diffuse8Rows(w.in, w.out, W, H); break;
    case LifeReference: life8Reference(w.in, w.out, W, H); break;
    case LifeRows: life8Rows(w.in, w.out, W, H); break;
    case LifePacked: lifePacked32(w.bits, w.next_bits, W / 32, H); break;
    case DecayReference: decay565Reference(w.colors, w.next_colors, Strip, 239); break;
    case DecayLanes: decay565Packed(w.colors, w.next_colors, Strip, 239); break;
    case ParticleAoS: advectAoS(w.particles, Particles, 1.0f / 60.0f); break;
    case ParticleSoA: advectSoA(w.x, w.y, w.vx, w.vy, Particles, 1.0f / 60.0f); break;
    case IndexedExpand: paletteExpand(w.in, w.next_colors, Strip, w.palette); break;
    case BilinearScalar:
      for (int y = 0; y < 8; ++y) for (int x = 0; x < 320; ++x)
        w.out[y * 320 + x] = bilinear8(w.in, 81, 61, x * 64, (y + 80) * 64);
      break;
    case BilinearCached:
      for (int y = 0; y < 8; ++y) {
        Bilinear8Row row(w.in, 81, 61, (y + 80) * 64);
        for (int x = 0; x < 320; ++x) w.out[y * 320 + x] = row.sample(x * 64);
      }
      break;
    case SwapScalar: display::swapRgb565Scalar(w.next_colors, Strip); break;
    case SwapPairs: display::swapRgb565Pairs(w.next_colors, Strip); break;
    case BlendScalar:
      for (int i = 0; i < Strip; ++i) w.next_colors[i] = blend565(w.colors[i], w.palette[w.in[i]], 91);
      break;
    case BlendLanes:
      for (int i = 0; i < Strip; ++i) w.next_colors[i] = blend565Packed(w.colors[i], w.palette[w.in[i]], 91);
      break;
    default: break;
  }
}
uint64_t outputHash(const Workspace& w, Case which) {
  if (which <= RotateOsc) return hashBytes(w.oscillator, 320 * sizeof(int16_t));
  if (which <= SeparableField) return hashBytes(w.out, Strip);
  if (which == BilinearScalar || which == BilinearCached) return hashBytes(w.out, Strip);
  if (which <= LifeRows) return hashBytes(w.out, Cells);
  if (which == LifePacked) return hashBytes(w.next_bits, Cells / 8);
  if (which == ParticleAoS) return hashBytes(w.particles, Particles * sizeof(Particle));
  if (which == ParticleSoA) return hashBytes(w.y, Particles * sizeof(float), hashBytes(w.x, Particles * sizeof(float)));
  return hashBytes(w.next_colors, Strip * sizeof(uint16_t));
}
} // namespace

bool runBenchmark(Arena& arena, const BenchmarkCallbacks& cb, unsigned repetitions) {
  if (!cb.now_ns) return false;
  Workspace w{};
  if (!w.allocate(arena)) {
    if (cb.check) cb.check(cb.context, "kernel_workspace", false, double(arena.capacity()), double(kBenchmarkArenaBytes));
    return false;
  }
  bool valid = true;
  const auto gate = [&](const char* id, bool pass, double value, double limit) {
    valid &= pass;
    if (cb.check) cb.check(cb.context, id, pass, value, limit);
  };
  double oscillator_error = 0;
  for (Case which : {FloatOsc, LookupOsc, BranchlessOsc, UnrolledOsc, RotateOsc}) {
    execute(w, which);
    double error = 0; uint32_t phase = Phase;
    for (int x = 0; x < 320; ++x, phase += Step) {
      const double reference = std::sin(double(phase) * (kTau / 4294967296.0)) * 32767.0;
      error = std::max(error, std::abs(double(w.oscillator[x]) - reference));
    }
    const double limit = which == RotateOsc ? 3.0 : 1.1;
    gate(cases[which].id, error <= limit, error, limit);
    oscillator_error = std::max(oscillator_error, error);
  }
  (void)oscillator_error;
  fieldDirect(w); std::memcpy(w.in, w.out, Strip); fieldSeparable(w);
  int field_error = 0;
  for (int i = 0; i < Strip; ++i) field_error = std::max(field_error, std::abs(int(w.in[i]) - int(w.out[i])));
  gate("matched_spatial_field", field_error <= 1, field_error, 1);
  seedInput(w, DiffuseReference); execute(w, DiffuseReference);
  const uint64_t diffuse_hash = outputHash(w, DiffuseReference);
  execute(w, DiffuseRows);
  gate("matched_diffusion", diffuse_hash == outputHash(w, DiffuseRows), diffuse_hash != outputHash(w, DiffuseRows), 0);
  seedInput(w, LifeReference); execute(w, LifeReference);
  const uint64_t life_hash = outputHash(w, LifeReference);
  execute(w, LifeRows);
  gate("matched_life_rows", life_hash == outputHash(w, LifeRows), life_hash != outputHash(w, LifeRows), 0);
  execute(w, LifePacked); unpackLife32(w.next_bits, w.out, W, H);
  gate("matched_life_native_bits", life_hash == hashBytes(w.out, Cells), life_hash != hashBytes(w.out, Cells), 0);
  seedInput(w, DecayReference); execute(w, DecayReference);
  const uint64_t decay_hash = outputHash(w, DecayReference);
  execute(w, DecayLanes);
  gate("matched_rgb565_decay", decay_hash == outputHash(w, DecayLanes), decay_hash != outputHash(w, DecayLanes), 0);
  resetParticles(w); execute(w, ParticleAoS); execute(w, ParticleSoA);
  bool particles_equal = true;
  for (int i = 0; i < Particles; ++i) particles_equal &= w.particles[i].x == w.x[i] && w.particles[i].y == w.y[i];
  gate("matched_particle_layout", particles_equal, !particles_equal, 0);
  seedInput(w, BilinearScalar); execute(w, BilinearScalar);
  const uint64_t reconstruction_hash = outputHash(w, BilinearScalar);
  execute(w, BilinearCached);
  gate("matched_bilinear_reconstruction", reconstruction_hash == outputHash(w, BilinearCached), reconstruction_hash != outputHash(w, BilinearCached), 0);
  seedInput(w, SwapScalar); resetIteration(w, SwapScalar); execute(w, SwapScalar);
  bool swap_oracle = true;
  for (int i = 0; i < Strip; ++i)
    swap_oracle &= w.next_colors[i] == static_cast<uint16_t>((w.colors[i] >> 8) | (w.colors[i] << 8));
  const uint64_t swap_hash = outputHash(w, SwapScalar);
  resetIteration(w, SwapPairs); execute(w, SwapPairs);
  for (int i = 0; i < Strip; ++i)
    swap_oracle &= w.next_colors[i] == static_cast<uint16_t>((w.colors[i] >> 8) | (w.colors[i] << 8));
  const bool swaps_equal = swap_oracle && swap_hash == outputHash(w, SwapPairs);
  gate("matched_rgb565_swap", swaps_equal, !swaps_equal, 0);
  seedInput(w, BlendScalar); execute(w, BlendScalar);
  const uint64_t blend_hash = outputHash(w, BlendScalar);
  execute(w, BlendLanes);
  bool blend_exact = blend_hash == outputHash(w, BlendLanes);
  for (int i = 0; i < Strip; ++i) blend_exact &= w.next_colors[i] == blend565(w.colors[i], w.palette[w.in[i]], 91);
  gate("matched_rgb565_blend", blend_exact, !blend_exact, 0);
  if (!valid) return false;
  repetitions = std::max(3u, std::min(MaxRepetitions, repetitions));
  for (unsigned id = 0; id < CaseCount; ++id) {
    const Case which = static_cast<Case>(id);
    seedInput(w, which);
    for (unsigned warm = 0; warm < 4; ++warm) {
      resetIteration(w, which);
      execute(w, which);
      if (cb.yield) cb.yield(cb.context);
    }
    uint64_t hash = 0;
    for (unsigned repetition = 0; repetition < repetitions; ++repetition) {
      resetIteration(w, which);
      const uint64_t begin = cb.now_ns(cb.context);
      execute(w, which);
      const uint64_t end = cb.now_ns(cb.context);
      if (end < begin) { gate("monotonic_benchmark_clock", false, 1, 0); return false; }
      w.raw[repetition] = end - begin;
      // Observing the output after each interval prevents dead-code elimination.
      // Hashing, reset, callbacks and yielding are excluded from reported costs.
      hash = outputHash(w, which);
      if (cb.yield) cb.yield(cb.context);
    }
    std::copy_n(w.raw, repetitions, w.sorted);
    std::sort(w.sorted, w.sorted + repetitions);
    const unsigned p95 = (repetitions * 95u + 99u) / 100u - 1u;
    const BenchmarkResult result{cases[id].id, cases[id].workload, cases[id].equivalence, cases[id].units,
      repetitions, w.sorted[repetitions / 2], w.sorted[p95], w.sorted[repetitions - 1], hash, w.raw};
    if (cb.result) cb.result(cb.context, result);
  }
  return true;
}
} // namespace visions::kernels
