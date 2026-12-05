#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/reaction_diffusion.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef VISIONS_SOURCE_SHA
#define VISIONS_SOURCE_SHA "standalone"
#endif
#define VISIONS_STRINGIFY_INNER(x) #x
#define VISIONS_STRINGIFY(x) VISIONS_STRINGIFY_INNER(x)
#if defined(_MSC_FULL_VER)
#define VISIONS_COMPARISON_COMPILER "MSVC " VISIONS_STRINGIFY(_MSC_FULL_VER)
#else
#define VISIONS_COMPARISON_COMPILER __VERSION__
#endif
namespace {
using namespace visions;
constexpr int W = 112, H = 84, N = W * H;
int integer_scale = 32768;
std::string integer_model = "q15-rounded";
bool validate_live_scene = true;
void require(bool valid, const char* reason) { if (!valid) throw std::runtime_error(reason); }
template<class Real> struct Chemistry {
  std::vector<Real> u, v, next_u, next_v;
  Chemistry() : u(N), v(N), next_u(N), next_v(N) {}
  void swap() { u.swap(next_u); v.swap(next_v); }
};
struct RollingChemistry {
  std::vector<float> u, v, workspace;
  RollingChemistry() : u(N), v(N), workspace(6 * W) {}
};
// Independent real-valued stencil: literal periodic neighbourhood enumeration
// and one Euler step, without the staged integer truncations of grayScottQ12.
template<class Real> void floatingStep(Chemistry<Real>& state, int feed_q12,
                                       int kill_q12, int diffusion_q8) {
  const Real feed = Real(feed_q12) / Real(4096), kill = Real(kill_q12) / Real(4096);
  const Real du = Real(diffusion_q8) / Real(256), dv = du / Real(2);
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    Real lu = 0, lv = 0;
    for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
      const int weight = !dx && !dy ? -20 : (!dx || !dy ? 4 : 1);
      const int at = ((y + dy + H) % H) * W + (x + dx + W) % W;
      lu += state.u[size_t(at)] * Real(weight) / Real(20);
      lv += state.v[size_t(at)] * Real(weight) / Real(20);
    }
    const size_t at = size_t(y * W + x);
    const Real a = state.u[at], b = state.v[at], reaction = a * b * b;
    state.next_u[at] = std::max(Real(0), std::min(Real(1), a + du * lu - reaction + feed * (Real(1) - a)));
    state.next_v[at] = std::max(Real(0), std::min(Real(1), b + dv * lv + reaction - (feed + kill) * b));
  }
  state.swap();
}
unsigned sample(const std::vector<uint8_t>& image, int x, int y) {
  const int sx = x * 7 / 20, sy = y * 7 / 20, fx = x * 7 % 20, fy = y * 7 % 20;
  const int nx = std::min(W - 1, sx + 1), ny = std::min(H - 1, sy + 1);
  const int a = image[size_t(sy * W + sx)] * (20 - fx) + image[size_t(sy * W + nx)] * fx;
  const int b = image[size_t(ny * W + sx)] * (20 - fx) + image[size_t(ny * W + nx)] * fx;
  return unsigned((a * (20 - fy) + b * fy + 200) / 400);
}
std::vector<uint16_t> appearance(const std::vector<uint8_t>& field, const Palette& palette) {
  std::vector<uint16_t> image(320 * 240);
  for (int y = 0; y < 240; ++y) for (int x = 0; x < 320; ++x) {
    const unsigned v = sample(field, x, y);
    const int gradient = int(sample(field, std::min(319, x + 2), y)) - int(sample(field, x, std::min(239, y + 2)));
    const unsigned light = unsigned(std::max(55, std::min(255, 180 + gradient * 3)));
    image[size_t(y * 320 + x)] = population::dim565(palette[12u + v * 242u / 255u], light);
  }
  return image;
}
void writePpm(const std::string& path, const std::vector<uint16_t>& image) {
  std::ofstream file(path, std::ios::binary); require(bool(file), "Cannot open comparison image");
  file << "P6\n320 240\n255\n";
  for (uint16_t color : image) {
    const char rgb[3] = {char((color >> 11) * 255 / 31), char(((color >> 5) & 63u) * 255 / 63), char((color & 31u) * 255 / 31)};
    file.write(rgb, 3);
  }
}
template<class Real> double concentration(Real value) {
  if constexpr (std::is_integral<Real>::value) return double(value) / integer_scale;
  return double(value);
}
struct Topology { unsigned occupied = 0, components = 0, largest = 0; };
template<class Real> Topology topology(const std::vector<Real>& field) {
  Topology result;
  std::vector<uint8_t> visited(N, 0);
  std::vector<int> queue; queue.reserve(N);
  for (int at = 0; at < N; ++at) {
    if (concentration(field[size_t(at)]) <= 0.1) continue;
    ++result.occupied;
    if (visited[size_t(at)]) continue;
    ++result.components; queue.clear(); queue.push_back(at); visited[size_t(at)] = 1;
    for (size_t cursor = 0; cursor < queue.size(); ++cursor) {
      const int here = queue[cursor], x = here % W, y = here / W;
      const int neighbours[4] = {y * W + (x + W - 1) % W, y * W + (x + 1) % W,
                                ((y + H - 1) % H) * W + x, ((y + 1) % H) * W + x};
      for (const int next : neighbours) if (!visited[size_t(next)] && concentration(field[size_t(next)]) > 0.1) {
        visited[size_t(next)] = 1; queue.push_back(next);
      }
    }
    result.largest = std::max(result.largest, unsigned(queue.size()));
  }
  return result;
}
template<class State> void metrics(const State& state, const Chemistry<double>& reference,
                                 unsigned preset, unsigned frame, const char* name) {
  double squared = 0, maximum = 0, mean_v = 0;
  for (size_t i = 0; i < N; ++i) {
    const double a = concentration(state.u[i]), b = concentration(state.v[i]);
    require(std::isfinite(a) && std::isfinite(b) && a >= 0 && a <= 1 && b >= 0 && b <= 1,
            "Concentration is not finite and bounded");
    const double u_error = a - reference.u[i], v_error = b - reference.v[i];
    squared += u_error * u_error + v_error * v_error;
    maximum = std::max(maximum, std::max(std::abs(u_error), std::abs(v_error))); mean_v += b;
  }
  const auto shape = topology(state.v), target = topology(reference.v);
  std::cout << "{\"preset\":" << preset << ",\"frame\":" << frame << ",\"model\":\"" << name
    << "\",\"rms_uv\":" << std::sqrt(squared / (2 * N)) << ",\"max_uv\":" << maximum
    << ",\"mean_v\":" << mean_v / N << ",\"active_cells\":" << shape.occupied
    << ",\"components\":" << shape.components << ",\"largest_component\":" << shape.largest
    << ",\"reference_active_cells\":" << target.occupied << ",\"reference_components\":" << target.components
    << ",\"reference_largest_component\":" << target.largest << "}\n";
}
void snapshot(const std::string& folder, unsigned preset, unsigned frame, unsigned steps,
              const Chemistry<uint16_t>& q, const Chemistry<float>& f, const Chemistry<double>& d, const RollingChemistry& rolling,
              const Scene& scene, const Scene& float_scene) {
  Palette palette; makePalette(4, palette);
  std::vector<uint8_t> iq(N), iff(N), id(N), ir(N);
  for (size_t i = 0; i < N; ++i) {
    iq[i] = uint8_t(std::min(255, int(q.v[i]) * 255 / (1700 * (integer_scale / 4096))));
    iff[i] = uint8_t(std::min(255, int(double(f.v[i]) * 4096 * 255 / 1700)));
    id[i] = uint8_t(std::min(255, int(d.v[i] * 4096 * 255 / 1700)));
    ir[i] = uint8_t(std::min(255, int(rolling.v[i] * 1044480.0f / 1700.0f)));
  }
  const auto image_q = appearance(iq, palette), image_f = appearance(iff, palette), image_d = appearance(id, palette), image_r = appearance(ir, palette);
  std::vector<uint16_t> native(320 * 240), error(320 * 240);
  const RenderContext context{palette, {0.5f, 0.5f}};
  for (int y = 0; y < 240; ++y) scene.renderSpan(0, y, 320, native.data() + y * 320, context);
  require(!validate_live_scene || native == image_q, "Comparison raster does not match the actual selected scene");
  uint64_t hash = hashBytes(q.u.data(), N * sizeof(uint16_t)); hash = hashBytes(q.v.data(), N * sizeof(uint16_t), hash);
  require(!validate_live_scene || scene.stateHash() == population::hashWord(hash, steps), "Comparison integer state does not match the actual scene");
  for (int y = 0; y < 240; ++y) float_scene.renderSpan(0, y, 320, native.data() + y * 320, context);
  require(native == image_r, "Rolling FP32 raster does not match its actual scene alternative");
  hash = hashBytes(rolling.u.data(), N * sizeof(float)); hash = hashBytes(rolling.v.data(), N * sizeof(float), hash);
  require(float_scene.stateHash() == population::hashWord(hash, steps), "Phase-shared FP32 scratch changed chemical state");
  for (int y = 0; y < 240; ++y) for (int x = 0; x < 320; ++x) {
    const size_t at = size_t((y * 7 / 20) * W + x * 7 / 20);
    const auto e = unsigned(std::min(255.0, std::abs(double(q.v[at]) / integer_scale - d.v[at]) * 1020));
    error[size_t(y * 320 + x)] = rgb565(e, e / 3u, 0);
  }
  const std::string stem = folder + "/morphology-" + std::to_string(preset) + "-" + std::to_string(frame);
  writePpm(stem + "-" + integer_model + ".ppm", image_q); writePpm(stem + "-float.ppm", image_f);
  writePpm(stem + "-double.ppm", image_d); writePpm(stem + "-error-" + integer_model + ".ppm", error);
  writePpm(stem + "-rolling-float.ppm", image_r);
  metrics(rolling, d, preset, frame, "float32_rolling");
  metrics(q, d, preset, frame, integer_model.c_str()); metrics(f, d, preset, frame, "float32");
}
} // namespace
int main(int argc, char** argv) {
  try {
    require((argc == 3 || argc == 5) && std::string(argv[1]) == "--out", "Usage: compare_morphology --out EXISTING_DIRECTORY [--kernel q12|q15|q15-rounded]");
    if (argc == 5) { require(std::string(argv[3]) == "--kernel", "Expected --kernel"); integer_model = argv[4]; }
    require(integer_model == "q12" || integer_model == "q15" || integer_model == "q15-rounded", "Unknown integer kernel");
    integer_scale = integer_model == "q12" ? 4096 : 32768;
    validate_live_scene = integer_model == "q15-rounded";
    const auto integer_step = integer_model == "q12" ? population::grayScottQ12 : integer_model == "q15" ? population::grayScottQ15 : population::grayScottQ15Rounded;
    const std::string folder = argv[2];
    std::cout << std::setprecision(10);
    std::cout << "{\"schema\":\"visions.morphology.comparison.v1\",\"grid\":[112,84],\"seed\":1297044048,\"warmup_microsteps\":180,\"microsteps_per_frame\":4,\"palette\":4,\"error_image_full_scale\":0.25,\"physical_qualification\":\"NOT-RUN\"}\n";
    std::cout << "{\"kernel\":\"" << integer_model << "\",\"integer_scale\":" << integer_scale << ",\"live_scene_equality_checked\":" << (validate_live_scene ? "true" : "false") << ",\"rolling_float_scene_equality_checked\":true,\"rolling_float_scene_arena_bytes\":84672}\n";
    std::cout << "{\"source\":\"" << VISIONS_SOURCE_SHA << "\",\"compiler\":\"" << VISIONS_COMPARISON_COMPILER << "\"}\n";
    const int feeds[3] = {143, 150, 220}, kills[3] = {246, 266, 250};
    for (unsigned preset = 0; preset < 3; ++preset) {
      Chemistry<uint16_t> q; Chemistry<float> f; Chemistry<double> d; RollingChemistry rolling;
      population::seedMorphogenQ12(q.u.data(), q.v.data(), W, H, 0x4d4f5250u, preset);
      for (size_t i = 0; i < N; ++i) { q.u[i] = uint16_t(q.u[i] * (integer_scale / 4096)); q.v[i] = uint16_t(q.v[i] * (integer_scale / 4096)); }
      for (size_t i = 0; i < N; ++i) {
        f.u[i] = float(q.u[i]) / float(integer_scale); f.v[i] = float(q.v[i]) / float(integer_scale);
        d.u[i] = double(q.u[i]) / integer_scale; d.v[i] = double(q.v[i]) / integer_scale;
        rolling.u[i] = f.u[i]; rolling.v[i] = f.v[i];
      }
      std::unique_ptr<Scene> scene(createPopulationScene(population::MorphogenIndex));
      std::vector<uint64_t> memory((scene->info().state_bytes + 7) / 8);
      Arena arena(memory.data(), scene->info().state_bytes);
      require(scene->init(arena, 0x4d4f5250u, preset), "Live comparison scene allocation failed");
      std::unique_ptr<Scene> float_scene(population::makeMorphogenFloat());
      std::vector<uint64_t> float_memory((float_scene->info().state_bytes + 7) / 8);
      Arena float_arena(float_memory.data(), float_scene->info().state_bytes);
      require(float_scene->init(float_arena, 0x4d4f5250u, preset) && float_arena.used() == 84672, "Rolling FP32 scene exceeded matched Arena budget");
      const int diffusion = preset == 2 ? 96 : 128;
      double q_us = 0, f_us = 0, d_us = 0, rolling_us = 0;
      for (unsigned step = 1; step <= 4980; ++step) {
        auto a = std::chrono::steady_clock::now();
        integer_step(q.u.data(), q.v.data(), q.next_u.data(), q.next_v.data(), W, H, feeds[preset], kills[preset], diffusion);
        q.swap(); auto b = std::chrono::steady_clock::now();
        floatingStep(f, feeds[preset], kills[preset], diffusion); auto c = std::chrono::steady_clock::now();
        population::grayScottFloatRolling(rolling.u.data(), rolling.v.data(), rolling.workspace.data(), W, H, feeds[preset], kills[preset], diffusion);
        auto r = std::chrono::steady_clock::now();
        floatingStep(d, feeds[preset], kills[preset], diffusion); auto e = std::chrono::steady_clock::now();
        q_us += std::chrono::duration<double, std::micro>(b - a).count();
        f_us += std::chrono::duration<double, std::micro>(c - b).count();
        rolling_us += std::chrono::duration<double, std::micro>(r - c).count();
        d_us += std::chrono::duration<double, std::micro>(e - r).count();
        if (step > 180 && (step - 180) % 4 == 0) {
          FrameContext frame; frame.frame = (step - 180) / 4 - 1; scene->update(frame); float_scene->update(frame);
        }
        if (step == 180 || step == 420 || step == 900 || step == 2580 || step == 4980)
          snapshot(folder, preset, (step - 180) / 4, step, q, f, d, rolling, *scene, *float_scene);
      }
      std::cout << "{\"preset\":" << preset << ",\"host_only_timing\":true,\"microsteps\":4980,\"kernel_mean_us\":" << q_us / 4980
        << ",\"float32_rolling_mean_us\":" << rolling_us / 4980 << ",\"float32_mean_us\":" << f_us / 4980 << ",\"double_mean_us\":" << d_us / 4980 << "}\n";
    }
    return 0;
  } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
