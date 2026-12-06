#pragma once
#include <cstdlib>
#include <cstdint>
constexpr unsigned MALLOC_CAP_INTERNAL=1,MALLOC_CAP_8BIT=2;
inline void* heap_caps_malloc(size_t bytes,unsigned){return std::malloc(bytes);}
inline void* heap_caps_aligned_alloc(size_t alignment,size_t bytes,unsigned){void* p=std::malloc(bytes);if(p&&reinterpret_cast<uintptr_t>(p)%alignment){std::free(p);return nullptr;}return p;}
inline void heap_caps_free(void* p){std::free(p);}
