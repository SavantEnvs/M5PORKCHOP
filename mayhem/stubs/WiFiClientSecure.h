#pragma once
// TLS client stand-in (the WiGLE / WPA-SEC sync code uses setInsecure(), so whoever sits on the
// WiFi path supplies the reply). Every connect() takes the next queued server reply; read()/
// available()/readBytes*() serve it byte by byte, and connected() stays true until it is drained
// (the server closes after its reply: "Connection: close"). With no reply left, connect() fails,
// like an unreachable host. Everything the client writes is discarded.
#include <cstddef>
#include <cstdint>
#include <vector>
#include "Arduino.h"

struct StubNetReply { const uint8_t* data; size_t len; };
inline std::vector<StubNetReply> stub_net_replies;  // harness fills, one per connection
inline size_t stub_net_next = 0;
inline size_t stub_net_connects = 0;
inline void stub_net_reset() { stub_net_replies.clear(); stub_net_next = 0; stub_net_connects = 0; }

class WiFiClientSecure : public Stream {
 public:
  void setInsecure() {}
  void setCACert(const char*) {}
  void setHandshakeTimeout(unsigned long) {}
  void setNoDelay(bool) {}
  int connect(const char*, uint16_t) { return open(); }
  int connect(const char*, uint16_t, int32_t) { return open(); }
  int lastError(char* buf, size_t n) { if (buf && n) buf[0] = 0; return -1; }
  size_t write(uint8_t) override { return open_ ? 1 : 0; }
  size_t write(const uint8_t*, size_t n) override { return open_ ? n : 0; }
  using Print::write;
  int available() override { return open_ ? (int)(len_ - pos_) : 0; }
  int read() override { return (open_ && pos_ < len_) ? data_[pos_++] : -1; }
  int peek() override { return (open_ && pos_ < len_) ? data_[pos_] : -1; }
  bool connected() { return open_ && pos_ < len_; }
  void stop() { open_ = false; }
  void flush() {}
  operator bool() { return connected(); }

 private:
  int open() {
    stub_net_connects++;
    if (stub_net_next >= stub_net_replies.size()) return 0;
    const StubNetReply& r = stub_net_replies[stub_net_next++];
    data_ = r.data; len_ = r.len; pos_ = 0; open_ = true;
    return 1;
  }
  const uint8_t* data_ = nullptr;
  size_t len_ = 0, pos_ = 0;
  bool open_ = false;
};
