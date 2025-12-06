#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>

// our modules
#include "Config.h"
#include "SDManager/SDManager.h"
#include "WiFiManager/WiFiManager.h"
#include "WebPortal/WebPortal.h"
#include "Sensors/Sensors.h"
#include "MQTTClient/MQTTClient.h"

SDManager sdManager;
WiFiManager wifiManager(sdManager);
WebPortal webPortal;
Sensors sensors;
MQTTClientWrapper mqttClient;

void setup()
{
    Serial.begin(115200);
    delay(500);
    Serial.printf("\n=== %s v%s ===\n", DEVICE_NAME, DEVICE_VERSION);

    if (!LittleFS.begin())
        Serial.println("[LittleFS] Mount failed.");
    else
        Serial.println("[LittleFS] Mounted successfully.");

    if (!wifiManager.loadCredentials())
    {
        Serial.println("[Setup] No credentials → AP mode.");
        webPortal.begin(&wifiManager);
        return;
    }

    if (wifiManager.connectToWiFi())
    {
        Serial.println("[Setup] Wi-Fi connected!");
        sensors.begin();
        mqttClient.begin();
    }
    else
    {
        Serial.println("[Setup] Connection failed → AP mode.");
        webPortal.begin(&wifiManager);
    }
}

void loop()
{
    if (wifiManager.isConnected())
    {
        mqttClient.loop();
        sensors.publishData(mqttClient);
        delay(SENSOR_PUBLISH_INTERVAL_MS);
    }
    else
    {
        delay(200);
    }
}
