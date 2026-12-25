#include "visions/app.h"
#include "visions/population/fluid.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace visions;
using namespace visions::population;
void require(bool condition, const char* reason) { if (!condition) throw std::runtime_error(reason); }
template<class T> double periodicSample(const std::vector<T>& input, int width, int height, double x, double y) {
  const int ix = int(std::floor(x)), iy = int(std::floor(y));
  const double fx = x - ix, fy = y - iy;
  double result = 0;
  for (int oy = 0; oy < 2; ++oy) for (int ox = 0; ox < 2; ++ox) {
    const int sx = ((ix + ox) % width + width) % width, sy = ((iy + oy) % height + height) % height;
    const double weight = (ox ? fx : 1 - fx) * (oy ? fy : 1 - fy);
    result += input[size_t(sy * width + sx)] * weight;
  }
  return result;
}
void testAdvection() {
  double worst = 0;
  for (int width : {1, 2, 7, 64}) for (int height : {1, 2, 9, 48}) {
    const size_t n = size_t(width * height);
    std::vector<float> u(n + 1), v(n + 1), nu(n + 1, 12345), nv(n + 1, -54321);
    std::vector<uint8_t> dye(n + 1), nd(n + 1, 0xa5);
    uint32_t rng = uint32_t(width * 7541 + height * 6473);
    for (size_t i = 0; i < n; ++i) { u[i] = float(random32(rng) & 8191u) / 2048.0f - 2; v[i] = float(random32(rng) & 8191u) / 2048.0f - 2; dye[i] = uint8_t(random32(rng)); }
    for (float dt : {0.0f, 0.25f, 1.0f}) {
      fluidAdvectVelocity(u.data(), v.data(), nu.data(), nv.data(), width, height, dt, 1);
      for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        const size_t at = size_t(y * width + x);
        const int xm = (x + width - 1) % width, xp = (x + 1) % width;
        const int ym = (y + height - 1) % height, yp = (y + 1) % height;
        const double vx = (double(u[at]) + u[size_t(y * width + xm)] + u[size_t(yp * width + x)] + u[size_t(yp * width + xm)]) / 4;
        const double uy = (double(v[at]) + v[size_t(y * width + xp)] + v[size_t(ym * width + x)] + v[size_t(ym * width + xp)]) / 4;
        const double a = periodicSample(u, width, height, x - dt * double(u[at]), y - dt * uy);
        const double b = periodicSample(v, width, height, x - dt * vx, y - dt * double(v[at]));
        worst = std::max(worst, std::max(std::abs(double(nu[at]) - a), std::abs(double(nv[at]) - b)));
      }
    }
    require(nu[n] == 12345 && nv[n] == -54321, "Velocity advection exceeded array bounds");
    std::fill(u.begin(), u.end(), 1.0f); std::fill(v.begin(), v.end(), 0.0f);
    fluidAdvectDye(dye.data(), u.data(), v.data(), nd.data(), width, height, 1, 1);
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x)
      require(nd[size_t(y * width + x)] == dye[size_t(y * width + (x + width - 1) % width)], "Integer dye translation is not exact");
    require(nd[n] == 0xa5, "Dye advection exceeded array bounds");
    fluidAdvectDyeCorrected(dye.data(), u.data(), v.data(), nd.data(), nu.data(), width, height, 1, 1);
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x)
      require(nd[size_t(y * width + x)] == dye[size_t(y * width + (x + width - 1) % width)], "Corrected integer dye translation is not exact");
    std::fill(dye.begin(), dye.end(), uint8_t(173));
    std::fill(u.begin(), u.end(), 1.25f); std::fill(v.begin(), v.end(), -0.75f);
    fluidAdvectVelocity(u.data(), v.data(), nu.data(), nv.data(), width, height, 1, 1);
    fluidAdvectDye(dye.data(), u.data(), v.data(), nd.data(), width, height, 1, 1);
    for (size_t i = 0; i < n; ++i) require(nu[i] == 1.25f && nv[i] == -0.75f && nd[i] == 173, "Advection changed a constant field");
    fluidAdvectDyeCorrected(dye.data(), u.data(), v.data(), nd.data(), nu.data(), width, height, 1, 1);
    for (size_t i = 0; i < n; ++i) require(nd[i] == 173, "Corrected dye changed a constant field");
    require(nu[n] == 12345 && nd[n] == 0xa5, "Corrected invariance checks exceeded array bounds");
  }
  require(worst < 2e-5, "MAC advection differs excessively from independent double interpolation");
  std::cout << "{\"check\":\"advection\",\"maximum_velocity_error\":" << worst << ",\"tolerance\":0.00002,\"status\":\"PASS\"}\n";
}
void testCorrectedDye() {
  unsigned worst = 0;
  for (int width : {1, 2, 7, 64}) for (int height : {1, 2, 9, 48}) {
    const size_t n = size_t(width * height);
    std::vector<float> u(n), v(n), predictor(n + 1, 12345);
    std::vector<uint8_t> dye(n), output(n + 1, 0xa5);
    std::vector<double> reference(n), source(n);
    uint32_t rng = uint32_t(width * 1949 + height * 7541);
    for (size_t i = 0; i < n; ++i) {
      u[i] = float(random32(rng) & 4095u) / 1024.0f - 2;
      v[i] = float(random32(rng) & 4095u) / 1024.0f - 2;
      dye[i] = uint8_t(random32(rng)); source[i] = dye[i];
    }
    for (float dt : {0.0f, 0.25f, 1.0f}) {
      for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        const size_t at = size_t(y * width + x), left = size_t(y * width + (x + width - 1) % width), above = size_t(((y + height - 1) % height) * width + x);
        const double ux = (double(u[at]) + u[left]) / 2, vy = (double(v[at]) + v[above]) / 2;
        reference[at] = periodicSample(source, width, height, x - dt * ux, y - dt * vy);
      }
      fluidAdvectDyeCorrected(dye.data(), u.data(), v.data(), output.data(), predictor.data(), width, height, dt, 1);
      for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        const size_t at = size_t(y * width + x), left = size_t(y * width + (x + width - 1) % width), above = size_t(((y + height - 1) % height) * width + x);
        const double ux = (double(u[at]) + u[left]) / 2, vy = (double(v[at]) + v[above]) / 2;
        const double back = periodicSample(reference, width, height, x + dt * ux, y + dt * vy);
        const int dx = int(std::floor(x - dt * ux)), dy = int(std::floor(y - dt * vy));
        unsigned lo = 255, hi = 0;
        for (int oy = 0; oy < 2; ++oy) for (int ox = 0; ox < 2; ++ox) {
          const int sx = ((dx + ox) % width + width) % width, sy = ((dy + oy) % height + height) % height;
          const unsigned value = dye[size_t(sy * width + sx)]; lo = std::min(lo, value); hi = std::max(hi, value);
        }
        const double corrected = std::max(double(lo), std::min(double(hi), reference[at] + (source[at] - back) / 2));
        worst = std::max(worst, unsigned(std::abs(int(output[at]) - int(corrected))));
        require(output[at] >= lo && output[at] <= hi, "Corrected dye created a new departure-neighbourhood extremum");
      }
      require(predictor[n] == 12345 && output[n] == 0xa5, "Corrected dye exceeded predictor/output payload");
    }
  }
  require(worst <= 1, "Corrected dye differs by more than one byte unit from independent double oracle");
  constexpr int width = 64, height = 48, n = width * height, steps = 20;
  std::vector<float> u(n, 0.625f), v(n, -0.375f), predictor(n);
  std::vector<uint8_t> first(n), corrected(n), next_first(n), next_corrected(n);
  const auto analytic = [](double x, double y) { return 128 + 60 * std::sin(x * 6.283185307179586 / 16) + 40 * std::cos(y * 6.283185307179586 / 16); };
  for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) first[size_t(y * width + x)] = corrected[size_t(y * width + x)] = uint8_t(analytic(x,y));
  for (int step = 0; step < steps; ++step) {
    fluidAdvectDye(first.data(), u.data(), v.data(), next_first.data(), width, height, 1, 1);
    fluidAdvectDyeCorrected(corrected.data(), u.data(), v.data(), next_corrected.data(), predictor.data(), width, height, 1, 1);
    first.swap(next_first); corrected.swap(next_corrected);
  }
  double first_error = 0, corrected_error = 0;
  for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
    const size_t at = size_t(y * width + x); const double exact = analytic(x - 0.625 * steps, y + 0.375 * steps);
    first_error += (first[at] - exact) * (first[at] - exact); corrected_error += (corrected[at] - exact) * (corrected[at] - exact);
  }
  first_error = std::sqrt(first_error / n); corrected_error = std::sqrt(corrected_error / n);
  require(corrected_error < first_error, "Corrected dye did not improve the matched smooth-transport cohort");
  std::cout << "{\"check\":\"corrected-dye\",\"maximum_oracle_byte_difference\":" << worst << ",\"smooth_transport_steps\":20,\"first_order_rms\":" << first_error
    << ",\"corrected_rms\":" << corrected_error << ",\"status\":\"PASS\"}\n";
}
double rms(const std::vector<float>& values, size_t n) {
  double sum = 0; for (size_t i = 0; i < n; ++i) sum += double(values[i]) * values[i];
  return std::sqrt(sum / double(n));
}
void testProjection() {
  double worst = 0, worst_ratio = 0;
  for (int width : {1, 2, 7, 64}) for (int height : {1, 2, 9, 48}) for (unsigned iterations : {0u, 1u, 7u, 20u}) {
    const size_t n = size_t(width * height);
    std::vector<float> u(n + 1), v(n + 1), pressure(n + 1), divergence(n + 1, 12345), scratch(n + 1, -54321);
    uint32_t rng = uint32_t(width * 7151 + height * 977 + iterations * 41);
    for (size_t i = 0; i < n; ++i) {
      u[i] = float(random32(rng) & 4095u) / 1024.0f - 2; v[i] = float(random32(rng) & 4095u) / 1024.0f - 2;
      pressure[i] = iterations == 20 ? 0.0f : float(random32(rng) & 1023u) / 4096.0f;
    }
    u[n] = 2345; v[n] = -2345; pressure[n] = 6789;
    const auto old_u = u, old_v = v;
    std::vector<double> p(n, 0), next(n), div(n);
    for (size_t i = 0; i < n; ++i) p[i] = pressure[i];
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
      const size_t at = size_t(y * width + x), left = size_t(y * width + (x + width - 1) % width), above = size_t(((y + height - 1) % height) * width + x);
      div[at] = double(u[at]) - u[left] + double(v[at]) - v[above];
    }
    for (unsigned step = 0; step < iterations; ++step) {
      for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        const size_t at = size_t(y * width + x);
        double sum = 0;
        for (const auto& offset : {std::pair<int,int>{-1,0}, {1,0}, {0,-1}, {0,1}})
          sum += p[size_t(((y + offset.second + height) % height) * width + (x + offset.first + width) % width)];
        next[at] = p[at] + ((sum - div[at]) / 4 - p[at]) * (2.0 / 3.0);
      }
      p.swap(next);
    }
    fluidProject(u.data(), v.data(), pressure.data(), divergence.data(), scratch.data(), width, height, iterations);
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
      const size_t at = size_t(y * width + x), right = size_t(y * width + (x + 1) % width), below = size_t(((y + 1) % height) * width + x);
      const double au = double(old_u[at]) - (p[right] - p[at]), av = double(old_v[at]) - (p[below] - p[at]);
      worst = std::max(worst, std::max(std::abs(double(u[at]) - au), std::abs(double(v[at]) - av)));
      require(std::abs(double(pressure[at]) - p[at]) < 3e-6, "Projection pressure differs from independent Jacobi oracle");
    }
    const double before = rms(divergence, n);
    fluidDivergence(u.data(), v.data(), divergence.data(), width, height);
    const double after = rms(divergence, n);
    if (iterations == 20 && before > 1e-8) {
      worst_ratio = std::max(worst_ratio, after / before);
      require(after < before * 0.12, "Twenty projection iterations failed to reduce random-field divergence");
    }
    require(u[n] == 2345 && v[n] == -2345 && pressure[n] == 6789 && divergence[n] == 12345 && scratch[n] == -54321, "Projection exceeded exact payloads");
  }
  require(worst < 3e-6, "Projection velocity differs from independent double stencil");
  // Manufactured pressure gradients must disappear. Checkerboard catches the
  // even-grid oscillation of unweighted Jacobi on a periodic domain.
  constexpr int width = 16, height = 12, n = width * height;
  for (bool checkerboard : {false, true}) {
    std::vector<float> u(n), v(n), p(n), div(n), scratch(n), phi(n);
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x)
      phi[size_t(y * width + x)] = checkerboard ? float((x + y) & 1 ? 1 : -1) : float(std::sin(x * 6.283185307179586 * 2 / width) + std::cos(y * 6.283185307179586 * 2 / height));
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
      const size_t at = size_t(y * width + x);
      u[at] = phi[size_t(y * width + (x + 1) % width)] - phi[at];
      v[at] = phi[size_t(((y + 1) % height) * width + x)] - phi[at];
    }
    fluidProject(u.data(), v.data(), p.data(), div.data(), scratch.data(), width, height, 192);
    require(rms(u, n) < 3e-5 && rms(v, n) < 3e-5, "Projection failed manufactured gradient/checkerboard cancellation");
  }
  std::cout << "{\"check\":\"projection\",\"maximum_velocity_error\":" << worst << ",\"maximum_random_divergence_ratio_20\":" << worst_ratio << ",\"status\":\"PASS\"}\n";
}
std::vector<uint16_t> render(const Scene& scene, unsigned palette_index) {
  Palette palette{}; makePalette(palette_index, palette); RenderContext context{palette, {}};
  std::vector<uint16_t> image(320 * 240);
  for (int y = 0; y < 240; ++y) scene.renderSpan(0, y, 320, image.data() + y * 320, context);
  return image;
}
void ppm(const std::string& path, const std::vector<uint16_t>& pixels) {
  std::ofstream file(path, std::ios::binary); require(bool(file), "Cannot write fluid image"); file << "P6\n320 240\n255\n";
  for (uint16_t p : pixels) { const char rgb[3] = {char((p >> 11) * 255 / 31), char(((p >> 5) & 63u) * 255 / 63), char((p & 31u) * 255 / 31)}; file.write(rgb, 3); }
}
void testScenes(const std::string& gallery, bool corrected_dye) {
  for (unsigned preset = 0; preset < 3; ++preset) {
    std::unique_ptr<FluidScene> a(makeFluid(corrected_dye)), b(makeFluid(corrected_dye));
    const SceneInfo info = a->info();
    require(info.state_bytes == 79872, "Fluid budget changed");
    std::vector<uint64_t> ma((info.state_bytes + 7) / 8 + 1, 0x123456789abcdef0ull), mb(ma.size());
    for (size_t capacity : {size_t(0), info.state_bytes / 2, info.state_bytes - 1}) {
      Arena rejected(ma.data(), capacity); require(!a->init(rejected, info.default_seed, preset) && rejected.failed(), "Fluid admission accepted insufficient memory"); a.reset(makeFluid(corrected_dye));
    }
    Arena aa(ma.data(), info.state_bytes), ab(mb.data(), info.state_bytes);
    const auto init_start = std::chrono::steady_clock::now();
    require(a->init(aa, info.default_seed, preset), "Fluid init failed");
    const double init_us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - init_start).count();
    require(b->init(ab, info.default_seed, preset), "Fluid replay init failed");
    require(aa.used() == info.state_bytes && ab.used() == info.state_bytes, "Fluid did not match exact admitted budget");
    require(a->metrics().simulation_updates == 0 && b->metrics().simulation_updates == 0, "Fluid init performed hidden simulation updates");
    require(a->metrics().divergence_rms < 1e-6, "Analytic fluid initial field is not discretely solenoidal");
    float peak_velocity = 0; double peak_divergence = 0, update_us = 0;
    std::vector<uint16_t> previous;
    for (unsigned step = 0; step <= 1200; ++step) {
      if (step) {
        FrameContext f; f.frame = step - 1;
        const auto begin = std::chrono::steady_clock::now(); a->update(f);
        update_us += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - begin).count(); b->update(f);
      }
      require(a->stateHash() == b->stateHash(), "Fluid fixed-seed replay diverged");
      const auto m = a->metrics();
      require(m.finite && m.maximum_component < 4 && std::isfinite(m.divergence_rms), "Fluid failed finite velocity bound");
      peak_velocity = std::max(peak_velocity, m.maximum_component); peak_divergence = std::max(peak_divergence, m.divergence_rms);
      if (!gallery.empty() && step >= 183 && step <= 300 && step % 3 == 0)
        ppm(gallery + "/fluid-" + std::to_string(preset) + "-motion-" + std::to_string((step - 183) / 3) + ".ppm", render(*a, 5));
      if (step == 0 || step == 60 || step == 180 || step == 600 || step == 1200) {
        const auto image = render(*a, 5); require(image == render(*b, 5), "Fluid replay images differ");
        require(previous.empty() || previous != image, "Fluid motion froze between snapshots"); previous = image;
        if (!gallery.empty()) {
          ppm(gallery + "/fluid-" + std::to_string(preset) + "-" + std::to_string(step) + ".ppm", image);
          if (step == 600) for (unsigned palette : {0u, 1u, 2u, 3u, 4u, 6u, 7u}) ppm(gallery + "/fluid-" + std::to_string(preset) + "-palette" + std::to_string(palette) + ".ppm", render(*a, palette));
        }
        std::cout << "{\"check\":\"scene\",\"preset\":" << preset << ",\"step\":" << step << ",\"state_hash\":\"" << std::hex << a->stateHash()
          << "\",\"frame_hash\":\"" << hashBytes(image.data(), image.size() * sizeof(uint16_t)) << "\",\"velocity_hash\":\"" << m.velocity_hash << std::dec << "\",\"divergence_rms\":" << m.divergence_rms
          << ",\"maximum_component\":" << m.maximum_component << ",\"dye_sum\":" << m.dye_sum << ",\"status\":\"PASS\"}\n";
      }
    }
    Palette palette{}; makePalette(5, palette); RenderContext context{palette, {}}; const auto whole = render(*a, 5);
    a->renderSpan(320, 239, 0, nullptr, context);
    const uint64_t state = a->stateHash(); uint32_t rng = 0x5346414cu;
    for (int y = 239; y >= 0; --y) for (int x = 0; x < 320;) {
      const int count = std::min(320 - x, int(random32(rng) % 37) + 1); std::array<uint16_t, 39> span; span.fill(0xa55a);
      a->renderSpan(x, y, count, span.data() + 1, context);
      require(span.front() == 0xa55a && span[size_t(count + 1)] == 0xa55a, "Fluid span exceeded destination");
      for (int k = 0; k < count; ++k) require(span[size_t(k + 1)] == whole[size_t(y * 320 + x + k)], "Fluid span partition changed pixels");
      x += count;
    }
    require(state == a->stateHash(), "Fluid render mutated state");
    for (int corner = 0; corner < 4; ++corner) {
      FrameContext f; f.params = {float(corner & 1), float((corner >> 1) & 1)};
      for (int step = 0; step < 128; ++step) {
        a->update(f); b->update(f); require(a->stateHash() == b->stateHash(), "Fluid parameter replay differs");
        require(a->metrics().finite && a->metrics().maximum_component < 4, "Fluid parameter endpoint escaped bounds");
      }
      require(a->metrics().finite && a->metrics().maximum_component < 4, "Fluid parameter endpoint escaped bounds");
    }
    require(aa.used() == info.state_bytes && ma.back() == 0x123456789abcdef0ull, "Fluid allocated after init or exceeded Arena");
    std::cout << "{\"check\":\"summary\",\"preset\":" << preset << ",\"arena_bytes\":" << aa.used()
      << ",\"peak_component\":" << peak_velocity << ",\"peak_divergence_rms\":" << peak_divergence
      << ",\"host_init_us\":" << init_us << ",\"host_update_mean_us\":" << update_us / 1200 << ",\"physical\":\"NOT-RUN\",\"status\":\"PASS\"}\n";
  }
}
} // namespace
int main(int argc, char** argv) {
  try {
    std::string gallery; bool corrected = true;
    for (int i = 1; i < argc; ++i) {
      if (std::string(argv[i]) == "--gallery" && i + 1 < argc) gallery = argv[++i];
      else if (std::string(argv[i]) == "--first-order") corrected = false;
      else require(false, "Usage: population_fluid_tests [--gallery EXISTING_DIRECTORY] [--first-order]");
    }
    std::cout << std::setprecision(10) << "{\"configuration\":\"fluid-64x48\",\"seed\":1179407689,\"warmup_updates\":0,\"pressure_iterations\":20,\"preview_palette\":5,\"dye_model\":\"" << (corrected ? "bounded-maccormack" : "first-order") << "\"}\n";
    testAdvection(); testCorrectedDye(); testProjection(); testScenes(gallery, corrected); return 0;
  } catch (const std::exception& error) { std::cerr << "FAIL: " << error.what() << '\n'; return 1; }
}
