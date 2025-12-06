#pragma once
#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <WiFi.h>
#include <FS.h>
#include <LittleFS.h>
#include "../WiFiManager/WiFiManager.h"

// the WebPortal only handles AP mode provisioning UI
class WebPortal
{
public:
    void begin(WiFiManager *wifiMgr);
    void loop() {} // placeholder for future extensions (OTA, etc.)
private:
    AsyncWebServer server{80};
};
