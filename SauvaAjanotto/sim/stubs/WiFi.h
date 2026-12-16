#pragma once
#include "sim.h"
#define WL_CONNECTED 3
#define WIFI_STA 1
#define WIFI_AP 2
struct IPAddress { uint8_t a[4] = {192, 168, 4, 1}; };
#define WIFI_OFF 0
struct WiFiSim {
  std::string availableSsid;  // verkko joka on "kantamalla"
  std::string ssid; uint64_t connectAt = 0; bool on = false; std::vector<std::string> tried;
  void mode(int m) { on = m != 0; apMode = m == WIFI_AP; }
  bool apMode = false; std::string apSsid, apPass;
  bool softAP(const char* s, const char* p) { apSsid = s; apPass = p; return true; }
  IPAddress softAPIP() { return IPAddress(); }
  void begin(const char* s, const char*) { ssid = s; tried.push_back(s); connectAt = simUs + 800000; }
  int status() { return (on && !ssid.empty() && ssid == availableSsid && simUs >= connectAt) ? WL_CONNECTED : 0; }
  void disconnect(bool) { ssid.clear(); }
};
inline WiFiSim WiFi;
inline bool simNtpOk = true;
inline void configTzTime(const char* tz, const char*, const char*) {
  setenv("TZ", tz, 1); tzset();
  if (simNtpOk) { simWallSet = true; simWallOffsetUs = simTrueOffsetUs; }
}
