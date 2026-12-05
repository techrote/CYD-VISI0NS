#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population {
namespace {

constexpr unsigned kMapSide = 128u;
constexpr unsigned kMapCells = kMapSide * kMapSide;
constexpr unsigned kHeightBytes = kMapCells;
constexpr unsigned kMaterialBytes = kMapCells / 2u;
constexpr unsigned kImageBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kArenaBytes = kHeightBytes + kMaterialBytes + kImageBytes;
constexpr unsigned kMaxDepth = 192u;
constexpr unsigned kDepthStep = 4u;
constexpr unsigned kSamplesPerColumn = kMaxDepth / kDepthStep;
constexpr unsigned kMaxProjectionSamples = unsigned(kWidth) * kSamplesPerColumn;
constexpr unsigned kMaxBeamCells = 72u;
constexpr unsigned kWorldMaskQ8 = 0x7fffu;
constexpr int kFocal = 184;
constexpr int kHorizontalFocal = 141;
constexpr int kDefaultHorizon = 88;
constexpr uint32_t kDefaultSeed = 0x53544748u; // STGH
constexpr int kBeaconY = 62;
constexpr int kBeaconTop = 94;

static_assert(kArenaBytes == 101376u, "Stormglass v2h arena budget changed");
static_assert(kSamplesPerColumn == 48u, "Stormglass v2h sample count changed");
static_assert(kMaxProjectionSamples == 15360u, "Stormglass v2h maximum projection work changed");
static_assert(kMaxBeamCells == 48u + 24u, "Stormglass v2h beam cell capacity changed");
static_assert((128 - 8) * kFocal < 65536, "Stormglass v2h reciprocal bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned depth = kDepthStep; depth <= kMaxDepth; depth += kDepthStep)
    values[depth] = uint16_t(65536u / depth);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

enum Material : unsigned {
  DeepWater = 0u, SlateWater = 1u, Current = 2u, Foam = 3u,
  Shore = 4u, Basalt = 5u, BasaltShadow = 6u, LitStrata = 7u,
  Fissure = 8u, Beacon = 9u, Lagoon = 10u
};

struct Island {
  int8_t side;
  uint8_t y;
  uint8_t offset;
  uint8_t rx;
  uint8_t ry;
  uint8_t peak;
  uint8_t crater;
};

// Broad broken plateaus and caldera-like cuts are deliberately distributed
// unevenly. They read as an archipelago, rather than the continuous reef walls,
// repeated stacks or ice floes used by the sibling Stormglass prototypes.
constexpr Island kIslands[] = {
  {-1,  7, 27, 28,  8, 78, 0}, { 1, 21, 25, 30,  9, 74, 1},
  {-1, 37, 30, 28,  8, 82, 1}, { 1, 62, 27, 30, 10, 58, 2},
  {-1, 78, 24, 29,  9, 78, 1}, { 1, 94, 31, 30,  9, 82, 0},
  {-1,109, 25, 27,  8, 74, 2}, { 1,123, 29, 25,  9, 70, 0}
};

inline int divideByDepth(int numerator, unsigned depth) {
  const bool negative = numerator < 0;
  const unsigned magnitude = unsigned(negative ? -numerator : numerator);
  unsigned quotient = (magnitude * kDepthReciprocal[depth]) >> 16;
  while ((quotient + 1u) * depth <= magnitude) ++quotient;
  while (quotient * depth > magnitude) --quotient;
  return negative ? -int(quotient) : int(quotient);
}

inline int divideByScaledDepth(int numerator, unsigned depth) {
  const int quotient = divideByDepth(numerator, depth);
  return quotient < 0 ? -((-quotient) >> 1) : quotient >> 1;
}

inline int wrappedDelta(int a, int b) {
  int delta = (a - b) & 127;
  if (delta > 63) delta -= 128;
  return delta;
}

inline uint32_t cellNoise(uint32_t seed, unsigned x, unsigned y) {
  return mix(seed ^ (x * 0x9e3779b9u) ^ (y * 0x85ebca6bu));
}

inline int effectiveHorizon(int16_t row) {
  return row < 0 ? kDefaultHorizon : std::max(32, std::min(144, int(row)));
}

// Broad even harmonics tile the 128-cell world exactly; a weaker third
// harmonic gives the channel a nonuniform, slow bend between island groups.
inline int centerlineQ8(uint32_t y_q8) {
  return 64 * 256 + sine(y_q8 * 2u + 5800u) * (10 * 256) / 32768 +
         sine(y_q8 * 4u + 18200u) * (4 * 256) / 32768 +
         sine(y_q8 * 6u + 6900u) * (2 * 256) / 32768;
}

constexpr SceneInfo kStormglassV2hInfo = {
  "stormglass-v2h", "BEACON ARCHIPELAGO", "Voxel storm-island flight",
  "A low flight over fractured basalt islands beneath a rotating search beacon.",
  "FLIGHT PACE", "EYE HEIGHT",
  {"BLUE HOUR", "SQUALL LANTERN", "ASHEN WATCH"},
  kArenaBytes, kDefaultSeed
};

class StormglassV2h final : public Scene {
 public:
  const SceneInfo& info() const override { return kStormglassV2hInfo; }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kImageBytes);
    if (!height_ || !material_ || !image_ || arena.used() != kArenaBytes)
      return false;
    seed_ = seed ? seed : kDefaultSeed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    camera_y_q8_ = 0;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 27;
    horizon_ = kDefaultHorizon;
    horizon_override_ = -1;
    beacon_x_ = ((centerlineQ8(unsigned(kBeaconY) * 256u) >> 8) + 128 + 27) & 127;
    buildWorld();
    updateBeam();
    buildSky();
    project(nullptr);
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    horizon_override_ = frame.horizon_row;
    const int next_horizon = effectiveHorizon(frame.horizon_row);
    if (next_horizon != horizon_) horizon_ = next_horizon;
    const unsigned speed = unsigned(unit(frame.params.x) * 255.0f + 0.5f);
    camera_y_q8_ = (camera_y_q8_ + 32u + speed * 88u / 255u) & kWorldMaskQ8;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 22 + int(unit(frame.params.y) * 16.0f + 0.5f);
    const int before = centerlineQ8((camera_y_q8_ - 512u) & kWorldMaskQ8);
    const int after = centerlineQ8((camera_y_q8_ + 512u) & kWorldMaskQ8);
    const int slope_q8 = (after - before) / 4;
    yaw_ = uint32_t(std::max(-2200, std::min(2200, slope_q8 * 25)));
    ++frame_;
    updateBeam();
    buildSky();
    project(frame.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    horizon_ = effectiveHorizon(row);
    camera_eye_ = 22 + int(unit(parameters.y) * 16.0f + 0.5f);
    updateBeam();
    buildSky();
    project(nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    const unsigned row = unsigned(y);
    for (int i = 0; i < count; ++i) {
      const unsigned code = source[i];
      if (code) {
        dst[i] = render.palette[code];
        continue;
      }
      const unsigned px = unsigned(x + i);
      unsigned sky = sky_code_[row];
      if (row >= storm_top_[px] && row <= storm_bottom_[px])
        sky = storm_code_[px];
      if (row >= shelf_top_[px] && row <= shelf_bottom_[px])
        sky = shelf_code_[px];
      if (row >= beam_top_[px] && row <= beam_bottom_[px])
        sky = beam_code_[px];
      dst[i] = render.palette[std::min(255u, sky)];
    }
  }

  uint64_t stateHash() const override {
    uint64_t hash = hashBytes(height_, kHeightBytes);
    hash = hashBytes(material_, kMaterialBytes, hash);
    hash = hashBytes(image_, kImageBytes, hash);
    hash = hashBytes(sky_code_.data(), sky_code_.size(), hash);
    hash = hashBytes(storm_top_.data(), storm_top_.size(), hash);
    hash = hashBytes(storm_bottom_.data(), storm_bottom_.size(), hash);
    hash = hashBytes(storm_code_.data(), storm_code_.size(), hash);
    hash = hashBytes(shelf_top_.data(), shelf_top_.size(), hash);
    hash = hashBytes(shelf_bottom_.data(), shelf_bottom_.size(), hash);
    hash = hashBytes(shelf_code_.data(), shelf_code_.size(), hash);
    hash = hashBytes(beam_top_.data(), beam_top_.size(), hash);
    hash = hashBytes(beam_bottom_.data(), beam_bottom_.size(), hash);
    hash = hashBytes(beam_code_.data(), beam_code_.size(), hash);
    hash = hashWord(hash, seed_);
    hash = hashWord(hash, preset_);
    hash = hashWord(hash, frame_);
    hash = hashWord(hash, camera_x_q8_);
    hash = hashWord(hash, camera_y_q8_);
    hash = hashWord(hash, yaw_);
    hash = hashWord(hash, beam_phase_);
    hash = hashWord(hash, uint32_t(camera_eye_));
    hash = hashWord(hash, uint32_t(horizon_));
    hash = hashWord(hash, uint32_t(beacon_screen_x_));
    hash = hashWord(hash, uint32_t(beacon_screen_y_));
    return hashWord(hash, uint32_t(horizon_override_));
  }

 private:
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  std::array<uint8_t, kHeight> sky_code_{};
  std::array<uint8_t, kWidth> storm_top_{};
  std::array<uint8_t, kWidth> storm_bottom_{};
  std::array<uint8_t, kWidth> storm_code_{};
  std::array<uint8_t, kWidth> shelf_top_{};
  std::array<uint8_t, kWidth> shelf_bottom_{};
  std::array<uint8_t, kWidth> shelf_code_{};
  std::array<uint8_t, kWidth> beam_top_{};
  std::array<uint8_t, kWidth> beam_bottom_{};
  std::array<uint8_t, kWidth> beam_code_{};
  std::array<uint16_t, kMaxBeamCells> beam_cells_{};
  unsigned beam_cell_count_ = 0;
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0;
  uint32_t camera_x_q8_ = 0;
  uint32_t camera_y_q8_ = 0;
  uint32_t yaw_ = 0;
  uint32_t beam_phase_ = 0;
  unsigned preset_ = 0;
  int camera_eye_ = 27;
  int horizon_ = kDefaultHorizon;
  int horizon_override_ = -1;
  int beacon_x_ = 0;
  int beacon_screen_x_ = -1000;
  int beacon_screen_y_ = -1000;
  int beacon_forward_ = 0;

  void storeMaterial(unsigned index, unsigned code) {
    uint8_t& packed = material_[index >> 1];
    if (index & 1u)
      packed = uint8_t((packed & 0x0fu) | ((code & 0x0fu) << 4));
    else
      packed = uint8_t((packed & 0xf0u) | (code & 0x0fu));
  }

  unsigned loadMaterial(unsigned index) const {
    return (material_[index >> 1] >> ((index & 1u) * 4u)) & 0x0fu;
  }

  bool beamAt(unsigned index) const {
    return (height_[index] & 0x80u) != 0u;
  }

  void setBeamCell(int x, int y) {
    const unsigned index = (unsigned(y) & 127u) * kMapSide + (unsigned(x) & 127u);
    if (height_[index] & 0x80u) return;
    if (beam_cell_count_ >= kMaxBeamCells) return;
    beam_cells_[beam_cell_count_++] = uint16_t(index);
    height_[index] |= 0x80u;
  }

  void buildWorld() {
    std::memset(material_, 0, kMaterialBytes);
    for (unsigned y = 0; y < kMapSide; ++y) {
      const int route_x = (centerlineQ8(y * 256u) >> 8) & 127;
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = y * kMapSide + x;
        const uint32_t noise = cellNoise(seed_ ^ (preset_ * 0x27d4eb2du), x, y);
        const unsigned phase = preset_ * 6144u;
        const int wave_a = sine(x * 1536u + y * 512u + phase + (seed_ & 0xffffu)) / 6200;
        const int wave_b = sine(0u - x * 512u + y * 1024u + (seed_ >> 7) + phase) / 7600;
        const int wave_c = sine(x * 2048u - y * 1536u + (seed_ >> 3)) / 14700;
        const int cross = std::abs(wrappedDelta(int(x), route_x));
        int h = 10 + wave_a + wave_b + wave_c + int((noise >> 12) & 1u);
        if (cross <= 3) h -= 4;
        else if (cross <= 7) h -= 2;
        else if (cross >= 11) h += 1 + int((noise >> 25) & 1u);
        h = std::max(4, std::min(21, h));

        unsigned mat = h <= 7 ? DeepWater : h <= 12 ? SlateWater : Current;
        if (h >= 15 && wave_a > 2 && wave_b > 0 && ((noise >> 19) & 7u) < 2u)
          mat = Foam;
        if (cross <= 2 && ((y * 3u + x + preset_) % 23u) < 2u)
          mat = Foam;

        for (unsigned n = 0; n < sizeof(kIslands) / sizeof(kIslands[0]); ++n) {
          if (cross < 10) continue; // Carve a collision-free route through the island field.
          const Island& island = kIslands[n];
          const int center_y = int(island.y);
          const int center_x = ((centerlineQ8(unsigned(center_y) * 256u) >> 8) + 128 +
                                int(island.side) * int(island.offset)) & 127;
          const int dx = wrappedDelta(int(x), center_x);
          const int dy = wrappedDelta(int(y), center_y);
          const int adx = std::abs(dx), ady = std::abs(dy);
          const int a = adx * int(island.ry);
          const int b = ady * int(island.rx);
          const int octagonal = std::max(a, b) + std::min(a, b) / 3;
          const int rim = int(island.rx) * int(island.ry);
          if (octagonal > rim) continue;

          const int interior = rim - octagonal;
          if (island.crater && interior > rim * 3 / 5 &&
              ((dx * dx + dy * dy + int(noise & 3u)) < int(island.rx * island.rx / 5u))) {
            h = std::max(h, 13 + int((noise >> 8) & 3u));
            mat = Lagoon;
            continue;
          }

          const int relief = interior * (int(island.peak) - 24) / std::max(1, rim);
          int plateau = 23 + relief + int((noise >> 27) & 3u);
          plateau = (plateau / 4) * 4;
          if (octagonal > rim - 4) {
            h = std::max(h, 20 + int((noise >> 10) & 3u));
            mat = Shore;
          } else {
            const int fracture = (dx * 5 + dy * 3 + int((noise >> 17) & 15u) + int(n * 7u)) & 31;
            if (fracture < 2 && interior > rim / 3) {
              plateau = std::max(22, plateau - 12);
              mat = Fissure;
            } else if (((dx + dy + int(n)) & 7) < 3 && plateau > int(island.peak) - 16) {
              mat = LitStrata;
            } else if (dx * int(island.side) < -2 && interior > rim / 2) {
              mat = BasaltShadow;
            } else {
              mat = Basalt;
            }
            h = std::max(h, plateau);
          }
        }

        height_[index] = uint8_t(std::max(0, std::min(95, h)));
        storeMaterial(index, mat);
      }
    }

    // A broad stepped beacon plinth and crown on the right-hand island.
    // Height-map projection supplies near/far occlusion; an 11x11 foot keeps the
    // landmark legible at native resolution without a screen-space sprite.
    const int beacon_y = kBeaconY;
    for (int dy = -5; dy <= 5; ++dy) {
      for (int dx = -5; dx <= 5; ++dx) {
        const int x = (beacon_x_ + dx) & 127;
        const int y = (beacon_y + dy) & 127;
        const unsigned index = unsigned(y) * kMapSide + unsigned(x);
        const int ring = std::max(std::abs(dx), std::abs(dy));
        const int desired = ring == 0 ? kBeaconTop : ring == 1 ? 88 : ring == 2 ? 82 : ring == 3 ? 73 : ring == 4 ? 64 : 55;
        height_[index] = uint8_t(std::max(int(height_[index]), desired));
        storeMaterial(index, ring <= 2 ? Beacon : ring == 3 ? LitStrata : Basalt);
      }
    }
  }

  void buildSky() {
    for (unsigned y = 0; y < kHeight; ++y) {
      const unsigned rise = y * 34u / unsigned(std::max(1, horizon_));
      sky_code_[y] = uint8_t(std::min(54u, 5u + rise));
    }
    for (unsigned x = 0; x < unsigned(kWidth); ++x) {
      const uint32_t phase = x * 109u + frame_ * 17u + seed_;
      const int broad = sine(phase) / 5000;
      const int grain = int((cellNoise(seed_ ^ (frame_ >> 3), x / 7u, 0u) >> 28) & 3u) - 1;
      const int storm_top = std::max(0, horizon_ - 20 + broad + grain);
      storm_top_[x] = uint8_t(storm_top);
      storm_bottom_[x] = uint8_t(std::max(0, horizon_ - 2));
      const unsigned storm_base = preset_ == 0u ? 56u : preset_ == 1u ? 66u : 49u;
      storm_code_[x] = uint8_t(storm_base + ((cellNoise(seed_, x / 9u, frame_ / 4u) >> 25) & 7u));

      const int shelf_center = horizon_ - 37 + sine(phase * 2u + 13000u) / 12000;
      const int shelf_half = preset_ == 1u ? 4 : 6;
      shelf_top_[x] = uint8_t(std::max(0, shelf_center - shelf_half));
      shelf_bottom_[x] = uint8_t(std::max(0, std::min(horizon_ - 3, shelf_center + shelf_half)));
      const unsigned shelf_base = preset_ == 0u ? 47u : preset_ == 1u ? 57u : 43u;
      shelf_code_[x] = uint8_t(shelf_base + ((cellNoise(seed_ ^ 0xa511e9b3u, x / 5u, frame_ / 7u) >> 27) & 7u));
    }
  }

  void buildBeamMask() {
    for (unsigned i = 0; i < beam_cell_count_; ++i)
      height_[beam_cells_[i]] &= 0x7fu;
    beam_cell_count_ = 0;
    const int dir_x = sine(beam_phase_ + 16384u);
    const int dir_y = sine(beam_phase_);
    int px_q8 = beacon_x_ * 256;
    int py_q8 = kBeaconY * 256;
    const int step_x = dir_x / 128;
    const int step_y = dir_y / 128;
    for (int distance = 1; distance <= 48; ++distance) {
      px_q8 += step_x;
      py_q8 += step_y;
      const int x = (px_q8 >> 8) & 127;
      const int y = (py_q8 >> 8) & 127;
      setBeamCell(x, y);
      // A sparse adjacent cell makes the searchlight footprint survive the
      // coarse world grid without turning it into a broad glowing wedge.
      if ((distance & 1) == 0) {
        const int side_x = dir_y >= 0 ? 1 : -1;
        const int side_y = dir_x >= 0 ? -1 : 1;
        setBeamCell(x + side_x, y + side_y);
      }
    }
  }

  void projectBeacon() {
    const int camera_x = int((camera_x_q8_ >> 8) & 127u);
    const int camera_y = int((camera_y_q8_ >> 8) & 127u);
    const int delta_x = wrappedDelta(beacon_x_, camera_x);
    const int delta_y = wrappedDelta(kBeaconY, camera_y);
    const int yaw_s = sine(yaw_);
    const int yaw_c = sine(yaw_ + 16384u);
    const int forward = (delta_x * yaw_s + delta_y * yaw_c) / 32768;
    const int lateral = (-delta_x * yaw_c + delta_y * yaw_s) / 32768;
    beacon_forward_ = forward;
    beacon_screen_x_ = -1000;
    beacon_screen_y_ = -1000;
    if (forward < 6 || forward > 110) return;
    beacon_screen_x_ = kWidth / 2 + lateral * kHorizontalFocal / forward;
    // Projection depth advances four units per world cell; vertical scale must
    // use the same depth convention as projectColumns (4 * 2 in the divisor).
    beacon_screen_y_ = horizon_ + (camera_eye_ - kBeaconTop) * kFocal / (forward * 8);
  }

  void markBeamPixel(int x, int y, unsigned brightness) {
    if (unsigned(x) >= unsigned(kWidth) || y < 0 || y >= horizon_ + 2) return;
    const unsigned ux = unsigned(x);
    const uint8_t top = uint8_t(std::max(0, y - 1));
    const uint8_t bottom = uint8_t(std::min(kHeight - 1, y + 1));
    beam_top_[ux] = std::min(beam_top_[ux], top);
    beam_bottom_[ux] = std::max(beam_bottom_[ux], bottom);
    beam_code_[ux] = uint8_t(std::min(250u, brightness));
  }

  void buildBeamOverlay() {
    beam_top_.fill(255u);
    beam_bottom_.fill(0u);
    beam_code_.fill(0u);
    projectBeacon();
    if (beacon_screen_x_ < 0 || beacon_screen_x_ >= kWidth ||
        beacon_screen_y_ < 0 || beacon_screen_y_ >= horizon_) return;

    const int dir_x = sine(beam_phase_ + 16384u);
    const int dir_y = sine(beam_phase_);
    const int screen_fwd = (dir_x * sine(yaw_) + dir_y * sine(yaw_ + 16384u)) / 32768;
    const int screen_right = (-dir_x * sine(yaw_ + 16384u) + dir_y * sine(yaw_)) / 32768;
    int tip_x = beacon_screen_x_ + screen_right * 220 / 32768;
    int tip_y = beacon_screen_y_ - screen_fwd * 112 / 32768;
    tip_x = std::max(0, std::min(kWidth - 1, tip_x));
    tip_y = std::max(0, std::min(horizon_ + 1, tip_y));

    int x = beacon_screen_x_, y = beacon_screen_y_;
    const int dx = std::abs(tip_x - x), sx = x < tip_x ? 1 : -1;
    const int dy = -std::abs(tip_y - y), sy = y < tip_y ? 1 : -1;
    int error = dx + dy;
    for (int guard = 0; guard < 360; ++guard) {
      const unsigned distance = unsigned(std::abs(x - beacon_screen_x_) +
                                         std::abs(y - beacon_screen_y_));
      const unsigned brightness = 222u + ((distance + (frame_ >> 2)) & 7u);
      markBeamPixel(x, y, brightness);
      if (x == tip_x && y == tip_y) break;
      const int twice = 2 * error;
      if (twice >= dy) { error += dy; x += sx; }
      if (twice <= dx) { error += dx; y += sy; }
    }

    // A compact lens flare at the tower head makes the rotating ray's origin
    // legible, without introducing a screen-space HUD or an unbounded effect.
    for (int offset = -3; offset <= 3; ++offset) {
      markBeamPixel(beacon_screen_x_ + offset, beacon_screen_y_,
                    unsigned(248 - std::abs(offset) * 6));
      if (offset != 0)
        markBeamPixel(beacon_screen_x_, beacon_screen_y_ + offset,
                      unsigned(248 - std::abs(offset) * 6));
    }
  }

  void updateBeam() {
    const unsigned spin = preset_ == 0u ? 185u : preset_ == 1u ? 223u : 161u;
    beam_phase_ = frame_ * spin + seed_ + preset_ * 4096u;
    buildBeamMask();
    buildBeamOverlay();
  }

  int materialCode(unsigned material, int h, int light,
                   unsigned wx, unsigned wy) const {
    int base = 0;
    switch (material) {
      case DeepWater: base = 34 + h * 2; break;
      case SlateWater: base = 58 + h * 2; break;
      case Current: base = 79 + h * 2; break;
      case Foam: base = 182 + int((wx + wy + (frame_ >> 2)) & 7u) * 2; break;
      case Shore: base = 91 + (h & 15); break;
      case Basalt: base = 108 + (h & 23); break;
      case BasaltShadow: base = 78 + (h & 15); break;
      case LitStrata: base = 148 + (h & 23); break;
      case Fissure: base = 59 + (h & 7); break;
      case Beacon: base = h >= kBeaconTop ? 235 + int((frame_ >> 3) & 3u) :
                           h >= 86 ? 213 : h >= 78 ? 197 : 177; break;
      case Lagoon: base = 68 + (h & 15); break;
      default: base = 78 + h; break;
    }
    if (preset_ == 1u && material <= Current) base += 9;
    if (preset_ == 2u && material >= Shore && material <= LitStrata) base -= 12;
    const unsigned grain = (wx * 13u + wy * 5u + (frame_ >> 3)) & 7u;
    base += light + int(grain >> 2);
    if ((material == Foam || material == LitStrata) &&
        ((frame_ + wx * 3u + wy * 5u) & 31u) < 3u) base += 9;
    return std::max(1, std::min(248, base));
  }

  void projectColumns(unsigned begin, unsigned end) {
    const int yaw_s = sine(yaw_);
    const int yaw_c = sine(yaw_ + 16384u);
    for (unsigned column = begin; column < end; ++column) {
      const int screen_q15 = (int(column) * 2 - (kWidth - 1)) * 32768 / 282;
      const int ray_x = (yaw_s - yaw_c * screen_q15 / 32768) / 128;
      const int ray_y = (yaw_c + yaw_s * screen_q15 / 32768) / 128;
      uint32_t sample_x = camera_x_q8_ + uint32_t(ray_x);
      uint32_t sample_y = camera_y_q8_ + uint32_t(ray_y);
      int ceiling = kHeight;
      int previous_h = 0;
      for (unsigned depth = kDepthStep; depth <= kMaxDepth && ceiling > 0;
           depth += kDepthStep) {
        sample_x += uint32_t(ray_x);
        sample_y += uint32_t(ray_y);
        const unsigned wx = (sample_x >> 8) & 127u;
        const unsigned wy = (sample_y >> 8) & 127u;
        const unsigned index = wy * kMapSide + wx;
        const int h = height_[index] & 0x7fu;
        const unsigned mat = loadMaterial(index);
        const int top = std::max(0, std::min(kHeight - 1,
          horizon_ + divideByScaledDepth((camera_eye_ - h) * kFocal, depth)));
        if (top < ceiling) {
          const int h_x = height_[wy * kMapSide + ((wx + 1u) & 127u)] & 0x7f;
          const int h_y = height_[((wy + 1u) & 127u) * kMapSide + wx] & 0x7f;
          const int slope = std::max(-8, std::min(8, (h - h_x) + (h - h_y) / 2));
          const int light = std::max(-12, std::min(12, slope * 2 + 1));
          int code = materialCode(mat, h, light, wx, wy);
          if (beamAt(index)) code += (mat <= Current || mat == Lagoon) ? 46 : 30;
          const int fog = std::max(0, int(depth) - 112) * 2;
          code += (72 - code) * std::min(178, fog) / 256;
          if (std::abs(h - previous_h) >= 8 && mat >= Basalt && mat <= LitStrata)
            code = std::min(247, code + 11);
          const uint8_t body = uint8_t(std::max(1, std::min(255, code)));
          int y = ceiling - 1;
          for (; y >= top; --y) {
            uint8_t row_code = body;
            if (y == top) row_code = uint8_t(std::min(255, int(body) + (mat == Foam ? 13 : 8)));
            else if (mat <= Current || mat == Lagoon) {
              const unsigned glint = (unsigned(y) * 5u + wx * 7u + wy * 3u + (frame_ >> 2)) & 31u;
              if (glint < 3u) row_code = uint8_t(std::min(255, int(body) + 9));
              else if (glint > 28u) row_code = uint8_t(std::max(1, int(body) - 4));
            }
            image_[unsigned(y) * unsigned(kWidth) + column] = row_code;
          }
          ceiling = top;
          previous_h = h;
        }
      }
    }
  }

  void project(ComputeExecutor* compute) {
    std::fill(image_, image_ + kImageBytes, uint8_t(0));
    if (!compute) {
      projectColumns(0, kWidth);
    } else {
      struct Job { StormglassV2h* scene; } job{this};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        static_cast<Job*>(context)->scene->projectColumns(begin, end);
      }, &job);
    }
  }
};

static_assert(sizeof(StormglassV2h) < 4096u, "Stormglass v2h scene object unexpectedly large");

} // namespace

Scene* makeStormglassV2h() { return new (std::nothrow) StormglassV2h; }

}} // namespace visions::population
