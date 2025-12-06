#include "Sensors.h"
#include <Wire.h>

void Sensors::begin()
{
    Wire.begin(8, 9);
    if (light.begin(BH1750::CONTINUOUS_HIGH_RES_MODE))
        Serial.println("✅ BH1750 ready");
    if (mlx.begin())
        Serial.println("✅ MLX90614 ready");
    pinMode(SOIL_AO, INPUT);
    pinMode(SOIL_DO, INPUT);
}

void Sensors::publishData(MQTTClientWrapper &mqtt)
{
    float lux = light.readLightLevel();
    double temp = mlx.readObjectTempC();
    int soilRaw = analogRead(SOIL_AO);
    float soilPercent = map(soilRaw, 4095, 0, 0, 100);

    mqtt.publishSensorJSON(lux, temp, soilPercent);
}
