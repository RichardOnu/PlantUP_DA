#pragma once
#include <BH1750.h>
#include <Adafruit_MLX90614.h>
#include <Wire.h>
#include "../MQTTClient/MQTTClient.h"
#include "../Config.h"

class Sensors
{
public:
    void begin();
    void publishData(MQTTClientWrapper &mqtt);

private:
    BH1750 light;
    Adafruit_MLX90614 mlx;
};
