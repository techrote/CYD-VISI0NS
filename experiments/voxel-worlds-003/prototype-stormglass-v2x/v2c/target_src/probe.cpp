// Build-only stub: forcing the factory reference keeps the entire v2c
// translation unit in the link without changing firmware sources or flashing.
#include "visions/scene.h"

namespace visions { namespace population {
Scene* makeStormglassV2c();
}}

void setup() {
  delete visions::population::makeStormglassV2c();
}

void loop() {}

#include "../../src/stormglass_v2c.cpp"
#include "../../../../../src/population/sine.cpp"
