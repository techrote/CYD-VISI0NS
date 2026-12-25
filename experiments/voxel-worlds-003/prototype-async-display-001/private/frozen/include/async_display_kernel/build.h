#pragma once
#if defined(VISIONS_CMAKE_BUILD)
#include "async_display_kernel_generated_build.h"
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
#ifndef VISIONS_SOURCE_TREE_SHA256
#define VISIONS_SOURCE_TREE_SHA256 "unfingerprinted"
#endif
namespace async_display_kernel {
// Referenced by each executable's identity receipt, so packaging can reject a
// stale binary even when its surrounding working tree has since been committed.
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT) || defined(VISIONS_BUILD_HAS_SOURCE_TREE)
constexpr const char* kBuildIdentity="VISIONS_BUILD:" VISIONS_SOURCE_SHA ":" VISIONS_SOURCE_STATE ":" VISIONS_SOURCE_TREE_SHA256;
#else
constexpr const char* kBuildIdentity="VISIONS_BUILD:" VISIONS_SOURCE_SHA ":" VISIONS_SOURCE_STATE;
#endif
}
