// Fuzz DO NO HAM passive mode's capture path (src/modes/do_no_ham.cpp): DoNoHamMode::start() starts
// NetworkRecon (which registers the promiscuous RX callback with esp_wifi) and hooks DNH's own packet
// callback into it. DNH has its own beacon/probe-response IE parser, EAPOL M1-M4 tracker, PMKID KDE
// walk and incomplete-handshake tracker, separate from OINK's (upstream fix 0eb403b landed here).
// update() runs the deferred processing and adaptive hopping as the main loop does; stop() flushes
// the captures through DNH's own hashcat 22000 / PCAP exporters to the scratch SD root.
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
#include "modes/do_no_ham.h"
#include "core/config.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  uint32_t now = 1000;
  stub_set_millis(now);
  stub_fs_reset();  // empty SD card per input: earlier inputs' captures must not leak in
  DoNoHamMode::init();
  DoNoHamMode::start();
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
    DoNoHamMode::update();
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
  DoNoHamMode::stop();  // also saves PMKIDs + handshakes (saveAllPMKIDs / saveAllHandshakes)
  NetworkRecon::stop();
  NetworkRecon::freeNetworks();
  return 0;
}
