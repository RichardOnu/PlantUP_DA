#include "MQTTClient.h"

void MQTTClientWrapper::begin()
{
    client.setClient(espClient);
    client.setServer(MQTT_BROKER_IP, MQTT_BROKER_PORT);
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
        DEBUG_PRINT("[MQTT] Connecting...");
        if (client.connect(DEVICE_NAME))
        {
            DEBUG_PRINTLN("✅ connected");
        }
        else
        {
            DEBUG_PRINT("[MQTT] failed rc=");
            DEBUG_PRINTLN(client.state());
            delay(5000);
        }
    }
}

void MQTTClientWrapper::publishSensorJSON(float lux, float temp, float soil)
{
    String payload = "{";
    payload += "\"user_id\":\"" + String(SUPABASE_USER_ID) + "\",";
    payload += "\"plant_id\":\"" + String(SUPABASE_PLANT_ID) + "\",";
    payload += "\"light\":" + String(lux, 2) + ",";
    payload += "\"temperature\":" + String(temp, 2) + ",";
    payload += "\"humidity\":0.0,";
    payload += "\"soil_moisture\":" + String(soil, 1) + ",";
    payload += "\"electrical_conductivity\":0.0}";
    client.publish(MQTT_TOPIC, payload.c_str());
}
