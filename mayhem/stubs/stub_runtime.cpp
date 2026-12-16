// Host definitions for the Arduino/ESP-IDF globals declared in mayhem/stubs/*.h.
#include "Arduino.h"
#include "WiFi.h"
#include "SPI.h"
#include "FS.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "M5Cardputer.h"
#include <sys/stat.h>
#include <unistd.h>
#include <ftw.h>
#include <cerrno>

static uint32_t g_millis = 0;
uint32_t millis() { return g_millis; }
uint32_t micros() { return g_millis * 1000u; }
void stub_set_millis(uint32_t ms) { g_millis = ms; }

HardwareSerial Serial(0);
HardwareSerial Serial1(1);
HardwareSerial Serial2(2);
EspClass ESP;
WiFiClass WiFi;
SPIClass SPI;
wifi_promiscuous_cb_t stub_promiscuous_cb = nullptr;
esp_now_recv_cb_t stub_esp_now_recv_cb = nullptr;
esp_now_send_cb_t stub_esp_now_send_cb = nullptr;
M5CardputerClass M5Cardputer;

const char* stub_fs_root() {
  static std::string root;
  if (root.empty()) {
    const char* t = getenv("TMPDIR");
    root = std::string(t && *t ? t : "/tmp") + "/porkchop-fs-" + std::to_string((long)getpid());
    mkdir(root.c_str(), 0700);
  }
  return root.c_str();
}

static int rm_entry(const char* p, const struct stat*, int, struct FTW*) { return ::remove(p); }
void stub_fs_reset() {
  std::string root = stub_fs_root();
  nftw(root.c_str(), rm_entry, 16, FTW_DEPTH | FTW_PHYS);
  mkdir(root.c_str(), 0700);
}

namespace fs {
File FS::open(const char* p, const char* mode, bool) {
  std::string r = real(p);
  ::mkdir((std::string(stub_fs_root()) + prefix_).c_str(), 0700);  // the mounted volume's root
  struct stat st;
  if (stat(r.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) return File(nullptr, p ? p : "", true, r);
  const char* m = (mode && mode[0] == 'w') ? "w+b" : (mode && mode[0] == 'a') ? "a+b" : "rb";
  FILE* f = fopen(r.c_str(), m);
  return f ? File(f, p ? p : "") : File();
}
bool FS::exists(const char* p) { struct stat st; return stat(real(p).c_str(), &st) == 0; }
bool FS::remove(const char* p) { return ::unlink(real(p).c_str()) == 0; }
bool FS::rename(const char* a, const char* b) { return ::rename(real(a).c_str(), real(b).c_str()) == 0; }
bool FS::mkdir(const char* p) {
  std::string r = real(p);
  for (size_t i = 1; i < r.size(); i++)
    if (r[i] == '/') { r[i] = 0; ::mkdir(r.c_str(), 0700); r[i] = '/'; }
  return ::mkdir(r.c_str(), 0700) == 0 || errno == EEXIST;
}
bool FS::rmdir(const char* p) { return ::rmdir(real(p).c_str()) == 0; }
}  // namespace fs
