#pragma once
#include "sim.h"
inline std::map<std::string, std::string> simNvs;  // sailyy "uudelleenkaynnistyksen" yli
class Preferences {
 public:
  bool begin(const char*, bool) { return true; }
  uint32_t getUInt(const char* k, uint32_t d) { auto it = simNvs.find(k); return it == simNvs.end() ? d : (uint32_t)std::stoul(it->second); }
  void putUInt(const char* k, uint32_t v) { simNvs[k] = std::to_string(v); }
  uint8_t getUChar(const char* k, uint8_t d) { return (uint8_t)getUInt(k, d); }
  void putUChar(const char* k, uint8_t v) { putUInt(k, v); }
  String getString(const char* k, const String& d) { auto it = simNvs.find(k); return it == simNvs.end() ? d : String(it->second); }
  void putString(const char* k, const char* v) { simNvs[k] = v; }
  void putString(const char* k, const String& v) { simNvs[k] = v.c_str(); }
  bool getBool(const char* k, bool d) { return getUInt(k, d ? 1 : 0) != 0; }
  void putBool(const char* k, bool v) { putUInt(k, v ? 1 : 0); }
  bool isKey(const char* k) { return simNvs.count(k) > 0; }
  int32_t getInt(const char* k, int32_t d) { auto it = simNvs.find(k); return it == simNvs.end() ? d : (int32_t)std::stol(it->second); }
  void putInt(const char* k, int32_t v) { simNvs[k] = std::to_string(v); }
  bool remove(const char* k) { return simNvs.erase(k) > 0; }
};
