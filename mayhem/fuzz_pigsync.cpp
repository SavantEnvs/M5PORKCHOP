// Fuzz the PIGSYNC ESP-NOW client (src/modes/pigsync_mode.cpp + pigsync_protocol.h): the fuzz input
// is the sequence of ESP-NOW frames a nearby "Sirloin" peer sends. PigSyncMode::start() registers
// the receive callback with esp_now as on the device; each frame is delivered to that callback
// (header/opcode dispatch, BEACON_GRUNT discovery, HELLO/RING/CHUNK/COMPLETE handling, chunk
// reassembly) and update() runs the deferred processing. The harness plays the user: once a peer
// is discovered it connects to it, and once connected it starts a sync, so the transfer states run.
//
// Input: a sequence of records [len:1][frame:len], each from the same peer MAC.
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "Arduino.h"
#include "FS.h"
#include "esp_now.h"
#include "core/network_recon.h"
#include "modes/pigsync_mode.h"

static const uint8_t kPeer[6] = {0x24, 0x6f, 0x28, 0xaa, 0xbb, 0xcc};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  uint32_t now = 1000;
  stub_set_millis(now);
  stub_fs_reset();  // empty SD card per input: earlier inputs' captures must not leak in
  NetworkRecon::start();
  PigSyncMode::start();
  size_t off = 0;
  int frames = 0;
  while (off < size && frames < 256 && stub_esp_now_recv_cb) {
    size_t len = data[off++];
    if (len > size - off) len = size - off;
    // Each frame in its own exact-size heap buffer so ASan sees overreads past the received length.
    uint8_t* buf = (uint8_t*)malloc(len ? len : 1);
    memcpy(buf, data + off, len);
    off += len;
    stub_esp_now_recv_cb(kPeer, buf, (int)len);
    free(buf);

    now += 120;
    stub_set_millis(now);
    PigSyncMode::update();
    if (PigSyncMode::getDeviceCount() > 0 && !PigSyncMode::isConnected() && !PigSyncMode::isConnecting()) {
      PigSyncMode::connectTo(0);
    } else if (PigSyncMode::isConnected() && !PigSyncMode::isSyncing() && !PigSyncMode::isSyncComplete()) {
      PigSyncMode::startSync();
    }
    frames++;
  }
  char msg[96];
  PigSyncMode::getStatusMessage(msg, sizeof msg);
  PigSyncMode::stop();
  NetworkRecon::stop();
  NetworkRecon::freeNetworks();
  return 0;
}
