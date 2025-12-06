#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <BH1750.h>
#include <Adafruit_MLX90614.h>
#include <esp_sleep.h>


// --- Wi-Fi credentials ---
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- MQTT broker info ---
const char* mqtt_server = "192.168.1.100";   // IP Address of the MQTT BROKER
const int mqtt_port = 1883;
const char* mqtt_topic = "plantup/sensor";

// --- Supabase IDs (same as your .NET example) ---
const char* user_id = "939ad4a0-7ded-4155-a990-5b4ea946d14f";
const char* plant_id = "ae85c3b5-7075-4fd7-a209-19bb8ca5e873";

// --- Sensor pins ---
#define SOIL_ANALOG_PIN 1   // AO from LM393
#define SOIL_DIGITAL_PIN 2  // DO from LM393

// --- ESP32 Deep Sleep ---
#define uS_TO_S_FACTOR 1000000ULL  // Conversion factor for seconds
#define TIME_TO_SLEEP  600          // 10 minutes = 600 seconds



// --- Sensors ---
BH1750 lightMeter;
Adafruit_MLX90614 mlx = Adafruit_MLX90614();

WiFiClient espClient;
PubSubClient client(espClient);

// --- WiFi connection ---
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.printf("Connecting to %s", ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ WiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// --- MQTT reconnect ---
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect("ESP32_PlantUpPublisher")) {
      Serial.println("✅ connected");
    } else {
      Serial.print("❌ failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5s");
      delay(5000);
    }
  }
}

void setup() {

  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
  Serial.printf("Wakeup reason: %d\n", wakeup_reason);

  Serial.begin(115200);
  delay(1000);
  Serial.println("🌿 Starting PlantUp MQTT publisher...");

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);

  Wire.begin(8, 9); // SDA, SCL

  // Initialize sensors
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE))
    Serial.println("✅ BH1750 ready");
  else
    Serial.println("❌ BH1750 not detected!");

  if (mlx.begin())
    Serial.println("✅ MLX90614 ready");
  else {
    Serial.println("❌ MLX90614 not detected!");
    while (1);
  }

  pinMode(SOIL_ANALOG_PIN, INPUT);
  pinMode(SOIL_DIGITAL_PIN, INPUT);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  // --- Read sensors ---
  float lux = lightMeter.readLightLevel();
  double temp = mlx.readObjectTempC();
  int soilRaw = analogRead(SOIL_ANALOG_PIN);
  float soilPercent = map(soilRaw, 4095, 0, 0, 100);  // invert scale

  // --- Construct JSON payload ---
  String payload = "{";
  payload += "\"user_id\":\"" + String(user_id) + "\",";
  payload += "\"plant_id\":\"" + String(plant_id) + "\",";
  payload += "\"light\":" + String(lux, 2) + ",";
  payload += "\"temperature\":" + String(temp, 2) + ",";
  payload += "\"humidity\":0.0,";  // no humidity sensor, keep placeholder
  payload += "\"soil_moisture\":" + String(soilPercent, 1) + ",";
  payload += "\"electrical_conductivity\":0.0"; // placeholder
  payload += "}";

  Serial.println("📤 Publishing:");
  Serial.println(payload);

  // --- Publish ---
  client.publish(mqtt_topic, payload.c_str());

  // delay(10000); // send every 5s

  Serial.println("Going to sleep now...");
  esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR);
  esp_deep_sleep_start();


}
