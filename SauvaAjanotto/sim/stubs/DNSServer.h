#pragma once
#include "WiFi.h"
class DNSServer { public: bool started = false; bool start(uint16_t, const char*, IPAddress) { started = true; return true; } void processNextRequest() {} };
