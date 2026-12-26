#pragma once
#include "sim.h"
#include "WiFi.h"
#include "WiFiClientSecure.h"
#include "LittleFS.h"
struct HttpReq { std::string url; std::map<std::string, std::string> headers; std::string body; uint64_t at; };
struct HttpSim { int imuCode = 0; int code = 200; uint64_t latencyUs = 400000; std::vector<HttpReq> reqs; int getCode = 200; std::string getBody;
  std::map<std::string, std::pair<int, std::string>> routes;   // URL-osa -> (koodi, runko)
  std::string lastBody; };
inline HttpSim httpSim;
#define HTTPC_STRICT_FOLLOW_REDIRECTS 1
class HTTPClient {
 public:
  HttpReq r;
  void setConnectTimeout(uint32_t) {}
  void setTimeout(uint32_t) {}
  void setFollowRedirects(int) {}
  std::string body;
  int route(int def, const std::string& defBody) {
    for (auto& kv : httpSim.routes) if (r.url.find(kv.first) != std::string::npos) { body = kv.second.second; return kv.second.first; }
    body = defBody; return def;
  }
  int GET() {
    if (WiFi.status() != WL_CONNECTED) { simUs += 2000000; return -1; }
    simUs += httpSim.latencyUs; r.at = simUs; httpSim.reqs.push_back(r);
    return route(httpSim.getCode, httpSim.getBody);
  }
  String getString() { return String(body.c_str()); }
  bool begin(WiFiClientSecure&, const String& url) { r = HttpReq(); r.url = url.s; return true; }
  void addHeader(const char* k, const String& v) { r.headers[k] = v.s; }
  int POST(const String& body) {
    if (WiFi.status() != WL_CONNECTED) { simUs += 2000000; return -1; }
    simUs += httpSim.latencyUs; r.body = body.s; r.at = simUs; httpSim.reqs.push_back(r); return route(httpSim.code, "");
  }
  template <class S> int sendRequest(const char*, S* st, size_t n) {
    if (WiFi.status() != WL_CONNECTED) { simUs += 2000000; return -1; }
    std::string b(n, '\0'); st->read((uint8_t*)&b[0], n);
    simUs += httpSim.latencyUs + n * 20;               // ~50 kt/s
    r.body = b; r.at = simUs; httpSim.reqs.push_back(r); return httpSim.imuCode ? httpSim.imuCode : httpSim.code;
  }
  void end() {}
};
