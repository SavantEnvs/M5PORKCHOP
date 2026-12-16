#pragma once
#include "FS.h"
#include "SPI.h"
class SDFS : public fs::FS {
 public:
  SDFS() : fs::FS("/sd") {}
  bool begin(int = 0, SPIClass& = SPI, uint32_t = 0, const char* = "/sd", uint8_t = 5, bool = false) { return true; }
  void end() {}
  uint64_t cardSize() { return 1ull << 32; }
  uint64_t totalBytes() { return 1ull << 32; }
  uint64_t usedBytes() { return 0; }
  int cardType() { return 2; }
};
extern SDFS SD;
#define CARD_NONE 0
#define CARD_SD 2
