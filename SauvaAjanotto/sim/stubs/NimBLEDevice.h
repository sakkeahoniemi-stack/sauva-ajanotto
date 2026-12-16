#pragma once
#include "sim.h"
#define BLE_HS_IO_NO_INPUT_OUTPUT 3

struct NimBLEUUID {
  uint16_t v;
  explicit NimBLEUUID(uint16_t x) : v(x) {}
  bool operator==(const NimBLEUUID& o) const { return v == o.v; }
  std::string toString() const { char b[16]; snprintf(b, sizeof b, "0x%04x", v); return b; }
};

struct NimBLEAddress {
  std::string a; uint8_t t = 0;
  NimBLEAddress() {}
  NimBLEAddress(const std::string& s, uint8_t type) : a(s), t(type) {}
  std::string toString() const { return a; }
  uint8_t getType() const { return t; }
  mutable uint8_t v[6] = {0};
  const uint8_t* getVal() const {                          // NimBLE: tavut kaanteisessa jarjestyksessa
    unsigned b[6] = {0}; sscanf(a.c_str(), "%x:%x:%x:%x:%x:%x", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]);
    for (int i = 0; i < 6; i++) v[i] = (uint8_t)b[5 - i];
    return v;
  }
  bool operator==(const NimBLEAddress& o) const { return a == o.a && t == o.t; }
};

struct NimBLEAdvertisedDevice {
  NimBLEAddress addr; bool hidSvc = false; bool hasApp = false; uint16_t app = 0;
  std::string svcData;                                   // BTHome-palveludata (UUID 0xFCD2)
  bool haveServiceData() const { return !svcData.empty(); }
  std::string getServiceData(const NimBLEUUID& u) const { return u.v == 0xFCD2 ? svcData : std::string(); }
  const NimBLEAddress& getAddress() const { return addr; }
  bool haveAppearance() const { return hasApp; }
  uint16_t getAppearance() const { return app; }
  bool isAdvertisingService(const NimBLEUUID& u) const { return hidSvc && u.v == 0x1812; }
};

struct NimBLEScanResults {};
class NimBLEScanCallbacks {
 public:
  virtual ~NimBLEScanCallbacks() {}
  virtual void onResult(const NimBLEAdvertisedDevice*) {}
  virtual void onScanEnd(const NimBLEScanResults&, int) {}
};

class NimBLERemoteCharacteristic;
typedef std::function<void(NimBLERemoteCharacteristic*, uint8_t*, size_t, bool)> notify_callback;

class NimBLERemoteCharacteristic {
 public:
  NimBLEUUID uuid; bool notify; notify_callback cb;
  NimBLERemoteCharacteristic(uint16_t u, bool n) : uuid(u), notify(n) {}
  const NimBLEUUID& getUUID() const { return uuid; }
  bool canNotify() const { return notify; }
  bool canRead() const { return true; }
  bool wr = false;
  bool canWrite() const { return wr; }
  bool canWriteNoResponse() const { return wr; }
  std::string readValue() { reads++; return std::string(1, (char)77); }
  bool writeValue(const uint8_t*, size_t, bool = false) { writes++; return true; }
  int reads = 0, writes = 0;
  bool subscribe(bool, notify_callback c = nullptr, bool = true) { cb = c; return true; }
};

class NimBLERemoteService {
 public:
  NimBLEUUID uuid{0x1812};
  std::vector<NimBLERemoteCharacteristic*> chars;
  const NimBLEUUID& getUUID() const { return uuid; }
  NimBLERemoteCharacteristic* getCharacteristic(const NimBLEUUID& u) { for (auto* c : chars) if (c->uuid == u) return c; return nullptr; }
  const std::vector<NimBLERemoteCharacteristic*>& getCharacteristics(bool = false) const { return chars; }
};

// Simuloitu laukaisin: HID-palvelu, jossa kaksi raporttia (nappaimisto + kuluttajaohjaus)
struct BleSim {
  bool advertising = true;          // laukaisin mainostaa
  bool connectOk = true;
  bool connected = false;
  int connects = 0;
  NimBLEAdvertisedDevice dev;
  NimBLERemoteService svc;
  NimBLERemoteCharacteristic kbd{0x2A4D, true}, cons{0x2A4D, true}, map{0x2A4B, false};
  NimBLERemoteCharacteristic info{0x2A4A, false}, ctrl{0x2A4C, false}, outr{0x2A4D, false}, batl{0x2A19, true};
  NimBLERemoteService bat;
  BleSim() {
    dev.addr = NimBLEAddress("ff:ee:dd:cc:bb:aa", 1); dev.hidSvc = true;
    ctrl.wr = true; outr.wr = true;
    svc.chars = {&map, &info, &ctrl, &kbd, &cons, &outr};
    bat.uuid = NimBLEUUID(0x180F); bat.chars = {&batl};
  }
};
inline BleSim bleSim;

class NimBLEClient;
class NimBLEClientCallbacks {
 public:
  virtual ~NimBLEClientCallbacks() {}
  virtual void onDisconnect(NimBLEClient*, int) {}
};

class NimBLEClient {
 public:
  NimBLEClientCallbacks* cbs = nullptr;
  void setClientCallbacks(NimBLEClientCallbacks* c, bool = true) { cbs = c; }
  void setConnectionParams(uint16_t, uint16_t, uint16_t, uint16_t, uint16_t = 16, uint16_t = 16) {}
  bool connect(const NimBLEAddress& a, bool = true, bool = false, bool = true) {
    if (!bleSim.advertising || !bleSim.connectOk || !(a == bleSim.dev.addr)) return false;
    bleSim.connected = true; bleSim.connects++; simUs += 300000; return true;
  }
  bool secureConnection(bool = false) const { return true; }
  NimBLERemoteService* getService(const NimBLEUUID& u) { return u.v == 0x1812 ? &bleSim.svc : (u.v == 0x180F ? &bleSim.bat : nullptr); }
  std::vector<NimBLERemoteService*> svcs;
  const std::vector<NimBLERemoteService*>& getServices(bool = false) { svcs = {&bleSim.svc, &bleSim.bat}; return svcs; }
  bool disconnect(uint8_t = 0) { bleSim.connected = false; if (cbs) cbs->onDisconnect(this, 0x216); return true; }
  bool isConnected() const { return bleSim.connected; }
};

class NimBLEScan {
 public:
  NimBLEScanCallbacks* cb = nullptr; bool scanning = false; int starts = 0;
  void setScanCallbacks(NimBLEScanCallbacks* c, bool = false) { cb = c; }
  void setActiveScan(bool) {}
  void setInterval(uint16_t) {}
  void setWindow(uint16_t) {}
  void setDuplicateFilter(uint8_t) {}
  void setMaxResults(uint8_t) {}
  bool start(uint32_t, bool = false, bool = true) { scanning = true; starts++; return true; }
  bool stop() { if (scanning) { scanning = false; if (cb) cb->onScanEnd(NimBLEScanResults(), 0); } return true; }
  bool isScanning() const { return scanning; }
};
inline NimBLEScan simScan;
inline int simBondsDeleted = 0;

struct NimBLEDevice {
  static bool init(const std::string&) { return true; }
  static void setSecurityAuth(bool, bool, bool) {}
  static void setSecurityIOCap(uint8_t) {}
  static bool deleteAllBonds() { simBondsDeleted++; return true; }
  static NimBLEClient* createClient() { return new NimBLEClient(); }
  static NimBLEScan* getScan() { return &simScan; }
};

// Kutsutaan simulaatiosilmukassa: jos skannaus kaynnissa ja laukaisin mainostaa -> loydos
// Shelly BLU -mainospaketti: BTHome v2, pakettinumero, paristo, painiketapahtuma
inline NimBLEAdvertisedDevice simShelly;
inline void simShellyAdv(int pid, int btn, const char* mac = "3c:2e:f5:aa:bb:cc") {
  simShelly.addr = NimBLEAddress(mac, 0);
  simShelly.svcData = std::string("\x40\x00", 2) + (char)pid + std::string("\x01\x5a", 2) + "\x3a" + (char)btn;
  if (simScan.scanning && simScan.cb) simScan.cb->onResult(&simShelly);
}
inline void simBleTick() {
  if (simScan.scanning && bleSim.advertising && !bleSim.connected && simScan.cb) simScan.cb->onResult(&bleSim.dev);
}
// Laukaisimen painallus: raportti (painallus) + nollaraportti (vapautus)
inline void simShutterPress(bool viaConsumer = true) {
  if (!bleSim.connected) return;
  auto& ch = viaConsumer ? bleSim.cons : bleSim.kbd;
  if (!ch.cb) return;
  uint8_t down[2] = {0xE9, 0x00}, up[2] = {0, 0};
  ch.cb(&ch, down, 2, true);
  ch.cb(&ch, up, 2, true);
}
