#pragma once
// mDNS responder: advertising a hostname, nothing the fuzzed code parses.
class MDNSResponder {
 public:
  bool begin(const char*) { return true; }
  void end() {}
  bool addService(const char*, const char*, unsigned short) { return true; }
};
inline MDNSResponder MDNS;
