#pragma once
#include "visions/scene.h"
#include <cstdint>
namespace visions { namespace population {
struct LumenWork {
  uint64_t samples=0,visibility_rejects=0,material_reads=0,quotients=0,depth_bounds=0,pixels=0,projections=0;
};
struct LumenView {
  unsigned frame=0,preset=0;int camera_x_q8=0,camera_y_q8=0,eye=0,horizon=0,route_height=0;
  size_t arena_bytes=0,object_bytes=0;bool oracle=false,parallel=false;
};
// An observational counter instance is deliberately serial; normal instances
// use joined, disjoint columns through the supplied ComputeExecutor.
Scene* makeLumenMarsh(bool direct_oracle=false,LumenWork* work=nullptr);
Palette lumenMarshPalette(unsigned preset);
bool lumenMarshView(const Scene*,LumenView&);
}}
