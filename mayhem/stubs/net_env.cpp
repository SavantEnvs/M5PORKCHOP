// Host stand-ins for the fuzz_wigle / fuzz_wpasec targets: the ESP-IDF heap/mbedTLS hooks that
// src/core/tls.cpp references (its arena is only used by UI menus, never by the sync code), and
// the WiFi heap conditioning the sync calls before TLS (a radio/heap bounce; nothing to parse).
#include <cstddef>
#include <cstdlib>
#include "multi_heap.h"
#include "mbedtls/platform.h"
#include "core/wifi_utils.h"

multi_heap_handle_t multi_heap_register(void*, size_t) { return nullptr; }  // no arena: calloc fallback
void* multi_heap_malloc(multi_heap_handle_t, size_t) { return nullptr; }
void multi_heap_free(multi_heap_handle_t, void*) {}
size_t multi_heap_free_size(multi_heap_handle_t) { return 0; }
int mbedtls_platform_set_calloc_free(void* (*)(size_t, size_t), void (*)(void*)) { return 0; }

namespace WiFiUtils {
size_t conditionHeapForTLS() { return 100000; }
}  // namespace WiFiUtils
