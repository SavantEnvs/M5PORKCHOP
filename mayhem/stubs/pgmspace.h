#pragma once
// ESP32 Arduino <pgmspace.h>: flash and RAM share one address space, so the _P helpers are the
// plain libc ones.
#include <cstring>
#define PROGMEM
#define PGM_P const char*
#ifndef strlen_P
#define strlen_P(s) strlen(s)
#define strcpy_P(d, s) strcpy(d, s)
#define strncpy_P(d, s, n) strncpy(d, s, n)
#define memcpy_P(d, s, n) memcpy(d, s, n)
#define strcmp_P(a, b) strcmp(a, b)
#define pgm_read_byte(p) (*(const unsigned char*)(p))
#endif
