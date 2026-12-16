// Fuzz OINK's "boar bros" exclusion-list loader (OinkMode::loadBoarBros, src/modes/oink.cpp): the
// fuzz input is the list file as found on the SD card (lines "AABBCCDDEEFF  optional SSID",
// '#' comments). The input is written to the path the firmware reads (SDLayout::boarBrosPath(),
// under the scratch SD root), loaded, then queried and re-saved as the BOAR BROS menu does.
#include <cstdint>
#include <cstdio>
#include <string>

#include "Arduino.h"
#include "SD.h"
#include "core/sd_layout.h"
#include "modes/oink.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  stub_fs_reset();  // empty SD card per input
  const char* path = SDLayout::boarBrosPath();
  std::string p(path);
  size_t slash = p.rfind('/');
  if (slash != std::string::npos && slash > 0) SD.mkdir(p.substr(0, slash).c_str());
  File f = SD.open(path, FILE_WRITE);
  if (!f) return 0;
  f.write(data, size);
  f.close();

  OinkMode::loadBoarBros();
  uint16_t n = OinkMode::getExcludedCount();
  const OinkMode::BoarBro* list = OinkMode::getExcludedList();
  volatile unsigned sink = 0;
  for (uint16_t i = 0; i < n; i++) {
    uint8_t mac[6];
    for (int b = 0; b < 6; b++) mac[b] = (uint8_t)(list[i].bssid >> (8 * (5 - b)));
    sink += OinkMode::isExcluded(mac);
  }
  (void)sink;
  OinkMode::saveBoarBros();
  SD.remove(path);
  return 0;
}
