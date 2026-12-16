#pragma once
#include "HTTPClient.h"
#include <functional>
enum t_httpUpdate_return { HTTP_UPDATE_FAILED, HTTP_UPDATE_NO_UPDATES, HTTP_UPDATE_OK };
struct HTTPUpdateSim { int result = HTTP_UPDATE_OK; std::vector<std::string> urls; bool restarted = false; };
inline HTTPUpdateSim otaSim;
class HTTPUpdate {
 public:
  void setFollowRedirects(int) {}
  void rebootOnUpdate(bool) {}
  void onProgress(std::function<void(int, int)> f) { if (f) { f(0, 100); f(50, 100); f(100, 100); } }
  t_httpUpdate_return update(WiFiClientSecure&, const String& url) { otaSim.urls.push_back(url.s); return (t_httpUpdate_return)otaSim.result; }
  String getLastErrorString() { return String("simuloitu virhe"); }
};
inline HTTPUpdate httpUpdate;
