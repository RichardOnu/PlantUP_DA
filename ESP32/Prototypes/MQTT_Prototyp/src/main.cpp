#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <time.h>
#include <Wire.h>
#include <BH1750.h>

// ===== CONFIG =====
const char *ssid = "Abudi";
const char *password = "asimasim2";
const char *mqtt_server = "192.168.0.244"; // your broker IP
const int mqtt_port = 1883;
const char *mqtt_topic = "plantup/env/data";
const char *mqtt_client_id = "PlantUp_Env_ESP32";

// ===== PINS =====
#define SOIL_ANALOG_PIN 1
#define SOIL_DIGITAL_PIN 2
#define I2C_SDA_PIN 8
#define I2C_SCL_PIN 9

// ===== OBJECTS =====
WiFiClient espClient;
PubSubClient client(espClient);
BH1750 lightMeter;

// ===== NTP =====
const char *ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 0;
const int daylightOffset_sec = 0;

// ----------------------------------------------------
// 1. CONNECT WIFI + MQTT + NTP
// ----------------------------------------------------
void connectWiFi()
{
  Serial.printf("[WiFi] Connecting to %s", ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi connected!");
  Serial.print("[WiFi] IP: ");
  Serial.println(WiFi.localIP());
}

void connectMQTT()
{
  while (!client.connected())
  {
    Serial.print("[MQTT] Connecting...");
    if (client.connect(mqtt_client_id))
    {
      Serial.println("✅ Connected!");
    }
    else
    {
      Serial.printf("❌ Failed rc=%d. Retry in 2s\n", client.state());
      delay(2000);
    }
  }
}

void syncTime()
{
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo))
  {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\n[NTP] Time synchronized!");
}

// ----------------------------------------------------
// 2. SENSOR INITIALIZATION
// ----------------------------------------------------
void initSensors()
{
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE))
    Serial.println("[BH1750] ✅ Ready");
  else
    Serial.println("[BH1750] ❌ Not detected!");

  pinMode(SOIL_ANALOG_PIN, INPUT);
  pinMode(SOIL_DIGITAL_PIN, INPUT);
}

// ----------------------------------------------------
// 3. PUBLISH SENSOR DATA (same as sendFixedData BLE)
// ----------------------------------------------------
void publishData()
{
  if (!client.connected())
    connectMQTT();

  // --- Read BH1750 ---
  float lightLux = 0.0f;
  if (lightMeter.measurementReady(true))
    lightLux = lightMeter.readLightLevel();

  // --- Read soil sensor (LM393) ---
  int soilAnalog = analogRead(SOIL_ANALOG_PIN);
  int soilDigital = digitalRead(SOIL_DIGITAL_PIN);
  float soilPercent = 100.0f - ((soilAnalog / 4095.0f) * 100.0f);

  // --- Timestamp ---
  time_t now;
  time(&now);
  unsigned long long ts_ms = (unsigned long long)now * 1000ULL;

  // --- JSON Payload ---
  char payload[200];
  snprintf(payload, sizeof(payload),
           "{\"soil_percent\":%.1f,"
           "\"soil_raw\":%d,"
           "\"soil_digital\":%d,"
           "\"light_lx\":%.1f,"
           "\"ts_unix\":%llu}",
           soilPercent,
           soilAnalog,
           soilDigital,
           lightLux,
           ts_ms);

  // --- Publish ---
  client.publish(mqtt_topic, payload);
  Serial.print("[MQTT] → ");
  Serial.println(payload);
}

// ----------------------------------------------------
// 4. MAIN
// ----------------------------------------------------
void setup()
{
  Serial.begin(115200);
  delay(500);
  Serial.println("\n[BOOT] PlantUp MQTT Publisher (Real Sensors)");

  connectWiFi();
  syncTime();
  initSensors();

  client.setServer(mqtt_server, mqtt_port);
  connectMQTT();
}

void loop()
{
  static unsigned long lastSend = 0;
  unsigned long now = millis();

  if (now - lastSend > 1000)
  {
    lastSend = now;
    publishData();
  }

  client.loop();
}
