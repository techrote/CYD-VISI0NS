// Direct LX6 syntax/compile check for all public kernels. No board access or
// display calls are made; build with the installed Xtensa ESP32 C++ compiler.
#include "illusion_geometry.h"

using illusion_geometry::Effect;
using illusion_geometry::Motion;
using illusion_geometry::Params;

extern "C" __attribute__((noinline)) int illusion_geometry_compile_check(
    uint16_t *strip, uint8_t framePhase, int firstRow) {
  Params p;
  p.strength = 200;
  p.phase = framePhase;
  p.motion = Motion::Augment;
  int rows = 0;
  rows += illusion_geometry::renderRows(Effect::CafeWall, strip, firstRow, 8, p);
  p.motion = Motion::Cancel;
  rows += illusion_geometry::renderRows(Effect::Zollner, strip, firstRow, 8, p);
  rows += illusion_geometry::renderRows(Effect::Poggendorff, strip, firstRow, 8, p);
  rows += illusion_geometry::renderRows(Effect::MoireBitplanes, strip, firstRow, 8, p);
  return rows;
}
