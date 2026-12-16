#pragma once
// fs::File / fs::FS backed by the host filesystem under a scratch root (stub_fs_root()).
#include "Arduino.h"
#include <cstdio>
#include <string>
#include <algorithm>
#include <memory>
#include <vector>
#include <dirent.h>
#include <sys/stat.h>
#define FILE_READ "r"
#define FILE_WRITE "w"
#define FILE_APPEND "a"
const char* stub_fs_root();
// Remove every file under the scratch root (harnesses call it so each input starts from an empty card).
void stub_fs_reset();
namespace fs {
enum SeekMode { SeekSet = 0, SeekCur = 1, SeekEnd = 2 };
class File : public Stream {
 public:
  File() {}
  File(FILE* f, const std::string& path, bool dir = false, const std::string& real = std::string())
      : f_(f), path_(path), dir_(dir), real_(real) {}
  File(const File& o) = default;
  File& operator=(const File& o) = default;
  operator bool() const { return f_ != nullptr || dir_; }
  size_t write(uint8_t c) override { return f_ ? fwrite(&c, 1, 1, f_) : 0; }
  size_t write(const uint8_t* b, size_t n) override { return f_ ? fwrite(b, 1, n, f_) : 0; }
  int available() override {
    if (!f_) return 0;
    long cur = ftell(f_); fseek(f_, 0, SEEK_END); long end = ftell(f_); fseek(f_, cur, SEEK_SET);
    return (int)(end - cur);
  }
  int read() override { if (!f_) return -1; int c = fgetc(f_); return c == EOF ? -1 : c; }
  size_t read(uint8_t* b, size_t n) { return f_ ? fread(b, 1, n, f_) : 0; }
  int peek() override { if (!f_) return -1; int c = fgetc(f_); if (c != EOF) ungetc(c, f_); return c == EOF ? -1 : c; }
  bool seek(uint32_t pos, SeekMode m = SeekSet) { return f_ && fseek(f_, pos, (int)m) == 0; }
  size_t position() const { return f_ ? (size_t)ftell(f_) : 0; }
  size_t size() const {
    if (!f_) return 0;
    long cur = ftell(f_); fseek(f_, 0, SEEK_END); long end = ftell(f_); fseek(f_, cur, SEEK_SET);
    return (size_t)end;
  }
  void flush() { if (f_) fflush(f_); }
  void close() { if (f_) fclose(f_); f_ = nullptr; dir_ = false; }
  bool isDirectory() const { return dir_; }
  const char* name() const { size_t p = path_.rfind('/'); return path_.c_str() + (p == std::string::npos ? 0 : p + 1); }
  const char* path() const { return path_.c_str(); }
  // Directory iteration over the host directory, in name order (deterministic across hosts).
  File openNextFile() {
    if (!dir_ || real_.empty()) return File();
    if (!ents_) {
      ents_ = std::make_shared<std::vector<std::string>>();
      if (DIR* d = opendir(real_.c_str())) {
        while (struct dirent* e = readdir(d))
          if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) ents_->push_back(e->d_name);
        closedir(d);
      }
      std::sort(ents_->begin(), ents_->end());
      next_ = std::make_shared<size_t>(0);
    }
    while (*next_ < ents_->size()) {
      const std::string& n = (*ents_)[(*next_)++];
      std::string r = real_ + "/" + n, p = (path_ == "/" ? "" : path_) + "/" + n;
      struct stat st;
      if (stat(r.c_str(), &st) != 0) continue;
      if (S_ISDIR(st.st_mode)) return File(nullptr, p, true, r);
      if (FILE* f = fopen(r.c_str(), "rb")) return File(f, p);
    }
    return File();
  }
  void rewindDirectory() { if (next_) *next_ = 0; ents_.reset(); }
  time_t getLastWrite() { return 0; }
  String readStringUntil(char t) {
    String s; int c;
    while ((c = read()) >= 0 && c != t) s += (char)c;
    return s;
  }
  String readString() { String s; int c; while ((c = read()) >= 0) s += (char)c; return s; }
  using Print::write;

 private:
  FILE* f_ = nullptr;
  std::string path_;
  bool dir_ = false;
  std::string real_;
  std::shared_ptr<std::vector<std::string>> ents_;
  std::shared_ptr<size_t> next_;
};
class FS {
 public:
  explicit FS(const char* prefix = "/sd") : prefix_(prefix) {}
  // Host path under the scratch root. A ".." path component is kept as a plain name ("_dotdot_"):
  // the SD card's FAT driver has no parent-directory lookup (ESP-IDF builds FatFs with
  // FF_FS_RPATH=0), and a fuzzed path must never reach host files outside the scratch root.
  std::string real(const char* p) const {
    std::string s = p ? p : "";
    for (size_t i = 0; (i = s.find("..", i)) != std::string::npos;) {
      bool startOk = i == 0 || s[i - 1] == '/';
      bool endOk = i + 2 == s.size() || s[i + 2] == '/';
      if (startOk && endOk) { s.replace(i, 2, "_dotdot_"); i += 8; } else { i += 2; }
    }
    return std::string(stub_fs_root()) + prefix_ + (!s.empty() && s[0] == '/' ? "" : "/") + s;
  }
  File open(const char* p, const char* mode = FILE_READ, bool create = false);
  File open(const String& p, const char* mode = FILE_READ, bool create = false) { return open(p.c_str(), mode, create); }
  bool exists(const char* p);
  bool exists(const String& p) { return exists(p.c_str()); }
  bool remove(const char* p);
  bool remove(const String& p) { return remove(p.c_str()); }
  bool rename(const char* a, const char* b);
  bool rename(const String& a, const String& b) { return rename(a.c_str(), b.c_str()); }
  bool mkdir(const char* p);
  bool mkdir(const String& p) { return mkdir(p.c_str()); }
  bool rmdir(const char* p);
  bool rmdir(const String& p) { return rmdir(p.c_str()); }

 private:
  std::string prefix_;
};
}  // namespace fs
using fs::File;
using fs::FS;
