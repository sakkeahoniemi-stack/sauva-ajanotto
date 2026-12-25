#pragma once
#include "sim.h"
#include <set>
#define FILE_APPEND "a"
#define FILE_READ "r"
inline std::map<std::string, std::string> simFiles;
class File {
 public:
  std::string path; size_t pos = 0; bool ok = false; bool rd = false; bool dir = false; size_t li = 0;
  String name() const { return String(path.substr(path.rfind('/') + 1)); }
  bool isDirectory() const { return dir; }
  size_t size() const { auto it = simFiles.find(path); return it == simFiles.end() ? 0 : it->second.size(); }
  File openNextFile() {
    std::string pre = path == "/" ? "/" : path + "/";
    size_t k = 0;
    for (auto& kv : simFiles) {
      if (kv.first.rfind(pre, 0) != 0 || kv.first.find('/', pre.size()) != std::string::npos) continue;
      if (k++ == li) { File f; f.path = kv.first; f.ok = true; li++; return f; }
    }
    return File();
  }
  explicit operator bool() const { return ok; }
  void println(const String& s) { simFiles[path] += s.s + "\n"; }
  void print(int v) { simFiles[path] += std::to_string(v); }
  void print(const String& v) { simFiles[path] += v.s; }
  void print(const char* v) { simFiles[path] += v; }
  size_t write(const uint8_t* b, size_t n) { simFiles[path].append((const char*)b, n); return n; }
  int read(uint8_t* b, size_t n) { auto& d = simFiles[path]; size_t k = std::min(n, d.size() - pos); memcpy(b, d.data() + pos, k); pos += k; return (int)k; }
  int available() { return (int)(simFiles[path].size() - pos); }
  int read() { return simFiles[path][pos++]; }
  void close() {}
};
struct LittleFSSim {
  bool begin(bool) { return true; }
  bool exists(const char* p) { return simFiles.count(p) > 0 || dirs.count(p) > 0; }
  bool remove(const char* p) { return simFiles.erase(p) > 0; }
  std::set<std::string> dirs;
  bool mkdir(const char* p) { dirs.insert(p); return true; }
  size_t totalBytes() { return 1500000; }
  size_t usedBytes() { size_t u = 0; for (auto& kv : simFiles) u += kv.second.size(); return u; }
  File open(const char* p, const char* mode = "r") {
    File f; f.path = p; f.rd = std::string(mode) == "r";
    if (std::string(p) == "/" || dirs.count(p)) { f.dir = true; f.ok = true; return f; }
    if (f.rd && !simFiles.count(p)) return f;
    if (!f.rd) { if (std::string(mode) == "w") simFiles[p].clear(); else simFiles[p]; }
    f.ok = true; return f;
  }
};
inline LittleFSSim LittleFS;
