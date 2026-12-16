// Minimal Arduino-ESP32 host stand-in for fuzzing PORKCHOP parser TUs natively.
// Only what the fuzzed translation units use; behavior is a plain host emulation.
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <cmath>
#include <cctype>
#include <string>
#include <algorithm>

typedef uint8_t byte;
typedef bool boolean;

uint32_t millis();
uint32_t micros();
void stub_set_millis(uint32_t ms);
inline void delay(uint32_t) {}
inline void delayMicroseconds(uint32_t) {}
inline void yield() {}
inline long random(long max) { return max > 0 ? 4 % max : 0; }
inline long random(long lo, long hi) { return hi > lo ? lo + (4 % (hi - lo)) : lo; }
inline void randomSeed(unsigned long) {}
inline uint32_t esp_random() { return 0x12345678u; }

#ifndef PI
#define PI 3.14159265358979323846
#endif
#define DEG_TO_RAD 0.017453292519943295769236907684886
#define RAD_TO_DEG 57.295779513082320876798154814105
#define TWO_PI 6.283185307179586476925286766559
#define radians(deg) ((deg) * DEG_TO_RAD)
#define degrees(rad) ((rad) * RAD_TO_DEG)
#define sq(x) ((x) * (x))
#define HIGH 1
#define LOW 0
#define INPUT 1
#define OUTPUT 3
#define INPUT_PULLUP 5
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline int digitalRead(int) { return 0; }
#define HEX 16
#define DEC 10
#define IRAM_ATTR
#define DRAM_ATTR
#define RTC_DATA_ATTR
#define RTC_NOINIT_ATTR
#define PROGMEM
#define PSTR(s) (s)
#define F(s) (s)
#define FPSTR(s) (s)
typedef char __FlashStringHelper;

template <class T, class L, class H>
inline T constrain(T x, L lo, H hi) { return x < lo ? (T)lo : (x > hi ? (T)hi : x); }
using std::min;
using std::max;

class String {
 public:
  String() {}
  String(const char* s) : s_(s ? s : "") {}
  String(const std::string& s) : s_(s) {}
  String(char c) : s_(1, c) {}
  String(int v, int base = 10) { fmt_int((long long)v, base); }
  String(unsigned v, int base = 10) { fmt_uint(v, base); }
  String(long v, int base = 10) { fmt_int(v, base); }
  String(unsigned long v, int base = 10) { fmt_uint(v, base); }
  String(long long v, int base = 10) { fmt_int(v, base); }
  String(unsigned long long v, int base = 10) { fmt_uint(v, base); }
  String(float v, int dec = 2) { fmt_d(v, dec); }
  String(double v, int dec = 2) { fmt_d(v, dec); }
  const char* c_str() const { return s_.c_str(); }
  unsigned length() const { return (unsigned)s_.size(); }
  bool isEmpty() const { return s_.empty(); }
  char operator[](unsigned i) const { return i < s_.size() ? s_[i] : 0; }
  char& operator[](unsigned i) { return s_[i]; }
  char charAt(unsigned i) const { return (*this)[i]; }
  String& operator+=(const String& o) { s_ += o.s_; return *this; }
  String& operator+=(const char* o) { if (o) s_ += o; return *this; }
  String& operator+=(char c) { s_ += c; return *this; }
  String& operator+=(int v) { return *this += String(v); }
  String& operator+=(unsigned v) { return *this += String(v); }
  String& operator+=(long v) { return *this += String(v); }
  String& operator+=(unsigned long v) { return *this += String(v); }
  bool concat(const String& o) { s_ += o.s_; return true; }
  bool concat(const char* o) { if (o) s_ += o; return true; }
  bool concat(char c) { s_ += c; return true; }
  bool concat(const char* o, unsigned n) { if (o) s_.append(o, n); return true; }
  bool operator==(const String& o) const { return s_ == o.s_; }
  bool operator==(const char* o) const { return s_ == (o ? o : ""); }
  bool operator!=(const String& o) const { return s_ != o.s_; }
  bool operator!=(const char* o) const { return !(*this == o); }
  bool operator<(const String& o) const { return s_ < o.s_; }
  bool equals(const String& o) const { return s_ == o.s_; }
  bool equalsIgnoreCase(const String& o) const {
    if (s_.size() != o.s_.size()) return false;
    for (size_t i = 0; i < s_.size(); i++)
      if (tolower((unsigned char)s_[i]) != tolower((unsigned char)o.s_[i])) return false;
    return true;
  }
  bool startsWith(const String& p) const { return s_.compare(0, p.s_.size(), p.s_) == 0; }
  bool endsWith(const String& p) const {
    return s_.size() >= p.s_.size() && s_.compare(s_.size() - p.s_.size(), p.s_.size(), p.s_) == 0;
  }
  int indexOf(char c, unsigned from = 0) const { size_t p = s_.find(c, from); return p == std::string::npos ? -1 : (int)p; }
  int indexOf(const String& t, unsigned from = 0) const { size_t p = s_.find(t.s_, from); return p == std::string::npos ? -1 : (int)p; }
  int lastIndexOf(char c) const { size_t p = s_.rfind(c); return p == std::string::npos ? -1 : (int)p; }
  int lastIndexOf(const String& t) const { size_t p = s_.rfind(t.s_); return p == std::string::npos ? -1 : (int)p; }
  String substring(unsigned b) const { return b >= s_.size() ? String() : String(s_.substr(b)); }
  String substring(unsigned b, unsigned e) const {
    if (b > e) std::swap(b, e);
    if (b >= s_.size()) return String();
    if (e > s_.size()) e = (unsigned)s_.size();
    return String(s_.substr(b, e - b));
  }
  void trim() {
    size_t a = 0, b = s_.size();
    while (a < b && isspace((unsigned char)s_[a])) a++;
    while (b > a && isspace((unsigned char)s_[b - 1])) b--;
    s_ = s_.substr(a, b - a);
  }
  void toLowerCase() { for (auto& c : s_) c = (char)tolower((unsigned char)c); }
  void toUpperCase() { for (auto& c : s_) c = (char)toupper((unsigned char)c); }
  void replace(const String& f, const String& t) {
    if (f.s_.empty()) return;
    size_t p = 0;
    while ((p = s_.find(f.s_, p)) != std::string::npos) { s_.replace(p, f.s_.size(), t.s_); p += t.s_.size(); }
  }
  void remove(unsigned i) { if (i < s_.size()) s_.erase(i); }
  void remove(unsigned i, unsigned n) { if (i < s_.size()) s_.erase(i, n); }
  long toInt() const { return strtol(s_.c_str(), nullptr, 10); }
  float toFloat() const { return strtof(s_.c_str(), nullptr); }
  double toDouble() const { return strtod(s_.c_str(), nullptr); }
  void reserve(unsigned n) { s_.reserve(n); }
  void toCharArray(char* buf, unsigned n) const {
    if (!n) return;
    size_t k = std::min<size_t>(n - 1, s_.size());
    memcpy(buf, s_.data(), k);
    buf[k] = 0;
  }
  void getBytes(unsigned char* buf, unsigned n) const { toCharArray((char*)buf, n); }
  void setCharAt(unsigned i, char c) { if (i < s_.size()) s_[i] = c; }
  const char* begin() const { return s_.c_str(); }
  const char* end() const { return s_.c_str() + s_.size(); }
  // ArduinoJson writer support
  size_t write(uint8_t c) { s_ += (char)c; return 1; }
  size_t write(const uint8_t* b, size_t n) { s_.append((const char*)b, n); return n; }
  friend String operator+(const String& a, const String& b) { String r(a); r += b; return r; }
  friend String operator+(const String& a, const char* b) { String r(a); r += b; return r; }
  friend String operator+(const char* a, const String& b) { String r(a); r += b; return r; }
  friend String operator+(const String& a, char b) { String r(a); r += b; return r; }
  friend String operator+(const String& a, int b) { String r(a); r += String(b); return r; }
  friend String operator+(const String& a, unsigned b) { String r(a); r += String(b); return r; }
  friend String operator+(const String& a, long b) { String r(a); r += String(b); return r; }
  friend String operator+(const String& a, unsigned long b) { String r(a); r += String(b); return r; }

 private:
  void fmt_int(long long v, int base) {
    if (base == 10) s_ = std::to_string(v); else fmt_uint((unsigned long long)v, base);
  }
  void fmt_uint(unsigned long long v, int base) {
    if (base == 10) { s_ = std::to_string(v); return; }
    char b[72]; int i = 70; b[71] = 0;
    if (!v) b[i--] = '0';
    while (v) { int d = (int)(v % base); b[i--] = (char)(d < 10 ? '0' + d : 'A' + d - 10); v /= base; }
    s_ = &b[i + 1];
  }
  void fmt_d(double v, int dec) { char b[64]; snprintf(b, sizeof b, "%.*f", dec, v); s_ = b; }
  std::string s_;
};

class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t c) { (void)c; return 1; }
  virtual size_t write(const uint8_t* b, size_t n) { for (size_t i = 0; i < n; i++) write(b[i]); return n; }
  size_t write(const char* s) { return s ? write((const uint8_t*)s, strlen(s)) : 0; }
  size_t print(const char* s) { return write(s); }
  size_t print(char* s) { return write((const char*)s); }
  size_t print(const String& s) { return write(s.c_str()); }
  size_t print(char c) { return write((uint8_t)c); }
  template <class T> size_t print(T v, int base = 10) { return print(String(v, base)); }
  size_t println() { return write("\n"); }
  template <class T> size_t println(const T& v) { size_t n = print(v); return n + println(); }
  template <class T> size_t println(T v, int base) { size_t n = print(v, base); return n + println(); }
  size_t printf(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    char buf[512];
    va_list ap; va_start(ap, fmt); int n = vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    if (n < 0) return 0;
    return write((const uint8_t*)buf, std::min<size_t>((size_t)n, sizeof buf - 1));
  }
  void flush() {}
};

class Stream : public Print {
 public:
  virtual int available() { return 0; }
  virtual int read() { return -1; }
  virtual int peek() { return -1; }
  size_t readBytes(uint8_t* b, size_t n) { size_t i = 0; int c; while (i < n && (c = read()) >= 0) b[i++] = (uint8_t)c; return i; }
  size_t readBytes(char* b, size_t n) { return readBytes((uint8_t*)b, n); }
  void setTimeout(unsigned long) {}
  size_t readBytesUntil(char t, char* b, size_t n) {
    size_t i = 0; int c;
    while (i < n && (c = read()) >= 0 && c != t) b[i++] = (char)c;
    return i;
  }
  size_t readBytesUntil(char t, uint8_t* b, size_t n) { return readBytesUntil(t, (char*)b, n); }
};

// Serial ports: a harness hands a port its received bytes with feed(); the code under test
// then reads them through available()/read() exactly as on the device. Output is discarded.
class HardwareSerial : public Stream {
 public:
  explicit HardwareSerial(int n = 0) : num_(n) {}
  void begin(unsigned long, uint32_t = 0, int8_t = -1, int8_t = -1, bool = false, unsigned long = 0, uint8_t = 0) {}
  void end() {}
  void feed(const uint8_t* d, size_t n) { rx_ = d; rxn_ = n; rxi_ = 0; }
  int available() override { return (int)(rxn_ - rxi_); }
  int read() override { return rxi_ < rxn_ ? rx_[rxi_++] : -1; }
  int peek() override { return rxi_ < rxn_ ? rx_[rxi_] : -1; }
  size_t write(uint8_t) override { return 1; }
  size_t write(const uint8_t*, size_t n) override { return n; }
  size_t setRxBufferSize(size_t n) { return n; }
  size_t setTxBufferSize(size_t n) { return n; }
  operator bool() const { return true; }

 private:
  int num_;
  const uint8_t* rx_ = nullptr;
  size_t rxn_ = 0, rxi_ = 0;
};
extern HardwareSerial Serial;
extern HardwareSerial Serial1;
extern HardwareSerial Serial2;
#define SERIAL_8N1 0x800001c

class EspClass {
 public:
  uint32_t getFreeHeap() { return 200000; }
  uint32_t getMinFreeHeap() { return 150000; }
  uint32_t getMaxAllocHeap() { return 100000; }
  uint32_t getHeapSize() { return 320000; }
  uint32_t getFreePsram() { return 0; }
  uint32_t getPsramSize() { return 0; }
  uint64_t getEfuseMac() { return 0x0000AABBCCDDEEFFull; }
  void restart() { abort(); }
  const char* getSdkVersion() { return "stub"; }
  uint32_t getCpuFreqMHz() { return 240; }
};
extern EspClass ESP;

#include "freertos/FreeRTOS.h"
#include "esp_heap_caps.h"
