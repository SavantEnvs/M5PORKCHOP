#pragma once
// mbedTLS platform allocator hook (defined in net_env.cpp; the host has no mbedTLS).
#include <cstddef>
int mbedtls_platform_set_calloc_free(void* (*calloc_func)(size_t, size_t), void (*free_func)(void*));
