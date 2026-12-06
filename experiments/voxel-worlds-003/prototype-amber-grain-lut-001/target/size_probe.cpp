// Compile-time ABI extents only; this object is never linked or installed.
#include "../candidate/grain.cpp"
namespace visions::population {
extern "C" {
unsigned char GrainObjectBytes[sizeof(AmberShear003)];
unsigned char GrainProjectionJobBytes[AmberShear003::projectionJobBytes()];
unsigned char GrainArenaBytes[kArenaBytes];
unsigned char GrainColorLutBytes[32];
unsigned char GrainMasksBytes[sizeof(grain::Masks)];
}
}
