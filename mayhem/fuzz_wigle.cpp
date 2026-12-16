// Fuzz the WiGLE sync client's handling of server replies (src/web/wigle.cpp). WiGLE::syncFiles()
// uploads every pending *.wigle.csv under the wardriving dir (one HTTPS POST each), then fetches
// the user stats (HTTPS GET), parses each reply (status line, headers, JSON body via ArduinoJson)
// and caches the stats on SD, which WiGLE::getUserStats() parses back. The client calls
// setInsecure() (no certificate check), so anyone on the WiFi path writes these replies.
//
// Input: [files:1][reply]*   files%4 = how many CSV files are pending on the card (0..3), so the
//   replies go to 0..3 uploads and then the stats fetch. reply = [len:2 LE][bytes:len], the raw
//   bytes the server sends on one connection (mayhem/stubs/WiFiClientSecure.h). A connection with
//   no reply left fails to connect.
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
#include "web/wigle.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return 0;
  stub_set_millis(1000);
  stub_fs_reset();
  stub_net_reset();
  SDLayout::setUseNewLayout(false);
  // Fresh-device settings, with WiGLE credentials entered so the sync runs.
  Config::gps() = GPSConfig();
  Config::ml() = MLConfig();
  Config::wifi() = WiFiConfig();
  Config::ble() = BLEConfig();
  Config::personality() = PersonalityConfig();
  Config::c5() = C5Config();
  strcpy(Config::wifi().wigleApiName, "AIDporkchop");
  strcpy(Config::wifi().wigleApiToken, "0123456789abcdef");
  stub_wifi_status = WL_CONNECTED;
  WiGLE::freeUploadedListMemory();  // drop the uploaded-list cache; reloaded from the card

  const char* dir = SDLayout::wardrivingDir();
  SD.mkdir(dir);
  unsigned files = data[0] % 4;
  for (unsigned i = 0; i < files; i++) {
    char path[80];
    snprintf(path, sizeof(path), "%s/2026120%u_porkchop.wigle.csv", dir, i);
    File f = SD.open(path, FILE_WRITE);
    if (f) {
      static const char kCsv[] =
          "WigleWifi-1.4,appRelease=1.0,model=Cardputer,release=1,device=porkchop,display=,board=,brand=M5\n"
          "MAC,SSID,AuthMode,FirstSeen,Channel,RSSI,CurrentLatitude,CurrentLongitude,AltitudeMeters,AccuracyMeters,Type\n"
          "aa:bb:cc:dd:ee:ff,pig,[WPA2-PSK-CCMP][ESS],2026-12-16 04:00:00,6,-60,52.1,4.3,1,5,WIFI\n";
      f.write((const uint8_t*)kCsv, sizeof(kCsv) - 1);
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

  WigleSyncResult r = WiGLE::syncFiles(nullptr);
  WiGLE::WigleUserStats st = WiGLE::getUserStats();
  volatile uint64_t sink = r.uploaded + r.failed + r.skipped + st.valid + st.rank + st.wifi + st.cell + st.bt;
  (void)sink;
  WiGLE::freeUploadedListMemory();
  return 0;
}
