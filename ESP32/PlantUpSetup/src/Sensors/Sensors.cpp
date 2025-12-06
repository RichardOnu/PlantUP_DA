#include "Sensors.h"

void Sensors::begin()
{
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

    // ===== Real hardware init (commented out for test mode) =====
    /*
    if (light.begin(BH1750::CONTINUOUS_HIGH_RES_MODE))
        Serial.println("✅ BH1750 ready");
    else
        Serial.println("❌ BH1750 not detected!");

    if (mlx.begin())
        Serial.println("✅ MLX90614 ready");
    else
    {
        Serial.println("❌ MLX90614 not detected!");
        // while (1); // fail hard
    }
    */

    // ============================================================

    Serial.println("🔧 Running in TEST MODE – fake sensor data enabled.");

    pinMode(SOIL_ANALOG_PIN, INPUT);
    pinMode(SOIL_DIGITAL_PIN, INPUT);
}

void Sensors::publishData(MQTTClientWrapper &mqtt)
{
    // ===== Real sensor reading (commented out for test mode) =====
    /*
    float lux = light.readLightLevel();
    double temp = mlx.readObjectTempC();
    int soilRaw = analogRead(SOIL_ANALOG_PIN);
    float soilPercent = map(soilRaw, 4095, 0, 0, 100);
    */

    // ======== Fake test data section ========
    static float lux = 300.0f;
    static float temp = 22.5f;
    static float soil = 45.0f;

    // add small variation
    lux += random(-30, 30) * 0.5f;
    temp += random(-5, 5) * 0.1f;
    soil += random(-10, 10) * 0.2f;

    // clamp to realistic ranges
    lux = constrain(lux, 0.0f, 1000.0f);
    temp = constrain(temp, 15.0f, 35.0f);
    soil = constrain(soil, 0.0f, 100.0f);

    Serial.print("[TEST] Light: ");
    Serial.print(lux, 2);
    Serial.print(" lx, Temp: ");
    Serial.print(temp, 2);
    Serial.print(" °C, Soil: ");
    Serial.print(soil, 2);
    Serial.println("%");

    mqtt.publishSensorJSON(lux, temp, soil);
}
