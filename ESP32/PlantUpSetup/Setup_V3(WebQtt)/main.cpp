#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>

#include "SDManager/SDManager.h"
#include "WiFiManager/WiFiManager.h"
#include "WebPortal/WebPortal.h"
#include "Sensors/Sensors.h"
#include "MQTTClient/MQTTClient.h"

// === Global module instances ===
SDManager sdManager;
WiFiManager wifiManager(sdManager);
WebPortal webPortal;
Sensors sensors;
MQTTClientWrapper mqttClient;

// === Setup ===
void setup()
{
    Serial.begin(115200);
    delay(500);
    Serial.println("\n=== Plant Up! Controller Boot ===");

    // Mount filesystem (for logo and assets)
    if (!LittleFS.begin())
    {
        Serial.println("[LittleFS] Mount failed — logo won’t load.");
    }
    else
    {
        Serial.println("[LittleFS] Mounted successfully.");
    }

    // Try loading credentials from SD
    if (!wifiManager.loadCredentials())
    {
        Serial.println("[Setup] No Wi-Fi credentials found → starting AP setup mode.");
        webPortal.begin(&wifiManager); // start AsyncWebServer (AP mode)
        return;                        // stay in AP mode until reboot
    }

    // Connect using stored credentials
    if (wifiManager.connectToWiFi())
    {
        Serial.println("[Setup] Wi-Fi connected successfully!");
        Serial.print("[Wi-Fi] IP: ");
        Serial.println(WiFi.localIP());

        // Init sensors and MQTT
        sensors.begin();
        mqttClient.begin();
    }
    else
    {
        Serial.println("[Setup] Wi-Fi connection failed → fallback to AP setup mode.");
        webPortal.begin(&wifiManager);
    }
}

// === Main Loop ===
void loop()
{
    // If Wi-Fi is connected, handle MQTT + sensor publishing
    if (wifiManager.isConnected())
    {
        mqttClient.loop();
        sensors.publishData(mqttClient);
        delay(5000); // publish interval
    }
    else
    {
        // AsyncWebServer runs independently — just idle
        delay(200);
    }
}
