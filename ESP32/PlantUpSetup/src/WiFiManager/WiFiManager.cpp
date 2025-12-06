#include "WiFiManager.h"

bool WiFiManager::loadCredentials()
{
    if (!sdManager.begin())
        return false;
    if (!sdManager.exists(WIFI_CONFIG_FILE))
        return false;

    String content = sdManager.readFile(WIFI_CONFIG_FILE);
    int newline = content.indexOf('\n');
    if (newline == -1)
        return false;

    ssid = content.substring(0, newline);
    password = content.substring(newline + 1);
    ssid.trim();
    password.trim();

    DEBUG_PRINT("[WiFiManager] Loaded SSID: ");
    DEBUG_PRINTLN(ssid);
    return !ssid.isEmpty();
}

void WiFiManager::saveCredentials(const String &ssidIn, const String &passIn)
{
    if (!sdManager.begin())
        return;
    String data = ssidIn + "\n" + passIn + "\n";
    sdManager.writeFile(WIFI_CONFIG_FILE, data);
    DEBUG_PRINTLN("[WiFiManager] Credentials saved to SD.");
}

bool WiFiManager::connectToWiFi()
{
    if (ssid.isEmpty())
        return false;

    DEBUG_PRINT("[WiFi] Connecting to ");
    DEBUG_PRINTLN(ssid);

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), password.c_str());
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 10000)
    {
        delay(500);
        DEBUG_PRINT(".");
    }
    DEBUG_PRINTLN("");

    return WiFi.status() == WL_CONNECTED;
}

bool WiFiManager::testConnection(const String &testSsid, const String &testPass)
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(testSsid.c_str(), testPass.c_str());
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 8000)
    {
        delay(500);
        DEBUG_PRINT(".");
    }
    bool ok = WiFi.status() == WL_CONNECTED;
    WiFi.disconnect(true);
    DEBUG_PRINTLN(ok ? "\n✅ Test OK" : "\n❌ Test failed");
    return ok;
}
