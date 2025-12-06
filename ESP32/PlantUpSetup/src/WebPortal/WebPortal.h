#pragma once
#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <WiFi.h>
#include <FS.h>
#include <LittleFS.h>
#include "../WiFiManager/WiFiManager.h"
#include "../Config.h"

class WebPortal
{
public:
    void begin(WiFiManager *wifiMgr);

private:
    AsyncWebServer server{80};
};
