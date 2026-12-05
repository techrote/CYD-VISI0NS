// Compile-only classic ESP32 probe. This is not an application image and is
// never uploaded to hardware.
#include "stormglass_v2l.h"

void setup() {
  delete visions::population::makeStormglassV2l(false, false, nullptr);
  delete visions::population::makeStormglassV2l(true, true, nullptr);
}

void loop() {}

#include "../src/stormglass_v2l.cpp"
#include "../../../../../src/population/sine.cpp"
