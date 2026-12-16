#pragma once
// ESP-IDF multi_heap API (used by src/core/tls.cpp's mbedTLS arena). Host: no arena; the
// declarations are defined in net_env.cpp and register() fails, so tls.cpp falls back to calloc.
#include <cstddef>
typedef struct multi_heap_info* multi_heap_handle_t;
multi_heap_handle_t multi_heap_register(void* start, size_t size);
void* multi_heap_malloc(multi_heap_handle_t heap, size_t size);
void multi_heap_free(multi_heap_handle_t heap, void* p);
size_t multi_heap_free_size(multi_heap_handle_t heap);
