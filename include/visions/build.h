#pragma once
#if defined(VISIONS_CMAKE_BUILD)
#include "visions_generated_build.h"
#endif
#ifndef VISIONS_SOURCE_SHA
#define VISIONS_SOURCE_SHA "unversioned"
#endif
#ifndef VISIONS_SOURCE_DIRTY
#define VISIONS_SOURCE_DIRTY 1
#endif
#ifndef VISIONS_SOURCE_STATE
#define VISIONS_SOURCE_STATE "dirty"
#endif
namespace visions {
// Referenced by each executable's identity receipt, so packaging can reject a
// stale binary even when its surrounding working tree has since been committed.
constexpr const char* kBuildIdentity="VISIONS_BUILD:" VISIONS_SOURCE_SHA ":" VISIONS_SOURCE_STATE;
}
