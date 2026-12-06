// Observational per-pixel counters deliberately disabled; indexed columns are disjoint.
#include "visions/population/common.h"
#include "visions/population/signed_quotient_stepper.h"
#include "visions/population/voxel_projection.h"
#include "amber003.h"
#include "grain.h"
#include "grain_selector.h"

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
static_assert(kFocal==224&&kDepthStep==4u&&kMaxDepth<kFocal,"Amber003 specialized recurrence domain changed");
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

const SceneInfo kCacheInfo = {
  "amber003-cache", "AMBER SHEAR CACHE", "Voxel canyon",
  "Low flight through fractured ochre shelves and glowing shear seams",
  "Route pace", "Camera eye height",
  {"Saffron Divide", "Copper Haze", "Obsidian Glass"},
  kArenaBytes, kSeed
};

const SceneInfo kMathInfo = {
  "amber003-math", "AMBER SHEAR MATH", "Voxel canyon",
  "Low flight through fractured ochre shelves and glowing shear seams",
  "Route pace", "Camera eye height",
  {"Saffron Divide", "Copper Haze", "Obsidian Glass"},
  kArenaBytes, kSeed
};

const SceneInfo kWorkerInfo = {
  "amber003-worker", "AMBER SHEAR WORKER", "Voxel canyon",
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

class AmberShear003 final : public Scene {
 public:
  explicit AmberShear003(unsigned variant,unsigned grain_mode=0) : variant_(variant),grain_mode_(grain_mode) {}
  unsigned grainMode()const{return grain_mode_;}

  const SceneInfo& info() const override { return variant_==0?kCacheInfo:variant_==1?kMathInfo:kWorkerInfo; }
  bool supportsParallelUpdate() const override { return variant_==2; }
  static constexpr size_t projectionJobBytes() { return sizeof(ProjectionWork); }
  Amber003Resources resources() const { return {kArenaBytes,sizeof(*this),sizeof(ProjectionWork),240u,variant_==2,true}; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kImageBytes);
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
    return !arena.failed() && arena.used() == kArenaBytes;
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizonOverride_ = row;
    project(parameters.y);
  }

  void update(const FrameContext& f) override {
    horizonOverride_ = f.horizon_row;
    const unsigned pace = unsigned(unit(f.params.x) * 255.0f + 0.5f);
    const int stepQ8 = 84 + int(pace * 74u / 255u);
    cameraYQ8_ = (cameraYQ8_ + uint32_t(stepQ8)) & kWorldMaskQ8;
    cameraXQ8_ = centerlineQ8(int(cameraYQ8_)) & int(kWorldMaskQ8);
    angle_ = computeYaw(cameraYQ8_);
    ++frame_;
    project(f.params.y,f.compute);
  }

  void updateBatch(const FrameContext* frames,unsigned count) override {
    if(!count)return;
    for(unsigned i=0;i<count;++i) {
      const auto& f=frames[i];
      horizonOverride_ = f.horizon_row;
      const unsigned pace = unsigned(unit(f.params.x) * 255.0f + 0.5f);
      const int stepQ8 = 84 + int(pace * 74u / 255u);
      cameraYQ8_ = (cameraYQ8_ + uint32_t(stepQ8)) & kWorldMaskQ8;
      cameraXQ8_ = centerlineQ8(int(cameraYQ8_)) & int(kWorldMaskQ8);
      angle_ = computeYaw(cameraYQ8_);
      ++frame_;


    }
    const auto& f=frames[count-1];
    project(f.params.y,f.compute);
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


 private:
  struct ProjectionWork { AmberShear003* self; int dirX,dirY,fogTarget,heightBudget; };
  unsigned variant_=0;
  unsigned grain_mode_=0;
  std::array<uint8_t,240> sky_{};
  int sunX_=0,sunY_=0;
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

  uint16_t skyColor(int x,int y,const Palette& palette) const {
    int color=sky_[unsigned(y)];
    if(std::abs(x-sunX_)<9&&std::abs(y-sunY_)<5)color+=30;
    return palette[unsigned(std::max(1,std::min(250,color)))];
  }

  int fogTarget() const {
    return preset_ == 0 ? 63 : preset_ == 1 ? 83 : 51;
  }

  void fillSpanOptimized(int x, int top, int bottom, unsigned depth, int eye,
                         unsigned wx, unsigned wy, unsigned mat, int base,
                         int fog, int target) {
    if(variant_!=0){fillSpanFast(x,top,bottom,depth,eye,wx,wy,mat,base,fog,target);return;}
    const int rim = mat == Glass ? 16 : mat == Water ? 7 : 11;
    // One shade table per span; the hot loop selects among the four results.
    const int plain = voxelFog(base, target, fog);
    const int dark = voxelFog(base - 21, target, fog);
    const int lit = voxelFog(base + 11, target, fog);
    const int darkLit = voxelFog(base - 10, target, fog);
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
    const int a=eye+int(wx*3u+wy), b=eye+int(wx+wy*2u+frame_/4u);
    auto index=[&](int q){ return unsigned(((a-q)&15)<2) | (unsigned(((b-q)&31)<3)<<1); };
    const unsigned rows=unsigned(bottom-top);
    const unsigned cutoff=grain::threshold(grain_mode_);
    const bool use_lut=cutoff&&rows>=cutoff;
    const bool use_masks=grain_mode_==4u&&rows>0;
    uint8_t color_lut[32]; // stack-local; read only after all 32 entries are set.
    grain::Masks modifiers; // stack-local; read only in the initialized mask path.
    if(use_lut)grain::makeColors(color_lut,shade,a,b);
    if(use_masks)modifiers=grain::makeMasks(a,b);
#if defined(GRAIN_WORK_AUDIT)
    grain::recordSpan(rows,use_lut,use_masks);
#endif

    uint8_t* dst=image_+unsigned(bottom*kWidth+x);
    int q=0;
    const int n=(bottom-horizon_)*int(depth);
    q=n/224; int r=n-q*224;
    for(int y=bottom;y>top;--y) {
      *dst=use_lut?color_lut[uint32_t(q)&31u]:shade[use_masks?modifiers.index(q):index(q)]; dst-=kWidth;
      r-=int(depth);
      if(r<0 && (q>0 || r<=-224)){r+=224;--q;}
    }
    const int rim=mat==Glass?16:mat==Water?7:11;
    *dst=uint8_t(std::max(1,std::min(255,raw[index(q)]+rim)));
  }

  void project(float altitude,ComputeExecutor* compute=nullptr) {
    std::fill(image_, image_ + kImageBytes, uint8_t(0));
    horizon_ = horizonForFrame();
    cameraEye_ = eyeForParameter(altitude);
    for(int y=0;y<240;++y)sky_[unsigned(y)]=uint8_t((preset_==2?10:preset_==1?18:12)+std::min(40,y*42/std::max(1,horizon_)));
    sunX_=218+sine(frame_*9u)/10000;sunY_=std::max(3,horizon_-22);
    const int dirX = sine(angle_ + 16384u);
    const int dirY = sine(angle_);
    const int fogTargetValue = fogTarget();
    const int heightBudget = (maxHeight_ - cameraEye_) * kFocal;
    ProjectionWork work{this,dirX,dirY,fogTargetValue,heightBudget};
    if(variant_==2&&compute)compute->forRows(kWidth,projectColumns,&work);
    else projectColumns(&work,0,kWidth);
  }
  static void projectColumns(void* opaque,unsigned begin,unsigned end) {
    const auto& work=*static_cast<ProjectionWork*>(opaque);
    work.self->projectRange(work,begin,end);
  }
  void projectRange(const ProjectionWork& work,unsigned begin,unsigned end) {
    const int dirX=work.dirX,dirY=work.dirY,fogTargetValue=work.fogTarget,heightBudget=work.heightBudget;
    for (int x=int(begin);x<int(end);++x) {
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
        if (!voxelVisible(numerator, int(depth), ceiling - horizon_)) continue;
        const unsigned mat = loadMaterial(material_, mapI);
        if (mat == Air) continue;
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
          fillSpanOptimized(x, top, ceiling - 1, depth, cameraEye_, wx, wy, mat,
                            base, fog, fogTargetValue);

        ceiling = top;
        lastDepth = voxelLastDepth(lastDepth, ceiling - horizon_, heightBudget);
      }
    }
  }
};

static_assert(sizeof(AmberShear003) < 4096u, "v2m scene object unexpectedly large");

} // namespace

Scene* makeGrainCandidateBase(unsigned variant) { return variant<3?new(std::nothrow) AmberShear003(variant):nullptr; }
Scene* makeGrainCandidateBaseCache() { return makeGrainCandidateBase(0); }
Scene* makeGrainCandidateBaseMath() { return makeGrainCandidateBase(1); }
Scene* makeGrainCandidateBaseWorker() { return makeGrainCandidateBase(2); }
#if !defined(ARDUINO)
bool readGrainCandidateBaseResources(const Scene* scene,Amber003Resources& out) {
  const auto* typed=dynamic_cast<const AmberShear003*>(scene);
  if(!typed)return false;out=typed->resources();return true;
}
#endif
}} // namespace visions::population

namespace visions::grain {
Scene* make(Mode mode,bool worker) {
#if defined(GRAIN_WORK_AUDIT)
  // Diagnostic work accounting is serial-only by construction.
  if(worker)return nullptr;
#endif
  return unsigned(mode)<5u?new(std::nothrow) population::AmberShear003(worker?2u:1u,unsigned(mode)):nullptr;
}
#if !defined(ARDUINO)
bool resources(const Scene* scene,Resources& out) {
  const auto* typed=dynamic_cast<const population::AmberShear003*>(scene);
  if(!typed)return false;
  const auto r=typed->resources();
  out={r.arena_bytes,r.object_bytes,r.projection_job_bytes,32u,8u,Mode(typed->grainMode()),r.worker_capable};
  return true;
}
#endif
}
