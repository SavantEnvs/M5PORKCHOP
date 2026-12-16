#pragma once
#include "Arduino.h"
class Preferences {
 public:
  bool begin(const char*, bool = false) { return true; }
  void end() {}
  bool clear() { return true; }
  bool remove(const char*) { return true; }
  bool isKey(const char*) { return false; }
  uint32_t getUInt(const char*, uint32_t d = 0) { return d; }
  int32_t getInt(const char*, int32_t d = 0) { return d; }
  uint8_t getUChar(const char*, uint8_t d = 0) { return d; }
  uint16_t getUShort(const char*, uint16_t d = 0) { return d; }
  uint64_t getULong64(const char*, uint64_t d = 0) { return d; }
  bool getBool(const char*, bool d = false) { return d; }
  float getFloat(const char*, float d = 0) { return d; }
  String getString(const char*, const String& d = String()) { return d; }
  size_t getBytes(const char*, void*, size_t) { return 0; }
  size_t getBytesLength(const char*) { return 0; }
  template <class T> size_t putUInt(const char*, T) { return 4; }
  template <class T> size_t putInt(const char*, T) { return 4; }
  template <class T> size_t putUChar(const char*, T) { return 1; }
  template <class T> size_t putUShort(const char*, T) { return 2; }
  template <class T> size_t putULong64(const char*, T) { return 8; }
  template <class T> size_t putBool(const char*, T) { return 1; }
  template <class T> size_t putFloat(const char*, T) { return 4; }
  size_t putString(const char*, const char*) { return 1; }
  size_t putString(const char*, const String&) { return 1; }
  size_t putBytes(const char*, const void*, size_t n) { return n; }
};
