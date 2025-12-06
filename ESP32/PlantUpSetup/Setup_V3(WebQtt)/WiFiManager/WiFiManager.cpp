#include "WiFiManager.h"

#define WIFI_CONFIG_FILE "/wifi.txt"

bool WiFiManager::loadCredentials()
{
    if (!sdManager.begin())
    {
        Serial.println("[SD] Init failed!");
        return false;
    }

    if (!sdManager.exists(WIFI_CONFIG_FILE))
    {
        Serial.println("[SD] No WiFi config found.");
        return false;
    }

    String content = sdManager.readFile(WIFI_CONFIG_FILE);
    int newline = content.indexOf('\n');
    if (newline == -1)
        return false;

    ssid = content.substring(0, newline);
    password = content.substring(newline + 1);
    ssid.trim();
    password.trim();

    Serial.printf("[WiFiManager] Loaded SSID: %s\n", ssid.c_str());
    return !ssid.isEmpty();
}

void WiFiManager::saveCredentials(const String &ssidIn, const String &passIn)
{
    if (!sdManager.begin())
        return;

    String data = ssidIn + "\n" + passIn + "\n";
    sdManager.writeFile(WIFI_CONFIG_FILE, data);
    Serial.println("[WiFiManager] Credentials saved to SD.");
}

bool WiFiManager::connectToWiFi()
{
    if (ssid.isEmpty())
        return false;

    Serial.printf("[WiFi] Connecting to %s...\n", ssid.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), password.c_str());

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 10000)
    {
        delay(500);
        Serial.print(".");
    }
    Serial.println();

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
        Serial.print(".");
    }
    bool ok = WiFi.status() == WL_CONNECTED;
    WiFi.disconnect(true);
    Serial.println(ok ? "\n✅ Test OK" : "\n❌ Test failed");
    return ok;
}
