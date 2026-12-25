// Host-simulaatio: korvikkeet Arduino/M5Unified/NimBLE/LittleFS/Preferences/FreeRTOS -rajapinnoille.
// Tarkoitus: ajaa SauvaAjanotto.ino:n logiikka PC:llä ja tarkistaa nayton sisalto.
#pragma once
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cmath>
using std::isnan;
#include <string>
#include <vector>
#include <map>
#include <deque>
#include <functional>
#include <algorithm>
#include <ctime>
#include <cstdlib>
#include <sys/time.h>

// ---------- aika ----------
inline uint64_t simUs = 0;
inline uint32_t millis() { return (uint32_t)(simUs / 1000); }
inline void delay(uint32_t ms) { simUs += (uint64_t)ms * 1000; }
inline int64_t esp_timer_get_time() { return (int64_t)simUs; }
inline void setCpuFrequencyMhz(int) {}
using std::min; using std::max;

// ---------- String ----------
class String {
 public:
  std::string s;
  String() {}
  String(const char* c) : s(c ? c : "") {}
  String(const std::string& x) : s(x) {}
  String(int v) : s(std::to_string(v)) {}
  String(unsigned v) : s(std::to_string(v)) {}
  String(long v) : s(std::to_string(v)) {}
  String(unsigned long v) : s(std::to_string(v)) {}
  String(long long v) : s(std::to_string(v)) {}
  String(unsigned long long v) : s(std::to_string(v)) {}
  int indexOf(char c) const { size_t p = s.find(c); return p == std::string::npos ? -1 : (int)p; }
  int lastIndexOf(char c) const { size_t i = s.rfind(c); return i == std::string::npos ? -1 : (int)i; }
  bool endsWith(const char* p) const { size_t n = strlen(p); return s.size() >= n && s.compare(s.size() - n, n, p) == 0; }
  long toInt() const { return atol(s.c_str()); }
  char operator[](size_t i) const { return s[i]; }
  bool operator==(const char* o) const { return s == o; }
  String(char c) : s(1, c) {}
  String substring(size_t a, size_t b = std::string::npos) const { return String(s.substr(a, b == std::string::npos ? std::string::npos : b - a)); }
  bool startsWith(const char* p) const { return s.rfind(p, 0) == 0; }
  void replace(const char* a, const char* b) { size_t i = 0; size_t la = strlen(a); size_t lb = strlen(b); while ((i = s.find(a, i)) != std::string::npos) { s.replace(i, la, b); i += lb; } }
  void trim() { size_t b = s.find_first_not_of(" \t\r\n"); size_t e = s.find_last_not_of(" \t\r\n"); s = b == std::string::npos ? "" : s.substr(b, e - b + 1); }
  String(double v, int dec) { char b[64]; snprintf(b, sizeof b, "%.*f", dec, v); s = b; }
  size_t length() const { return s.size(); }
  const char* c_str() const { return s.c_str(); }
  String operator+(const String& o) const { return String(s + o.s); }
  String operator+(const char* o) const { return String(s + o); }
  bool operator==(const String& o) const { return s == o.s; }
  String& operator+=(const String& o) { s += o.s; return *this; }
  String& operator+=(const char* o) { s += o; return *this; }
};
inline String operator+(const char* a, const String& b) { return String(std::string(a) + b.s); }

// ---------- Serial ----------
struct SerialSim {
  std::deque<char> in;
  std::string out;
  bool echo = false;
  void begin(int) {}
  void println(const String& x) { out += x.s + "\n"; if (echo) printf("[serial] %s\n", x.c_str()); }
  void println(const char* x) { println(String(x)); }
  void write(int c) { out += (char)c; }
  void printf(const char* f, ...) { char b[512]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); out += b; if (echo) ::printf("[serial] %s", b); }
  int available() { return (int)in.size(); }
  int read() { if (in.empty()) return -1; char c = in.front(); in.pop_front(); return c; }
};
inline SerialSim Serial;

// ---------- FreeRTOS-jono ----------
#include <cstring>
struct QueueSim { std::deque<std::vector<uint8_t>> q; size_t cap, sz; };
typedef QueueSim* QueueHandle_t;
typedef int BaseType_t;
#define pdTRUE 1
#define pdFALSE 0
#define IRAM_ATTR
// FreeRTOS-tehtavat, mutexit ja keskeytykset (simulaatiossa ei rinnakkaisuutta)
typedef void* SemaphoreHandle_t;
typedef uint32_t TickType_t;
#define portMAX_DELAY 0xFFFFFFFF
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
#define portYIELD_FROM_ISR()
inline SemaphoreHandle_t xSemaphoreCreateMutex() { static int m; return &m; }
inline int xSemaphoreTake(SemaphoreHandle_t, uint32_t) { return 1; }
inline int xSemaphoreGive(SemaphoreHandle_t) { return 1; }
inline int simTasks = 0;
inline int xTaskCreatePinnedToCore(void (*)(void*), const char*, uint32_t, void*, int, void*, int) { simTasks++; return 1; }
inline TickType_t xTaskGetTickCount() { return 0; }
inline void vTaskDelayUntil(TickType_t*, TickType_t) {}
inline void vTaskDelay(TickType_t) {}
#define MALLOC_CAP_SPIRAM 1
inline bool simNoPsram = false;
inline void* heap_caps_malloc(size_t n, uint32_t) { return simNoPsram ? nullptr : malloc(n); }
#define INPUT_PULLUP 5
#define FALLING 2
#define CHANGE 3
#ifndef LOW
#define LOW 0
#define HIGH 1
#endif
inline int simPin[64] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
inline int digitalRead(int p) { return simPin[p]; }
inline void pinMode(int, int) {}
inline void (*simIsr[64])() = {};
inline void attachInterrupt(int pin, void (*fn)(), int) { simIsr[pin] = fn; }
inline QueueHandle_t xQueueCreate(size_t n, size_t sz) { auto* q = new QueueSim(); q->cap = n; q->sz = sz; return q; }
inline int xQueueSend(QueueHandle_t q, const void* v, int) {
  if (q->q.size() >= q->cap) return pdFALSE;
  const uint8_t* b = (const uint8_t*)v; q->q.push_back(std::vector<uint8_t>(b, b + q->sz)); return pdTRUE;
}
inline int xQueueSendFromISR(QueueHandle_t q, const void* v, BaseType_t* w) { if (w) *w = pdFALSE; return xQueueSend(q, v, 0); }
inline int xQueueReceive(QueueHandle_t q, void* v, int) {
  if (q->q.empty()) return pdFALSE; memcpy(v, q->q.front().data(), q->sz); q->q.pop_front(); return pdTRUE;
}

// ---------- seinakello (simuloitu) ----------
inline bool simWallSet = false;          // onko laitteen kello asetettu
inline int64_t simWallOffsetUs = 0;      // laitteen seinakello = simUs + offset
inline int64_t simTrueOffsetUs = 0;      // "oikea" aika, jonka NTP antaa
inline time_t sim_time(time_t* p) { int64_t w = simWallSet ? (int64_t)simUs + simWallOffsetUs : (int64_t)simUs; time_t t = (time_t)(w / 1000000); if (p) *p = t; return t; }
inline int sim_gettimeofday(struct timeval* tv, void*) { int64_t w = simWallSet ? (int64_t)simUs + simWallOffsetUs : (int64_t)simUs; tv->tv_sec = w / 1000000; tv->tv_usec = w % 1000000; return 0; }
inline int sim_settimeofday(const struct timeval* tv, const void*) { simWallSet = true; simWallOffsetUs = (int64_t)tv->tv_sec * 1000000 + tv->tv_usec - (int64_t)simUs; return 0; }
#define time(x) sim_time(x)
#define gettimeofday sim_gettimeofday
#define settimeofday sim_settimeofday

struct EspSim { int restarts = 0; uint64_t getEfuseMac() { return 0x1234A1B2C3ULL; } void restart() { restarts++; } };
inline EspSim ESP;
