#pragma once
// Host stand-in for the ESP32 Arduino WebServer. It keeps the routes the code registers with on()
// and onNotFound(), and the request state (URI, method, query/form args, multipart upload) a
// harness sets per request; the harness then dispatches the request to the registered handler the
// way WebServer::handleClient() does (upload callback first, then the request handler). Replies
// (send/sendHeader/sendContent/client writes) are discarded.
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include "Arduino.h"
#include "FS.h"
#include "WiFi.h"
#include "pgmspace.h"

typedef enum { HTTP_ANY = 0, HTTP_GET, HTTP_HEAD, HTTP_POST, HTTP_PUT, HTTP_PATCH, HTTP_DELETE, HTTP_OPTIONS } HTTPMethod;
enum HTTPUploadStatus { UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED };
#define HTTP_UPLOAD_BUFLEN 1436
#define CONTENT_LENGTH_UNKNOWN ((size_t)-1)
#define CONTENT_LENGTH_NOT_SET ((size_t)-2)

struct HTTPUpload {
  HTTPUploadStatus status = UPLOAD_FILE_START;
  String filename;
  String name;
  String type;
  size_t totalSize = 0;
  size_t currentSize = 0;
  uint8_t buf[HTTP_UPLOAD_BUFLEN];
};

class WebServer;
inline WebServer* stub_last_webserver = nullptr;  // the server most recently constructed
class WebServer {
 public:
  typedef std::function<void(void)> THandlerFunction;
  struct Route { String uri; HTTPMethod method; THandlerFunction fn, ufn; };

  explicit WebServer(int port = 80) { (void)port; stub_last_webserver = this; }
  ~WebServer() { if (stub_last_webserver == this) stub_last_webserver = nullptr; }
  void begin() {}
  void handleClient() {}
  void close() {}
  void stop() {}
  void on(const String& uri, HTTPMethod m, THandlerFunction fn) { routes_.push_back({uri, m, fn, nullptr}); }
  void on(const String& uri, HTTPMethod m, THandlerFunction fn, THandlerFunction ufn) { routes_.push_back({uri, m, fn, ufn}); }
  void on(const String& uri, THandlerFunction fn) { routes_.push_back({uri, HTTP_ANY, fn, nullptr}); }
  void onNotFound(THandlerFunction fn) { notFound_ = fn; }

  // Request state, as WebServer parses it from the socket.
  String uri() { return uri_; }
  HTTPMethod method() { return method_; }
  String arg(const String& name) {
    for (auto& a : args_) if (a.first == name) return a.second;
    return String();
  }
  String arg(int i) { return (i >= 0 && (size_t)i < args_.size()) ? args_[i].second : String(); }
  String argName(int i) { return (i >= 0 && (size_t)i < args_.size()) ? args_[i].first : String(); }
  int args() { return (int)args_.size(); }
  bool hasArg(const String& name) { for (auto& a : args_) if (a.first == name) return true; return false; }
  String header(const String&) { return String(); }
  bool hasHeader(const String&) { return false; }
  String hostHeader() { return String("porkchop.local"); }
  HTTPUpload& upload() { return upload_; }
  WiFiClient client() { return WiFiClient(); }

  // Replies: discarded.
  void send(int, const char* = nullptr, const String& = String()) {}
  void send(int, const String&, const String&) {}
  void send(int, const char*, const char*) {}
  void send_P(int, const char*, const char*) {}
  void send_P(int, const char*, const char*, size_t) {}
  void sendHeader(const String&, const String&, bool = false) {}
  void sendContent(const String&) {}
  void sendContent(const char*, size_t) {}
  void sendContent_P(const char*) {}
  void sendContent_P(const char*, size_t) {}
  void setContentLength(size_t) {}
  template <class T> size_t streamFile(T& f, const String&, int = 200) { return f.size(); }

  // Harness side.
  std::vector<Route> routes_;
  THandlerFunction notFound_;
  String uri_;
  HTTPMethod method_ = HTTP_GET;
  std::vector<std::pair<String, String>> args_;
  HTTPUpload upload_;
};
