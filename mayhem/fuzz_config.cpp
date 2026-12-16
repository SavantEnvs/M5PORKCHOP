// Fuzz PORKCHOP's boot-time configuration loading (src/core/config.cpp, Config::init): the fuzz
// input is a file the user (or anyone with the SD card) controls. The first byte picks which file,
// the rest is its content; the card starts empty every input, then Config::init() runs as on boot:
// SD mount, layout migration, personality JSON, binary config blob or JSON-config migration (via
// ArduinoJson), range sanitising, and the WPA-SEC / WiGLE key files.
#include <cstdint>
#include <cstddef>

#include "Arduino.h"
#include "SD.h"
#include "SPIFFS.h"
#include "core/config.h"
#include "core/sd_layout.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return 0;
  stub_fs_reset();
  // Fresh-device defaults every input: applyJson() and the key-file / personality loaders only
  // assign the fields an input carries, so values from an earlier input would otherwise survive.
  // (Config::init() never reads `initialized`, so the six structs are all the state it keeps.)
  Config::gps() = GPSConfig();
  Config::ml() = MLConfig();
  Config::wifi() = WiFiConfig();
  Config::ble() = BLEConfig();
  Config::personality() = PersonalityConfig();
  Config::c5() = C5Config();
  SDLayout::setUseNewLayout(false);  // a card without the /m5porkchop marker: legacy paths
  fs::FS* vol = &SD;
  const char* path;
  switch (data[0] % 5) {
    case 0: path = "/porkchop.dat"; break;                 // binary config blob (legacy SD path)
    case 1: path = SDLayout::configPathSD(); break;        // JSON config (migration path)
    case 2: path = "/personality.json"; vol = &SPIFFS; break;  // PERSONALITY_FILE on SPIFFS
    case 3: path = SDLayout::wpasecKeyPath(); break;
    default: path = SDLayout::wigleKeyPath(); break;
  }
  File f = vol->open(path, FILE_WRITE);
  if (!f) return 0;
  f.write(data + 1, size - 1);
  f.close();
  Config::init();
  return 0;
}
