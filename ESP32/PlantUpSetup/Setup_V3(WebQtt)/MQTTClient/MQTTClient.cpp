#include "MQTTClient.h"

const char *MQTT_SERVER = "192.168.1.100";
const int MQTT_PORT = 1883;
const char *MQTT_TOPIC = "plantup/sensor";

const char *USER_ID = "939ad4a0-7ded-4155-a990-5b4ea946d14f";
const char *PLANT_ID = "ae85c3b5-7075-4fd7-a209-19bb8ca5e873";

void MQTTClientWrapper::begin()
{
    client.setClient(espClient);
    client.setServer(MQTT_SERVER, MQTT_PORT);
}

void MQTTClientWrapper::loop()
{
    if (!client.connected())
        reconnect();
    client.loop();
}

void MQTTClientWrapper::reconnect()
{
    while (!client.connected())
    {
        Serial.print("[MQTT] Connecting...");
        if (client.connect("ESP32_PlantUpPublisher"))
        {
            Serial.println("✅ connected");
        }
        else
        {
            Serial.printf("❌ failed rc=%d\n", client.state());
            delay(5000);
        }
    }
}

void MQTTClientWrapper::publishSensorJSON(float lux, float temp, float soil)
{
    String payload = "{";
    payload += "\"user_id\":\"" + String(USER_ID) + "\",";
    payload += "\"plant_id\":\"" + String(PLANT_ID) + "\",";
    payload += "\"light\":" + String(lux, 2) + ",";
    payload += "\"temperature\":" + String(temp, 2) + ",";
    payload += "\"humidity\":0.0,";
    payload += "\"soil_moisture\":" + String(soil, 1) + ",";
    payload += "\"electrical_conductivity\":0.0}";
    client.publish(MQTT_TOPIC, payload.c_str());
}
