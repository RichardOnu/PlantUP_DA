#pragma once
#include <Arduino.h>

// =====================================================
// =============== 🌿 Plant Up! Config =================
// =====================================================

// --- Device Information ---
#define DEVICE_NAME "PlantBox_Controller"
#define DEVICE_VERSION "1.0.0"

// --- Wi-Fi Access Point (Setup Mode) ---
#define AP_SSID "PlantBox_Setup"
#define AP_PASSWORD "plantup123"
#define AP_IP IPAddress(192, 168, 4, 1)
#define AP_GATEWAY IPAddress(192, 168, 4, 1)
#define AP_SUBNET IPAddress(255, 255, 255, 0)

// --- SD Card Configuration ---
#define SD_MISO_PIN 13
#define SD_MOSI_PIN 11
#define SD_SCK_PIN 12
#define SD_CS_PIN 10
#define WIFI_CONFIG_FILE "/wifi.txt"

// --- I²C Configuration (for BH1750 + MLX90614) ---
#define I2C_SDA_PIN 8
#define I2C_SCL_PIN 9

// --- Sensor Pins ---
#define SOIL_ANALOG_PIN 1  // LM393 analog output
#define SOIL_DIGITAL_PIN 2 // LM393 digital output

// --- MQTT Configuration ---
#define MQTT_BROKER_IP "10.231.26.213"
#define MQTT_BROKER_PORT 1883
#define MQTT_TOPIC "plantup/sensor"

// --- Supabase IDs (for reference) ---
#define SUPABASE_USER_ID "156777a9-8c52-4a88-a3ac-3b73f1c0482b"
#define SUPABASE_PLANT_ID "ae85c3b5-7075-4fd7-a209-19bb8ca5e873"

// --- Publishing Interval ---
#define SENSOR_PUBLISH_INTERVAL_MS 300000

// --- Power Settings ---
#define ENABLE_DEEP_SLEEP false
#define DEEP_SLEEP_MINUTES 15

// --- Logging Options ---
#define ENABLE_DEBUG_LOGS true

// --- File System ---
#define FS_LOGO_PATH "/logo.png"

// --- Utility Macros ---
#if ENABLE_DEBUG_LOGS
#define DEBUG_PRINT(x) Serial.print(x)
#define DEBUG_PRINTLN(x) Serial.println(x)
#else
#define DEBUG_PRINT(x)
#define DEBUG_PRINTLN(x)
#endif
