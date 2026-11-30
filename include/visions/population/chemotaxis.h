#pragma once
#include <cstdint>
namespace visions { namespace population {
// Periodic 3x3 mean with simultaneous fractional decay. Exact integer result:
// sum(nine input bytes) * retention / (9 * 256), rounded downward once.
// Positive dimensions; disjoint width*height-byte input and output surfaces.
void diffuseTrail8(const uint8_t* field,uint8_t* next,int width,int height,uint8_t retention);
}} // namespace visions::population
