#include "visions/population/fluid.h"
#include "visions/population/common.h"

namespace visions { namespace population {
namespace {
constexpr int W = 64, H = 48, N = W * H;
const SceneInfo kFluidInfo = {"fluid", "FLUID", "Pressure-projected flow",
  "Staggered fluid velocities advect dye through a periodic pressure-projected domain",
  "Drive", "Dye life", {"Thermal plumes", "Counter-rotors", "Shear tapestry"}, 79872, 0x464c5549u};
float oscillator(uint32_t phase) { return float(sine(phase)) / 32768.0f; }
float distance(float value, float extent) {
  if (value > extent * 0.5f) value -= extent;
  if (value < -extent * 0.5f) value += extent;
  return value;
}
unsigned sampleImage(const uint8_t* field, int x, int y) {
  const int sx = x / 5, sy = y / 5, fx = x % 5, fy = y % 5;
  const int nx = sx + 1 < W ? sx + 1 : 0, ny = sy + 1 < H ? sy + 1 : 0;
  const int a = field[sy * W + sx] * (5 - fx) + field[sy * W + nx] * fx;
  const int b = field[ny * W + sx] * (5 - fx) + field[ny * W + nx] * fx;
  return unsigned((a * (5 - fy) + b * fy + 12) / 25);
}
class Fluid final : public FluidScene {
  float *u_ = nullptr, *v_ = nullptr, *next_u_ = nullptr, *next_v_ = nullptr;
  float *pressure_ = nullptr, *divergence_ = nullptr;
  uint8_t *dye_ = nullptr, *appearance_ = nullptr;
  uint32_t seed_ = 0, steps_ = 0, third_clock_ = 0;
  unsigned preset_ = 0;
  bool corrected_dye_ = true;
  void rotor(float cx, float cy, float spin, float drive) {
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      const float dx = distance(float(x) - cx, float(W)), dy = distance(float(y) - cy, float(H));
      const float weight = std::max(0.0f, 1.0f - (dx * dx + dy * dy) / 196.0f);
      const float force = weight * weight * spin * drive * 0.037f;
      const int at = y * W + x; u_[at] -= dy * force; v_[at] += dx * force;
    }
  }
  void inject(float cx, float cy, float radius, float amount) {
    const int extent = int(radius) + 1;
    for (int dy = -extent; dy <= extent; ++dy) for (int dx = -extent; dx <= extent; ++dx) {
      const int x = (int(cx) + dx + W) % W, y = (int(cy) + dy + H) % H;
      const float xx = float(dx) - (cx - float(int(cx))), yy = float(dy) - (cy - float(int(cy)));
      const float weight = std::max(0.0f, 1.0f - (xx * xx + yy * yy) / (radius * radius));
      const int at = y * W + x;
      dye_[at] = uint8_t(std::min(255, int(dye_[at]) + int(amount * weight)));
    }
  }
  void appearance() {
    for (int y = 0; y < H; ++y) {
      const int row = y * W, above = (y ? y - 1 : H - 1) * W;
      const int below = (y + 1 < H ? y + 1 : 0) * W;
      for (int x = 0; x < W; ++x) {
        const int left = row + (x ? x - 1 : W - 1), right = row + (x + 1 < W ? x + 1 : 0), at = row + x;
        const float curl = (v_[right] - v_[left] - u_[below + x] + u_[above + x]) * 0.5f;
        appearance_[at] = uint8_t(clamp8(130 + int(dye_[at]) / 3 + int(curl * 92.0f)));
      }
    }
  }
 public:
  explicit Fluid(bool corrected_dye) : corrected_dye_(corrected_dye) {}
  const SceneInfo& info() const override { return kFluidInfo; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    u_ = arena.array<float>(N); v_ = arena.array<float>(N);
    next_u_ = arena.array<float>(N); next_v_ = arena.array<float>(N);
    pressure_ = arena.array<float>(N); divergence_ = arena.array<float>(N);
    dye_ = arena.array<uint8_t>(N); appearance_ = arena.array<uint8_t>(N);
    if (!u_ || !v_ || !next_u_ || !next_v_ || !pressure_ || !divergence_ || !dye_ || !appearance_) return false;
    seed_ = seed; steps_ = 0; preset_ = preset % 3; third_clock_ = seed % 196608u;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      const int at = y * W + x;
      u_[at] = 0.12f * oscillator(uint32_t(y) * 65536u / H + seed);
      v_[at] = 0.12f * oscillator(uint32_t(x) * 65536u / W - seed);
    }
    if (preset_ == 0) {
      for (int y = 5; y < 44; ++y) for (int x = 0; x < W; ++x) {
        const float a = 18.0f + 4.0f * oscillator(seed + uint32_t(y) * 1400u);
        const float b = 46.0f + 4.0f * oscillator(seed + uint32_t(y) * 1100u + 21000u);
        const float da = float(x) - a, db = float(x) - b;
        const float width = 2.0f + float(43 - y) * 0.035f;
        const float weight = std::max(0.0f, 1.0f - std::min(da * da, db * db) / (width * width));
        dye_[y * W + x] = uint8_t(weight * (90.0f + float(y) * 3.0f));
      }
      for (int i = 0; i < N; ++i) v_[i] -= 0.25f;
    } else if (preset_ == 1) {
      const float ax = 18.0f + 6.0f * oscillator(seed / 2u), ay = 24.0f + 8.0f * oscillator(seed / 3u + 12000u);
      const float bx = 46.0f + 5.0f * oscillator(seed / 3u + 24000u), by = 24.0f + 9.0f * oscillator(seed / 2u + 32768u);
      for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const float adx = distance(float(x) + 0.5f - ax, float(W)), ady = distance(float(y) + 0.5f - ay, float(H));
        const float bdx = distance(float(x) + 0.5f - bx, float(W)), bdy = distance(float(y) + 0.5f - by, float(H));
        const float ar = adx * adx + ady * ady, br = bdx * bdx + bdy * bdy;
        const float a = std::max(0.0f, 1.0f - ar / 196.0f), b = std::max(0.0f, 1.0f - br / 196.0f);
        pressure_[y * W + x] = 12.0f * (a * a - b * b); // temporary corner streamfunction
        const unsigned stripe = unsigned(std::max(0, wave(uint32_t(std::min(ar, br) * 400.0f) + uint32_t(x * 700) + seed) - 120));
        dye_[y * W + x] = uint8_t(std::min(255.0f, float(stripe) * 2.0f * std::max(a, b)));
      }
      // Discrete curl gives compatible staggered velocities without a hidden
      // pressure/advection warm-up. The corner potential is then discarded.
      for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const int at = y * W + x, left = y * W + (x ? x - 1 : W - 1), above = (y ? y - 1 : H - 1) * W + x;
        u_[at] += pressure_[at] - pressure_[above]; v_[at] -= pressure_[at] - pressure_[left];
      }
      std::fill(pressure_, pressure_ + N, 0.0f);
    } else {
      for (int x = 0; x < W; x += 3) {
        const float bend = 3.5f * oscillator(uint32_t(x) * 2048u + seed);
        inject(float(x), 10.0f + bend, 1.9f, 180); inject(float(x), 15.0f + bend, 1.9f, 180);
        inject(float(x), 33.0f - bend, 1.9f, 180); inject(float(x), 38.0f - bend, 1.9f, 180);
      }
      for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) u_[y * W + x] += 0.7f * oscillator(uint32_t(y) * 65536u / H);
    }
    appearance();
    return true;
  }
  void update(const FrameContext& frame) override {
    const float drive = 0.4f + 1.4f * unit(frame.params.x);
    const uint32_t phase = steps_ * 193u + seed_;
    // Dividing a wrapped uint32 phase by three would jump by one third-turn.
    const uint32_t third = third_clock_ / 3u;
    const float ax = 18.0f + 6.0f * oscillator(phase / 2u), ay = 24.0f + 8.0f * oscillator(third + 12000u);
    const float bx = 46.0f + 5.0f * oscillator(third + 24000u), by = 24.0f + 9.0f * oscillator(phase / 2u + 32768u);
    if (preset_ == 1) { rotor(ax, ay, 1, drive); rotor(bx, by, -1, drive); }
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      const int at = y * W + x;
      if (preset_ == 0) {
        v_[at] -= float(dye_[at]) * (0.020f / 255.0f) * drive;
        if (y > 34) {
          const float dx1 = float(x) - (18.0f + 3.0f * oscillator(phase));
          const float dx2 = float(x) - (46.0f + 3.0f * oscillator(phase + 22000u));
          const float dy = float(y - 41);
          const float fuel = std::max(0.0f, 1.0f - (std::min(dx1 * dx1, dx2 * dx2) + dy * dy) / 25.0f);
          v_[at] -= fuel * 0.12f * drive;
        }
        u_[at] += oscillator(phase + uint32_t(x * 1500 + y * 1100)) * 0.006f * drive;
      } else if (preset_ == 2) {
        const float band_a = std::max(0.0f, 1.0f - std::abs(float(y - 12)) / 6.0f);
        const float band_b = std::max(0.0f, 1.0f - std::abs(float(y - 36)) / 6.0f);
        u_[at] += ((1.35f - u_[at]) * band_a * band_a + (-1.35f - u_[at]) * band_b * band_b) * 0.07f * drive;
        v_[at] += oscillator(uint32_t(x) * 2048u + phase) * (band_a + band_b) * 0.025f * drive;
      }
      u_[at] = std::max(-2.5f, std::min(2.5f, u_[at]));
      v_[at] = std::max(-2.5f, std::min(2.5f, v_[at]));
    }
    fluidAdvectVelocity(u_, v_, next_u_, next_v_, W, H, 1.0f, 0.995f, frame.compute);
    std::swap(u_, next_u_); std::swap(v_, next_v_);
    // The old velocity plane is dead after advection. Reuse it as Jacobi output
    // while immutable divergence and alternating pressure planes are live.
    fluidProject(u_, v_, pressure_, divergence_, next_u_, W, H, 20, frame.compute);
    // The second dead velocity plane holds a float dye predictor. Correction
    // preserves finer filaments without adding memory or permitting overshoot.
    const float dye_retention = 0.975f + 0.024f * unit(frame.params.y);
    if (corrected_dye_) fluidAdvectDyeCorrected(dye_, u_, v_, appearance_, next_v_, W, H, 1.0f, dye_retention, frame.compute);
    else fluidAdvectDye(dye_, u_, v_, appearance_, W, H, 1.0f, dye_retention, frame.compute);
    std::swap(dye_, appearance_);
    if (preset_ == 0) {
      inject(18.0f + 3.0f * oscillator(phase), 41, 3.0f, 66.0f);
      inject(46.0f + 3.0f * oscillator(phase + 22000u), 41, 2.7f, 66.0f);
      // A local dye sink clears the top of this periodic velocity domain.
      for (int x = 0; x < W; ++x) for (int y = 0; y < 3; ++y) dye_[y * W + x] = uint8_t(dye_[y * W + x] * 3u / 4u);
    } else if (preset_ == 1) {
      inject(ax + 8.0f * oscillator(phase * 3u), ay + 8.0f * oscillator(phase * 3u + 16384u), 1.9f, 95);
      inject(bx + 8.0f * oscillator(phase * 3u + 32768u), by + 8.0f * oscillator(phase * 3u + 49152u), 1.9f, 95);
    } else {
      for (unsigned jet = 0; jet < 4; ++jet) {
        inject(float(3 + jet * 16), 12.0f + 2.5f * oscillator(phase * 2u + jet * 12300u), 1.9f, 60);
        inject(float(11 + jet * 16), 36.0f + 2.5f * oscillator(phase * 2u + jet * 12300u + 32768u), 1.9f, 60);
      }
    }
    appearance(); ++steps_; third_clock_ = fluidAdvanceThirdClock(third_clock_);
  }
  bool supportsParallelUpdate() const override { return true; }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const override {
    for (int k = 0; k < count; ++k) {
      const unsigned dye = sampleImage(dye_, x + k, y);
      const unsigned hue = sampleImage(appearance_, x + k, y);
      const unsigned light = std::min(255u, dye * 330u / (dye + 26u));
      dst[k] = dim565(render.palette[hue], light);
    }
  }
  uint64_t stateHash() const override {
    uint64_t hash = hashBytes(u_, N * sizeof(float)); hash = hashBytes(v_, N * sizeof(float), hash);
    hash = hashBytes(pressure_, N * sizeof(float), hash); hash = hashBytes(dye_, N, hash);
    return hashWord(hashWord(hashWord(hashWord(hash, steps_), seed_), corrected_dye_ ? 1u : 0u), third_clock_);
  }
  FluidMetrics metrics() const override {
    FluidMetrics result;
    double divergence_squared = 0;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      const int at = y * W + x, left = y * W + (x ? x - 1 : W - 1), above = (y ? y - 1 : H - 1) * W + x;
      const double divergence = double(u_[at]) - u_[left] + double(v_[at]) - v_[above];
      divergence_squared += divergence * divergence;
      result.kinetic_mean += double(u_[at]) * u_[at] + double(v_[at]) * v_[at];
      result.maximum_component = std::max(result.maximum_component, std::max(std::abs(u_[at]), std::abs(v_[at])));
      result.dye_sum += dye_[at];
      result.finite = result.finite && std::isfinite(u_[at]) && std::isfinite(v_[at])
        && std::isfinite(next_u_[at]) && std::isfinite(next_v_[at]) && std::isfinite(pressure_[at]) && std::isfinite(divergence_[at]);
    }
    result.divergence_rms = std::sqrt(divergence_squared / N); result.kinetic_mean /= N;
    result.velocity_hash = hashBytes(v_, N * sizeof(float), hashBytes(u_, N * sizeof(float)));
    result.simulation_updates = steps_;
    return result;
  }
};
} // namespace
FluidScene* makeFluid(bool corrected_dye) { return new(std::nothrow) Fluid(corrected_dye); }
}} // namespace visions::population
