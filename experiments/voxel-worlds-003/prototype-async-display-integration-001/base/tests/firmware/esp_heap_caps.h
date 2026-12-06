#pragma once
#include <cstddef>
#include <cstdint>
constexpr unsigned MALLOC_CAP_INTERNAL=1,MALLOC_CAP_8BIT=2,MALLOC_CAP_DMA=4;
void* heap_caps_malloc(size_t bytes,unsigned flags);
uint32_t heap_caps_get_free_size(unsigned flags);
uint32_t heap_caps_get_largest_free_block(unsigned flags);
uint32_t heap_caps_get_minimum_free_size(unsigned flags);
size_t heap_caps_get_allocated_size(const void* pointer);
