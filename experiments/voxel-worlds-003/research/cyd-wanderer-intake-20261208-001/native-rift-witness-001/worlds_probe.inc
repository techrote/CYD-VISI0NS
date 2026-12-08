#include "visions/course.h"
#include "visions/population/common.h"
#include <array>
#include "visions/population/voxel_projection.h"
#include "visions/population/voxel_route_audit.h"

namespace visions { namespace population {
namespace {
enum Material : uint8_t { Air, Sand, Stone, Verdant, Crystal, River, WetBank, Building, Avenue, Spire, BuildingLit };

constexpr std::array<uint16_t, 169> makeDepthReciprocals() {
  std::array<uint16_t, 169> values{};
  for (unsigned z = 2; z <= 168; ++z) values[z] = uint16_t(65536u / z);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

// Projection calls this only for depth 2..168 and a bounded height difference
// (|numerator| <= 25,500, including expedition projection); the reciprocal
// product therefore fits in uint32_t.
int divideByDepth(int numerator, unsigned depth) {
  return voxelDivideByDepth(numerator, depth, kDepthReciprocal[depth]);
}

unsigned worldNoise(uint32_t seed, int x, int y, unsigned cell) {
  const unsigned gx = unsigned(x) / cell, gy = unsigned(y) / cell;
  unsigned fx = (unsigned(x) % cell) * 256u / cell;
  unsigned fy = (unsigned(y) % cell) * 256u / cell;
  fx = fx * fx * (768u - 2u * fx) / 65536u;
  fy = fy * fy * (768u - 2u * fy) / 65536u;
  const unsigned period = 128u / cell;
  const auto corner = [&](unsigned cx, unsigned cy) {
    return mix(seed ^ ((cx % period) * 73244475u) ^ ((cy % period) * 15267329u)) & 255u;
  };
  const unsigned a = (corner(gx, gy) * (256u - fx) + corner(gx + 1u, gy) * fx) >> 8;
  const unsigned b = (corner(gx, gy + 1u) * (256u - fx) + corner(gx + 1u, gy + 1u) * fx) >> 8;
  return (a * (256u - fy) + b * fy) >> 8;
}

int wrappedDistance(int a, int b) {
  const int d = std::abs(a - b);
  return std::min(d, 128 - d);
}

// The Rift river and camera route share this centerline. The sine phase closes
// exactly at the 128-cell map seam (128 * 512 == 65536), while worldNoise is
// already periodic at that boundary.
int riftCenterCell(uint32_t seed, unsigned x) {
  x &= 127u;
  const int bend = sine(uint32_t(x * 512u) + uint32_t(worldNoise(seed, int(x), 0, 32) * 19u)) / 9000;
  return 64 + bend;
}

int riftCenterQ8(uint32_t seed, int x_q8) {
  const unsigned wrapped = unsigned(x_q8) & 32767u;
  const unsigned x0 = wrapped >> 8;
  const unsigned frac = wrapped & 255u;
  const int y0 = riftCenterCell(seed, x0);
  const int y1 = riftCenterCell(seed, x0 + 1u);
  return y0 * int(256u - frac) + y1 * int(frac);
}

uint32_t riftTangent(uint32_t seed, int x_q8) {
  // Approximate atan2(dy, 8) in the renderer's 16-bit turn units. The
  // 8-cell baseline keeps this compact table smooth even where the centerline
  // changes between adjacent map cells.
  static constexpr int16_t angle_by_delta[17] = {
    -8192, -7498, -6712, -5826, -4836, -3742, -2555, -1297, 0,
     1297,  2555,  3742,  4836,  5826,  6712,  7498, 8192
  };
  const int before = riftCenterQ8(seed, x_q8 - 4 * 256);
  const int after = riftCenterQ8(seed, x_q8 + 4 * 256);
  const int delta = after - before;
  const int rounded = delta >= 0 ? (delta + 128) / 256 : (delta - 128) / 256;
  const int index = std::max(-8, std::min(8, rounded)) + 8;
  return uint16_t(angle_by_delta[index]);
}

struct Island { int x, y, rx, ry, crown; };
constexpr Island islands[] = {
  {18, 64, 12, 8, 26}, {43, 51, 12, 9, 36}, {69, 72, 13, 9, 42},
  {96, 55, 14, 9, 32}, {120, 73, 11, 8, 44}, {47, 96, 10, 7, 28},
  {91, 101, 10, 7, 33}
};

int materialBase(unsigned material) {
  switch (material) {
    case Sand: return 73;
    case Stone: return 102;
    case Verdant: return 137;
    case Crystal: return 173;
    case River: return 194;
    case WetBank: return 47;
    case Building: return 110;
    case BuildingLit: return 110;
    case Avenue: return 61;
    case Spire: return 168;
    default: return 0;
  }
}

class Worlds final : public Scene {
public:
  uint8_t *height_ = nullptr, *material_ = nullptr, *image_ = nullptr;
  uint32_t angle_ = 0, route_phase_ = 0, frame_ = 0;
  int camera_x_ = 0, camera_y_ = 0;
  int camera_datum_ = 46, horizon_base_ = 56;
  int horizon_override_ = -1;
  int camera_eye_ = 0;
  unsigned preset_ = 0;
  uint8_t max_height_ = 0;
  bool travel_ = false;
  int travel_exit_ = -1;
  const unsigned family_;
#if !defined(ARDUINO)
  const bool grouped_columns_;
#endif


  void storeMaterial(unsigned index, unsigned material) {
    uint8_t& packed = material_[index >> 1];
    if (index & 1u) packed = uint8_t((packed & 0x0fu) | ((material & 0x0fu) << 4));
    else packed = uint8_t((packed & 0xf0u) | (material & 0x0fu));
  }

  unsigned loadMaterial(unsigned index) const {
    return (material_[index >> 1] >> ((index & 1u) * 4u)) & 0x0fu;
  }

  void buildCloudsea(uint32_t seed) {
    for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x) {
      int best = 1000, crown = 0;
      unsigned island_id = 0;
      for (unsigned n = 0; n < sizeof(islands) / sizeof(islands[0]); ++n) {
        const Island& island = islands[n];
        const int dx = wrappedDistance(x, island.x), dy = wrappedDistance(y, island.y);
        const int nx = dx * 256 / island.rx, ny = dy * 256 / island.ry;
        const int q = std::max(nx, ny) + std::min(nx, ny) / 4;
        const int edge = int(worldNoise(seed ^ uint32_t(island.x * 193 + island.y * 71), x, y, 8)) - 128;
        const int distorted = q - edge / 4;
        if (distorted < best) { best = distorted; crown = island.crown; island_id = n; }
      }
      const int i = y * 128 + x;
      if (best > 280) { height_[i] = 0; storeMaterial(unsigned(i), Air); continue; }
      const int coarse = int(worldNoise(seed, x, y, 32));
      const int medium = int(worldNoise(seed ^ 0x51ed270bu, x, y, 16));
      const int fine = int(worldNoise(seed ^ 0x9e3779b9u, x, y, 4));
      const int tier = std::max(0, std::min(7, (280 - best) / 31));
      const int island_height = 52 + tier * 7 + crown * tier / 55;
      const Island& island = islands[island_id];
      const int sx = wrappedDistance(x, (island.x + island.rx / 3) & 127);
      const int sy = wrappedDistance(y, (island.y - island.ry / 4 + 128) & 127);
      const bool pinnacle = (island_id & 1u) == 0u && sx <= 1 && sy <= 1 && tier >= 4;
      const int height = clamp8(island_height + (coarse - 128) / 18 +
        (medium - 128) / 20 + (fine - 128) / 30 + (pinnacle ? 18 : 0));
      height_[i] = uint8_t(height);
      if (best > 230) storeMaterial(unsigned(i), Sand);
      else if (pinnacle) storeMaterial(unsigned(i), Crystal);
      else if (tier >= 5 && height < 118) storeMaterial(unsigned(i), Verdant);
      else storeMaterial(unsigned(i), Stone);
    }
  }

#if defined(VISIONS_RIFT_SIDE_CHASMS)
  // Carve only the canyon shoulders, once at initialization. The original
  // river, travel update, collision predicate and renderer remain unchanged.
  void carveRiftChasms(uint32_t seed) {
    struct Point { int x, y; };
    uint32_t rng = mix(seed ^ 0x6aa7b3e1u);
    const auto pick = [&](unsigned n) { return int(random32(rng) % n); };
    const auto carve = [&](Point a, Point b, int width) {
      const int dx=b.x-a.x, dy=b.y-a.y, denom=dx*dx+dy*dy;
      const int radius=width+5;
      if (!denom) return;
      for (int y=std::min(a.y,b.y)-radius; y<=std::max(a.y,b.y)+radius; ++y) {
        for (int x=std::min(a.x,b.x)-radius; x<=std::max(a.x,b.x)+radius; ++x) {
          const int wx=x&127, wy=y&127;
          if (wrappedDistance(wy,riftCenterCell(seed,unsigned(wx)))<=8) continue;
          const int t=std::max(0,std::min(denom,(x-a.x)*dx+(y-a.y)*dy));
          const int ex=(x-a.x)*16-dx*t*16/denom;
          const int ey=(y-a.y)*16-dy*t*16/denom;
          const int d2=ex*ex+ey*ey;
          const int n=int(worldNoise(seed^0x431adecbu,wx,wy,4));
          const int floorRadius=width*16+(n-128)/18;
          if (d2>(radius*16)*(radius*16)) continue;
          int tier=0;
          while (tier<4 && d2>(floorRadius+tier*19)*(floorRadius+tier*19)) ++tier;
          if (tier==4 && d2>(floorRadius+4*19)*(floorRadius+4*19)) continue;
          // Basal tier <80 is traversable at #55's eye of 88; the first
          // shoulder tier deliberately blocks, exactly as in the main rift.
          const int h=tier==0 ? 64+n/24 : 81+(tier-1)*17+n/30;
          const unsigned i=unsigned(wy*128+wx);
          if (h>=height_[i]) continue;
          height_[i]=uint8_t(h);
          const bool crystal=tier>=2 && n>179 &&
            worldNoise(seed^0x304f73a1u,wx,wy,16)>142;
          storeMaterial(i, crystal?Crystal:tier&1?Stone:Sand);
        }
      }
    };
    // Three approximately perpendicular mouths per bank. The first two
    // link beyond the bend; the third is a fork with two turnable termini.
    for (int side : {-1,1}) {
      const int anchors[3]={side<0?24:39,side<0?64:79,side<0?104:115};
      Point ends[3]{};
      for(int i=0;i<3;++i) {
        const int x=anchors[i]+pick(7)-3;
        const int cy=riftCenterCell(seed,unsigned(x));
        const int width=5+pick(2);
        const Point mouth{x,cy+side*7};
        const Point throat{x,cy+side*(24+pick(4))};
        const Point elbow{x+(pick(2)?1:-1)*(5+pick(4)),cy+side*(34+pick(3))};
        ends[i]={elbow.x+pick(7)-3,cy+side*(44+pick(4))};
        carve(mouth,throat,width);
        carve(throat,elbow,width);
        carve(elbow,ends[i],width);
      }
      const Point bend{(ends[0].x+ends[1].x)/2,
          (ends[0].y+ends[1].y)/2+side*(5+pick(2))};
      carve(ends[0],bend,5);
      carve(bend,ends[1],5);
      const Point end=ends[2];
      for(int direction : {-1,1}) {
        const Point spur{end.x+direction*(8+pick(3)),end.y-side*(1+pick(3))};
        carve(end,spur,5);
      }
    }
  }
#endif

  void buildRift(uint32_t seed) {
    for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x) {
      const int i = y * 128 + x;
      const int center = riftCenterCell(seed, unsigned(x));
      const int dist = wrappedDistance(y, (center + 128) & 127);
      const int coarse = int(worldNoise(seed, x, y, 32));
      const int medium = int(worldNoise(seed ^ 0x68bc21ebu, x, y, 16));
      const int fine = int(worldNoise(seed ^ 0x02e5be93u, x, y, 4));
      const int width = 16 + int(worldNoise(seed ^ uint32_t(x * 977), x, y, 16)) / 48;
      int height;
      if (dist <= 1) {
        height = 46 + medium / 20;
        storeMaterial(unsigned(i), River);
      } else if (dist == 2) {
        height = 49 + medium / 25;
        storeMaterial(unsigned(i), WetBank);
      } else if (dist <= 8) {
        height = 62 + medium / 30 + fine / 34;
        storeMaterial(unsigned(i), Sand);
      } else if (dist < width) {
        const int wall = dist - 8;
        const int terrace = std::min(5, wall / 2);
        height = 74 + terrace * 22 + medium / 24 + fine / 36;
        height = (height / 5) * 5;
        storeMaterial(unsigned(i), (terrace & 1) ? Stone : Sand);
      } else {
        height = 152 + coarse / 7 + medium / 16 + fine / 30;
        height = (height / 12) * 12;
        storeMaterial(unsigned(i), (coarse > 196 && fine > 153) ? Crystal : Stone);
      }
      height_[i] = uint8_t(clamp8(height));
    }
#if defined(VISIONS_RIFT_SIDE_CHASMS)
    // Probe applies this pass after saving the stock map.
#endif
  }

  void buildCity(uint32_t seed) {
    for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x) {
      const int i = y * 128 + x;
      const int dx = wrappedDistance(x, 64), dy = wrappedDistance(y, 64);
      const int radius2 = dx * dx + dy * dy;
      // The inner civic ring is a broad boulevard with room for the camera's
      // collision margin; the outer ring keeps its original narrow profile.
      const bool ring_road = std::abs(radius2 - 29 * 29) < 29 * 10 ||
                             std::abs(radius2 - 51 * 51) < 80;
      const int bx = (x + 128 - 64) & 31, by = (y + 128 - 64) & 31;
      const bool arterial = bx < 6 || by < 6;
      const bool grand_avenue = wrappedDistance(y, 64) < 6;
      const bool plaza = radius2 < 15 * 15 && radius2 > 4 * 4;
      const bool block = bx >= 6 && bx < 27 && by >= 6 && by < 27;
      const unsigned lot_x = unsigned(x >> 3), lot_y = unsigned(y >> 3);
      const uint32_t key = mix(seed ^ (lot_x * 0x45d9f3bu) ^ (lot_y * 0x119de1f3u));
      int h = 58 + int(key & 7u);
      unsigned material = Avenue;
      if (!ring_road && !arterial && !grand_avenue && !plaza && block) {
        const uint32_t block_key = mix(seed ^ (lot_x * 0x9e3779b9u) ^ (lot_y * 0x85ebca6bu));
        const int lx = x & 7, ly = y & 7;
        const bool footprint = lx >= 1 && lx <= 6 && ly >= 1 && ly <= 6;
        const bool tower = footprint && (block_key & 7u) >= 1u;
        if (tower) {
          const int floors = 7 + int((block_key >> 16) % 18u);
          h = 78 + floors * 6;
          if (radius2 < 28 * 28) h += 28;
          if (lx >= 2 && lx <= 5 && ly >= 2 && ly <= 5) h += 18;
          h += (int(worldNoise(seed ^ block_key, x, y, 8)) - 128) / 24;
          material = (radius2 < 15 * 15 && h > 205) ? Spire : Building;
        } else if (footprint) {
          h = 71 + int((block_key >> 4) & 23u);
          material = (block_key & 1u) ? Stone : Verdant;
        }
      }
      if (ring_road || arterial || grand_avenue) { h = 58 + int((key >> 8) & 3u); material = Avenue; }
      if (plaza) { h = 61 + int((key >> 6) & 1u); material = Sand; }
      if (radius2 < 4 * 4) { h = 236; material = Spire; }
      // Store the static lit-window decision in the existing 4-bit material
      // map. Projection no longer runs a 32-bit hash for every Building cell
      // sampled by every ray on every frame.
      if (material == Building && ((mix(uint32_t(x * 79 + y * 131)) >> 5) & 3u) != 0u)
        material = BuildingLit;
      height_[i] = uint8_t(clamp8(h));
      storeMaterial(unsigned(i), material);
    }
  }

  // Two canyon profiles descend over 96 cells and recover over the final 32.
  // The other worlds use the same continuous navigation coordinate but open
  // terrain, not canyon walls. Terrain and eye datum close at the map seam.
  int expeditionFloorCell(unsigned x) const {
    x &= 127u;
    if (preset_ == 4 || preset_ == 6)
      return x <= 96 ? 78 - int(x * 44u / 96u) : 34 + int((x - 96u) * 44u / 32u);
    return preset_ == 8 ? 36 : 48;
  }

  int expeditionEye(int x_q8, float altitude) const {
    const unsigned x = unsigned(x_q8) & 32767u;
    const unsigned f = x & 255u;
    const int floor = (expeditionFloorCell(x >> 8) * int(256u - f) +
                       expeditionFloorCell((x >> 8) + 1u) * int(f)) / 256;
    const int margin = preset_ == 8 ? 48 : preset_ == 5 ? 34 :
                       preset_ == 7 ? 32 : preset_ == 3 ? 26 : 18;
    return floor + margin + int(unit(altitude) * 24.0f + 0.5f);
  }

  void buildRenaissance(uint32_t seed) {
    for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x) {
      const unsigned i = unsigned(y * 128 + x);
      const int center = riftCenterCell(seed, unsigned(x));
      const int d = wrappedDistance(y, center);
      const int floor = expeditionFloorCell(unsigned(x));
      const int a = int(worldNoise(seed, x, y, 32));
      const int b = int(worldNoise(seed ^ 0x51ed270bu, x, y, 8));
      const int c = int(worldNoise(seed ^ 0x9e3779b9u, x, y, 4));
      const int taper = std::min(20, std::max(0, d - 5));
      const uint32_t key = mix(seed ^ unsigned(x / 8) * 0x9e3779b9u ^ unsigned(y / 8) * 0x85ebca6bu);
      int h = floor, m = Sand;
      switch (preset_) {
        case 3: { // Open water, eroded mineral islands and faceted crystal clusters.
          const int island = std::max(0, a - 120) + std::max(0, b - 155) / 2;
          const int shore = std::min(24, std::max(0, d - 5));
          const int relief = island * shore / 24;
          h = floor + relief / 2;
          m = relief < 12 ? River : relief < 25 ? WetBank : Stone;
          if (m == River) h = floor;
          const int lx = x & 7, ly = y & 7;
          const int facet = std::max(std::abs(lx - 3), std::abs(ly - 3));
          if (d > 9 && relief > 45 && facet < 3 && (key & 3u) != 0) {
            h += (3 - facet) * (12 + int(key & 7u)); m = Crystal;
          }
          break;
        }
        case 4: { // Basalt Cathedral: stepped nave walls and organ-pipe pillars.
          const int column = std::min(x & 7, 8 - (x & 7));
          h = floor + taper * 4 + b / 12;
          h = (h / 8) * 8;
          m = Stone;
          if (d > 9 && d < 36 && column >= 2 && (y & 7) >= 2 && (y & 7) <= 5) {
            h += 35 + int(key & 31u); m = Spire;
          }
          if (d < 9) { h = floor + b / 128; m = Avenue; }
          break;
        }
        case 5: { // Rolling mycelial hills with rounded fruiting bodies.
          const int ridge = 255 - std::abs(b * 2 - 255);
          const int lx = (x & 15) - 8, ly = (y & 15) - 8;
          const int cap = std::max(0, 49 - lx * lx - ly * ly);
          const uint32_t colony = mix(seed ^ unsigned(x / 16) * 0x9e3779b9u ^ unsigned(y / 16) * 0x85ebca6bu);
          const int fringe = std::min(16, std::max(0, d - 4));
          h = floor + a / 22 + b / 48 + cap * fringe * (2 + int(colony & 1u)) / 64;
          m = ridge > 225 ? Crystal : (b > 95 ? Verdant : Stone);
          if (cap > 25 && fringe > 8) m = Verdant;
          break;
        }
        case 6: { // Cloudfall Gorge: long downhill river and stratified walls.
          const int wall = std::min(8, std::max(0, d - 7) / 3);
          h = floor + wall * 14 + a / 16 + b / 24;
          m = (wall & 1) ? Sand : Stone;
          if (d < 6) { h = floor + b / 128; m = River; }
          else if (d < 9) { h = floor + 4 + b / 64; m = WetBank; }
          else if (wall > 4 && c > 215) m = Crystal;
          break;
        }
        case 7: { // Open boulevards and tiered buildings around civic squares.
          const int lx = x & 15, ly = y & 15;
          const uint32_t district = mix(seed ^ unsigned(x / 16) * 0x9e3779b9u ^ unsigned(y / 16) * 0x85ebca6bu);
          h = floor + 3; m = Avenue;
          if (d > 12 && lx >= 3 && lx <= 12 && ly >= 3 && ly <= 12 && (district & 7u) != 0) {
            h += 14 + int((district >> 8) & 47u);
            if (lx >= 5 && lx <= 10 && ly >= 5 && ly <= 10) h += 16;
            if ((district & 3u) == 0 && lx >= 6 && lx <= 9 && ly >= 6 && ly <= 9) h += 40;
            m = (district & 3u) == 0 ? Spire : Building;
          }
          break;
        }
        default: { // Wide periodic dune ridges, with no artificial trench.
          const int phase = sine(unsigned(y * 1536 + x * 512 + a * 48));
          const int ridge = (phase + 32768) / 2048;
          h = floor + ridge + b / 48;
          m = phase > 23000 && c > 180 ? Crystal : (phase > -12000 ? Sand : Stone);
          break;
        }
      }
      // Only the low canyon/water/urban routes need a flattened safety lane.
      // The rolling hills and dunes already have bounded near-route relief.
      if (d <= 4 && preset_ != 5 && preset_ != 8) {
        h = floor + b / 128;
        m = (preset_ == 3 || preset_ == 6) ? River :
            (preset_ == 4 || preset_ == 7) ? Avenue : Sand;
      }
      height_[i] = uint8_t(clamp8(h));
      storeMaterial(i, unsigned(m));
    }
  }

  void updateRenaissance(float altitude, float travel) {
    const int speed = 9 + int(unit(travel) * 12.0f + 0.5f);
    const int next_x = (camera_x_ + speed) & 32767;
    const int next_y = riftCenterQ8(route_phase_, next_x);
    const int target_eye = expeditionEye(next_x, altitude);
    const int eye = std::max(camera_eye_ - 2, std::min(camera_eye_ + 2, target_eye));
    if (!blocksCamera(next_x, next_y, eye)) {
      camera_x_ = next_x; camera_y_ = next_y;
      camera_eye_ = eye;
      turnToward(riftTangent(route_phase_, camera_x_));
    }
  }

  CourseControl course_;
  void updateTravel() {
    course_.rotate(angle_);
    int dx=0,dy=0;
    course_.delta(sine(angle_+16384u),sine(angle_),preset_==4?5:24,dx,dy);
    const int nx=(camera_x_+dx)&32767,ny=(camera_y_+dy)&32767;
    const int eye=cameraEye(.5f);
    const int old_x=camera_x_;
    if(!blocksCamera(nx,ny,eye)){camera_x_=nx;camera_y_=ny;}
    else if(dx && !blocksCamera(nx,camera_y_,eye))camera_x_=nx;
    else if(dy && !blocksCamera(camera_x_,ny,eye))camera_y_=ny;
    if(preset_==3 && old_x<45*256 && camera_x_>=45*256 && !course_.reverse)travel_exit_=1;
    if(preset_==4 && ((old_x<50*256 && camera_x_>=50*256 && !course_.reverse) ||
         (old_x>13*256 && camera_x_<=13*256 && course_.reverse)))travel_exit_=0;
  }

  int cameraEye(float altitude) const {
    if (preset_ >= 3) return camera_eye_;
    if (preset_ == 2) {
      // The city roads top out around 61 world units. Keep the default view
      // about one-and-a-half building floors above them instead of several
      // floors up, while retaining a useful (but bounded) altitude control.
      return 66 + int(altitude * 18.0f + 0.5f);
    }
    if (preset_ == 0 && camera_eye_ > 0) return camera_eye_;
    if (preset_ == 1) {
      // Keep the eye above the River height range (46..58) at Y=0 while
      // retaining an overall low canyon camera. The old 56..112 range could
      // place the eye below the animated water surface and fill the view.
      return 64 + int(altitude * 48.0f + 0.5f);
    }
    return camera_datum_ + 10 + int(altitude * 56.0f + 0.5f);
  }

  template<int Focal, bool Enhanced>
  void projectColumns(float altitude, unsigned work_begin, unsigned work_end, bool interleave) {
    const int dir_x = sine(angle_ + 16384u), dir_y = sine(angle_);
    const int eye = cameraEye(altitude);
    const int horizon = horizon_override_ >= 0
      ? horizon_override_ : horizon_base_ + sine(angle_ * 2u) / 11000;
    const int fog_target = Enhanced ? (preset_ == 4 || preset_ == 7 ? 48 : 68)
                                    : preset_ == 0 ? 40 : preset_ == 1 ? 48 : 34;
    const int sun_dx = Enhanced ? sine(frame_ * 17u) / 8192 : 0;
    const int sun_dy = Enhanced ? sine(frame_ * 17u + 16384u) / 8192 : 0;
    const int height_budget = (int(max_height_) - eye) * Focal;
    for (unsigned work = work_begin; work < work_end; ++work) {
      const int x = int(voxelColumn(work, interleave,
#if !defined(ARDUINO)
                                    grouped_columns_
#else
                                    false
#endif
                                    ));
      const int ray_x = (dir_x - dir_y * (x - kWidth / 2) / 190) / 128;
      const int ray_y = (dir_y + dir_x * (x - kWidth / 2) / 190) / 128;
      int sample_x = camera_x_ + ray_x * 2;
      int sample_y = camera_y_ + ray_y * 2;
      int ceiling = kHeight;
      int last_depth = 168;
      for (int z = 2; z <= last_depth && ceiling > 0; ++z) {
        const int wx = (sample_x >> 8) & 127;
        const int wy = (sample_y >> 8) & 127;
        sample_x += ray_x;
        sample_y += ray_y;
        const int map_i = wy * 128 + wx;
        const int h = height_[map_i];
        const int numerator = (eye - h) * Focal;
        if (!voxelVisible(numerator, z, ceiling - horizon)) continue;
        const unsigned material = loadMaterial(unsigned(map_i));
        if (material == Air) continue;
        const int top = std::max(0, horizon + divideByDepth(numerator, unsigned(z)));
        if (top >= ceiling) continue;
        const int fog_mix = std::min(224, std::max(0, z - 52) * 3);
        int base = materialBase(material);
        if constexpr (Enhanced) {
          if (preset_ == 3 && material == River) base = 104;
          if (preset_ == 3 && material == Crystal) base = 218;
          if (preset_ == 5 && material == Crystal) base = 208 + sine(frame_ * 73u + unsigned(wx * 1300 + wy * 1900)) / 4096;
          if (preset_ == 8 && material == Sand) base = 111 + sine(frame_ * 41u + unsigned(wx * 512 + wy * 1024)) / 2048;
        }
        const int light_dx = h - height_[wy * 128 + ((wx + 1) & 127)];
        const int light_dy = h - height_[((wy + 1) & 127) * 128 + wx];
        const int light = std::max(0, std::min(38, 15 + light_dx * 2 - light_dy * 2 +
          (light_dx * sun_dx + light_dy * sun_dy) / 4));
        const int river_ripple = material == River
          ? sine(uint32_t(wx * 3100 + wy * 870) + (frame_ >> 2) * 29u) / 5000 : 0;
        const bool building = material == Building || material == BuildingLit;
        const int window_col = building ? (wx * 5 + wy * 11) & 7 : 0;
        const bool windows_lit = material == BuildingLit;
        const int main_avenue_offset = preset_ == 2 && material == Avenue
          ? wrappedDistance(wy, 64) : 99;
        const bool strata = (preset_ == 1 || (Enhanced && preset_ != 8)) &&
                            (material == Sand || material == Stone || material == WetBank);
        const bool needs_elevation = building || material == Spire || strata;
        if (!needs_elevation) {
          int body = base + light;
          if (material == River) body += river_ripple;
          int edge = body;
          if (material == Avenue && main_avenue_offset == 3) edge += 12;
          else if (material == Avenue && main_avenue_offset == 0 && (wx & 7) < 4) edge += 7;
          if (fog_mix) { body = voxelFog(body, fog_target, fog_mix); edge = voxelFog(edge, fog_target, fog_mix); }
          body = std::max(1, std::min(255, body));
          edge = std::max(1, std::min(255, edge + 14));
          for (int y = ceiling - 1; y > top; --y)
            image_[y * kWidth + x] = uint8_t(body);
          image_[top * kWidth + x] = uint8_t(edge);
          ceiling = top;
          last_depth = voxelLastDepth(last_depth, ceiling - horizon, height_budget);
          continue;
        }
        // Fog is a function of the small discrete material-shade set, not y.
        // Retain the original signed rounding, and add the silhouette edge
        // after fog, exactly as in the reference path.
        const int flat = base + light - (strata && material == WetBank ? 7 : 0);
        if (strata && ceiling - top <= 3) {
          // Most distant strata spans are only one or two pixels. Computing
          // four fogged shades up front is wasted work for those spans.
          for (int y = ceiling - 1; y >= top; --y) {
            const int elevation = eye - (y - horizon) * z / Focal;
            int color = flat;
            if (((elevation + wx * 3 + wy) & 15) < 2) color -= 20;
            if ((elevation & 31) < 2) color += 10;
            color = voxelFog(color, fog_target, fog_mix) + (y == top ? 14 : 0);
            image_[y * kWidth + x] = uint8_t(std::max(1, std::min(255, color)));
          }
          ceiling = top;
          last_depth = voxelLastDepth(last_depth, ceiling - horizon, height_budget);
          continue;
        }
        const int plain = voxelFog(flat, fog_target, fog_mix);
        if (strata) {
          const int dark = voxelFog(flat - 20, fog_target, fog_mix);
          const int bright = voxelFog(flat + 10, fog_target, fog_mix);
          const int both = voxelFog(flat - 10, fog_target, fog_mix);
          for (int y = ceiling - 1; y >= top; --y) {
            const int delta = (y - horizon) * z;
            const int elevation = eye - delta / Focal;
            const bool a = ((elevation + wx * 3 + wy) & 15) < 2;
            const bool b = (elevation & 31) < 2;
            const int color = a ? (b ? both : dark) : (b ? bright : plain);
            image_[y * kWidth + x] = uint8_t(std::max(1, std::min(255, color + (y == top ? 14 : 0))));
          }
        } else {
          const int accent = voxelFog(building ? 219 + int((wx + wy) & 7) : flat + 22,
                                      fog_target, fog_mix);
          const bool has_windows = building && window_col < 5 && windows_lit;
          for (int y = ceiling - 1; y >= top; --y) {
            const int delta = (y - horizon) * z;
            const int elevation = eye - delta / Focal;
            const bool mark = building
              ? has_windows && ((elevation + int((wx * 7 + wy * 3) & 3)) & 7) < 2 && elevation < h - 9
              : ((elevation + wx + wy) & 7) < 2;
            const int color = mark ? accent : plain;
            image_[y * kWidth + x] = uint8_t(std::max(1, std::min(255, color + (y == top ? 14 : 0))));
          }
        }
        ceiling = top;
        last_depth = voxelLastDepth(last_depth, ceiling - horizon, height_budget);
      }
    }
  }

  void projectRange(float altitude, unsigned begin, unsigned end, bool interleave) {
    if (preset_ < 3) projectColumns<40, false>(altitude, begin, end, interleave);
    else if (preset_ == 4 || preset_ == 6) projectColumns<100, true>(altitude, begin, end, interleave);
    else projectColumns<64, true>(altitude, begin, end, interleave);
  }

  void project(float altitude, ComputeExecutor* compute = nullptr) {
    std::fill(image_, image_ + kWidth * kHeight, uint8_t(0));
    if (!compute) {
      projectRange(altitude, 0, kWidth, false);
      return;
    }
    struct ProjectionJob { Worlds* world; float altitude; } job{this, altitude};
    // Each worker owns disjoint x columns and writes only those image pixels.
    // forRows is a synchronous barrier, so camera/maps remain immutable until
    // the complete projection is ready for display.
    compute->forRows(kWidth, [](void* context, unsigned begin, unsigned end) {
      auto& work = *static_cast<ProjectionJob*>(context);
      work.world->projectRange(work.altitude, begin, end, true);
    }, &job);
  }

  bool blocksCamera(int x, int y, int eye) const {
    const int wx = (x >> 8) & 127, wy = (y >> 8) & 127;
    const unsigned index = unsigned(wy * 128 + wx);
    const unsigned material = loadMaterial(index);
    const int height = height_[index];
    if (preset_ == 2) {
      const auto solid = [](unsigned value) {
        return value == Building || value == BuildingLit || value == Spire || value == Stone || value == Verdant;
      };
      if (solid(material) && height >= eye - 8) return true;
      if (material == Avenue || material == Sand) {
        // Keep two cells from high lot walls. One cell still rendered as a
        // giant near-field slab, while the avenues have enough width for a
        // protected center lane.
        for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) {
          if (!dx && !dy) continue;
          const int nx = (wx + dx) & 127, ny = (wy + dy) & 127;
          const unsigned ni = unsigned(ny * 128 + nx);
          if (solid(loadMaterial(ni)) && height_[ni] >= eye - 8) return true;
        }
      }
      return false;
    }
    if (material == Air || (preset_ == 1 && (material == River || material == WetBank))) return false;
    return height >= eye - 8;
  }

  void turnToward(uint32_t target_angle) {
    int delta = int((target_angle - angle_) & 65535u);
    if (delta > 32767) delta -= 65536;
    const int turn = std::max(-512, std::min(512, delta));
    angle_ += uint32_t(turn);
  }

  void updateRift(float altitude, float steering) {
    // X is forward speed here. The river center is interpolated in Q8, so the
    // camera follows bends and the map seam without stepping between lanes.
    const unsigned speed = 16u + unsigned(steering * 16.0f + 0.5f);
    const int next_x = (camera_x_ + int(speed)) & 32767;
    const int next_y = riftCenterQ8(route_phase_, next_x);
    const int eye = cameraEye(altitude);
    if (!blocksCamera(next_x, next_y, eye)) {
      camera_x_ = next_x;
      camera_y_ = next_y;
      turnToward(riftTangent(route_phase_, camera_x_));
    }
  }

  void updateCloudsea(float altitude, float steering) {
    const int requested_eye = camera_datum_ + 10 + int(altitude * 56.0f + 0.5f);
    if (camera_eye_ < requested_eye) {
      // Move altitude gradually. This avoids an abrupt viewpoint jump when an
      // external control changes Y while the camera is beside an island.
      camera_eye_ = std::min(requested_eye, camera_eye_ + 2);
    } else if (camera_eye_ > requested_eye) {
      const int lower_eye = std::max(requested_eye, camera_eye_ - 2);
      // Do not lower the eye into terrain. The camera keeps its current safe
      // height while it steers back into open air, then descends smoothly.
      if (!blocksCamera(camera_x_, camera_y_, lower_eye)) camera_eye_ = lower_eye;
    }

    angle_ += uint32_t(int((steering - 0.5f) * 420.0f) + 11);
    const int dx = sine(angle_ + 16384u) / 1000;
    const int dy = sine(angle_) / 1000;
    const int next_x = (camera_x_ + dx) & 32767;
    const int next_y = (camera_y_ + dy) & 32767;
    const int eye = cameraEye(altitude);
    if (!blocksCamera(next_x, next_y, eye)) {
      camera_x_ = next_x;
      camera_y_ = next_y;
      return;
    }

    // Preserve the original axis-slide preference when one axis is clear.
    const bool x_clear = !blocksCamera(next_x, camera_y_, eye);
    const bool y_clear = !blocksCamera(camera_x_, next_y, eye);
    if (x_clear && (!y_clear || std::abs(dx) >= std::abs(dy))) {
      camera_x_ = next_x;
      turnToward(dx >= 0 ? 0u : 32768u);
      return;
    }
    if (y_clear) {
      camera_y_ = next_y;
      turnToward(dy >= 0 ? 16384u : 49152u);
      return;
    }

    // Both component probes are blocked. Try one normal-sized step in the
    // eight compass directions, starting nearest the current heading. Every
    // recovery displacement is at most 32 Q8 units, so this cannot teleport.
    static constexpr int8_t dx8[8] = {32, 23, 0, -23, -32, -23, 0, 23};
    static constexpr int8_t dy8[8] = {0, 23, 32, 23, 0, -23, -32, -23};
    const unsigned first = ((angle_ + 4096u) >> 13) & 7u;
    for (unsigned n = 0; n < 8; ++n) {
      const unsigned direction = (first + n) & 7u;
      const int candidate_x = (camera_x_ + dx8[direction]) & 32767;
      const int candidate_y = (camera_y_ + dy8[direction]) & 32767;
      if (blocksCamera(candidate_x, candidate_y, eye)) continue;
      camera_x_ = candidate_x;
      camera_y_ = candidate_y;
      turnToward(direction * 8192u);
      return;
    }
    // A safe current point always has a same-cell escape direction. If a map
    // invariant is violated and all probes fail, stay in place and scan the
    // next heading sector on the following update.
    turnToward((first + 1u) * 8192u);
  }

 public:
  explicit Worlds(unsigned family = 0, bool grouped_columns = false) : family_(family)
#if !defined(ARDUINO)
      , grouped_columns_(grouped_columns)
#endif
  { (void)grouped_columns; }
#if !defined(ARDUINO)
  void routeAudit(VoxelRouteAudit& out) const {
    out = {camera_x_, camera_y_, camera_eye_, angle_, frame_};
  }
#endif
  bool beginTravel() override {
    if(preset_!=1 && preset_!=3 && preset_!=4)return false;
    course_=CourseControl{};course_.active=true;travel_=true;
    return true;
  }
  bool travelInput(int x,bool down) override {return course_.input(x,down);}
  bool deferredProjectionSupported() const override {return true;}
  void refreshProjection(const FrameContext& f) override {
    project(travel_?.5f:unit(f.params.y),f.compute);
  }
  bool coursePose(int& x,int& y,unsigned& heading,bool& reverse) const override {
    x=camera_x_;y=camera_y_;heading=angle_&65535u;reverse=course_.reverse;return travel_;
  }
  int takeTravelExit() override {
    const int pending=travel_exit_;travel_exit_=-1;return pending;
  }
  const SceneInfo& info() const override {
    return kInfo[family_ == 1 ? RenaissanceIndex : family_ == 2 ? ExpeditionIndex : WorldsIndex];
  }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(16384);
    material_ = arena.array<uint8_t>(8192);
    image_ = arena.array<uint8_t>(kWidth * kHeight);
    if (!height_ || !material_ || !image_) return false;
    preset_ = preset % 3 + family_ * 3; angle_ = 0; frame_ = 0; horizon_override_ = -1;
    if (preset_ >= 3) {
      route_phase_ = seed ? seed : info().default_seed;
      horizon_base_ = preset_ == 4 || preset_ == 6 ? 67 : preset_ == 7 ? 83 : 105;
      buildRenaissance(route_phase_);
      camera_x_ = 9 * 256;
      camera_y_ = riftCenterQ8(route_phase_, camera_x_);
      angle_ = riftTangent(route_phase_, camera_x_);
      camera_eye_ = expeditionEye(camera_x_, 0.5f);
    } else if (preset_ == 0) {
      camera_datum_ = 92; horizon_base_ = 52; angle_ = 3650;
      camera_eye_ = camera_datum_ + 10 + int(0.5f * 56.0f + 0.5f);
      buildCloudsea(seed); camera_x_ = 28 * 256; camera_y_ = 32 * 256;
      const unsigned start = unsigned(((camera_y_ >> 8) & 127) * 128 + ((camera_x_ >> 8) & 127));
      if (blocksCamera(camera_x_, camera_y_, camera_eye_))
        camera_eye_ = std::max(camera_eye_, int(height_[start]) + 9);
    } else if (preset_ == 1) {
      camera_datum_ = 46; horizon_base_ = 56;
      route_phase_ = seed;
      buildRift(seed); camera_x_ = 9 * 256; camera_y_ = riftCenterQ8(seed, camera_x_);
      angle_ = riftTangent(seed, camera_x_);
    } else {
      camera_datum_ = 58; horizon_base_ = 58;
      buildCity(seed);
      // Circle the civic core on the new inner boulevard, looking along the
      // tangent so that camera motion and perspective remain in agreement.
      route_phase_ = 0;
      angle_ = 16384u;
      camera_x_ = (64 + 29) * 256;
      camera_y_ = 64 * 256;
    }
    max_height_ = *std::max_element(height_, height_ + 16384);
    project(0.5f); return true;
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    project(unit(parameters.y));
  }

  void update(const FrameContext& f) override {
    horizon_override_ = f.horizon_row;
    const float altitude = travel_ ? 0.5f : unit(f.params.y);
    if (travel_) {
      updateTravel();
    } else if (preset_ >= 3) {
      updateRenaissance(altitude, unit(f.params.x));
    } else if (preset_ == 2) {
      // X controls orbit pace (16..32 phase units per frame, never zero).
      // Phase, camera position and tangent yaw advance together. The widened
      // ring and collision test keep the route away from tower lots and the
      // central spire without waypoint state or extra scene memory.
      const unsigned route_step = 16u + unsigned(unit(f.params.x) * 16.0f + 0.5f);
      const uint32_t next_phase = route_phase_ + route_step;
      constexpr int orbit_radius = 29 * 256;
      const int next_x = (64 * 256 + sine(next_phase + 16384u) * orbit_radius / 32768) & 32767;
      const int next_y = (64 * 256 + sine(next_phase) * orbit_radius / 32768) & 32767;
      if (!blocksCamera(next_x, next_y, cameraEye(altitude))) {
        route_phase_ = next_phase;
        camera_x_ = next_x;
        camera_y_ = next_y;
        angle_ = route_phase_ + 16384u;
      }
    } else if (preset_ == 1) {
      updateRift(altitude, unit(f.params.x));
    } else {
      updateCloudsea(altitude, unit(f.params.x));
    }
    ++frame_; if(!f.defer_projection)project(altitude, f.compute);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    const int sun_x = preset_ == 2 ? 73 + sine(angle_ / 3u) / 2200 : 225 + sine(angle_ / 2u) / 1650;
    const int sun_y = preset_ == 2 ? 25 + sine(angle_) / 5200 : 34 + sine(angle_) / 4200;
    for (int k = 0; k < count; ++k) {
      const int px = x + k;
      const unsigned ground = image_[y * kWidth + px];
      if (ground) { dst[k] = r.palette[ground]; continue; }
      unsigned sky_index = preset_ == 2 ? unsigned(5 + std::min(y, 100) / 4) : unsigned(9 + std::min(y, 120) / 3);
      if (preset_ >= 3) {
        // Cheap atmospheric gradients and two drifting horizontal haze bands.
        // Only unoccupied pixels evaluate this sky; geometry remains native.
        const int sky_horizon = horizon_base_ + 12;
        const int gradient = 20 + std::min(y, sky_horizon) * 52 / sky_horizon;
        const int shift = int(sine(uint32_t(px * 210) + frame_ * 23u) / 8192);
        const int haze = std::max(0, 14 - std::abs(y - sky_horizon + 18 + shift));
        const int cloud = std::max(0, 8 - std::abs(y - sky_horizon / 2 + shift));
        sky_index = unsigned(std::min(127, gradient + haze + cloud));
      }
      int cloud_amount = 0;
      if (preset_ == 0 && y > 45 && y < 154) {
        // An anisotropic, two-scale field reads as broad cloud strata rather
        // than isolated blobs. It is evaluated only where terrain left sky
        // visible, so island silhouettes remain a natural foreground mask.
        const int warp = sine(uint32_t(px * 12 - y * 520) + frame_ * 13u);
        const uint32_t carrier_phase = uint32_t(px * 36 + y * 300) + frame_ * 19u + uint32_t(warp / 4);
        cloud_amount = sine(carrier_phase) + warp / 2;
      }
      uint16_t color = r.palette[sky_index];
      if (preset_ == 0 && y > 45 && y < 154 && cloud_amount > -20000) {
        const int edge = std::min(y - 45, 154 - y);
        const unsigned fade = unsigned(std::min(256, edge * 8));
        const int density = std::max(0, std::min(38000, cloud_amount + 20000));
        const unsigned strength = unsigned(density * 140 / 38000) * fade / 256u;
        color = mix565(color, r.palette[96], strength);
      }
      if (preset_ == 2 && y < 58 && (mix(uint32_t(px * 271 + y * 353)) & 4095u) == 7u)
        color = mix565(color, r.palette[134], 96);
      const int dx = px - sun_x, dy = y - sun_y, d2 = dx * dx + dy * dy;
      const int radius = preset_ == 2 ? 19 : 31;
      if (d2 < radius * radius) color = mix565(color, r.palette[preset_ == 2 ? 207 : 202],
        unsigned(radius * radius - d2) * 156u / unsigned(radius * radius));
      if (d2 < 104) color = r.palette[preset_ == 2 ? 236 : 246];
      if (preset_ == 0) {
        const int mx = (px + 94) % 320 - 160, my = y - 24;
        if (mx * mx + my * my < 16) color = r.palette[188];
      }
      dst[k] = color;
    }
  }

  uint64_t stateHash() const override {
    uint64_t h = hashBytes(height_, 16384);
    h = hashBytes(material_, 8192, h);
    h = hashBytes(image_, kWidth * kHeight, h);
    h = hashWord(h, angle_); h = hashWord(h, uint32_t(camera_x_));
    h = hashWord(h, uint32_t(camera_y_));
    if (preset_ == 0 || preset_ >= 3) h = hashWord(h, uint32_t(camera_eye_));
    h = hashWord(h, uint32_t(horizon_override_));
    return hashWord(h, frame_);
  }
};
}

Scene* makeWorlds() { return new(std::nothrow) Worlds; }
Scene* makeRenaissance() { return new(std::nothrow) Worlds(1); }
Scene* makeExpedition() { return new(std::nothrow) Worlds(2); }
#if !defined(ARDUINO)
Scene* makeWorldsGrouped(unsigned family) {
  return family < 3 ? new(std::nothrow) Worlds(family, true) : nullptr;
}
bool inspectExpeditionRoute(const Scene& scene, VoxelRouteAudit& out) {
  if (&scene.info() != &kInfo[RenaissanceIndex] && &scene.info() != &kInfo[ExpeditionIndex]) return false;
  static_cast<const Worlds&>(scene).routeAudit(out);
  return true;
}
#endif
}} // namespace visions::population
