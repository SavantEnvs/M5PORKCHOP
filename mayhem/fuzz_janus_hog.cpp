// Fuzz the JanusHog C5-coprocessor UART protocol (src/core/janus_hog.cpp): the fuzz input is the
// byte stream the C5 sends on UART1. JanusHog::init() opens the port as on boot, then update()
// drains it line by line exactly as the main loop does, running processLine() and everything it
// reaches (scan CSV and channel-view parsers, capability probe, base64 file transfer, forwarded
// NMEA, the command sequencer). Time advances between updates so timeouts and retries fire.
#include <cstdint>
#include <cstddef>

#include "Arduino.h"
#include "FS.h"
#include "core/config.h"
#include "core/janus_hog.h"
#include "core/network_recon.h"

// The C5 link is opt-in on the device (Settings > C5); turn it on, and run the recon service the
// C5 scan results are injected into, as when a scanning mode is active.
extern "C" int LLVMFuzzerInitialize(int*, char***) {
  Config::c5().enabled = true;
  stub_set_millis(1000);
  NetworkRecon::start();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  uint32_t now = 1000;
  stub_set_millis(now);
  stub_fs_reset();  // empty SD card per input: earlier inputs' captures must not leak in
  JanusHog::init();
  Serial1.feed(data, size);
  // update() reads a bounded number of bytes per call; keep calling until the stream is drained.
  for (int i = 0; i < 4096 && Serial1.available() > 0; i++) {
    JanusHog::update();
    now += 50;
    stub_set_millis(now);
  }
  JanusHog::update();
  char status[64];
  JanusHog::getStatusString(status, sizeof status);
  Serial1.feed(nullptr, 0);
  JanusHog::shutdown();
  NetworkRecon::freeNetworks();
  NetworkRecon::stop();
  NetworkRecon::start();
  return 0;
}
