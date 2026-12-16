// Fuzz HOG ON SPECTRUM mode's packet path (src/modes/spectrum.cpp): SpectrumMode::start() starts
// NetworkRecon (which registers the promiscuous RX callback with esp_wifi) and hooks the spectrum
// callback into it. Spectrum has its own 802.11 parser, separate from OINK's and NetworkRecon's:
// beacon/probe-response SSID + RSN walk (detectPMF/detectPMFBits), data-frame client tracking.
// update() merges the pending networks, prunes and builds the render snapshot as the main loop
// does; at the end the screen is drawn once (getSelectedInfo / draw format the parsed SSIDs).
//
// Input: a sequence of records  [kind:1][rssi:1 -> -(b&0x7f) dBm][len:2 LE][frame:len]. kind&1 picks MGMT vs DATA
// (the driver's packet type). Each record's frame is copied into its own heap buffer of exactly
// sig_len+4 bytes (the driver appends 4 FCS bytes the parser strips), so ASan sees every overread.
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "Arduino.h"
#include "FS.h"
#include "esp_wifi.h"
#include "core/network_recon.h"
#include "modes/oink.h"  // struct DetectedNetwork
#include "modes/spectrum.h"
#include "M5Unified.h"
#include "core/config.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  uint32_t now = 1000;
  stub_set_millis(now);
  stub_fs_reset();  // empty SD card per input: earlier inputs' captures must not leak in
  SpectrumMode::start();  // calls init(): every spectrum static is reset here
  if (!stub_promiscuous_cb) return 0;

  size_t off = 0;
  int frames = 0;
  while (off + 4 <= size && frames < 512) {
    uint8_t kind = data[off];
    // rx_ctrl.rssi is the radio's received power in dBm, never above 0 (ESP-IDF wifi_pkt_rx_ctrl_t).
    int8_t rssi = (int8_t)-(int)(data[off + 1] & 0x7f);
    size_t len = (size_t)data[off + 2] | ((size_t)data[off + 3] << 8);
    off += 4;
    if (len > size - off) len = size - off;
    if (len > 4000) len = 4000;  // sig_len is a 12-bit field on the radio

    size_t total = sizeof(wifi_promiscuous_pkt_t) + len + 4;
    uint8_t* raw = (uint8_t*)malloc(total);
    wifi_promiscuous_pkt_t* pkt = (wifi_promiscuous_pkt_t*)raw;
    memset(&pkt->rx_ctrl, 0, sizeof(pkt->rx_ctrl));
    pkt->rx_ctrl.rssi = rssi;
    pkt->rx_ctrl.sig_len = (unsigned)(len + 4);
    pkt->rx_ctrl.channel = 1;
    memcpy(pkt->payload, data + off, len);
    memset(pkt->payload + len, 0, 4);
    off += len;

    stub_promiscuous_cb(pkt, (kind & 1) ? WIFI_PKT_DATA : WIFI_PKT_MGMT);
    free(raw);

    // Time moves forward between frames: exercises beacon-interval EMA, hopping and stale cleanup.
    now += 37u + (kind >> 1) * 251u;
    stub_set_millis(now);
    NetworkRecon::update();
    SpectrumMode::update();
    frames++;
  }


  // Read the table back the way the modes do.
  std::vector<DetectedNetwork>& nets = NetworkRecon::getNetworks();
  volatile unsigned sink = 0;
  for (const DetectedNetwork& n : nets) {
    sink += NetworkRecon::getQualityScore(n) + NetworkRecon::estimateClientCount(n) + strlen(n.ssid);
  }
  (void)sink;

  // Reset all state so the next input starts from scratch.
  char info[96];
  SpectrumMode::getSelectedInfo(info, sizeof(info));
  M5Canvas canvas;
  SpectrumMode::draw(canvas);
  SpectrumMode::stop();
  NetworkRecon::stop();
  NetworkRecon::freeNetworks();
  return 0;
}
