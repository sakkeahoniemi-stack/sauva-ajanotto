#pragma once
// WebServer-korvike: simWebRequest() kutsuu rekisteroitya kasittelijaa annetuilla kentilla
#include "sim.h"
enum HTTPMethod { HTTP_ANY = 0, HTTP_GET = 1, HTTP_POST = 3 };
class WebServer {
 public:
  typedef void (*Handler)();
  std::map<std::string, Handler> routes; Handler notFound = nullptr;
  std::map<std::string, std::string> args;
  int lastCode = 0; std::string lastBody, lastLocation;
  explicit WebServer(int) {}
  void on(const char* uri, HTTPMethod m, Handler h) { routes[std::to_string((int)m) + uri] = h; }
  void onNotFound(Handler h) { notFound = h; }
  void begin() {}
  void handleClient() {}
  bool hasArg(const char* k) { return args.count(k) > 0; }
  String arg(const char* k) { return String(args[k]); }
  void sendHeader(const char* n, const char* v, bool = false) { if (std::string(n) == "Location") lastLocation = v; }
  void send(int code, const char*, const String& body) { lastCode = code; lastBody = body.s; }
  HTTPMethod curMethod = HTTP_GET;
  HTTPMethod method() const { return curMethod; }
  template <class F> size_t streamFile(F& f, const char*) { std::string b; while (f.available()) b += (char)f.read(); lastCode = 200; lastBody = b; return b.size(); }
};
inline void simWebRequest(WebServer* w, HTTPMethod m, const std::string& uri, const std::map<std::string, std::string>& a) {
  w->args = a; w->curMethod = m;
  auto it = w->routes.find(std::to_string((int)m) + uri);
  if (it == w->routes.end()) it = w->routes.find(std::to_string((int)HTTP_ANY) + uri);
  if (it != w->routes.end()) it->second(); else if (w->notFound) w->notFound();
}
