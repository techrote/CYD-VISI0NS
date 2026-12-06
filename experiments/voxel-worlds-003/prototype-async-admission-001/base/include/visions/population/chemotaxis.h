#pragma once
#include <cstdint>
namespace visions { namespace population {
// Periodic 3x3 mean with simultaneous fractional decay. Exact integer result:
// sum(nine input bytes) * retention / (9 * 256), rounded downward once.
// Positive dimensions; disjoint width*height-byte input and output surfaces.
void diffuseTrail8(const uint8_t* field,uint8_t* next,int width,int height,uint8_t retention);
// Same immutable-input operation restricted to [begin,end) output rows.
// Caller guarantees 0 <= begin <= end <= height; no pointers are retained.
void diffuseTrail8Rows(const uint8_t* field,uint8_t* next,int width,int height,
                      uint8_t retention,unsigned begin,unsigned end);
}} // namespace visions::population
