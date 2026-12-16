#pragma once
#include "Arduino.h"
#include "esp_wifi.h"
#define WIFI_OFF WIFI_MODE_NULL
#define WIFI_STA WIFI_MODE_STA
#define WIFI_AP WIFI_MODE_AP
#define WIFI_AP_STA WIFI_MODE_APSTA
typedef enum {
  WL_IDLE_STATUS = 0, WL_NO_SSID_AVAIL, WL_SCAN_COMPLETED, WL_CONNECTED, WL_CONNECT_FAILED,
  WL_CONNECTION_LOST, WL_DISCONNECTED
} wl_status_t;
// Link state a harness may set (default: not connected, as before).
inline wl_status_t stub_wifi_status = WL_DISCONNECTED;
class IPAddress {
 public:
  IPAddress(uint8_t a = 0, uint8_t b = 0, uint8_t c = 0, uint8_t d = 0) : a_(a), b_(b), c_(c), d_(d) {}
  String toString() const { char s[16]; snprintf(s, sizeof s, "%u.%u.%u.%u", a_, b_, c_, d_); return String(s); }
 private:
  uint8_t a_, b_, c_, d_;
};
// TCP client of an accepted HTTP connection: always connected, everything written is discarded.
class WiFiClient : public Print {
 public:
  size_t write(uint8_t) override { return 1; }
  size_t write(const uint8_t*, size_t n) override { return n; }
  size_t write_P(const char*, size_t n) { return n; }
  using Print::write;
  int availableForWrite() { return 1436; }
  bool connected() { return true; }
  void setNoDelay(bool) {}
  void stop() {}
  void flush() {}
  operator bool() { return true; }
};
class WiFiClass {
 public:
  void persistent(bool) {}
  bool setSleep(bool) { return true; }
  bool mode(wifi_mode_t) { return true; }
  wifi_mode_t getMode() { return WIFI_MODE_STA; }
  bool disconnect(bool = false, bool = false) { return true; }
  wl_status_t status() { return stub_wifi_status; }
  wl_status_t begin(const char*, const char* = nullptr) { return stub_wifi_status; }
  IPAddress localIP() { return IPAddress(192, 168, 4, 2); }
  bool isConnected() { return false; }
  String macAddress() { return String("10:11:12:13:14:15"); }
  void macAddress(uint8_t* m) { for (int i = 0; i < 6; i++) m[i] = (uint8_t)(0x10 + i); }
  int8_t RSSI() { return -60; }
  String SSID() { return String(); }
};
extern WiFiClass WiFi;
