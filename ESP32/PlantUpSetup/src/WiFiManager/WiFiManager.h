#pragma once
#include <WiFi.h>
#include "../SDManager/SDManager.h"
#include "../Config.h"

class WiFiManager
{
public:
    WiFiManager(SDManager &sd) : sdManager(sd) {}

    bool loadCredentials();
    bool connectToWiFi();
    void saveCredentials(const String &ssid, const String &pass);
    bool testConnection(const String &ssid, const String &pass);

    String getSSID() const { return ssid; }
    bool isConnected() const { return WiFi.status() == WL_CONNECTED; }

private:
    SDManager &sdManager;
    String ssid, password;
};
