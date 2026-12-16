// Fuzz the WPA-SEC sync client's handling of server replies (src/web/wpasec.cpp).
// WPASec::syncCaptures() uploads every pending capture under the handshakes dir (one HTTPS POST
// each, the reply's status line decides success), then downloads the potfile (HTTPS GET: headers,
// then BSSID:CLIENT:SSID:password lines streamed to the SD cache) and reloads the cracked cache
// from it (WPASec::loadCache); the lookups the UI does then read that cache. The client calls
// setInsecure() (no certificate check), so anyone on the WiFi path writes these replies.
//
// Input: [files:1][reply]*   files%4 = how many captures are pending on the card (0..3), so the
//   replies go to 0..3 uploads and then the potfile download. reply = [len:2 LE][bytes:len], the
//   raw bytes the server sends on one connection (mayhem/stubs/WiFiClientSecure.h). A connection
//   with no reply left fails to connect.
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "Arduino.h"
#include "FS.h"
#include "SD.h"
#include "WiFi.h"
#include "WiFiClientSecure.h"
#include "core/config.h"
#include "core/sd_layout.h"
#include "web/wpasec.h"

static const char* const kCaps[] = {"AABBCCDDEEFF.22000", "pigpen_112233445566.pcap",
                                    "0A1B2C3D4E5F_hs.22000"};
static const char* const kLookups[] = {"AABBCCDDEEFF", "11:22:33:44:55:66", "0a1b2c3d4e5f",
                                       "DEADBEEF0001"};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return 0;
  stub_set_millis(1000);
  stub_fs_reset();
  stub_net_reset();
  SDLayout::setUseNewLayout(false);
  // Fresh-device settings, with a WPA-SEC key entered so the sync runs.
  Config::gps() = GPSConfig();
  Config::ml() = MLConfig();
  Config::wifi() = WiFiConfig();
  Config::ble() = BLEConfig();
  Config::personality() = PersonalityConfig();
  Config::c5() = C5Config();
  strcpy(Config::wifi().wpaSecKey, "0123456789abcdef0123456789abcdef");
  stub_wifi_status = WL_CONNECTED;
  WPASec::freeCacheMemory();  // drop the cracked/uploaded caches; reloaded from the card

  const char* dir = SDLayout::handshakesDir();
  SD.mkdir(dir);
  unsigned files = data[0] % 4;
  for (unsigned i = 0; i < files; i++) {
    char path[80];
    snprintf(path, sizeof(path), "%s/%s", dir, kCaps[i]);
    File f = SD.open(path, FILE_WRITE);
    if (f) {
      static const char kLine[] = "WPA*02*0123456789abcdef0123456789abcdef*aabbccddeeff*112233445566*706967*\n";
      f.write((const uint8_t*)kLine, sizeof(kLine) - 1);
      f.close();
    }
  }

  size_t off = 1;
  while (off + 2 <= size) {
    size_t len = (size_t)data[off] | ((size_t)data[off + 1] << 8);
    off += 2;
    if (len > size - off) len = size - off;
    stub_net_replies.push_back({data + off, len});
    off += len;
  }

  WPASecSyncResult r = WPASec::syncCaptures(nullptr);
  volatile size_t sink = r.uploaded + r.failed + r.cracked + r.newCracked + WPASec::getCrackedCount();
  for (const char* b : kLookups) {
    sink += WPASec::isCracked(b) + strlen(WPASec::getPassword(b)) + strlen(WPASec::getSSID(b)) +
            WPASec::isUploaded(b);
  }
  (void)sink;
  WPASec::freeCacheMemory();
  return 0;
}
