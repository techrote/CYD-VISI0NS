#pragma once
#include "visions/scene.h"
#include "visions/kernels/math.h"
#include <algorithm>
#include <cmath>
namespace visions::kernel_scenes {
extern const SceneInfo infos[5];
Scene* makePlasma();
Scene* makeInterference();
Scene* makeWarp();
Scene* makeSpectral();
Scene* makeFractal();
inline float control(float x) { return std::isfinite(x) ? std::max(0.0f, std::min(1.0f, x)) : 0.5f; }
inline uint32_t advance(float dt, double turns_per_second) {
  const double seconds = std::isfinite(dt) ? std::max(0.0, std::min(0.1, double(dt))) : 0.0;
  return kernels::phaseFromTurns(seconds * turns_per_second);
}
inline uint64_t stateWords(uint32_t phase, uint32_t seed, unsigned preset) {
  const uint32_t words[] = {phase, seed, static_cast<uint32_t>(preset)};
  return hashBytes(words, sizeof(words));
}
}
