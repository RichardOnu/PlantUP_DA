#include <Arduino.h>
#include <NimBLEDevice.h>
#include <WiFi.h>
#include <time.h>
#include <BH1750.h>
// ====== CONFIG ======
static const char *DEVICE_NAME = "PlantUp Env";
static const char *SERVICE_UUID = "7c3b0001-1cbe-4e4e-9e8a-5b5d3e8a9f01";
static const char *CHAR_DATA_UUID = "7c3b0002-1cbe-4e4e-9e8a-5b5d3e8a9f01";

// ====== STATE ======
NimBLEServer *pServer = nullptr;
NimBLECharacteristic *pDataChar = nullptr;
bool deviceConnected = false;
bool notificationsEnabled = false;

const char *ssid = "Abudi";
const char *password = "asimasim2";

// NTP settings
const char *ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 0;     // UTC
const int daylightOffset_sec = 0; // add +3600 if DST

#define SOIL_ANALOG_PIN 1
#define SOIL_DIGITAL_PIN 2
#define I2C_SDA_PIN 8
#define I2C_SCL_PIN 9

BH1750 lightMeter;

void connectWiFiAndSyncTime()
{
  Serial.printf("[WiFi] Connecting to %s", ssid);
  WiFi.begin(ssid, password);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(500);

    if (millis() - startAttempt > 15000)
    {
      Serial.println("\n[WiFi] Failed to connect!");
      return;
    }
  }

  Serial.println("\n[WiFi] Connected!");
  Serial.print("[WiFi] IP Address: ");
  Serial.println(WiFi.localIP());

  // Synchronize time via NTP
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  Serial.println("[NTP] Waiting for time...");

  struct tm timeinfo;
  while (!getLocalTime(&timeinfo))
  {
    Serial.print(".");
    delay(500);
  }

  Serial.println("\n[NTP] Time synchronized!");
  Serial.printf("[NTP] %02d:%02d:%02d\n", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
}

// ----------------------------------------------------
// 1. BLE CALLBACKS
// ----------------------------------------------------
class ServerCallbacks : public NimBLEServerCallbacks
{
  void onConnect(NimBLEServer *pServer) override
  {
    deviceConnected = true;
    Serial.println("[BLE] Central connected");
  }

  void onDisconnect(NimBLEServer *pServer) override
  {
    deviceConnected = false;
    notificationsEnabled = false;
    Serial.println("[BLE] Central disconnected");
    NimBLEDevice::startAdvertising();
  }
};

class CharacteristicCallbacks : public NimBLECharacteristicCallbacks
{
  void onSubscribe(NimBLECharacteristic *c, ble_gap_conn_desc *desc, uint16_t subValue) override
  {
    notificationsEnabled = (subValue & 0x0001) || (subValue & 0x0002);
    Serial.printf("[BLE] Notifications %s\n", notificationsEnabled ? "ENABLED" : "DISABLED");
  }
};

// ----------------------------------------------------
// 2. BLE INITIALIZATION
// ----------------------------------------------------
void initBLE()
{
  NimBLEDevice::init(DEVICE_NAME);
  NimBLEDevice::setSecurityAuth(true, false, false);
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);

  Serial.println("[BLE] Device initialized");
}

void createServiceAndCharacteristic()
{
  pServer = NimBLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());

  NimBLEService *service = pServer->createService(SERVICE_UUID);
  pDataChar = service->createCharacteristic(
      CHAR_DATA_UUID,
      NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  pDataChar->setCallbacks(new CharacteristicCallbacks());
  service->start();

  Serial.println("[BLE] Service + characteristic created");
}

void startAdvertising()
{
  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  adv->addServiceUUID(SERVICE_UUID);
  adv->setScanResponse(true);
  adv->start();
  Serial.println("[BLE] Advertising started");
}

// ----------------------------------------------------
// 3. DATA SENDER (Notify)
// ----------------------------------------------------
void sendFixedData()
{
  if (!deviceConnected || !notificationsEnabled)
    return;

  // --- Read sensors ---
  float lightLux = 0.0f;
  if (lightMeter.measurementReady(true))
  {
    lightLux = lightMeter.readLightLevel();
  }
  else
  {
    // fallback if not ready
    lightLux = 0.0f;
  }

  int soilAnalog = analogRead(SOIL_ANALOG_PIN);
  int soilDigital = digitalRead(SOIL_DIGITAL_PIN);

  // Convert analog value (0–4095 for ESP32 ADC) to percentage (0–100)
  float soilPercent = 100.0f - ((soilAnalog / 4095.0f) * 100.0f);

  // --- Timestamp ---
  time_t now;
  time(&now);
  unsigned long long ts_ms = (unsigned long long)now * 1000ULL;

  // --- JSON Payload ---
  char json[180];
  snprintf(json, sizeof(json),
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

  // --- Send via BLE ---
  pDataChar->setValue((uint8_t *)json, strlen(json));
  pDataChar->notify();

  // --- Debug log ---
  Serial.print("[BLE] → ");
  Serial.println(json);
}

// ----------------------------------------------------
// 4. MAIN
// ----------------------------------------------------
void setup()
{
  Serial.begin(115200);
  delay(500);
  Serial.println("\n[BOOT] PlantUp Env BLE demo (real sensors)");

  // --- I2C + BH1750 setup ---
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE))
  {
    Serial.println("[BH1750] Sensor ready");
  }
  else
  {
    Serial.println("[BH1750] Not detected, check wiring!");
  }

  // --- Soil sensor setup ---
  pinMode(SOIL_ANALOG_PIN, INPUT);
  pinMode(SOIL_DIGITAL_PIN, INPUT);

  connectWiFiAndSyncTime();
  initBLE();
  createServiceAndCharacteristic();
  startAdvertising();
}

void loop()
{
  static unsigned long lastSend = 0;
  unsigned long now = millis();

  // Send new data every second when subscribed
  if (now - lastSend >= 1000)
  {
    lastSend = now;
    sendFixedData();
  }

  delay(5);
}
