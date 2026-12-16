#pragma once
#include "M5Unified.h"
#include <vector>
// Keyboard that never has a key pressed: harnesses drive the radio/UART paths, not the UI.
#define KEY_BACKSPACE 0x2a
class Keyboard_Class {
 public:
  struct KeysState {
    std::vector<char> word;
    std::vector<uint8_t> hid_keys;
    std::vector<uint8_t> modifier_keys;
    bool tab = false, fn = false, shift = false, ctrl = false, opt = false, alt = false, del = false, enter = false, space = false;
    uint8_t modifiers = 0;
  };
  bool isChange() { return false; }
  bool isPressed() { return false; }
  bool isKeyPressed(char) { return false; }
  KeysState keysState() { return KeysState(); }
};
class M5CardputerClass {
 public:
  Keyboard_Class Keyboard;
  void update() {}
};
extern M5CardputerClass M5Cardputer;
