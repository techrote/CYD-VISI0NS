#include "visions/population/common.h"
#include "visions/population/signed_quotient_stepper.h"
#include "visions/population/voxel_projection.h"
#include "../include/amber002.h"

#include <array>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace visions { namespace population {
namespace {

constexpr unsigned kMapSide = 128u;
constexpr unsigned kHeightBytes = kMapSide * kMapSide;
constexpr unsigned kMaterialBytes = kHeightBytes / 2u;
constexpr unsigned kImageBytes = unsigned(kWidth * kHeight);
constexpr unsigned kArenaBytes = kHeightBytes + kMaterialBytes + kImageBytes;
constexpr unsigned kDepthStep = 4u;
constexpr unsigned kMaxDepth = 168u;
constexpr unsigned kSamples = kMaxDepth / kDepthStep;
constexpr int kFocal = 224;
constexpr int kDefaultHorizon = 76;
constexpr uint32_t kSeed = 0x414d4252u;
constexpr uint32_t kWorldMaskQ8 = (kMapSide * 256u) - 1u;

static_assert(kArenaBytes == 101376u, "v2m arena contract changed");
static_assert(kSamples == 42u, "v2m projection sample count changed");
static_assert(unsigned(kWidth) * kSamples == 13440u, "v2m projection ceiling changed");
static_assert((255 - 12) * kFocal < 65536, "v2m reciprocal bound changed");

enum Material : uint8_t { Air = 0, AmberSand = 1, Basalt = 2, Glass = 3, Water = 4 };

constexpr std::array<uint16_t, kMaxDepth + 1u> makeReciprocalTable() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned z = 2; z <= kMaxDepth; ++z)
    values[z] = uint16_t(65536u / z);
  return values;
}
constexpr auto kReciprocals = makeReciprocalTable();

const SceneInfo kInfo = {
  "stormglass-v2m", "AMBER SHEAR", "Voxel canyon",
  "Low flight through fractured ochre shelves and glowing shear seams",
  "Route pace", "Camera eye height",
  {"Saffron Divide", "Copper Haze", "Obsidian Glass"},
  kArenaBytes, kSeed
};

int wrapDelta(int a, int b) {
  int d = a - b;
  if (d > 64) d -= 128;
  if (d < -64) d += 128;
  return d;
}

int centerlineQ8(int yQ8) {
  const uint32_t phase = uint32_t(yQ8) * 2u;
  return 64 * 256 + sine(phase) * (5 * 256) / 32768 +
         sine(phase * 2u + 11700u) * (2 * 256) / 32768;
}

unsigned terrainNoise(uint32_t seed, unsigned x, unsigned y) {
  const unsigned coarse = mix(seed ^ ((x / 16u) * 0x9e3779b9u) ^ ((y / 16u) * 0x85ebca6bu));
  const unsigned fine = mix(seed ^ (x * 0x27d4eb2du) ^ (y * 0x165667b1u));
  return ((coarse >> 20) & 31u) * 4u + ((fine >> 25) & 7u);
}

unsigned loadMaterial(const uint8_t* packed, unsigned index) {
  return (packed[index >> 1] >> ((index & 1u) * 4u)) & 15u;
}

void storeMaterial(uint8_t* packed, unsigned index, unsigned material) {
  uint8_t& cell = packed[index >> 1];
  if (index & 1u) cell = uint8_t((cell & 0x0fu) | ((material & 15u) << 4));
  else cell = uint8_t((cell & 0xf0u) | (material & 15u));
}

class AmberShear final : public Scene {
 public:
  explicit AmberShear(unsigned variant) : variant_(variant) {}

  const SceneInfo& info() const override {
    static const SceneInfo lutInfo = [] { auto i=kInfo; i.state_bytes += 42u*208u; return i; }();
    return variant_ == 2 ? lutInfo : kInfo;
  }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kImageBytes);
    if (variant_ == 2) {
      quotient_ = arena.array<uint8_t>(42u*208u);
      if (!quotient_) return false;
      for (unsigned z=4; z<=168; z+=4)
        for (unsigned y=0; y<208; ++y) quotient_[(z/4-1)*208+y]=uint8_t(y*z/224);
    }
    if (!height_ || !material_ || !image_) return false;
    seed_ = seed ? seed : kSeed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    cameraYQ8_ = 18 * 256;
    cameraXQ8_ = centerlineQ8(int(cameraYQ8_)) & int(kWorldMaskQ8);
    horizonOverride_ = -1;
    maxHeight_ = 0;
    std::memset(material_, 0, kMaterialBytes);
    buildWorld();
    angle_ = computeYaw(cameraYQ8_);
    project(unit(0.5f));
    return !arena.failed() && arena.used() == info().state_bytes;
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizonOverride_ = row;
    project(parameters.y);
  }

  void update(const FrameContext& f) override {
#if !defined(ARDUINO)
    counts_ = {};
#endif
    horizonOverride_ = f.horizon_row;
    const unsigned pace = unsigned(unit(f.params.x) * 255.0f + 0.5f);
    const int stepQ8 = 84 + int(pace * 74u / 255u);
    cameraYQ8_ = (cameraYQ8_ + uint32_t(stepQ8)) & kWorldMaskQ8;
    cameraXQ8_ = centerlineQ8(int(cameraYQ8_)) & int(kWorldMaskQ8);
    angle_ = computeYaw(cameraYQ8_);
    ++frame_;
    project(f.params.y);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const override {
    for (int i = 0; i < count; ++i) {
      const unsigned code = image_[unsigned(y * kWidth + x + i)];
      if (code) dst[i] = render.palette[code];
      else dst[i] = skyColor(x + i, y, render.palette);
    }
  }

  uint64_t stateHash() const override {
    uint64_t h = hashBytes(height_, kHeightBytes);
    h = hashBytes(material_, kMaterialBytes, h);
    h = hashBytes(image_, kImageBytes, h);
    h = hashWord(h, seed_);
    h = hashWord(h, preset_);
    h = hashWord(h, frame_);
    h = hashWord(h, cameraXQ8_);
    h = hashWord(h, cameraYQ8_);
    h = hashWord(h, angle_);
    h = hashWord(h, uint32_t(horizon_));
    return hashWord(h, uint32_t(horizonOverride_));
  }

#if !defined(ARDUINO)
  AmberBaseWork counts() const { return counts_; }
  AmberCost costs() const {
    AmberCost c{}; c.span_count=counts_.accepted_spans;
    c.sky_pixels=unsigned(std::count(image_,image_+kImageBytes,uint8_t(0)));
    c.shaded_pixels=kImageBytes-c.sky_pixels;
    c.row_clamps=variant_==0?c.shaded_pixels:5u*c.span_count;
    c.sky_divisions=240; c.sky_sine_calls=1;
    c.quotient_lut_bytes=variant_==2?42u*208u:0u;
    c.scene_object_bytes=sizeof(*this); return c;
  }
#endif

 private:
  unsigned variant_ = 0;
  uint8_t* quotient_ = nullptr;
  std::array<uint8_t,240> sky_{};
  int sunX_ = 0, sunY_ = 0;
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  uint32_t seed_ = kSeed;
  uint32_t frame_ = 0;
  uint32_t cameraYQ8_ = 0;
  int cameraXQ8_ = 0;
  uint32_t angle_ = 0;
  unsigned preset_ = 0;
  int horizonOverride_ = -1;
  int horizon_ = kDefaultHorizon;
  int cameraEye_ = 56;
  int maxHeight_ = 0;
#if !defined(ARDUINO)
  AmberBaseWork counts_{};
#endif
#if !defined(ARDUINO)
  bool optimized_ = true;
#endif

  int computeYaw(uint32_t yQ8) const {
    const int before = centerlineQ8(int((yQ8 - 512u) & kWorldMaskQ8));
    const int after = centerlineQ8(int((yQ8 + 512u) & kWorldMaskQ8));
    const int slope = (after - before) / 4;
    const int yawShift = std::max(-5200, std::min(5200, slope * 19));
    return 16384 - yawShift;
  }

  void buildWorld() {
    const int riverWidth = preset_ == 1 ? 4 : 3;
    const int bankWidth = preset_ == 2 ? 9 : 7;
    for (unsigned y = 0; y < kMapSide; ++y) {
      const int center = (centerlineQ8(int(y * 256u)) >> 8) & 127;
      const int bend = (sine(y * 941u + seed_) / 16000);
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned i = y * kMapSide + x;
        const int d = std::abs(wrapDelta(int(x), center + bend));
        const unsigned n = terrainNoise(seed_, x, y);
        int h = 0;
        unsigned mat = Air;
        if (d <= riverWidth) {
          h = 14 + int((n >> 4) & 3u);
          mat = Water;
        } else if (d <= bankWidth) {
          h = 20 + int(n / 11u);
          mat = AmberSand;
        } else if (d <= 24) {
          const int tier = (d - bankWidth + int((n >> 5) & 1u)) / 3;
          h = 36 + tier * (preset_ == 2 ? 13 : 11) + int(n / 8u);
          h = (h / 5) * 5;
          mat = (tier % 3 == 0) ? Glass : (tier % 3 == 1 ? AmberSand : Basalt);
          // Sparse glass seams cross the stratified wall at oblique angles.
          const unsigned seam = (x * 7u + y * 3u + (seed_ >> 6)) & 63u;
          if (seam < 3u && d > bankWidth + 2) mat = Glass;
        } else {
          h = 178 + int((n >> 2) & 27u);
          mat = Basalt;
        }
        // Paired low ridges shape the route without enclosing the river.
        if (d > riverWidth + 1 && d < bankWidth + 2 && ((x + 5u * y) & 15u) < 2u)
          h += 8;
        height_[i] = uint8_t(std::max(0, std::min(255, h)));
        storeMaterial(material_, i, mat);
        maxHeight_ = std::max(maxHeight_, h);
      }
    }
  }

  int horizonForFrame() const {
    if (horizonOverride_ >= 32 && horizonOverride_ <= 144) return horizonOverride_;
    return kDefaultHorizon + sine(frame_ * 17u) / 9000;
  }

  int eyeForParameter(float value) const {
    const unsigned p = unsigned(unit(value) * 255.0f + 0.5f);
    return 48 + int(p * 25u / 255u);
  }

  int materialBase(unsigned mat) const {
    if (mat == Water) return preset_ == 0 ? 55 : preset_ == 1 ? 93 : 43;
    if (mat == Glass) return preset_ == 0 ? 202 : preset_ == 1 ? 172 : 223;
    if (mat == Basalt) return preset_ == 0 ? 53 : preset_ == 1 ? 47 : 61;
    return preset_ == 0 ? 151 : preset_ == 1 ? 123 : 181;
  }

  uint16_t skyColor(int x, int y, const Palette& palette) const {
    int color = sky_[unsigned(y)];
    if (std::abs(x-sunX_)<9 && std::abs(y-sunY_)<5) color+=30;
    return palette[unsigned(std::max(1,std::min(250,color)))];
  }

  int fogTarget() const {
    return preset_ == 0 ? 63 : preset_ == 1 ? 83 : 51;
  }

  void fillSpanReference(int x, int top, int bottom, unsigned depth, int eye,
                         int numerator, unsigned wx, unsigned wy, unsigned mat,
                         int base, int fog, int target) {
    const int rim = mat == Glass ? 16 : mat == Water ? 7 : 11;
    for (int y = bottom; y > top; --y) {
#if !defined(ARDUINO)
      ++counts_.row_divisions;
#endif
      const int elevation = eye - ((y - horizon_) * int(depth)) / kFocal;
      const bool dark = ((elevation + int(wx * 3u + wy)) & 15) < 2;
      const bool lit = ((elevation + int(wx + wy * 2u + frame_ / 4u)) & 31) < 3;
      int color = base - (dark ? 21 : 0) + (lit ? 11 : 0);
#if !defined(ARDUINO)
      ++counts_.fog_evaluations;
#endif
      color = voxelFog(color, target, fog);
      if (y == top) color += rim;
      image_[unsigned(y * kWidth + x)] = uint8_t(std::max(1, std::min(255, color)));
    }
    const int y = top;
#if !defined(ARDUINO)
    ++counts_.row_divisions;
#endif
    const int elevation = eye - ((y - horizon_) * int(depth)) / kFocal;
    const bool dark = ((elevation + int(wx * 3u + wy)) & 15) < 2;
    const bool lit = ((elevation + int(wx + wy * 2u + frame_ / 4u)) & 31) < 3;
    int color = base - (dark ? 21 : 0) + (lit ? 11 : 0);
#if !defined(ARDUINO)
    ++counts_.fog_evaluations;
#endif
    color = voxelFog(color, target, fog) + rim;
    image_[unsigned(y * kWidth + x)] = uint8_t(std::max(1, std::min(255, color)));
    (void)numerator;
  }

  void fillSpanOptimized(int x, int top, int bottom, unsigned depth, int eye,
                         unsigned wx, unsigned wy, unsigned mat, int base,
                         int fog, int target) {
    if (variant_ != 0) { fillSpanFast(x,top,bottom,depth,eye,wx,wy,mat,base,fog,target); return; }
    const int rim = mat == Glass ? 16 : mat == Water ? 7 : 11;
    // One shade table per span; the hot loop selects among the four results.
    const int plain = voxelFog(base, target, fog);
    const int dark = voxelFog(base - 21, target, fog);
    const int lit = voxelFog(base + 11, target, fog);
    const int darkLit = voxelFog(base - 10, target, fog);
#if !defined(ARDUINO)
    counts_.fog_evaluations += 4;
    ++counts_.stepper_spans;
#endif
    int y = bottom;
    detail::SignedQuotientStepper elevation(y - horizon_, depth, kFocal);
    for (; y > top; --y) {
      const int e = elevation.atEye(eye);
      const bool isDark = ((e + int(wx * 3u + wy)) & 15) < 2;
      const bool isLit = ((e + int(wx + wy * 2u + frame_ / 4u)) & 31) < 3;
      const int color = isDark ? (isLit ? darkLit : dark) : (isLit ? lit : plain);
      image_[unsigned(y * kWidth + x)] = uint8_t(std::max(1, std::min(255, color)));
      elevation.descend();
    }
    const int e = elevation.atEye(eye);
    const bool isDark = ((e + int(wx * 3u + wy)) & 15) < 2;
    const bool isLit = ((e + int(wx + wy * 2u + frame_ / 4u)) & 31) < 3;
    const int color = isDark ? (isLit ? darkLit : dark) : (isLit ? lit : plain);
    image_[unsigned(top * kWidth + x)] = uint8_t(std::max(1, std::min(255, color + rim)));
  }

  void fillSpanFast(int x,int top,int bottom,unsigned depth,int eye,unsigned wx,unsigned wy,
                    unsigned mat,int base,int fog,int target) {
    const int raw[4]={voxelFog(base,target,fog),voxelFog(base-21,target,fog),
                      voxelFog(base+11,target,fog),voxelFog(base-10,target,fog)};
    uint8_t shade[4];
    for(unsigned i=0;i<4;++i) shade[i]=uint8_t(std::max(1,std::min(255,raw[i])));
#if !defined(ARDUINO)
    counts_.fog_evaluations+=4; ++counts_.stepper_spans;
#endif
    const int a=eye+int(wx*3u+wy), b=eye+int(wx+wy*2u+frame_/4u);
    auto index=[&](int q){ return unsigned(((a-q)&15)<2) | (unsigned(((b-q)&31)<3)<<1); };
    uint8_t* dst=image_+unsigned(bottom*kWidth+x);
    int q=0;
    if(variant_==2) {
      const uint8_t* lut=quotient_+(depth/4u-1u)*208u;
      for(int y=bottom;y>top;--y) {
        const int d=y-horizon_; q=d<0?-int(lut[-d]):int(lut[d]);
        *dst=shade[index(q)]; dst-=kWidth;
      }
      const int d=top-horizon_; q=d<0?-int(lut[-d]):int(lut[d]);
    } else {
      const int n=(bottom-horizon_)*int(depth);
      q=n/224; int r=n-q*224;
      for(int y=bottom;y>top;--y) {
        *dst=shade[index(q)]; dst-=kWidth;
        r-=int(depth);
        if(r<0 && (q>0 || r<=-224)){r+=224;--q;}
      }
    }
    const int rim=mat==Glass?16:mat==Water?7:11;
    *dst=uint8_t(std::max(1,std::min(255,raw[index(q)]+rim)));
  }

  void project(float altitude) {
    std::fill(image_, image_ + kImageBytes, uint8_t(0));
    horizon_ = horizonForFrame();
    cameraEye_ = eyeForParameter(altitude);
    for (int y=0; y<240; ++y)
      sky_[unsigned(y)]=uint8_t((preset_==2?10:preset_==1?18:12)+std::min(40,y*42/std::max(1,horizon_)));
    sunX_=218+sine(frame_*9u)/10000;
    sunY_=std::max(3,horizon_-22);
    const int dirX = sine(angle_ + 16384u);
    const int dirY = sine(angle_);
    const int fogTargetValue = fogTarget();
    const int heightBudget = (maxHeight_ - cameraEye_) * kFocal;
    for (int x = 0; x < kWidth; ++x) {
      const int rayX = (dirX - dirY * (x - kWidth / 2) / 224) / 128;
      const int rayY = (dirY + dirX * (x - kWidth / 2) / 224) / 128;
      int sx = cameraXQ8_ + rayX * 2;
      int sy = int(cameraYQ8_) + rayY * 2;
      int ceiling = kHeight;
      int lastDepth = int(kMaxDepth);
      for (unsigned depth = kDepthStep; int(depth) <= lastDepth && ceiling > 0; depth += kDepthStep) {
        const unsigned wx = unsigned(sx >> 8) & 127u;
        const unsigned wy = unsigned(sy >> 8) & 127u;
        sx += rayX;
        sy += rayY;
        const unsigned mapI = wy * kMapSide + wx;
        const int h = height_[mapI];
        const int numerator = (cameraEye_ - h) * kFocal;
#if !defined(ARDUINO)
        ++counts_.projection_visits;
#endif
        if (!voxelVisible(numerator, int(depth), ceiling - horizon_)) continue;
        const unsigned mat = loadMaterial(material_, mapI);
        if (mat == Air) continue;
#if !defined(ARDUINO)
        ++counts_.accepted_spans;
#endif
        const int top = std::max(0, horizon_ + voxelDivideByDepth(
            numerator, depth, kReciprocals[depth]));
        if (top >= ceiling) continue;
        const int lightDx = h - height_[wy * kMapSide + ((wx + 1u) & 127u)];
        const int lightDy = h - height_[((wy + 1u) & 127u) * kMapSide + wx];
        const int glancing = std::max(-10, std::min(28, 12 + lightDx * 3 - lightDy * 2));
        const int ripple = mat == Water
            ? sine(uint32_t(wx * 3100u + wy * 870u) + (frame_ >> 2) * 31u) / 6200 : 0;
        const int base = materialBase(mat) + glancing + ripple;
        const int fog = std::min(224, std::max(0, int(depth) - 48) * 2);
#if !defined(ARDUINO)
        if (optimized_)
#endif
          fillSpanOptimized(x, top, ceiling - 1, depth, cameraEye_, wx, wy, mat,
                            base, fog, fogTargetValue);
#if !defined(ARDUINO)
        else
          fillSpanReference(x, top, ceiling - 1, depth, cameraEye_, numerator,
                            wx, wy, mat, base, fog, fogTargetValue);
#endif
        ceiling = top;
        lastDepth = voxelLastDepth(lastDepth, ceiling - horizon_, heightBudget);
      }
    }
  }
};

static_assert(sizeof(AmberShear) < 4096u, "v2m scene object unexpectedly large");

} // namespace

Scene* makeAmber002(unsigned variant) { return variant<=2 ? new (std::nothrow) AmberShear(variant) : nullptr; }

#if !defined(ARDUINO)

bool readAmber002Cost(const Scene* scene, AmberCost& out) {
  const auto* typed=dynamic_cast<const AmberShear*>(scene);
  if(!typed)return false;out=typed->costs();return true;
}
bool readAmber002Work(const Scene* scene, AmberBaseWork& out) {
  const auto* typed = dynamic_cast<const AmberShear*>(scene);
  if (!typed) return false;
  out = typed->counts();
  return true;
}
#endif

}} // namespace visions::population
