#pragma once
#include <cstdint>
namespace visions::board {
struct CpuTicks {uint32_t total[2];uint32_t busy[2];};
bool startCpuSampler();
CpuTicks cpuTicks();
}
