// Fuzz OINK mode's capture path (src/modes/oink.cpp): OinkMode::start() starts NetworkRecon (which
// registers the promiscuous RX callback with esp_wifi) and hooks OINK's packet callback into it.
// Frames are delivered to the registered callback exactly as the WiFi driver does: beacons/probe
// responses (SSID, RSN/WPA + PMF parsing), data frames carrying EAPOL (handshake M1-M4, PMKID KDE
// walk, deferred handshake queue). update() runs the deferred processing as the main loop does;
// at the end the captures are exported (hashcat 22000 + PCAP writers) to the scratch SD root.
//
// Input: a sequence of records  [kind:1][rssi:1][len:2 LE][frame:len]. kind&1 picks MGMT vs DATA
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
#include "modes/oink.h"
#include "core/config.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  uint32_t now = 1000;
  stub_set_millis(now);
  stub_fs_reset();  // empty SD card per input: earlier inputs' captures must not leak in
  OinkMode::init();
  OinkMode::start();
  if (!stub_promiscuous_cb) return 0;

  size_t off = 0;
  int frames = 0;
  while (off + 4 <= size && frames < 512) {
    uint8_t kind = data[off];
    int8_t rssi = (int8_t)data[off + 1];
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
    OinkMode::update();
    frames++;
  }

  // Export what was captured, as the auto-save / menu does.
  OinkMode::saveAllHandshakes();
  OinkMode::saveAllPMKIDs();

  // Read the table back the way the modes do.
  std::vector<DetectedNetwork>& nets = NetworkRecon::getNetworks();
  volatile unsigned sink = 0;
  for (const DetectedNetwork& n : nets) {
    sink += NetworkRecon::getQualityScore(n) + NetworkRecon::estimateClientCount(n) + strlen(n.ssid);
  }
  (void)sink;

  // Reset all state so the next input starts from scratch.
  OinkMode::stop();
  NetworkRecon::stop();
  NetworkRecon::freeNetworks();
  return 0;
}
