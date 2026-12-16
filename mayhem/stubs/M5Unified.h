#pragma once
// Display/peripheral types only: nothing is drawn on the host.
#include "Arduino.h"
class M5Canvas {
 public:
  M5Canvas() {}
  explicit M5Canvas(void*) {}
  template <class... A> void fillScreen(A...) {}
  template <class... A> void setTextColor(A...) {}
  template <class... A> void setTextSize(A...) {}
  template <class... A> void setTextDatum(A...) {}
  template <class... A> void setCursor(A...) {}
  template <class... A> void drawString(A...) {}
  template <class... A> void print(A...) {}
  template <class... A> void printf(A...) {}
  template <class... A> void fillRect(A...) {}
  template <class... A> void drawRect(A...) {}
  template <class... A> void drawLine(A...) {}
  template <class... A> void drawPixel(A...) {}
  template <class... A> void pushSprite(A...) {}
  template <class... A> void fillSprite(A...) {}
  template <class... A> void drawFastVLine(A...) {}
  template <class... A> void drawFastHLine(A...) {}
  template <class... A> void fillRoundRect(A...) {}
  void* createSprite(int, int) { return nullptr; }
  void deleteSprite() {}
  int width() const { return 240; }
  int height() const { return 135; }
  int textWidth(const char* s) const { return s ? 6 * (int)strlen(s) : 0; }
};
#define TFT_BLACK 0x0000
#define TFT_WHITE 0xFFFF

// Text datums (lgfx textdatum_t), used only as drawString() arguments.
enum : uint8_t { top_left = 0, top_center, top_right, middle_left, middle_center, middle_right,
                 bottom_left, bottom_center, bottom_right };
// Board identity / IMU: a plain Cardputer (no accelerometer), as the host has none.
namespace m5 { enum class board_t { board_unknown, board_M5Cardputer, board_M5CardputerADV }; }
struct M5ImuStub { bool getAccel(float* x, float* y, float* z) { *x = *y = 0; *z = 1; return false; } };
struct M5UnifiedStub {
  M5ImuStub Imu;
  m5::board_t getBoard() const { return m5::board_t::board_M5Cardputer; }
};
extern M5UnifiedStub M5;
