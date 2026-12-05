#pragma once
#if !defined(ARDUINO)
#include "visions/scene.h"
namespace visions { namespace population {
struct VoxelRouteAudit {
  int x_q8, y_q8, eye;
  uint32_t yaw, frame;
};
// Read-only host diagnostic. The underlying scene remains the actual renderer.
bool inspectExpeditionRoute(const Scene& scene, VoxelRouteAudit& out);
}}
#endif
