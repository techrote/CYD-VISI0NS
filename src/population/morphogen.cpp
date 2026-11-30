#include "visions/population/common.h"
#include "visions/population/reaction_diffusion.h"
#include "visions/population/morphogen_raster.h"
#include "visions/compute.h"

namespace visions { namespace population {
void grayScottQ12(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8) {
  for (int y = 0; y < height; ++y) {
    const int ym = (y ? y - 1 : height - 1) * width;
    const int yp = (y + 1 == height ? 0 : y + 1) * width;
    const int row = y * width;
    for (int x = 0; x < width; ++x) {
      const int xm = x ? x - 1 : width - 1, xp = x + 1 == width ? 0 : x + 1;
      const int i = row + x, a = u[i], b = v[i];
      const int lap_u = (4 * (int(u[ym + x]) + u[yp + x] + u[row + xm] + u[row + xp])
                       + u[ym + xm] + u[ym + xp] + u[yp + xm] + u[yp + xp] - 20 * a) / 20;
      const int lap_v = (4 * (int(v[ym + x]) + v[yp + x] + v[row + xm] + v[row + xp])
                       + v[ym + xm] + v[ym + xp] + v[yp + xm] + v[yp + xp] - 20 * b) / 20;
      const int reaction = (a * b / 4096) * b / 4096;
      const int na = a + lap_u * diffusion_q8 / 256 - reaction + feed * (4096 - a) / 4096;
      const int nb = b + lap_v * diffusion_q8 / 512 + reaction - (feed + kill) * b / 4096;
      out_u[i] = uint16_t(std::max(0, std::min(4096, na)));
      out_v[i] = uint16_t(std::max(0, std::min(4096, nb)));
    }
  }
}
void grayScottQ15(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8) {
  for (int y = 0; y < height; ++y) {
    const int ym = (y ? y - 1 : height - 1) * width;
    const int yp = (y + 1 == height ? 0 : y + 1) * width;
    const int row = y * width;
    for (int x = 0; x < width; ++x) {
      const int xm = x ? x - 1 : width - 1, xp = x + 1 == width ? 0 : x + 1;
      const int i = row + x, a = u[i], b = v[i];
      const int lap_u = (4 * (int(u[ym + x]) + u[yp + x] + u[row + xm] + u[row + xp])
                       + u[ym + xm] + u[ym + xp] + u[yp + xm] + u[yp + xp] - 20 * a) / 20;
      const int lap_v = (4 * (int(v[ym + x]) + v[yp + x] + v[row + xm] + v[row + xp])
                       + v[ym + xm] + v[ym + xp] + v[yp + xm] + v[yp + xp] - 20 * b) / 20;
      const int reaction = (a * b / 32768) * b / 32768;
      const int na = a + lap_u * diffusion_q8 / 256 - reaction + feed * (32768 - a) / 4096;
      const int nb = b + lap_v * diffusion_q8 / 512 + reaction - (feed + kill) * b / 4096;
      out_u[i] = uint16_t(std::max(0, std::min(32768, na)));
      out_v[i] = uint16_t(std::max(0, std::min(32768, nb)));
    }
  }
}
void grayScottQ15RoundedRows(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8, unsigned begin, unsigned end) {
  const auto rounded = [](int value, int divisor) {
    return (value + (value < 0 ? -(divisor / 2) : divisor / 2)) / divisor;
  };
  for (int y = int(begin); y < int(end); ++y) {
    const int ym = (y ? y - 1 : height - 1) * width;
    const int yp = (y + 1 == height ? 0 : y + 1) * width;
    const int row = y * width;
    for (int x = 0; x < width; ++x) {
      const int xm = x ? x - 1 : width - 1, xp = x + 1 == width ? 0 : x + 1;
      const int i = row + x, a = u[i], b = v[i];
      const int lap_u = rounded(4 * (int(u[ym + x]) + u[yp + x] + u[row + xm] + u[row + xp])
                       + u[ym + xm] + u[ym + xp] + u[yp + xm] + u[yp + xp] - 20 * a, 20);
      const int lap_v = rounded(4 * (int(v[ym + x]) + v[yp + x] + v[row + xm] + v[row + xp])
                       + v[ym + xm] + v[ym + xp] + v[yp + xm] + v[yp + xp] - 20 * b, 20);
      const int reaction = rounded(rounded(a * b, 32768) * b, 32768);
      const int na = a + rounded(lap_u * diffusion_q8, 256) - reaction + rounded(feed * (32768 - a), 4096);
      const int nb = b + rounded(lap_v * diffusion_q8, 512) + reaction - rounded((feed + kill) * b, 4096);
      out_u[i] = uint16_t(std::max(0, std::min(32768, na)));
      out_v[i] = uint16_t(std::max(0, std::min(32768, nb)));
    }
  }
}
void grayScottQ15Rounded(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8) {
  grayScottQ15RoundedRows(u, v, out_u, out_v, width, height, feed, kill, diffusion_q8, 0, unsigned(height));
}
void grayScottFloatRolling(float* u, float* v, float* workspace, int width, int height,
                           int feed_q12, int kill_q12, int diffusion_q8) {
  float *first_u = workspace, *first_v = first_u + width;
  float *previous_u = first_v + width, *previous_v = previous_u + width;
  float *output_u = previous_v + width, *output_v = output_u + width;
  const size_t row_bytes = size_t(width) * sizeof(float);
  std::memcpy(first_u, u, row_bytes); std::memcpy(first_v, v, row_bytes);
  const float feed = float(feed_q12) / 4096.0f, kill = float(kill_q12) / 4096.0f;
  const float du = float(diffusion_q8) / 256.0f, dv = du * 0.5f;
  for (int y = 0; y < height; ++y) {
    float *current_u = u + y * width, *current_v = v + y * width;
    const float* above_u = y ? previous_u : u + (height - 1) * width;
    const float* above_v = y ? previous_v : v + (height - 1) * width;
    const float* below_u = y + 1 < height ? u + (y + 1) * width : first_u;
    const float* below_v = y + 1 < height ? v + (y + 1) * width : first_v;
    for (int x = 0; x < width; ++x) {
      const int xm = x ? x - 1 : width - 1, xp = x + 1 < width ? x + 1 : 0;
      const float a = current_u[x], b = current_v[x];
      const float cardinal_u = above_u[x] + below_u[x] + current_u[xm] + current_u[xp];
      const float diagonal_u = above_u[xm] + above_u[xp] + below_u[xm] + below_u[xp];
      const float cardinal_v = above_v[x] + below_v[x] + current_v[xm] + current_v[xp];
      const float diagonal_v = above_v[xm] + above_v[xp] + below_v[xm] + below_v[xp];
      const float lap_u = cardinal_u * 0.2f + diagonal_u * 0.05f - a;
      const float lap_v = cardinal_v * 0.2f + diagonal_v * 0.05f - b;
      const float reaction = a * b * b;
      output_u[x] = std::max(0.0f, std::min(1.0f, a + du * lap_u - reaction + feed * (1.0f - a)));
      output_v[x] = std::max(0.0f, std::min(1.0f, b + dv * lap_v + reaction - (feed + kill) * b));
    }
    // Preserve the old row before overwriting either concentration. The first
    // row cache closes the periodic boundary when the final row is evaluated.
    std::memcpy(previous_u, current_u, row_bytes); std::memcpy(previous_v, current_v, row_bytes);
    std::memcpy(current_u, output_u, row_bytes); std::memcpy(current_v, output_v, row_bytes);
  }
}
void seedMorphogenQ12(uint16_t* u, uint16_t* v, int width, int height, uint32_t seed, unsigned preset) {
  preset %= 3;
  std::fill(v, v + width * height, uint16_t(0));
    std::fill(u, u + (width * height), uint16_t(4096));
    uint32_t rng = seed;
    if (preset != 2) {
      for (int cy = 7; cy < height - 5; cy += 12) for (int cx = 7; cx < width - 5; cx += 12) {
        const int jx = int(random32(rng) % 5u) - 2, jy = int(random32(rng) % 5u) - 2;
        const int radius = preset == 0 ? 3 : 2;
        for (int dy = -radius; dy <= radius; ++dy) for (int dx = -radius; dx <= radius; ++dx) {
          if (dx * dx + dy * dy > radius * radius + 1) continue;
          const int i = (cy + jy + dy) * width + cx + jx + dx;
          u[i] = uint16_t(2000u + random32(rng) % 300u); v[i] = uint16_t(1400u + random32(rng) % 300u);
        }
      }
    } else {
      // Seed broad curved bands throughout the domain. These are initial
      // concentrations, not a cosmetic pattern layered over the simulation.
      // Narrow high-frequency seeds were rejected: diffusion extinguished
      // them before they could develop a self-sustaining reaction front.
      for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        const int offset = sine(uint32_t(y * 900) + seed) / 4500;
        const int band = (x + offset + 224) % 14;
        if (band < 4 || band > 9 || (((y / 11) & 3) == 0 && ((x / 14) & 1) == 0 && y % 11 < 2)) continue;
        const int i = y * width + x;
        u[i] = uint16_t(2000u + random32(rng) % 300u); v[i] = uint16_t(1400u + random32(rng) % 300u);
      }
    }
}
void seedMorphogenFloat(float* u, float* v, int width, int height, uint32_t seed, unsigned preset) {
  preset %= 3;
  std::fill(v, v + width * height, 0.0f);
    std::fill(u, u + (width * height), 1.0f);
    uint32_t rng = seed;
    if (preset != 2) {
      for (int cy = 7; cy < height - 5; cy += 12) for (int cx = 7; cx < width - 5; cx += 12) {
        const int jx = int(random32(rng) % 5u) - 2, jy = int(random32(rng) % 5u) - 2;
        const int radius = preset == 0 ? 3 : 2;
        for (int dy = -radius; dy <= radius; ++dy) for (int dx = -radius; dx <= radius; ++dx) {
          if (dx * dx + dy * dy > radius * radius + 1) continue;
          const int i = (cy + jy + dy) * width + cx + jx + dx;
          u[i] = float(2000u + random32(rng) % 300u) / 4096.0f; v[i] = float(1400u + random32(rng) % 300u) / 4096.0f;
        }
      }
    } else {
      // Seed broad curved bands throughout the domain. These are initial
      // concentrations, not a cosmetic pattern layered over the simulation.
      // Narrow high-frequency seeds were rejected: diffusion extinguished
      // them before they could develop a self-sustaining reaction front.
      for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        const int offset = sine(uint32_t(y * 900) + seed) / 4500;
        const int band = (x + offset + 224) % 14;
        if (band < 4 || band > 9 || (((y / 11) & 3) == 0 && ((x / 14) & 1) == 0 && y % 11 < 2)) continue;
        const int i = y * width + x;
        u[i] = float(2000u + random32(rng) % 300u) / 4096.0f; v[i] = float(1400u + random32(rng) % 300u) / 4096.0f;
      }
    }
}
namespace {
constexpr int MW = 112, MH = 84, MN = MW * MH;
const SceneInfo kFloatInfo = {"morphogen", "MORPHOGEN", "Reaction-diffusion FP32",
  "FP32 synchronous chemistry with rolling rows and phase-shared appearance scratch",
  "Feed", "Kill", {"Coral labyrinth", "Mitosis", "Fingerprint"}, 84672, 0x4d4f5250u};
class Morphogen final : public Scene {
  uint16_t *u_ = nullptr, *v_ = nullptr, *next_u_ = nullptr, *next_v_ = nullptr;
  uint8_t* image_ = nullptr;
  float *float_u_ = nullptr, *float_v_ = nullptr, *scratch_ = nullptr;
  bool float_mode_ = false;
  unsigned preset_ = 0;
  uint32_t steps_ = 0;
  void chemistry(float feed_parameter, float kill_parameter, unsigned iterations, ComputeExecutor* compute = nullptr) {
    static constexpr int feeds[3] = {143, 150, 220};
    static constexpr int kills[3] = {246, 266, 250};
    const int feed = feeds[preset_] + int((feed_parameter - 0.5f) * 90.0f);
    const int kill = kills[preset_] + int((kill_parameter - 0.5f) * 45.0f);
    for (unsigned n = 0; n < iterations; ++n) {
      if (float_mode_) {
        grayScottFloatRolling(float_u_, float_v_, scratch_, MW, MH, feed, kill, preset_ == 2 ? 96 : 128);
        ++steps_; continue;
      }
      if (compute) {
        struct Job { const uint16_t *u, *v; uint16_t *out_u, *out_v; int feed, kill, diffusion; };
        Job job{u_, v_, next_u_, next_v_, feed, kill, preset_ == 2 ? 96 : 128};
        compute->forRows(MH, [](void* context, unsigned begin, unsigned end) {
          const auto& j = *static_cast<const Job*>(context);
          grayScottQ15RoundedRows(j.u, j.v, j.out_u, j.out_v, MW, MH, j.feed, j.kill, j.diffusion, begin, end);
        }, &job);
      } else grayScottQ15Rounded(u_, v_, next_u_, next_v_, MW, MH, feed, kill, preset_ == 2 ? 96 : 128);
      std::swap(u_, next_u_); std::swap(v_, next_v_); ++steps_;
    }
    if (float_mode_) {
      for (int i = 0; i < MN; ++i) image_[i] = uint8_t(std::min(255, int(float_v_[i] * 1044480.0f / 1700.0f)));
    } else for (int i = 0; i < MN; ++i) image_[i] = uint8_t(std::min(255, int(v_[i]) * 255 / 13600));
  }
 public:
  explicit Morphogen(bool floating = false) : float_mode_(floating) {}
  const SceneInfo& info() const override { return float_mode_ ? kFloatInfo : kInfo[MorphogenIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    if (float_mode_) {
      float_u_ = arena.array<float>(MN); float_v_ = arena.array<float>(MN);
      // The byte appearance is derived, so simulation may reuse it as float
      // row scratch. Every scratch element is written before read. Rendering
      // begins only after chemistry rebuilds the entire byte appearance.
      static_assert(MN % sizeof(float) == 0, "Float-aligned appearance allocation");
      static_assert(MN >= 6 * MW * sizeof(float), "Appearance holds six FP32 scratch rows");
      scratch_ = arena.array<float>(MN / sizeof(float));
      image_ = reinterpret_cast<uint8_t*>(scratch_);
      if (!float_u_ || !float_v_ || !scratch_) return false;
    } else {
      u_ = arena.array<uint16_t>(MN); v_ = arena.array<uint16_t>(MN);
      next_u_ = arena.array<uint16_t>(MN); next_v_ = arena.array<uint16_t>(MN);
      image_ = arena.array<uint8_t>(MN);
      if (!u_ || !v_ || !next_u_ || !next_v_ || !image_) return false;
    }
    preset_ = preset % 3; steps_ = 0;
    if (float_mode_) seedMorphogenFloat(float_u_, float_v_, MW, MH, seed, preset_);
    else {
      seedMorphogenQ12(u_, v_, MW, MH, seed, preset_);
      for (int i = 0; i < MN; ++i) { u_[i] = uint16_t(u_[i] * 8u); v_[i] = uint16_t(v_[i] * 8u); }
    }
    chemistry(0.5f, 0.5f, 180); return true;
  }
  void update(const FrameContext& f) override { chemistry(unit(f.params.x), unit(f.params.y), 4, f.compute); }
  bool supportsParallelUpdate() const override { return !float_mode_; }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    morphogenRasterRolling(image_, r.palette, x, y, count, dst);
  }
  uint64_t stateHash() const override {
    if (float_mode_) {
      uint64_t h = hashBytes(float_u_, MN * sizeof(float)); h = hashBytes(float_v_, MN * sizeof(float), h);
      return hashWord(h, steps_);
    }
    uint64_t h = hashBytes(u_, MN * sizeof(uint16_t)); h = hashBytes(v_, MN * sizeof(uint16_t), h); return hashWord(h, steps_);
  }
};
}
Scene* makeMorphogen() { return new(std::nothrow) Morphogen; }
Scene* makeMorphogenFloat() { return new(std::nothrow) Morphogen(true); }
}} // namespace visions::population
