#pragma once
class NimBLEScan {
 public:
  bool isScanning() { return false; }
  bool stop() { return true; }
  void clearResults() {}
};
class NimBLEAdvertising {
 public:
  bool isAdvertising() { return false; }
  bool stop() { return true; }
};
class NimBLEDevice {
 public:
  static bool isInitialized() { return false; }
  static NimBLEScan* getScan() { return nullptr; }
  static NimBLEAdvertising* getAdvertising() { return nullptr; }
  static bool deinit(bool = false) { return true; }
};
