#pragma once
#include <cstddef>
#include <cstdlib>
#define MALLOC_CAP_8BIT 4
#define MALLOC_CAP_INTERNAL 8
#define MALLOC_CAP_SPIRAM 16
#define MALLOC_CAP_DEFAULT 32
inline size_t heap_caps_get_largest_free_block(unsigned) { return 100000; }
inline size_t heap_caps_get_free_size(unsigned) { return 200000; }
inline size_t heap_caps_get_minimum_free_size(unsigned) { return 150000; }
inline size_t heap_caps_get_total_size(unsigned) { return 320000; }
inline void* heap_caps_malloc(size_t n, unsigned) { return malloc(n); }
inline void* heap_caps_calloc(size_t a, size_t b, unsigned) { return calloc(a, b); }
inline void heap_caps_free(void* p) { free(p); }
inline bool heap_caps_check_integrity_all(bool) { return true; }
