#pragma once
#include "FS.h"
class SPIFFSFS : public fs::FS {
 public:
  SPIFFSFS() : fs::FS("/spiffs") {}
  bool begin(bool = false, const char* = "/spiffs", uint8_t = 10, const char* = nullptr) { return true; }
  void end() {}
  bool format() { return true; }
  size_t totalBytes() { return 1u << 20; }
  size_t usedBytes() { return 0; }
};
extern SPIFFSFS SPIFFS;
