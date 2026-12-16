// Fuzz the GPS NMEA path (src/gps/gps.cpp + TinyGPSPlus): the fuzz input is the byte stream the
// GPS module sends on UART2. GPS::init() opens the port as on boot (and resets the sentence ring
// buffer); GPS::update() then runs processSerial() (sentence assembly + checksum validation +
// TinyGPSPlus::encode) and updateData() (fix/quality gating, time sync) as the main loop does.
#include <cstdint>
#include <cstddef>

#include "Arduino.h"
#include "gps/gps.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  uint32_t now = 1000;
  stub_set_millis(now);
  GPS::init(1, 2, 9600);
  Serial2.feed(data, size);
  for (int i = 0; i < 4096 && Serial2.available() > 0; i++) {
    now += 150;
    stub_set_millis(now);
    GPS::update();
  }
  char buf[64];
  GPS::getLocationString(buf, sizeof buf);
  GPS::getTimeString(buf, sizeof buf);
  (void)GPS::getStats();
  Serial2.feed(nullptr, 0);
  return 0;
}
