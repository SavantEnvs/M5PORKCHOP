// Host stand-ins for the PORKCHOP collaborators the fuzzed TUs call but that are not part of the
// parsing under test (persistent settings storage, MAC randomisation, the radio power path).
// Config storage lives in config_env.cpp (or the real src/core/config.cpp for fuzz_config).
#include "core/config.h"
#include "core/wsl_bypasser.h"
#include "core/wifi_utils.h"
#include "core/xp.h"
#include "core/sdlog.h"
#include "piglet/mood.h"
#include "piglet/avatar.h"
#include "ui/display.h"
#include "ui/flexes_screen.h"
#include "core/heap_health.h"
#include "modes/warhog.h"
#include "web/wpasec.h"
#include "web/wigle.h"
#include "core/stress_test.h"
#include "audio/sfx.h"
#include <esp_wifi.h>
#include <M5Unified.h>
#include <SD.h>
#include <SPIFFS.h>
#include <mbedtls/base64.h>


namespace WSLBypasser {
void randomizeMAC() {}
// Transmit path: the host has no radio; a deauth is only sent on a user's key press anyway.
bool sendDeauthFrame(const uint8_t*, uint8_t, const uint8_t*, uint8_t) { return true; }
}  // namespace WSLBypasser

namespace WiFiUtils {
// Same as upstream src/core/wifi_utils.cpp: unregister the promiscuous callback.
void stopPromiscuous() {
  esp_wifi_set_promiscuous(false);
  esp_wifi_set_promiscuous_rx_cb(nullptr);
}
}  // namespace WiFiUtils

// SD card: always "present"; files live under the per-process scratch root (stub_fs_root()).
SDFS SD;
SPIFFSFS SPIFFS;
M5UnifiedStub M5;

// UI / game-state sinks: the device draws or scores these; nothing to parse.
void Display::notify(NoticeKind, const char*, uint32_t, NoticeChannel) {}
void Display::notify(NoticeKind, const String&, uint32_t, NoticeChannel) {}
void Display::setGPSStatus(bool) {}
void Mood::onGPSFix() {}
void Mood::onGPSLost() {}
void Mood::setStatusMessage(const char*) {}
void Avatar::cuteJump() {}
void XP::addXP(XPEvent) {}
void XP::addXP(uint16_t) {}
void SDLog::log(const char*, const char*, ...) {}
void Display::setWiFiStatus(bool) {}
void Display::showLoot(const char*) {}
void Avatar::dropFruit() {}
void Avatar::hideTree() {}
void Avatar::setGrassMoving(bool, bool) {}
void Avatar::setGrassSpeed(uint16_t) {}
void Avatar::showTree(uint8_t) {}
void Avatar::sniff() {}
void Avatar::waveRipple(WaveMode, uint8_t) {}
void Mood::onBored(uint16_t) {}
void Mood::onDeauthSuccess(const uint8_t*) {}
void Mood::onDeauthing(const char*, uint32_t) {}
void Mood::onHandshakeCaptured(const char*) {}
void Mood::onNewNetwork(const char*, int8_t, uint8_t) {}
void Mood::onPMKIDCaptured(const char*) {}
void Mood::onSniffing(uint16_t, uint8_t) {}
void Mood::setDialogueLock(bool) {}
void Mood::onPassiveRecon(uint16_t, uint8_t) {}
void Avatar::setState(AvatarState) {}
void Display::showToast(const char*, uint32_t) {}
uint16_t getColorFG() { return 0xFFFF; }
uint16_t getColorBG() { return 0x0000; }
void SFX::play(SFX::Event) {}
void XP::unlockAchievement(PorkAchievement) {}
bool XP::hasAchievement(PorkAchievement) { return false; }
// Stress test (synthetic packet injector) is a debug menu feature: never active.
bool StressTest::active = false;
uint32_t StressTest::injectRate = 0;
void WarhogMode::markCaptured(const uint8_t*) {}
void WarhogMode::buildBountyList(uint8_t*, uint8_t* count) { if (count) *count = 0; }  // no bounties
// Weak: fuzz_wigle / fuzz_wpasec link the real src/web/wigle.cpp / wpasec.cpp, whose definitions win.
__attribute__((weak)) void WPASec::freeCacheMemory() {}
__attribute__((weak)) void WiGLE::freeUploadedListMemory() {}
const SessionStats& XP::getSession() { static SessionStats s{}; return s; }
void XP::processPendingSave() {}
namespace WSLBypasser { void init() {} }
// Game buffs/debuffs neutral: the configured base values (src/ui/flexes_screen.cpp with no buffs).
uint8_t FlexesScreen::getDeauthJitterMax() { return 5; }
uint16_t FlexesScreen::getChannelHopInterval() { return Config::wifi().channelHopInterval; }
uint32_t FlexesScreen::getLockTime() { return Config::wifi().lockTime; }
namespace HeapHealth { HeapPressureLevel getPressureLevel() { return HeapPressureLevel::Normal; } }

// RFC 4648 base64 with mbedtls's contract (the device links mbedtls from ESP-IDF).
static int b64val(unsigned char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}
int mbedtls_base64_decode(unsigned char* dst, size_t dlen, size_t* olen, const unsigned char* src, size_t slen) {
  size_t n = 0, pad = 0;
  for (size_t i = 0; i < slen; i++) {
    unsigned char c = src[i];
    if (c == ' ' || c == '\r' || c == '\n') continue;
    if (c == '=') { pad++; n++; continue; }
    if (pad || b64val(c) < 0) return MBEDTLS_ERR_BASE64_INVALID_CHARACTER;
    n++;
  }
  if (n == 0) { *olen = 0; return 0; }
  if (n % 4 != 0 || pad > 2) return MBEDTLS_ERR_BASE64_INVALID_CHARACTER;
  size_t need = (n / 4) * 3 - pad;
  if (dst == nullptr || dlen < need) { *olen = need; return MBEDTLS_ERR_BASE64_BUFFER_TOO_SMALL; }
  uint32_t acc = 0; int bits = 0; size_t o = 0;
  for (size_t i = 0; i < slen; i++) {
    int v = b64val(src[i]);
    if (v < 0) continue;
    acc = (acc << 6) | (uint32_t)v; bits += 6;
    if (bits >= 8) { bits -= 8; if (o < need) dst[o++] = (unsigned char)(acc >> bits); }
  }
  *olen = o;
  return 0;
}
int mbedtls_base64_encode(unsigned char* dst, size_t dlen, size_t* olen, const unsigned char* src, size_t slen) {
  static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  size_t need = ((slen + 2) / 3) * 4 + 1;
  if (dst == nullptr || dlen < need) { *olen = need; return MBEDTLS_ERR_BASE64_BUFFER_TOO_SMALL; }
  size_t o = 0;
  for (size_t i = 0; i < slen; i += 3) {
    uint32_t v = (uint32_t)src[i] << 16;
    if (i + 1 < slen) v |= (uint32_t)src[i + 1] << 8;
    if (i + 2 < slen) v |= src[i + 2];
    dst[o++] = T[(v >> 18) & 63];
    dst[o++] = T[(v >> 12) & 63];
    dst[o++] = i + 1 < slen ? T[(v >> 6) & 63] : '=';
    dst[o++] = i + 2 < slen ? T[v & 63] : '=';
  }
  dst[o] = 0;
  *olen = o;
  return 0;
}
