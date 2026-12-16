// Fuzz the XFER file server (src/web/xfer_server.cpp): the HTTP server PORKCHOP runs on the user's
// WiFi network so a browser can list, download, upload, rename, copy, move and delete SD-card
// files and edit the WPA-SEC / WiGLE credentials. Anyone on that network can send it requests.
//
// Each input runs one whole server session, as on the device: XferServer::init() + start() with
// the link up, update() reaches startServer(), which registers every route on the WebServer (the
// stand-in in mayhem/stubs/WebServer.h keeps them). The input is then a sequence of requests,
// each dispatched to the handler XferServer registered for it, the way WebServer::handleClient()
// does after parsing the request (for /upload: the multipart upload callback with START, WRITE
// chunks and END, then the request handler). update() runs between requests (the XP award scan
// over uploaded files), and stop() ends the session (resets the upload state, the XP caches and
// deletes the server). The SD card starts from the same small tree every input.
//
// Request record: [route:1][len:2 LE][body:len]
//   route % (routes+1) picks a registered route; the last value is an unknown URI (404 handler).
//   body = args ['\0' upload-filename '\0' upload-data]
//   args = '\n'-separated "name=value" pairs (query/form args; "plain" is the raw POST body).
//   For the unknown-URI route the first arg line is the request URI.
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <string>

#include "Arduino.h"
#include "FS.h"
#include "SD.h"
#include "WiFi.h"
#include "WebServer.h"
#include "core/config.h"
#include "core/sd_layout.h"
#include "web/xfer_server.h"

static void putFile(const char* path, const char* text) {
  File f = SD.open(path, FILE_WRITE);
  if (f) { f.write((const uint8_t*)text, strlen(text)); f.close(); }
}

// A small card in the legacy layout (no /m5porkchop marker), the tree the handlers work on.
static void seedCard() {
  SD.mkdir("/handshakes");
  SD.mkdir("/wardriving");
  SD.mkdir("/dir/sub");
  putFile("/a.txt", "hello\n");
  putFile("/dir/b.pcap", "\xd4\xc3\xb2\xa1 not much of a pcap");
  putFile("/dir/sub/c.csv", "WigleWifi-1.4\nMAC,SSID\n");
  putFile("/handshakes/AABBCCDDEEFF.22000", "WPA*02*00*aabbccddeeff*112233445566*70696767*\n");
  putFile("/wardriving/w.wigle.csv", "WigleWifi-1.4,appRelease=1\nMAC,SSID,AuthMode\n");
}

static void setArgs(WebServer* srv, const char* p, size_t n, bool firstIsUri) {
  srv->args_.clear();
  srv->uri_ = String();
  size_t i = 0;
  bool first = true;
  while (i < n) {
    size_t e = i;
    while (e < n && p[e] != '\n') e++;
    std::string line(p + i, e - i);
    if (first && firstIsUri) {
      srv->uri_ = String(line);
    } else {
      size_t eq = line.find('=');
      if (eq == std::string::npos) srv->args_.push_back({String(line), String()});
      else srv->args_.push_back({String(line.substr(0, eq)), String(line.substr(eq + 1))});
    }
    first = false;
    i = e + 1;
  }
}

static void doUpload(WebServer* srv, WebServer::Route& r, const char* name, size_t nameLen,
                     const char* data, size_t dataLen) {
  HTTPUpload& up = srv->upload_;
  up.filename = String(std::string(name, nameLen));
  up.name = String("file");
  up.totalSize = 0;
  up.currentSize = 0;
  up.status = UPLOAD_FILE_START;
  r.ufn();
  size_t off = 0;
  while (off < dataLen) {
    size_t c = dataLen - off < HTTP_UPLOAD_BUFLEN ? dataLen - off : HTTP_UPLOAD_BUFLEN;
    memcpy(up.buf, data + off, c);
    up.currentSize = c;
    up.totalSize += c;
    up.status = UPLOAD_FILE_WRITE;
    r.ufn();
    off += c;
  }
  up.currentSize = 0;
  up.status = UPLOAD_FILE_END;
  r.ufn();
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  uint32_t now = 1000;
  stub_set_millis(now);
  stub_fs_reset();
  SDLayout::setUseNewLayout(false);
  seedCard();
  // Credentials are settable over HTTP (/api/creds): fresh-device defaults every input.
  Config::gps() = GPSConfig();
  Config::ml() = MLConfig();
  Config::wifi() = WiFiConfig();
  Config::ble() = BLEConfig();
  Config::personality() = PersonalityConfig();
  Config::c5() = C5Config();

  stub_wifi_status = WL_CONNECTED;
  stub_last_webserver = nullptr;
  XferServer::init();
  XferServer::start("porkchop-net", "password");
  XferServer::update();  // CONNECTING + link up -> startServer() registers the routes
  WebServer* srv = stub_last_webserver;
  if (!srv || !XferServer::isRunning()) {
    XferServer::stop();
    return 0;
  }
  const size_t nroutes = srv->routes_.size();

  size_t off = 0;
  int reqs = 0;
  while (off + 3 <= size && reqs < 32) {
    size_t sel = data[off] % (nroutes + 1);
    size_t len = (size_t)data[off + 1] | ((size_t)data[off + 2] << 8);
    off += 3;
    if (len > size - off) len = size - off;
    const char* body = (const char*)data + off;
    off += len;

    // Split body into args / upload filename / upload data at the first two NULs.
    const char* z1 = (const char*)memchr(body, 0, len);
    size_t argsLen = z1 ? (size_t)(z1 - body) : len;
    const char* fname = nullptr; size_t fnameLen = 0;
    const char* udata = nullptr; size_t udataLen = 0;
    if (z1) {
      fname = z1 + 1;
      size_t rest = len - argsLen - 1;
      const char* z2 = (const char*)memchr(fname, 0, rest);
      fnameLen = z2 ? (size_t)(z2 - fname) : rest;
      if (z2) { udata = z2 + 1; udataLen = rest - fnameLen - 1; }
    }

    if (sel == nroutes) {
      setArgs(srv, body, argsLen, true);
      srv->method_ = HTTP_GET;
      if (srv->notFound_) srv->notFound_();
    } else {
      WebServer::Route& r = srv->routes_[sel];
      setArgs(srv, body, argsLen, false);
      srv->uri_ = r.uri;
      srv->method_ = r.method;
      if (r.ufn && fname) doUpload(srv, r, fname, fnameLen, udata ? udata : "", udataLen);
      if (r.fn) r.fn();
    }

    now += 1500;  // past the 1 s XP-scan throttle: every request is followed by an award scan
    stub_set_millis(now);
    XferServer::update();
    reqs++;
  }

  XferServer::stop();
  stub_wifi_status = WL_DISCONNECTED;
  return 0;
}
