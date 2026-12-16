// Host stand-ins for what the XFER file server (src/web/xfer_server.cpp) calls outside the HTTP
// handlers: the WiFi link management (the harness sets the link state directly), and the game
// state shown on the /api/swine status card (XP level, buffs, cached WiGLE stats). None of it is
// derived from a request, so fixed fresh-device values are used.
#include "Arduino.h"
#include "core/wifi_utils.h"
#include "core/xp.h"
#include "ui/flexes_screen.h"
#include "web/wigle.h"

namespace WiFiUtils {
void hardReset() {}
void shutdown() {}
TimeSyncStatus maybeSyncTimeForFileTransfer() { return TimeSyncStatus::SKIP_ALREADY_SYNCED; }
size_t conditionHeapForTLS() { return 100000; }
}  // namespace WiFiUtils

uint8_t XP::getLevel() { return 1; }
uint32_t XP::getTotalXP() { return 0; }
uint32_t XP::getXPToNextLevel() { return 100; }
uint8_t XP::getProgress() { return 0; }
const char* XP::getDisplayTitle() { return "BACON N00B"; }
TitleOverride XP::getTitleOverride() { return TitleOverride::NONE; }
const char* XP::getClassName() { return "SH0AT"; }
uint8_t XP::getUnlockedCount() { return 0; }
uint8_t XP::getAchievementCount() { return 64; }

BuffState FlexesScreen::calculateBuffs() { return BuffState{0, 0}; }
const char* FlexesScreen::getBuffName(PorkBuff) { return "BUFF"; }
const char* FlexesScreen::getDebuffName(PorkDebuff) { return "DEBUFF"; }

WiGLE::WigleUserStats WiGLE::getUserStats() { return WiGLE::WigleUserStats(); }
