#include "visions/kernels/math.h"
#include "visions/kernels/fractal.h"
#include "visions/kernels/benchmark.h"
#include "visions/population/reaction_diffusion.h"
#include "visions/scene.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <vector>

namespace {
unsigned checks = 0, failures = 0;
void check(bool pass, const char* name) {
  ++checks;
  if (!pass) { ++failures; std::fprintf(stderr, "FAIL %s\n", name); }
}
using namespace visions;
using namespace visions::kernels;

void oscillatorTests() {
  bool table_ok = true;
  for (unsigned i = 0; i < 1024; ++i)
    table_ok &= sineTable[i] == std::lround(std::sin(kTau * i / 1024.0) * 32767.0);
  check(table_ok, "literal sine table matches independent double oracle");
  double maximum = 0, squared = 0, nearest = 0;
  uint32_t rng = 0x91e10da5u;
  for (unsigned i = 0; i < 262144; ++i) {
    const uint32_t phase = i < 65536 ? i * 65536u : random32(rng);
    const double reference = std::sin(double(phase) * (kTau / 4294967296.0)) * 32767.0;
    const double error = sineQ15(phase) - reference;
    maximum = std::max(maximum, std::abs(error)); squared += error * error;
    nearest = std::max(nearest, std::abs(sineNearest(phase) - reference));
  }
  check(maximum <= 1.1, "interpolated Q15 sine max error <=1.1 code");
  check(nearest <= 202.1, "nearest sine explicit approximation bound");
  bool branchless_exact = true;
  // Exhaust all 1024 intervals and all 65536 interpolation fractions. Lower
  // six phase bits are deliberately ignored by both implementations.
  for (uint32_t i = 0; i < 1024; ++i) for (uint32_t fraction = 0; fraction < 65536; ++fraction) {
    const uint32_t phase = (i << 22) | (fraction << 6);
    branchless_exact &= sineQ15(phase) == sineQ15Branchless(phase);
  }
  check(branchless_exact, "all 67108864 Q15 interpolation inputs match branchless arithmetic");
  std::printf("QUALITY sine_q15 max_codes=%.9g rmse_codes=%.9g nearest_max_codes=%.9g\n", maximum, std::sqrt(squared / 262144), nearest);
  int16_t lookup[323], unrolled[323];
  for (unsigned n = 0; n <= 323; ++n) {
    sineLineLookup(lookup, n, 0xffffffe1u, 4278190097u);
    sineLineUnrolled(unrolled, n, 0xffffffe1u, 4278190097u);
    check(std::memcmp(lookup, unrolled, n * sizeof(int16_t)) == 0, "unrolled oscillator exact including tails and wrap");
  }
  double rotation_error = 0, norm_error = 0;
  for (unsigned trial = 0; trial < 4096; ++trial) {
    const uint32_t start = random32(rng), step = random32(rng);
    Rotation rotation; rotation.reset(start, step);
    uint32_t phase = start;
    for (unsigned x = 0; x < 320; ++x, phase += step) {
      const double ref = std::sin(double(phase) * (kTau / 4294967296.0));
      rotation_error = std::max(rotation_error, std::abs(double(rotation.next()) - ref));
      norm_error = std::max(norm_error, std::abs(double(rotation.cosine) * rotation.cosine + double(rotation.sine) * rotation.sine - 1.0));
    }
  }
  check(rotation_error < 3e-5, "recursive rotation 320 sample max absolute error");
  check(norm_error < 4e-5, "recursive rotation 320 sample norm drift");
  std::printf("QUALITY rotation_320 max_abs=%.9g max_norm_error=%.9g\n", rotation_error, norm_error);
  check(phaseFromTurns(0.25) == 0x40000000u && phaseFromTurns(-0.25) == 0xc0000000u, "signed turn conversion");
  check(phaseFromTurns(std::numeric_limits<double>::quiet_NaN()) == 0, "nonfinite turn conversion");
  check(phaseFromTurns(-1e-100) == UINT32_MAX, "sub-ulp negative turn conversion bounded");
}
void pixelTests() {
  bool colors = true, blends = true;
  for (unsigned gain = 0; gain <= 256; ++gain) for (unsigned c = 0; c < 65536; ++c) {
    if (scale565(static_cast<uint16_t>(c), gain) != scale565Reference(static_cast<uint16_t>(c), gain)) colors = false;
    const uint16_t second = static_cast<uint16_t>(c * 40503u + 0x934bu);
    const unsigned alpha = std::min(255u, gain);
    blends &= blend565Packed(static_cast<uint16_t>(c), second, alpha) == blend565(static_cast<uint16_t>(c), second, alpha);
  }
  check(colors, "all 65536 RGB565 colors at all 257 Q8 gains exactly match channel oracle");
  check(blends, "all RGB565 inputs and alpha values with permuted full-color partners match packed blend exactly");
  check(blend565(0x1234, 0x9876, 0) == 0x1234 && blend565(0x1234, 0x9876, 255) == 0x9876, "blend endpoints");
  uint32_t rng = 0x6789u;
  bool interpolation = true, cached_interpolation = true;
  for (const int w : {1, 2, 3, 17, 81}) for (const int h : {1, 2, 3, 11, 61}) {
    std::vector<uint8_t> field(w * h);
    for (auto& pixel : field) pixel = static_cast<uint8_t>(random32(rng));
    for (int i = 0; i < 4000; ++i) {
      const int x = static_cast<int>(random32(rng) % (w * 512 + 1)) - w * 128;
      const int y = static_cast<int>(random32(rng) % (h * 512 + 1)) - h * 128;
      interpolation &= bilinear8(field.data(), w, h, x, y) == bilinear8Reference(field.data(), w, h, x, y);
    }
    for (int row = -1; row <= h; ++row) {
      const int y = row * 256 + 111;
      Bilinear8Row cached(field.data(), w, h, y);
      for (int x = -512; x < (w + 2) * 256; x += 17)
        cached_interpolation &= cached.sample(x) == bilinear8Reference(field.data(), w, h, x, y);
      for (int i = 0; i < 64; ++i) {
        const int x = static_cast<int>(random32(rng) % (w * 512 + 1)) - w * 128;
        cached_interpolation &= cached.sample(x) == bilinear8Reference(field.data(), w, h, x, y);
      }
    }
  }
  check(interpolation, "fixed bilinear agrees exactly with double oracle including exterior and degenerate axes");
  check(cached_interpolation, "column-cached bilinear exactly matches double oracle for sequential and arbitrary coordinates");
  double correction_error = 0;
  for (unsigned i = 0; i <= 131072; ++i) {
    const float magnitude = 4.0f + 28.0f * float(i) / 131072.0f;
    const double reference = 256.0 * (2.0 - std::log2(std::log2(double(magnitude))));
    correction_error = std::max(correction_error, std::abs(escapeCorrectionQ8(magnitude) - reference));
  }
  check(correction_error <= 1.5, "escape smoothing LUT <=1.5 Q8 codes from log-log oracle");
  check(escapeCorrectionQ8(-1.0f) == escapeCorrectionQ8(4.0f) && escapeCorrectionQ8(100.0f) == escapeCorrectionQ8(32.0f), "escape correction exterior clamps");
  std::printf("QUALITY fractal_loglog max_q8_codes=%.9g max_iterations=%.9g\n", correction_error, correction_error / 256);
}
void cellularTests() {
  uint32_t rng = 0x99aabbccu;
  bool diffusion = true, life = true, bit_life = true;
  for (const int w : {1, 2, 3, 5, 32, 64, 96}) for (const int h : {1, 2, 3, 9, 33}) {
    std::vector<uint8_t> a(w * h), b(w * h), c(w * h);
    for (auto& value : a) value = static_cast<uint8_t>(random32(rng));
    for (int t = 0; t < 10; ++t) {
      diffuse8Reference(a.data(), b.data(), w, h); diffuse8Rows(a.data(), c.data(), w, h);
      diffusion &= b == c; a.swap(b);
    }
    for (auto& value : a) value = static_cast<uint8_t>(random32(rng) & 1u);
    std::vector<uint32_t> packed(w * h / 32), next(w * h / 32);
    if (w % 32 == 0) packLife32(a.data(), packed.data(), w, h);
    for (int t = 0; t < 30; ++t) {
      life8Reference(a.data(), b.data(), w, h); life8Rows(a.data(), c.data(), w, h);
      life &= b == c;
      if (w % 32 == 0) {
        lifePacked32(packed.data(), next.data(), w / 32, h); unpackLife32(next.data(), c.data(), w, h);
        bit_life &= b == c; packed.swap(next);
      }
      a.swap(b);
    }
  }
  check(diffusion, "row diffusion matches oracle over multi-step and boundary cohorts");
  check(life, "rolling cellular columns match scalar oracle");
  check(bit_life, "native bit-plane Life matches byte oracle across word boundaries");
  uint8_t glider[64 * 8] = {}; glider[1] = glider[64 + 2] = glider[128] = glider[129] = glider[130] = 1;
  uint8_t reference[64 * 8] = {}, unpacked[64 * 8] = {};
  uint32_t packed[16] = {}, next[16] = {};
  packLife32(glider, packed, 64, 8); lifePacked32(packed, next, 2, 8);
  life8Reference(glider, reference, 64, 8); unpackLife32(next, unpacked, 64, 8);
  check(std::memcmp(reference, unpacked, sizeof(reference)) == 0, "known glider boundary fixture");
}
void particleTests() {
  Particle aos[257]; float x[257], y[257], vx[257], vy[257];
  uint32_t rng = 9;
  for (unsigned i = 0; i < 257; ++i) {
    x[i] = float(int(random32(rng) % 4096) - 2048) / 256;
    y[i] = float(int(random32(rng) % 4096) - 2048) / 256;
    vx[i] = float(int(random32(rng) % 4096) - 2048) / 1024;
    vy[i] = float(int(random32(rng) % 4096) - 2048) / 1024;
    aos[i] = {x[i], y[i], vx[i], vy[i]};
  }
  bool exact = true;
  for (unsigned step = 0; step < 600; ++step) {
    advectAoS(aos, 257, 1.0f / 60); advectSoA(x, y, vx, vy, 257, 1.0f / 60);
    for (unsigned i = 0; i < 257; ++i) exact &= aos[i].x == x[i] && aos[i].y == y[i];
  }
  check(exact, "AoS and SoA particle updates match 600-step replay");
}

void juliaTests() {
  uint64_t samples = 0, iteration_differences = 0, classification_differences = 0;
  unsigned maximum_iteration_error = 0;
  bool finite = true;
  constexpr float real_c[3] = {-0.745f, -0.4f, -0.785f};
  constexpr float imag_c[3] = {0.186f, 0.603f, 0.148f};
  for (unsigned preset = 0; preset < 3; ++preset) for (const float scale : {0.58f, 1.17f, 1.76f})
  for (const float offset : {-0.012f, 0.0f, 0.012f}) {
    const float cr = real_c[preset] + offset, ci = imag_c[preset] - offset;
    for (int y = 0; y < 120; ++y) for (int x = 0; x < 160; ++x) {
      const float zr = ((float(x) + 0.5f) / 160.0f * 2.0f - 1.0f) * scale * (4.0f / 3.0f);
      const float zi = ((float(y) + 0.5f) / 120.0f * 2.0f - 1.0f) * scale;
      const auto actual = juliaFloat(zr, zi, cr, ci, 96);
      double r = zr, i = zi;
      unsigned reference = 0;
      for (; reference < 96; ++reference) {
        if (r * r + i * i > 4.0) break;
        const double real_next = r * r - i * i + double(cr);
        i = 2.0 * r * i + double(ci); r = real_next;
      }
      ++samples;
      iteration_differences += actual.iterations != reference;
      classification_differences += (actual.iterations == 96) != (reference == 96);
      maximum_iteration_error = std::max(maximum_iteration_error, static_cast<unsigned>(std::abs(int(actual.iterations) - int(reference))));
      finite &= std::isfinite(actual.orbit_trap) && std::isfinite(actual.magnitude_squared);
    }
  }
  check(finite, "Julia float iteration has bounded finite orbit state");
  check(double(classification_differences) / samples < 0.01, "Julia float/double classification disagreement below1percent in declared visual cohort");
  std::printf("QUALITY julia_float samples=%llu escape_iteration_disagreements=%llu interior_classification_disagreements=%llu max_iteration_error=%u\n", (unsigned long long)samples, (unsigned long long)iteration_differences, (unsigned long long)classification_differences, maximum_iteration_error);
}

void grayScottDouble(const double* u, const double* v, double* next_u, double* next_v,
                     int width, int height, double feed, double kill, int diffusion_q8 = 256) {
  for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
    double lu = 0, lv = 0;
    for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
      const double weight = !dx && !dy ? -1.0 : (!dx || !dy ? 0.2 : 0.05);
      const int at = ((y + dy + height) % height) * width + (x + dx + width) % width;
      lu += weight * u[at]; lv += weight * v[at];
    }
    const int i = y * width + x;
    const double reaction = u[i] * v[i] * v[i];
    next_u[i] = std::max(0.0, std::min(1.0, u[i] + lu * diffusion_q8 / 256.0 - reaction + feed * (1 - u[i])));
    next_v[i] = std::max(0.0, std::min(1.0, v[i] + lv * diffusion_q8 / 512.0 + reaction - (feed + kill) * v[i]));
  }
}
void grayScottIntegerOracle(const uint16_t* u, const uint16_t* v, uint16_t* next_u, uint16_t* next_v,
                            int width, int height, int feed, int kill, int diffusion_q8 = 256) {
  for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
    int64_t lu = 0, lv = 0;
    for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
      const int weight = !dx && !dy ? -20 : (!dx || !dy ? 4 : 1);
      const int at = ((y + dy + height) % height) * width + (x + dx + width) % width;
      lu += int64_t(weight) * u[at]; lv += int64_t(weight) * v[at];
    }
    const int i = y * width + x;
    const int64_t reaction = (int64_t(u[i]) * v[i] / 4096) * v[i] / 4096;
    const int64_t a = u[i] + (lu / 20) * diffusion_q8 / 256 - reaction + int64_t(feed) * (4096 - u[i]) / 4096;
    const int64_t b = v[i] + (lv / 20) * diffusion_q8 / 512 + reaction - int64_t(feed + kill) * v[i] / 4096;
    next_u[i] = static_cast<uint16_t>(std::max(int64_t(0), std::min(int64_t(4096), a)));
    next_v[i] = static_cast<uint16_t>(std::max(int64_t(0), std::min(int64_t(4096), b)));
  }
}
void reactionDiffusionTests() {
  uint32_t rng = 0x47524159u;
  bool integer_exact = true;
  double one_step_error = 0;
  for (const int w : {1, 2, 7, 32}) for (const int h : {1, 2, 9, 24}) {
    const int n = w * h;
    std::vector<uint16_t> u(n), v(n), next_u(n), next_v(n), oracle_u(n), oracle_v(n);
    std::vector<double> du(n), dv(n), out_u(n), out_v(n);
    for (const int diffusion : {0, 96, 128, 256}) for (const int feed : {0, 58, 143, 195, 4096}) for (const int kill : {0, 202, 266, 288, 4096}) {
      for (int i = 0; i < n; ++i) {
        u[i] = static_cast<uint16_t>(random32(rng) % 4097u); v[i] = static_cast<uint16_t>(random32(rng) % 4097u);
        du[i] = double(u[i]) / 4096; dv[i] = double(v[i]) / 4096;
      }
      population::grayScottQ12(u.data(), v.data(), next_u.data(), next_v.data(), w, h, feed, kill, diffusion);
      grayScottIntegerOracle(u.data(), v.data(), oracle_u.data(), oracle_v.data(), w, h, feed, kill, diffusion);
      grayScottDouble(du.data(), dv.data(), out_u.data(), out_v.data(), w, h, double(feed) / 4096, double(kill) / 4096, diffusion);
      integer_exact &= next_u == oracle_u && next_v == oracle_v;
      for (int i = 0; i < n; ++i) {
        one_step_error = std::max(one_step_error, std::abs(double(next_u[i]) - out_u[i] * 4096));
        one_step_error = std::max(one_step_error, std::abs(double(next_v[i]) - out_v[i] * 4096));
      }
    }
  }
  check(integer_exact, "Gray-Scott optimized implementation agrees with independent int64 periodic-stencil oracle");
  check(one_step_error < 5.0, "Gray-Scott one-step Q12 error <5 concentration codes vs double");
  std::printf("QUALITY gray_scott_one_step max_q12_codes=%.9g max_concentration_error=%.9g\n", one_step_error, one_step_error / 4096);
  constexpr int w = 64, h = 48, n = w * h;
  for (const int diffusion : {96, 128, 256}) {
  rng = 0x724159ebu;
  std::vector<uint16_t> u(n, 4096), v(n, 0), next_u(n), next_v(n);
  for (int spot = 0; spot < 6; ++spot) {
    const int cx = 8 + int(random32(rng) % 48), cy = 8 + int(random32(rng) % 32);
    for (int y = -4; y <= 4; ++y) for (int x = -4; x <= 4; ++x) if (x * x + y * y <= 16) {
      const int i = (cy + y) * w + cx + x;
      u[i] = static_cast<uint16_t>(1900 + random32(rng) % 300);
      v[i] = static_cast<uint16_t>(1200 + random32(rng) % 400);
    }
  }
  std::vector<double> du(n), dv(n), out_u(n), out_v(n);
  for (int i = 0; i < n; ++i) { du[i] = double(u[i]) / 4096; dv[i] = double(v[i]) / 4096; }
  bool bounded = true;
  for (int step = 1; step <= 5000; ++step) {
    population::grayScottQ12(u.data(), v.data(), next_u.data(), next_v.data(), w, h, 143, 254, diffusion);
    grayScottDouble(du.data(), dv.data(), out_u.data(), out_v.data(), w, h, 143.0 / 4096, 254.0 / 4096, diffusion);
    u.swap(next_u); v.swap(next_v); du.swap(out_u); dv.swap(out_v);
    for (int i = 0; i < n; ++i) bounded &= u[i] <= 4096 && v[i] <= 4096 && std::isfinite(du[i]) && std::isfinite(dv[i]);
    if (step == 1 || step == 10 || step == 100 || step == 1000 || step == 5000) {
      double squared = 0, maximum = 0, mean_q = 0, mean_d = 0;
      unsigned area_q = 0, area_d = 0;
      for (int i = 0; i < n; ++i) {
        const double a = double(u[i]) / 4096 - du[i], b = double(v[i]) / 4096 - dv[i];
        squared += a * a + b * b; maximum = std::max(maximum, std::max(std::abs(a), std::abs(b)));
        mean_q += double(v[i]) / 4096; mean_d += dv[i]; area_q += v[i] > 409; area_d += dv[i] > 0.1;
      }
      std::printf("QUALITY gray_scott_trajectory diffusion_q8=%d steps=%d rms_concentration=%.9g max_concentration=%.9g mean_v_q12=%.9g mean_v_double=%.9g area_v_above_0_1_q12=%u area_double=%u\n", diffusion, step, std::sqrt(squared / (2 * n)), maximum, mean_q / n, mean_d / n, area_q, area_d);
    }
  }
  check(bounded, "5000-step Gray-Scott bounded finite concentrations");
  }
  // Nonlinear trajectory divergence is reported, not mislabeled equivalence.
}

void sceneTests() {
  size_t count = 0; const auto* infos = kernelSceneInfo(count);
  check(count == 5, "five distinct kernel scene registrations");
  check(createKernelScene(count) == nullptr, "invalid kernel scene index");
  Palette palette;
  for (unsigned i = 0; i < 256; ++i) palette.colors[i] = rgb565(i, (i * 3) & 255, 255 - i);
  for (size_t scene_index = 0; scene_index < count; ++scene_index) {
    uint64_t preset_hashes[3] = {};
    for (unsigned preset = 0; preset < kPresetCount; ++preset) {
      std::vector<uint8_t> storage(infos[scene_index].state_bytes), other_storage(infos[scene_index].state_bytes);
      Arena arena(storage.data(), storage.size()), other(other_storage.data(), other_storage.size());
      std::unique_ptr<Scene> scene(createKernelScene(scene_index)), replay(createKernelScene(scene_index));
      check(scene && replay, "scene factory allocation");
      const uint32_t seed = infos[scene_index].default_seed;
      check(scene->init(arena, seed, preset), "scene fits declared memory budget");
      check(replay->init(other, seed, preset), "replay fits declared memory budget");
      FrameContext frame;
      for (unsigned t = 0; t < 180; ++t) {
        frame.frame = t; frame.time_ms = t * 1000u / 60u;
        scene->update(frame); replay->update(frame);
      }
      check(scene->stateHash() == replay->stateHash(), "fixed-seed simulation exact replay");
      std::vector<uint16_t> output(kWidth * kHeight), split(kWidth * kHeight);
      const uint64_t before = scene->stateHash();
      RenderContext render{palette, {0.5f, 0.5f}};
      for (int y = 0; y < kHeight; ++y) {
        scene->renderSpan(0, y, kWidth, output.data() + y * kWidth, render);
        for (int x = 0; x < kWidth; x += 37)
          scene->renderSpan(x, y, std::min(37, kWidth - x), split.data() + y * kWidth + x, render);
      }
      check(output == split, "arbitrary split span rendering exact");
      check(before == scene->stateHash(), "rendering does not mutate state");
      preset_hashes[preset] = hashBytes(output.data(), output.size() * sizeof(uint16_t));
      auto sorted = output; std::sort(sorted.begin(), sorted.end());
      check(std::unique(sorted.begin(), sorted.end()) - sorted.begin() >= 32, "nontrivial visual color population");
      std::printf("SCENE %s preset=%u arena_bytes=%zu frame_hash=%016llx state_hash=%016llx\n", infos[scene_index].id, preset, arena.used(), (unsigned long long)preset_hashes[preset], (unsigned long long)scene->stateHash());
      for (const float value : {0.0f, 1.0f, std::numeric_limits<float>::quiet_NaN()}) {
        frame.params = {value, value};
        for (unsigned n = 0; n < 20; ++n) scene->update(frame);
        scene->renderSpan(0, 239, kWidth, output.data(), render);
      }
    }
    check(preset_hashes[0] != preset_hashes[1] && preset_hashes[0] != preset_hashes[2] && preset_hashes[1] != preset_hashes[2], "each preset has distinct visual output");
    std::vector<uint8_t> reusable_storage(infos[scene_index].state_bytes), fresh_storage(infos[scene_index].state_bytes);
    Arena reusable_arena(reusable_storage.data(), reusable_storage.size()), fresh_arena(fresh_storage.data(), fresh_storage.size());
    std::unique_ptr<Scene> reusable(createKernelScene(scene_index)), fresh(createKernelScene(scene_index));
    check(reusable->init(reusable_arena, 0x12345678u, 1), "reused lifecycle fixture initializes");
    reusable_arena.reset();
    check(reusable->init(reusable_arena, infos[scene_index].default_seed, 0), "scene supports clean arena reinitialization");
    check(fresh->init(fresh_arena, infos[scene_index].default_seed, 0), "fresh lifecycle fixture initializes");
    check(reusable->stateHash() == fresh->stateHash(), "reinit clears previous preset state completely");
    std::unique_ptr<Scene> failure(createKernelScene(scene_index));
    Arena none(nullptr, 0);
    check(!failure->init(none, infos[scene_index].default_seed, 0), "scene rejects unavailable arena");
    uint8_t tiny[8]; Arena tiny_arena(tiny, sizeof(tiny));
    check(!failure->init(tiny_arena, 0, 3), "scene rejects invalid preset");
  }
}

void phaseWrapTests() {
  size_t count = 0; const SceneInfo* infos = kernelSceneInfo(count);
  Palette grayscale;
  for (unsigned i = 0; i < 256; ++i) grayscale.colors[i] = rgb565(i, i, i);
  const RenderContext render{grayscale, {0.5f, 0.5f}};
  std::vector<uint16_t> before(kWidth * kHeight), after(kWidth * kHeight);
  for (size_t index = 0; index < count; ++index) for (unsigned preset = 0; preset < kPresetCount; ++preset) {
    std::vector<uint8_t> memory(infos[index].state_bytes);
    Arena arena(memory.data(), memory.size());
    std::unique_ptr<Scene> scene(createKernelScene(index));
    check(scene->init(arena, 0xfffffff0u, preset), "phase wrap fixture initializes");
    for (int y = 0; y < kHeight; ++y) scene->renderSpan(0, y, kWidth, before.data() + y * kWidth, render);
    FrameContext frame; scene->update(frame);
    for (int y = 0; y < kHeight; ++y) scene->renderSpan(0, y, kWidth, after.data() + y * kWidth, render);
    uint64_t total = 0; int maximum = 0;
    for (size_t i = 0; i < before.size(); ++i) {
      const int difference = std::abs(int((before[i] >> 5) & 63u) - int((after[i] >> 5) & 63u));
      total += static_cast<unsigned>(difference); maximum = std::max(maximum, difference);
    }
    const double mean = double(total) / before.size();
    check(mean < 3.0, "phase rollover has no global visual jump at nominal 60Hz step");
    std::printf("QUALITY phase_wrap scene=%s preset=%u mean_green_codes=%.9g max_green_codes=%d\n", infos[index].id, preset, mean, maximum);
  }
}

void interferenceReferenceTests() {
  size_t count = 0; const SceneInfo* infos = kernelSceneInfo(count);
  Palette identity; for (unsigned i = 0; i < 256; ++i) identity.colors[i] = static_cast<uint16_t>(i);
  std::vector<uint16_t> image(kWidth * kHeight);
  std::vector<uint8_t> reference_image(kWidth * kHeight), actual_image(kWidth * kHeight);
  std::vector<uint8_t> nonlinear_image(kWidth * kHeight), uncompensated_image(kWidth * kHeight);
  const char* output_directory = std::getenv("VISIONS_KERNEL_REFERENCE_DIR");
  if (output_directory) std::filesystem::create_directories(output_directory);
  for (unsigned preset = 0; preset < 3; ++preset) for (const float parameter : {0.5f, 1.0f}) {
    std::vector<uint8_t> memory(infos[1].state_bytes);
    Arena arena(memory.data(), memory.size());
    std::unique_ptr<Scene> scene(createKernelScene(1));
    check(scene->init(arena, infos[1].default_seed, preset), "interference reference fixture initializes");
    FrameContext frame; frame.params = {parameter, parameter};
    for (unsigned t = 0; t < 180; ++t) scene->update(frame);
    const RenderContext render{identity, frame.params};
    for (int y = 0; y < kHeight; ++y) scene->renderSpan(0, y, kWidth, image.data() + y * kWidth, render);
    const int sources = preset == 0 ? 3 : (preset == 1 ? 5 : 2);
    double sx[5], sy[5]; int amplitude[5]; uint32_t phases[5];
    const uint32_t seed = infos[1].default_seed;
    uint32_t rng = seed;
    const double dt = double(frame.dt);
    const uint32_t slow = seed / 3u + phaseFromTurns(dt * 0.06) * 180u;
    for (int source = 0; source < sources; ++source) {
      if (preset == 2) { sx[source] = 142; sy[source] = 90 + source * 60; }
      else {
        const double angle = kTau * source / sources - kTau / 4;
        sx[source] = 160 + std::cos(angle) * (preset == 1 ? 84 : 68);
        sy[source] = 120 + std::sin(angle) * (preset == 1 ? 72 : 60);
      }
      sx[source] += int(random32(rng) % 7) - 3; sy[source] += int(random32(rng) % 7) - 3;
      amplitude[source] = 192 + sineQ15(slow + uint32_t(source) * 858993459u) / 512;
      phases[source] = seed + uint32_t(source) * 679093861u + phaseFromTurns(dt * 0.18 * double(source + 3) / 3.0) * 180u;
    }
    const uint32_t scale = static_cast<uint32_t>((0.012 + 0.032 * parameter) * 33554432.0);
    const int contrast = 192 + static_cast<int>(parameter * 320);
    // Retain the rejected presentation order and the uncompensated alternative
    // as executable reference models, using the same quantized source maps.
    std::vector<uint8_t> coarse_linear(81 * 61), coarse_nonlinear(81 * 61);
    for (int y = 0; y < 61; ++y) for (int x = 0; x < 81; ++x) {
      int sum = 0;
      for (int source = 0; source < sources; ++source) {
        const uint32_t distance = static_cast<uint32_t>(std::lround(std::hypot(x * 4 - sx[source], y * 4 - sy[source]) * 128));
        sum += sineQ15(distance * scale - phases[source]) * amplitude[source];
      }
      const int wave = sum / (sources * 256);
      coarse_linear[y * 81 + x] = saturate8(128 + wave / 256);
      int value = 128 + (wave / 128) * contrast / 256;
      if (preset == 1) value = 24 + std::abs(value - 128) * 2;
      coarse_nonlinear[y * 81 + x] = saturate8(value);
    }
    const double omega = kTau * (0.012 + 0.032 * parameter) * 4;
    const int compensation = static_cast<int>(std::lround(4096 * (1 + omega * omega / 12 + omega * omega * omega * omega / 240)));
    bool model_exact = true;
    double nonlinear_squared = 0, uncompensated_squared = 0;
    int nonlinear_maximum = 0, uncompensated_maximum = 0;
    double squared = 0, bias = 0; int maximum = 0, maximum_x = 0, maximum_y = 0;
    for (int y = 0; y < kHeight; ++y) for (int x = 0; x < kWidth; ++x) {
      double sum = 0;
      for (int source = 0; source < sources; ++source) {
        const double dx = x - sx[source], dy = y - sy[source];
        const double distance = std::sqrt(dx * dx + dy * dy);
        const double angle = (distance * 128 * scale - phases[source]) * (kTau / 4294967296.0);
        sum += std::sin(angle) * 32767 * amplitude[source];
      }
      const int wave = int(sum) / (sources * 256);
      int reference = 128 + (wave / 128) * contrast / 256;
      if (preset == 1) reference = 24 + std::abs(reference - 128) * 2;
      reference = saturate8(reference);
      const int linear_sample = int(bilinear8(coarse_linear.data(), 81, 61, x * 64, y * 64)) - 128;
      int uncompensated = 128 + linear_sample * contrast / 128;
      int modeled = 128 + linear_sample * contrast * compensation / 524288;
      if (preset == 1) {
        uncompensated = 24 + std::abs(uncompensated - 128) * 2;
        modeled = 24 + std::abs(modeled - 128) * 2;
      }
      uncompensated = saturate8(uncompensated);
      model_exact &= saturate8(modeled) == image[y * kWidth + x];
      const int nonlinear = bilinear8(coarse_nonlinear.data(), 81, 61, x * 64, y * 64);
      const int nonlinear_difference = nonlinear - reference, uncompensated_difference = uncompensated - reference;
      nonlinear_squared += nonlinear_difference * nonlinear_difference;
      uncompensated_squared += uncompensated_difference * uncompensated_difference;
      nonlinear_maximum = std::max(nonlinear_maximum, std::abs(nonlinear_difference));
      uncompensated_maximum = std::max(uncompensated_maximum, std::abs(uncompensated_difference));
      const int difference = int(image[y * kWidth + x]) - reference;
      squared += difference * difference; bias += difference;
      if (std::abs(difference) > maximum) { maximum = std::abs(difference); maximum_x = x; maximum_y = y; }
      reference_image[y * kWidth + x] = static_cast<uint8_t>(reference);
      actual_image[y * kWidth + x] = static_cast<uint8_t>(image[y * kWidth + x]);
      nonlinear_image[y * kWidth + x] = static_cast<uint8_t>(nonlinear);
      uncompensated_image[y * kWidth + x] = static_cast<uint8_t>(uncompensated);
    }
    double nearest_source = 1000;
    for (int source = 0; source < sources; ++source)
      nearest_source = std::min(nearest_source, std::hypot(maximum_x - sx[source], maximum_y - sy[source]));
    std::printf("QUALITY interference_reconstruction preset=%u parameter=%.1f grid=81x61 reference=320x240_double rms_intensity=%.9g max_intensity=%d bias_intensity=%.9g max_x=%d max_y=%d max_nearest_source_px=%.9g\n", preset, double(parameter), std::sqrt(squared / (kWidth * kHeight)), maximum, bias / (kWidth * kHeight), maximum_x, maximum_y, nearest_source);
    std::printf("QUALITY interference_retained preset=%u parameter=%.1f nonlinear_before_rms=%.9g nonlinear_before_max=%d uncompensated_rms=%.9g uncompensated_max=%d\n", preset, double(parameter), std::sqrt(nonlinear_squared / (kWidth * kHeight)), nonlinear_maximum, std::sqrt(uncompensated_squared / (kWidth * kHeight)), uncompensated_maximum);
    check(model_exact, "live interference agrees exactly with independently reconstructed selected pipeline model");
    if (output_directory) {
      for (unsigned variant = 0; variant < 4; ++variant) {
        char name[96];
        const char* names[] = {"selected", "reference", "nonlinear-before", "uncompensated"};
        std::snprintf(name, sizeof(name), "interference-p%u-%s-%s.pgm", preset, parameter == 0.5f ? "default" : "stress", names[variant]);
        std::ofstream file(std::filesystem::path(output_directory) / name, std::ios::binary);
        file << "P5\n" << kWidth << ' ' << kHeight << "\n255\n";
        const auto& pixels = variant == 0 ? actual_image : (variant == 1 ? reference_image : (variant == 2 ? nonlinear_image : uncompensated_image));
        file.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
        check(bool(file), "independent interference reference image written");
      }
    }
  }
  // Grid reconstruction is a deliberate spatial approximation; report actual
  // degradation instead of labeling it equivalent to a native-resolution field.
}

void benchmarkProtocolTests() {
  struct State {
    unsigned requested = 0, repetitions = 0, clock_calls = 0, yields = 0, results = 0, gates = 0;
    bool all_gates = true, correct_results = true, backwards = false, zero_resolution = false;
    Arena* arena = nullptr;
    uintptr_t memory_begin = 0;
    size_t required_usage = 57696;
    bool allocation_stable = true;
  };
  static constexpr const char* ids[] = {
    "oscillator_float", "oscillator_lut", "oscillator_branchless", "oscillator_unrolled", "oscillator_rotation",
    "field_direct_float", "field_separable_lut", "diffusion_scalar", "diffusion_rows", "life_scalar",
    "life_rolling_columns", "life_native_bits", "feedback_scalar", "feedback_separated_lanes",
    "particles_aos", "particles_soa", "indexed_expand", "reconstruct_bilinear_scalar", "reconstruct_bilinear_cached",
    "rgb565_swap_scalar", "rgb565_swap_pairs", "rgb565_blend_scalar", "rgb565_blend_lanes"
  };
  static constexpr uint64_t durations[] = {9, 1, 7, 3, 5};
  BenchmarkCallbacks callbacks{};
  callbacks.now_ns = [](void* context) -> uint64_t {
    auto& state = *static_cast<State*>(context);
    state.allocation_stable &= state.arena && state.arena->used() == state.required_usage;
    const unsigned call = state.clock_calls++;
    const uint64_t base = 1000u + uint64_t(call / 2u) * 100u;
    if (!(call & 1u)) return base;
    if (state.backwards) return base - 1u;
    return base + (state.zero_resolution ? 0u : durations[(call / 2u % state.repetitions) % 5u]);
  };
  callbacks.yield = [](void* context) { ++static_cast<State*>(context)->yields; };
  callbacks.check = [](void* context, const char* name, bool pass, double observed, double limit) {
    auto& state = *static_cast<State*>(context);
    ++state.gates;
    state.all_gates &= name && *name && pass && std::isfinite(observed) && std::isfinite(limit);
  };
  callbacks.result = [](void* context, const BenchmarkResult& result) {
    auto& state = *static_cast<State*>(context);
    bool valid = state.results < 23 && result.id && result.workload && result.equivalence && result.raw_ns && result.work_units > 0;
    const uintptr_t raw = reinterpret_cast<uintptr_t>(result.raw_ns);
    valid &= state.allocation_stable && raw >= state.memory_begin &&
      raw + state.repetitions * sizeof(uint64_t) <= state.memory_begin + state.required_usage &&
      raw % alignof(uint64_t) == 0;
    if (valid) valid &= std::strcmp(result.id, ids[state.results]) == 0 && result.repetitions == state.repetitions;
    std::vector<uint64_t> expected;
    for (unsigned i = 0; i < state.repetitions; ++i) {
      const uint64_t sample = state.zero_resolution ? 0u : durations[i % 5u];
      expected.push_back(sample);
      if (valid) valid &= result.raw_ns[i] == sample;
    }
    std::sort(expected.begin(), expected.end());
    const size_t p95 = static_cast<size_t>(std::ceil(double(expected.size()) * 0.95)) - 1;
    valid &= result.median_ns == expected[expected.size() / 2] && result.p95_ns == expected[p95] && result.maximum_ns == expected.back();
    state.correct_results &= valid; ++state.results;
  };
  std::vector<uint8_t> memory(kBenchmarkArenaBytes);
  for (const unsigned requested : {0u, 4u, 102u}) {
    State state; state.requested = requested; state.repetitions = std::max(3u, std::min(101u, requested));
    callbacks.context = &state;
    Arena arena(memory.data(), memory.size());
    state.arena = &arena; state.memory_begin = reinterpret_cast<uintptr_t>(memory.data());
    check(runBenchmark(arena, callbacks, requested), "benchmark accepts complete callback protocol and clamps API cohort size");
    check(state.gates == 14 && state.all_gates, "benchmark emits all fourteen finite numerical gates");
    check(state.results == 23 && state.correct_results, "benchmark raw sample ordering and upper median nearest-rank p95 summaries");
    check(state.clock_calls == 23u * state.repetitions * 2u && state.yields == 23u * (state.repetitions + 4u), "benchmark warmups and timer callback counts match contract");
    check(arena.used() == 57696 && state.allocation_stable, "benchmark timing arrays admitted in arena before first timed interval");
  }
  State state; state.repetitions = 3; state.zero_resolution = true; callbacks.context = &state;
  Arena arena(memory.data(), memory.size());
  state.arena = &arena; state.memory_begin = reinterpret_cast<uintptr_t>(memory.data());
  check(runBenchmark(arena, callbacks, 3) && state.results == 23 && state.correct_results, "benchmark preserves valid zero-duration quantized observations");
  state = {}; state.repetitions = 3; state.backwards = true; arena.reset();
  state.arena = &arena; state.memory_begin = reinterpret_cast<uintptr_t>(memory.data());
  check(!runBenchmark(arena, callbacks, 3) && state.results == 0 && state.gates == 15 && !state.all_gates, "benchmark rejects backward timer without unsigned underflow or partial result");
  state = {}; state.repetitions = 3;
  Arena unavailable(nullptr, 0);
  check(!runBenchmark(unavailable, callbacks, 3) && state.gates == 1 && !state.all_gates && state.clock_calls == 0, "benchmark reports workspace admission failure before timing");
  for (const size_t capacity : {size_t(56080), size_t(56887), size_t(56888), size_t(57695)}) {
    std::fill(memory.begin(), memory.end(), uint8_t(0xa7));
    Arena constrained(memory.data(), capacity);
    state = {}; state.repetitions = 3;
    state.arena = &constrained; state.memory_begin = reinterpret_cast<uintptr_t>(memory.data());
    check(!runBenchmark(constrained, callbacks, 3) && constrained.failed() && constrained.used() <= capacity &&
      state.gates == 1 && !state.all_gates && state.clock_calls == 0 && state.yields == 0 && state.results == 0,
      "timing-array allocation failure is reported before gates, warmups or samples");
    check(std::all_of(memory.begin() + capacity, memory.end(), [](uint8_t byte) { return byte == 0xa7; }),
      "failed timing-array admission preserves bytes beyond supplied capacity");
  }
  Arena exact(memory.data(), 57696);
  state = {}; state.repetitions = 3; state.arena = &exact;
  state.memory_begin = reinterpret_cast<uintptr_t>(memory.data());
  check(runBenchmark(exact, callbacks, 3) && exact.used() == exact.capacity() &&
    state.correct_results && state.gates == 14 && state.results == 23,
    "exact complete workspace admits both arrays and preserves sample protocol");
  Arena unaligned(memory.data() + 1, memory.size() - 1);
  state = {}; state.repetitions = 3; state.arena = &unaligned;
  state.memory_begin = reinterpret_cast<uintptr_t>(memory.data() + 1);
  state.required_usage += (alignof(uint64_t) - (state.memory_begin % alignof(uint64_t))) % alignof(uint64_t);
  check(runBenchmark(unaligned, callbacks, 3) && state.correct_results && state.results == 23 &&
    unaligned.used() == state.required_usage, "misaligned arena safely aligns timing storage within reservation");
  arena.reset(); callbacks.now_ns = nullptr;
  check(!runBenchmark(arena, callbacks, 3) && arena.used() == 0, "benchmark rejects absent timer without allocation");
}
}
int main() {
  oscillatorTests(); pixelTests(); cellularTests(); particleTests(); juliaTests(); reactionDiffusionTests(); sceneTests(); phaseWrapTests(); interferenceReferenceTests(); benchmarkProtocolTests();
  std::printf("SUMMARY kernel_checks=%u failures=%u\n", checks, failures);
  return failures ? 1 : 0;
}
