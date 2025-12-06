#pragma once
#include <PubSubClient.h>
#include <WiFi.h>
#include "../Config.h"

class MQTTClientWrapper
{
public:
    void begin();
    void loop();
    void publishSensorJSON(float lux, float temp, float soil);

private:
    void reconnect();
    WiFiClient espClient;
    PubSubClient client;
};
