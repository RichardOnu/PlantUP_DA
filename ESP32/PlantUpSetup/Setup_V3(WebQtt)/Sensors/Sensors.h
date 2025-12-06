#pragma once
#include <BH1750.h>
#include <Adafruit_MLX90614.h>
#include "../MQTTClient/MQTTClient.h"

class Sensors
{
public:
    void begin();
    void publishData(MQTTClientWrapper &mqtt);

private:
    BH1750 light;
    Adafruit_MLX90614 mlx;
    const int SOIL_AO = 1;
    const int SOIL_DO = 2;
};
