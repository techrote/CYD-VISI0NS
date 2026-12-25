#pragma once
#include <cstdint>
namespace visions { namespace population {
// Native two-bit storage, four cells per byte, low cell in the low two bits.
// Input/output must be disjoint and hold ceil(width*height/4) bytes. Dimensions
// are positive; threshold is 1..8. Boundaries wrap. neural=true selects the
// three-state exactly-N birth rule; false selects four-state >=N wave birth.
void excitablePackedStep(const uint8_t* cells, uint8_t* next, int width, int height,
                         unsigned threshold, bool neural);
}} // namespace visions::population
