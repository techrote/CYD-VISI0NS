#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/reaction_diffusion.h"
#include "visions/population/morphogen_raster.h"
#include "visions/population/cellular.h"
#include "visions/population/chemotaxis.h"
#include "visions/population/depth_reciprocal.h"
#include "visions/population/signed_quotient_stepper.h"
#include "visions/population/ocean_ray.h"
#include "visions/compute.h"
#include <array>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace visions;
void require(bool okay, const char* why) { if (!okay) throw std::runtime_error(why); }
void render(const Scene& scene, std::vector<uint16_t>& image, const RenderContext& context) {
  for (int y = 0; y < 240; ++y) scene.renderSpan(0, y, 320, image.data() + y * 320, context);
}
void writePpm(const std::string& path, const std::vector<uint16_t>& image) {
  std::ofstream out(path, std::ios::binary); require(bool(out), "Cannot open preview output");
  out << "P6\n320 240\n255\n";
  for (uint16_t c : image) {
    const char pixel[3] = {char(((c >> 11) & 31) * 255 / 31), char(((c >> 5) & 63) * 255 / 63), char((c & 31) * 255 / 31)};
    out.write(pixel, 3);
  }
}
void testChemistry() {
  constexpr int w = 13, h = 11, n = w * h;
  std::array<uint16_t, n> u{}, v{}, nu{}, nv{};
  u.fill(4096);
  population::grayScottQ12(u.data(), v.data(), nu.data(), nv.data(), w, h, 143, 254);
  for (int i = 0; i < n; ++i) require(nu[i] == 4096 && nv[i] == 0, "Homogeneous Gray-Scott equilibrium changed");
  uint32_t rng = 435324u;
  for (int i = 0; i < n; ++i) { u[i] = uint16_t(random32(rng) % 4097); v[i] = uint16_t(random32(rng) % 4097); }
  // General random concentrations exercise overflow limits, clamping and the
  // periodic boundary at a width not divisible by any SIMD/packed word size.
  for (int step = 0; step < 300; ++step) {
    population::grayScottQ12(u.data(), v.data(), nu.data(), nv.data(), w, h, 100 + step % 80, 220 + step % 60);
    for (int i = 0; i < n; ++i) require(nu[i] <= 4096 && nv[i] <= 4096, "Chemistry escaped declared Q12 bounds");
    u.swap(nu); v.swap(nv);
  }
}
void testHighPrecisionChemistry() {
  constexpr int width = 13, height = 11, size = width * height;
  std::array<uint16_t, size> u{}, v{}, next_u{}, next_v{};
  uint32_t rng = 0x513135u;
  for (bool rounding : {false, true}) for (int diffusion : {0, 96, 128, 256}) {
    for (int trial = 0; trial < 20; ++trial) {
      for (int i = 0; i < size; ++i) { u[i] = uint16_t(random32(rng) % 32769u); v[i] = uint16_t(random32(rng) % 32769u); }
      u[0] = v[0] = 32768; u[1] = v[1] = 0;
      const int feed = trial == 0 ? 4096 : int(random32(rng) % 4097u);
      const int kill = trial == 0 ? 4096 : int(random32(rng) % 4097u);
      if (rounding) population::grayScottQ15Rounded(u.data(), v.data(), next_u.data(), next_v.data(), width, height, feed, kill, diffusion);
      else population::grayScottQ15(u.data(), v.data(), next_u.data(), next_v.data(), width, height, feed, kill, diffusion);
      const auto divide = [rounding](int64_t value, int64_t denominator) {
        if (rounding) value += value < 0 ? -(denominator / 2) : denominator / 2;
        return value / denominator;
      };
      for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        int64_t lu = 0, lv = 0;
        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
          const int weight = !dx && !dy ? -20 : (!dx || !dy ? 4 : 1);
          const int at = ((y + dy + height) % height) * width + (x + dx + width) % width;
          lu += int64_t(weight) * u[at]; lv += int64_t(weight) * v[at];
        }
        const int at = y * width + x; const int64_t a = u[at], b = v[at];
        const int64_t reaction = divide(divide(a * b, 32768) * b, 32768);
        const int64_t na = a + divide(divide(lu, 20) * diffusion, 256) - reaction + divide(feed * (32768 - a), 4096);
        const int64_t nb = b + divide(divide(lv, 20) * diffusion, 512) + reaction - divide((feed + kill) * b, 4096);
        const auto bounded = [](int64_t value) { return uint16_t(std::max(int64_t(0), std::min(int64_t(32768), value))); };
        require(next_u[at] == bounded(na) && next_v[at] == bounded(nb), "Q15 chemistry differs from independent int64 stencil oracle");
      }
    }
  }
}
void testRollingFloatChemistry() {
  double maximum_error = 0;
  for (int w : {1, 2, 7, 112}) for (int h : {1, 2, 9, 84}) for (int diffusion : {0, 96, 128, 256}) {
    const size_t n = size_t(w * h);
    std::vector<float> u(n + 1), v(n + 1), scratch(size_t(6 * w + 1), 0);
    uint32_t rng = uint32_t(w * 1009 + h * 31 + diffusion);
    for (size_t i = 0; i < n; ++i) { u[i] = float(random32(rng) & 65535u) / 65535.0f; v[i] = float(random32(rng) & 65535u) / 65535.0f; }
    u[n] = 12345; v[n] = -54321; scratch[size_t(6 * w)] = 8192;
    const auto old_u = u, old_v = v;
    population::grayScottFloatRolling(u.data(), v.data(), scratch.data(), w, h, 143, 246, diffusion);
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
      double lu = 0, lv = 0;
      for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
        const double weight = !dx && !dy ? -1.0 : (!dx || !dy ? 0.2 : 0.05);
        const size_t at = size_t(((y + dy + h) % h) * w + (x + dx + w) % w);
        lu += weight * old_u[at]; lv += weight * old_v[at];
      }
      const size_t at = size_t(y * w + x); const double a = old_u[at], b = old_v[at], reaction = a * b * b;
      const double au = std::max(0.0, std::min(1.0, a + lu * diffusion / 256 - reaction + (143.0 / 4096) * (1 - a)));
      const double av = std::max(0.0, std::min(1.0, b + lv * diffusion / 512 + reaction - (389.0 / 4096) * b));
      maximum_error = std::max(maximum_error, std::max(std::abs(double(u[at]) - au), std::abs(double(v[at]) - av)));
      require(std::isfinite(u[at]) && std::isfinite(v[at]) && u[at] >= 0 && u[at] <= 1 && v[at] >= 0 && v[at] <= 1, "Rolling FP32 concentration escaped bounds");
    }
    require(u[n] == 12345 && v[n] == -54321 && scratch[size_t(6 * w)] == 8192, "Rolling FP32 exceeded exact state/scratch bounds");
  }
  require(maximum_error < 1e-6, "Rolling FP32 one-step error exceeded declared local tolerance");
  std::cout << "Rolling FP32 one-step maximum concentration error=" << maximum_error << '\n';
}
void testMorphogenRaster() {
  constexpr size_t size = 112 * 84;
  std::array<uint8_t, size> field{};
  std::array<uint16_t, 322> reference{}, rolling{};
  uint32_t rng = 0x52415354u;
  size_t checked_pixels = 0;
  for (unsigned pattern = 0; pattern < 8; ++pattern) {
    for (size_t i = 0; i < size; ++i) {
      switch (pattern) {
        case 0: field[i] = 0; break;
        case 1: field[i] = 255; break;
        case 2: field[i] = uint8_t((i + i / 112) % 2u ? 255 : 0); break;
        case 3: field[i] = uint8_t((i % 112) * 255u / 111u); break;
        case 4: field[i] = uint8_t((i / 112) * 255u / 83u); break;
        case 5: field[i] = uint8_t(i == 0 || i == size - 1 ? 255 : 0); break;
        default: field[i] = uint8_t(random32(rng)); break;
      }
    }
    const uint64_t before = hashBytes(field.data(), field.size());
    Palette palette{}; makePalette(pattern, palette);
    population::morphogenRasterReference(nullptr, palette, 320, 239, 0, nullptr);
    population::morphogenRasterRolling(nullptr, palette, 320, 239, 0, nullptr);
    for (int y = 0; y < 240; ++y) {
      reference.fill(0xa55a); rolling.fill(0xa55a);
      population::morphogenRasterReference(field.data(), palette, 0, y, 320, reference.data() + 1);
      population::morphogenRasterRolling(field.data(), palette, 0, y, 320, rolling.data() + 1);
      require(reference == rolling, "Rolling morphology raster differs from exact reference row");
      require(rolling.front() == 0xa55a && rolling.back() == 0xa55a, "Morphology raster wrote beyond a full row");
      for (int x = 0; x < 320;) {
        const int count = std::min(320 - x, int(random32(rng) % 41u) + 1);
        rolling.fill(0xa55a);
        population::morphogenRasterRolling(field.data(), palette, x, y, count, rolling.data() + 1);
        for (int k = 0; k < count; ++k) require(rolling[size_t(k + 1)] == reference[size_t(x + k + 1)], "Rolling raster changed with span partition");
        require(rolling.front() == 0xa55a && rolling[size_t(count + 1)] == 0xa55a, "Rolling raster exceeded a short span");
        checked_pixels += size_t(count); x += count;
      }
    }
    // Every possible start, including one-pixel tails and look-ahead clamping.
    for (int y : {0, 1, 2, 237, 238, 239}) for (int x = 0; x < 320; ++x) {
      for (int requested : {1, 2, 3, 7, 16, 63, 320}) {
        const int count = std::min(320 - x, requested);
        reference.fill(0xa55a); rolling.fill(0xa55a);
        population::morphogenRasterReference(field.data(), palette, x, y, count, reference.data() + 1);
        population::morphogenRasterRolling(field.data(), palette, x, y, count, rolling.data() + 1);
        require(reference == rolling, "Rolling raster boundary span differs from reference");
        checked_pixels += size_t(count);
      }
    }
    require(hashBytes(field.data(), field.size()) == before, "Morphology raster changed source field");
  }
  std::cout << "Morphology rolling raster: " << checked_pixels << " exact partitioned/boundary pixels\n";
}
void testMorphogenSeedPrecision() {
  for (int w : {7, 19, 112}) for (int h : {7, 25, 84}) for (unsigned preset = 0; preset < 3; ++preset) {
    const size_t size = size_t(w * h);
    std::vector<uint16_t> u(size), v(size);
    std::vector<float> fu(size), fv(size);
    population::seedMorphogenQ12(u.data(), v.data(), w, h, 0x4d4f5250u, preset);
    population::seedMorphogenFloat(fu.data(), fv.data(), w, h, 0x4d4f5250u, preset);
    for (size_t i = 0; i < size; ++i) require(fu[i] == float(u[i]) / 4096.0f && fv[i] == float(v[i]) / 4096.0f, "Morphology precision variants have different initial fields");
  }
}
class ReversePartitions final : public ComputeExecutor {
 public:
  unsigned calls = 0;
  void forRows(unsigned rows, Function function, void* context) override {
    ++calls;
    unsigned end = rows, stride = 1 + calls % 7;
    while (end) {
      const unsigned begin = end > stride ? end - stride : 0;
      function(context, begin, end); end = begin; stride = stride % 7 + 1;
    }
  }
};
void testComputePartitions() {
  for (const size_t index : {size_t(population::MorphogenIndex), size_t(population::ReticulumIndex),
                             size_t(population::OceanIndex), size_t(population::SaltglassDunesVoxelIndex)}) {
    for (unsigned preset = 0; preset < 3; ++preset) {
      std::unique_ptr<Scene> serial(createPopulationScene(index)), partitioned(createPopulationScene(index));
      const auto& info = serial->info();
      std::vector<uint64_t> a((info.state_bytes + 7) / 8), b((info.state_bytes + 7) / 8);
      Arena aa(a.data(), info.state_bytes), ab(b.data(), info.state_bytes);
      require(serial->init(aa, info.default_seed, preset) && partitioned->init(ab, info.default_seed, preset), "Compute test scene admission failed");
      require(serial->supportsParallelUpdate(), "Expected scene does not expose compute support");
      ReversePartitions executor;
      Palette palette; makePalette(0, palette);
      std::vector<uint16_t> image_a(320 * 240), image_b(320 * 240);
      for (uint32_t step = 0; step < 48; ++step) {
        FrameContext frame; frame.frame = step; frame.params = {float(step % 7) / 6, float((step * 3) % 11) / 10};
        serial->update(frame); frame.compute = &executor; partitioned->update(frame);
        require(serial->stateHash() == partitioned->stateHash(), "Compute row order changed scene state");
        if (step % 8 == 0 || step == 47) {
          const RenderContext context{palette, frame.params}; render(*serial, image_a, context); render(*partitioned, image_b, context);
          require(image_a == image_b, "Compute partition changed full-frame pixels");
        }
      }
      const unsigned expected_calls = index == population::MorphogenIndex ? 192u
                                    : index == population::OceanIndex ? 96u : 48u;
      require(executor.calls == expected_calls, "Missing per-microstep compute barrier");
      require(aa.used() == ab.used() && aa.used() == info.state_bytes, "Compute path changed Arena use");
    }
  }
}
void testRawRowKernels() {
  for (int w : {1, 7, 112}) for (int h : {1, 9, 84}) {
    const size_t n = size_t(w * h);
    std::vector<uint16_t> u(n), v(n), au(n), av(n), bu(n + 2, 0xa55a), bv(n + 2, 0xa55a);
    std::vector<uint8_t> heat(n), heat_a(n), heat_b(n + 2, 0xa5);
    uint32_t rng = uint32_t(w * 71 + h);
    for (size_t i = 0; i < n; ++i) { u[i] = uint16_t(random32(rng) % 32769u); v[i] = uint16_t(random32(rng) % 32769u); heat[i] = uint8_t(random32(rng)); }
    population::grayScottQ15Rounded(u.data(), v.data(), au.data(), av.data(), w, h, 143, 246, 128);
    population::diffuseTrail8(heat.data(), heat_a.data(), w, h, 242);
    for (int y = h - 1; y >= 0; --y) {
      population::grayScottQ15RoundedRows(u.data(), v.data(), bu.data() + 1, bv.data() + 1, w, h, 143, 246, 128, unsigned(y), unsigned(y + 1));
      population::diffuseTrail8Rows(heat.data(), heat_b.data() + 1, w, h, 242, unsigned(y), unsigned(y + 1));
    }
    for (size_t i = 0; i < n; ++i) require(au[i] == bu[i + 1] && av[i] == bv[i + 1] && heat_a[i] == heat_b[i + 1], "Reversed rows differ from complete kernel");
    require(bu.front() == 0xa55a && bu.back() == 0xa55a && bv.front() == 0xa55a && bv.back() == 0xa55a && heat_b.front() == 0xa5 && heat_b.back() == 0xa5, "Row kernel escaped output extent");
  }
}
void testPackedCellular() {
  const std::array<std::array<int, 2>, 5> dimensions{{{{1, 1}}, {{1, 7}}, {{7, 5}}, {{16, 9}}, {{160, 120}}}};
  for (const auto& d : dimensions) for (bool neural : {false, true}) for (unsigned threshold : {1u, 2u, 3u, 8u}) {
    const int w = d[0], h = d[1], n = w * h;
    const size_t bytes = size_t((n + 3) / 4);
    std::vector<uint8_t> byte_cells(size_t(n), 0), byte_next(size_t(n), 0);
    std::vector<uint8_t> packed(bytes + 1, 0), next(bytes + 1, 0);
    packed[bytes] = next[bytes] = 0xa5;
    uint32_t rng = uint32_t(n) ^ 0x43594du;
    for (int i = 0; i < n; ++i) {
      const unsigned state = random32(rng) & 3u;
      byte_cells[size_t(i)] = uint8_t(state);
      packed[size_t(i >> 2)] |= uint8_t(state << ((i & 3) * 2));
    }
    for (int step = 0; step < 40; ++step) {
      // Independent unpacked oracle: literal neighbourhood enumeration rather
      // than the packed implementation's precomputed neighbour addresses.
      for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        const unsigned state = byte_cells[size_t(y * w + x)];
        unsigned active = 0;
        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
          if (!dx && !dy) continue;
          const int nx = (x + dx + w) % w, ny = (y + dy + h) % h;
          if (byte_cells[size_t(ny * w + nx)] == 1u) ++active;
        }
        unsigned value = 0;
        if (state == 0) value = neural ? unsigned(active == threshold) : unsigned(active >= threshold);
        else if (state == 1) value = 2;
        else if (state == 2) value = neural ? 0u : 3u;
        byte_next[size_t(y * w + x)] = uint8_t(value);
      }
      population::excitablePackedStep(packed.data(), next.data(), w, h, threshold, neural);
      for (int i = 0; i < n; ++i) require(((next[size_t(i >> 2)] >> ((i & 3) * 2)) & 3u) == byte_next[size_t(i)], "Packed excitable state diverged from byte oracle");
      require(next[bytes] == 0xa5 && packed[bytes] == 0xa5, "Packed automaton exceeded exact byte budget");
      packed.swap(next); byte_cells.swap(byte_next);
    }
  }
}
void testSineApproximation() {
  double maximum = 0;
  for (uint32_t phase = 0; phase < 65536u; ++phase) {
    const double reference = 32767.0 * std::sin(double(phase) * 6.2831853071795864769 / 65536.0);
    maximum = std::max(maximum, std::abs(double(population::sine(phase)) - reference));
  }
  require(maximum <= 4.0, "Population LUT exceeded four Q15 units of absolute error");
  std::cout << "Population sine: exhaustive 65536 phases, maximum absolute Q15 error=" << maximum << '\n';
}
void testTrailDiffusion() {
  for (const int width : {1, 3, 13, 160}) for (const int height : {1, 2, 17, 120}) {
    const size_t size = size_t(width * height);
    std::vector<uint8_t> input(size), next(size + 1);
    uint32_t rng = uint32_t(width * 7541 + height * 1233);
    for (auto& v : input) v = uint8_t(random32(rng));
    for (const uint8_t retention : {uint8_t(0), uint8_t(232), uint8_t(242), uint8_t(252), uint8_t(255)}) {
      next[size] = 0xa5;
      population::diffuseTrail8(input.data(), next.data(), width, height, retention);
      for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        uint64_t sum = 0;
        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
          const int sx = (x + dx + width) % width, sy = (y + dy + height) % height;
          sum += input[size_t(sy * width + sx)];
        }
        require(next[size_t(y * width + x)] == sum * retention / (9u * 256u), "Trail diffusion differs from independent wide-accumulator oracle");
      }
      require(next[size] == 0xa5, "Trail diffusion exceeded payload");
    }
  }
}
void testScene(size_t index, unsigned preset, const std::string& gallery, bool floating_variant = false) {
  size_t count = 0;
  const SceneInfo& info = populationSceneInfo(count)[index];
  const auto create = [index, floating_variant]() { return floating_variant ? population::makeMorphogenFloat() : createPopulationScene(index); };
  std::unique_ptr<Scene> scene(create());
  require(bool(scene), "Factory failed");
  require(std::strcmp(scene->info().id, info.id) == 0 &&
          scene->info().state_bytes == info.state_bytes &&
          scene->info().default_seed == info.default_seed,
          "Population metadata differs from factory scene identity or budget");
  std::vector<uint64_t> memory((info.state_bytes + 7u) / 8u + 2u, 0x123456789abcdef0ull);
  // Exercise both first-allocation and partial-admission failures. No failed
  // scene is rendered; its destructor must remain safe after any prefix of
  // successful Arena allocations.
  for (const size_t capacity : {size_t(0), info.state_bytes / 2u, info.state_bytes - 1u}) {
    Arena too_small(memory.data(), capacity);
    require(!scene->init(too_small, info.default_seed, preset), "Insufficient-capacity admission unexpectedly succeeded");
    require(too_small.failed(), "Rejected admission did not set Arena failure");
    scene.reset(create());
    require(bool(scene), "Factory failed after rejected admission");
  }
  Arena arena(memory.data(), info.state_bytes);
  require(scene->init(arena, info.default_seed, preset), "Declared scene resource budget insufficient");
  require(!arena.failed() && arena.used() <= info.state_bytes, "Arena admission failed");
  const size_t admitted = arena.used();
  Palette palette{}; makePalette(0, palette);
  RenderContext context{palette, {0.5f, 0.5f}};
  FrameContext f;
  std::vector<uint16_t> before(320 * 240), image(320 * 240), replay(320 * 240);
  render(*scene, before, context);
  for (uint32_t i = 0; i < 180; ++i) { f.frame = i; f.time_ms = i * 1000u / 60u; scene->update(f); }
  render(*scene, image, context);
  require(arena.used() == admitted, "Scene allocated from Arena after init");
  require(before != image, "Scene has no visible temporal change");
  const uint64_t state_hash = scene->stateHash();
  const uint64_t frame_hash = hashBytes(image.data(), image.size() * sizeof(uint16_t));
  // Arbitrary native-output spans must agree with a complete-row renderer,
  // and neither render order nor repeated presentation may mutate state.
  uint32_t random = 0x58455431u;
  std::array<uint16_t, 41> guarded{};
  for (int y = 239; y >= 0; --y) for (int x = 0; x < 320;) {
    const int run = std::min(320 - x, 1 + int(random32(random) % 37u));
    guarded.fill(0xa55a);
    scene->renderSpan(x, y, run, guarded.data() + 1, context);
    require(guarded[0] == 0xa55a && guarded[size_t(run + 1)] == 0xa55a, "renderSpan wrote beyond requested range");
    for (int k = 0; k < run; ++k) require(guarded[size_t(k + 1)] == image[size_t(y * 320 + x + k)], "Span partition changed image");
    x += run;
  }
  require(state_hash == scene->stateHash(), "Presentation mutated simulation state");
  require(memory[memory.size() - 1] == 0x123456789abcdef0ull, "Arena guard modified");
  if (!gallery.empty()) writePpm(gallery + "/" + info.id + (floating_variant ? "-fp32-" : "-") + std::to_string(preset) + ".ppm", image);
  scene.reset(); arena.reset(); scene.reset(create());
  require(scene->init(arena, info.default_seed, preset), "Replay init failed");
  for (uint32_t i = 0; i < 180; ++i) { f.frame = i; f.time_ms = i * 1000u / 60u; scene->update(f); }
  render(*scene, replay, context);
  require(replay == image && scene->stateHash() == state_hash, "Fixed-seed replay diverged");
  for (int corner = 0; corner < 4; ++corner) {
    f.params = {float(corner & 1), float((corner >> 1) & 1)};
    context.params = f.params;
    for (int i = 0; i < 8; ++i) { ++f.frame; scene->update(f); }
    render(*scene, replay, context);
  }
  std::cout << "{\"scene\":\"" << info.id << "\",\"variant\":\"" << (floating_variant ? "fp32-rolling" : "default") << "\",\"preset\":" << preset << ",\"arena_bytes\":" << admitted
            << ",\"frame_hash\":\"" << std::hex << frame_hash << "\",\"state_hash\":\"" << state_hash << std::dec << "\",\"status\":\"PASS\"}\n";
}
void testSignedQuotientStepper() {
  constexpr int minimum_delta = -272;
  constexpr int maximum_delta = 239;
  const auto verify = [minimum_delta, maximum_delta](unsigned maximum_step, int divisor) {
    for (unsigned step = 2; step <= maximum_step; ++step) {
      for (int starting_delta = minimum_delta; starting_delta <= maximum_delta; ++starting_delta) {
        population::detail::SignedQuotientStepper stepper(starting_delta, step, divisor);
        for (int delta = starting_delta; delta >= minimum_delta; --delta) {
          const int expected = 88 - delta * int(step) / divisor;
          require(stepper.atEye(88) == expected,
                  "Voxel row recurrence differs from signed truncating division");
          stepper.descend();
        }
      }
    }
  };
  verify(124, 220); // Tidelock depth/focal range.
  verify(168, 40);  // Existing voxel-world depth/focal range.
}
void testVoxelDepthReciprocal() {
  uint64_t checked = 0;
  for (unsigned depth = 2; depth <= 168; ++depth) {
    for (int numerator = -7999; numerator <= 7999; ++numerator) {
      const int actual = population::detail::divideVoxelDepth(numerator, depth);
      const int expected = numerator / int(depth);
      if (actual != expected)
        throw std::runtime_error("Voxel reciprocal projection differs from exact signed division");
      ++checked;
    }
  }
  std::cout << "Voxel depth reciprocal: " << checked << " exact signed quotient cases\n";
}
void testOceanRayProjection() {
  constexpr int maximum_ray_q15 = 32768 + (320 * 32768 / 260) + 1;
  constexpr uint32_t maximum_distance_q8 = 226u * 256u;
  constexpr std::array<uint32_t, 6> boundary_distances{{0u, 1u, 819u, 32768u,
                                                       maximum_distance_q8 - 1u,
                                                       maximum_distance_q8}};
  uint64_t checked = 0;
  for (int ray = -maximum_ray_q15; ray <= maximum_ray_q15; ++ray) {
    for (const uint32_t distance : boundary_distances) {
      const int32_t exact = population::detail::oceanOffsetQ8Reference(ray, distance);
      require(population::detail::oceanOffsetQ8Split32(ray, distance) == exact,
              "Split 32-bit ocean projection differs from exact signed division");
      const int32_t q12 = population::detail::oceanOffsetQ8Q12(
          population::detail::oceanRayQ12(ray), distance);
      require(std::abs(q12 - exact) <= 8,
              "Q12 ocean projection exceeded its 8/256-world-unit bound");
      ++checked;
    }
  }
  uint32_t rng = 0x4f434e31u;
  for (unsigned sample = 0; sample < 1'000'000u; ++sample) {
    const int ray = int(random32(rng) % unsigned(maximum_ray_q15 * 2 + 1)) - maximum_ray_q15;
    const uint32_t distance = random32(rng) % (maximum_distance_q8 + 1u);
    const int32_t exact = population::detail::oceanOffsetQ8Reference(ray, distance);
    require(population::detail::oceanOffsetQ8Split32(ray, distance) == exact,
            "Random split 32-bit ocean projection differs from exact division");
    const int32_t q12 = population::detail::oceanOffsetQ8Q12(
        population::detail::oceanRayQ12(ray), distance);
    require(std::abs(q12 - exact) <= 8,
            "Random Q12 ocean projection exceeded its 8/256-world-unit bound");
    ++checked;
  }
  std::cout << "Ocean ray projection: " << checked
            << " split-exact/Q12-bound cases\n";
}
} // namespace
int main(int argc, char** argv) {
  try {
    std::string gallery;
    if (argc == 3 && std::string(argv[1]) == "--gallery") gallery = argv[2];
    else if (argc != 1) throw std::runtime_error("Usage: population_tests [--gallery EXISTING_DIRECTORY]");
    testChemistry(); testHighPrecisionChemistry(); testRollingFloatChemistry(); testMorphogenRaster(); testMorphogenSeedPrecision(); testComputePartitions(); testRawRowKernels(); testPackedCellular(); testSineApproximation(); testTrailDiffusion(); testSignedQuotientStepper(); testVoxelDepthReciprocal(); testOceanRayProjection();
    size_t count = 0; const SceneInfo* info = populationSceneInfo(count);
    // Append-only registry: keep every original index stable and ensure the
    // full metadata registry matches the factory enum, not just a larger count.
    static constexpr const char* expected[] = {
      "gate", "ashfire", "kaleido", "glyphfall", "attractor", "flowfield",
      "morphogen", "excitable", "organism", "feedback", "voxel", "reticulum",
      "fluid", "voxelworld", "tidelock", "squallglass", "canopy", "riftvoxel",
      "solarflux", "saltglass", "stormglass", "verdantsink", "citadelpass",
      "stormglass-v2a", "stormglass-v2b", "renaissance", "expedition",
      "atlas-celestial", "atlas-biomes", "atlas-voyager",
      "strata-depths", "strata-skyworks", "strata-frontier",
      "volume-relics", "volume-life", "volume-horizons",
      "kinetic-cosmos", "kinetic-life", "kinetic-machina",
      "aether-storm", "aether-ecology", "aether-cosmos",
      "hydro-mirror", "hydro-shoals", "hydro-rivers",
      "nimbus-skies", "nimbus-climes", "nimbus-expeditions",
      "radiance-polar", "radiance-nebula", "radiance-expeditions",
      "prism-gates", "prism-life", "prism-expeditions",
      "prism-topology", "prism-architecture", "prism-harmonics", "prism-voyages",
      "prism-manifolds", "prism-monuments", "prism-resonance", "prism-gravity",
      "prism-polyhedra", "prism-arcades", "prism-fields", "prism-infinity",
      "prism-curvature", "prism-megastructures", "prism-weaves", "prism-deepflight",
      "prism-vector-assault", "prism-tunnel-wars", "prism-battlezone-horizons", "prism-arcade-flux",
      "prism-space-battle", "prism-vector-racing", "prism-vector-mazes", "prism-planetary",
      "vault-depths", "vault-relics", "vault-expeditions",
      "vault-bastions", "vault-machina", "vault-living", "vault-deepways",
      "vault-skylines", "vault-geology", "vault-infrastructure", "vault-xeno",
      "vault-kinetic-machina", "vault-transforming", "vault-biomechanics", "vault-dynamic-expeditions",
      "vault-velocity-machina", "vault-adaptive-structures", "vault-rapid-biosystems", "vault-fast-descents"
    };
    require(count == population::SceneCount &&
            count == sizeof(expected) / sizeof(expected[0]),
            "Population metadata count/order disagrees with factory enum");
    std::set<std::string> ids;
    for (size_t i = 0; i < count; ++i) {
      require(std::string(info[i].id) == expected[i], "Population registry identity/order changed");
      require(ids.insert(info[i].id).second, "Duplicate scene ID");
      for (unsigned preset = 0; preset < 3; ++preset) testScene(i, preset, gallery);
    }
    for (unsigned preset = 0; preset < 3; ++preset) testScene(population::MorphogenIndex, preset, gallery, true);
    require(createPopulationScene(count) == nullptr, "Out-of-range factory accepted");
    std::cout << "Population qualification: PASS (" << count * 3
              << " presets plus 3 FP32 variants, replay, bounds, spans, admission, parameter corners, Q12 bounds, packed-byte oracle, trail-diffusion oracle, sine tolerance, exact signed quotient recurrences, ocean ray projection)\n";
    return 0;
  } catch (const std::exception& error) { std::cerr << "FAIL: " << error.what() << '\n'; return 1; }
}
