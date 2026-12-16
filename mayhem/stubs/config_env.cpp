// Config storage for the targets that do not fuzz the config loader: each struct's own in-class
// defaults, as on a fresh device, and an SD card that is present.
#include "core/config.h"

GPSConfig Config::gpsConfig;
MLConfig Config::mlConfig;
WiFiConfig Config::wifiConfig;
BLEConfig Config::bleConfig;
PersonalityConfig Config::personalityConfig;
C5Config Config::c5Config;
bool Config::isSDAvailable() { return true; }
