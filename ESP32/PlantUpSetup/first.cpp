#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <SD.h>
#include <SPI.h>

// =============================
// ======= PIN DEFINITIONS =====
// =============================
#define SD_MISO 13
#define SD_MOSI 11
#define SD_SCK  12
#define SD_CS   10

// =============================
// ======= CONFIGURATION =======
// =============================
#define WIFI_CONFIG_FILE "/wifi.txt"

SPIClass spiSD(FSPI);
AsyncWebServer server(80); // async server on port 8080

String ssid, password;

// =============================
// ======= SD FUNCTIONS ========
// =============================
bool initSD() {
  spiSD.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  return SD.begin(SD_CS, spiSD);
}

bool loadWiFiCredentials() {
  if (!initSD()) {
    Serial.println("[SD] Initialization failed!");
    return false;
  }

  File file = SD.open(WIFI_CONFIG_FILE);
  if (!file) {
    Serial.println("[SD] WiFi config not found.");
    return false;
  }

  ssid = file.readStringUntil('\n');
  password = file.readStringUntil('\n');
  file.close();
  ssid.trim();
  password.trim();

  if (ssid.isEmpty() || password.isEmpty()) {
    Serial.println("[SD] Empty WiFi credentials.");
    return false;
  }

  return true;
}

void saveWiFiCredentials(const String& newSsid, const String& newPass) {
  if (!initSD()) {
    Serial.println("[SD] SD init failed for saving!");
    return;
  }

  File file = SD.open(WIFI_CONFIG_FILE, FILE_WRITE);
  if (!file) {
    Serial.println("[SD] Failed to open WiFi config for writing!");
    return;
  }

  file.println(newSsid);
  file.println(newPass);
  file.close();
  Serial.println("[SD] WiFi credentials saved.");
}

// =============================
// ======= WIFI FUNCTIONS ======
// =============================
String generateNetworkOptions() {
  Serial.println("[AP] Scanning for networks...");
  int n = WiFi.scanNetworks();  // 10 s timeout
  String options;
  for (int i = 0; i < n; i++) {
    options += "<option value='" + WiFi.SSID(i) + "'>" + WiFi.SSID(i) + " (" +
               String(WiFi.RSSI(i)) + " dBm)</option>";
  }
  if (n == 0) options = "<option>No networks found</option>";
  return options;
}

void startAPMode() {
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IPAddress(192,168,4,1),
                    IPAddress(192,168,4,1),
                    IPAddress(255,255,255,0));
  WiFi.softAP("PlantBox_Setup", "plantup123");
  IPAddress IP = WiFi.softAPIP();
  Serial.printf("[AP] PlantBox_Setup started at %s\n", IP.toString().c_str());

  String networkOptions = generateNetworkOptions();

  // --- Root route (HTML form) ---
  server.on("/", HTTP_GET, [networkOptions](AsyncWebServerRequest *request){
    String html =
      "<html><head><title>Plant Up! Wi-Fi Setup</title>"
      "<style>body{background:white;font-family:sans-serif;text-align:center}"
      "form{margin-top:20px}"
      "img{width:180px;margin-top:20px}</style></head><body>"
      "<h2>🌱 Connect your PlantBox</h2>"
      "<form action='/save' method='POST'>"
      "Select Wi-Fi:<br><select name='ssid'>" + networkOptions + "</select><br><br>"
      "Password:<br><input type='password' name='pass'><br><br>"
      "<input type='submit' value='Save & Restart'>"
      "</form></body></html>";
    request->send(200, "text/html", html);
  });

  // --- Save credentials ---
  server.on("/save", HTTP_POST, [](AsyncWebServerRequest *request){
    String newSsid, newPass;

    if (request->hasParam("ssid", true)) {
      newSsid = request->getParam("ssid", true)->value();
    }
    if (request->hasParam("pass", true)) {
      newPass = request->getParam("pass", true)->value();
    }

    if (newSsid.isEmpty()) {
      request->send(400, "text/plain", "SSID cannot be empty!");
      return;
    }

    saveWiFiCredentials(newSsid, newPass);
    request->send(200, "text/html",
                  "<html><body><h3>✅ Saved! Rebooting…</h3></body></html>");
    delay(3000);
    ESP.restart();
  });

  server.begin();
  Serial.println("[AP] Async web server started.");
}

// =============================
// ========== SETUP ============
// =============================
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n=== Plant Up! Wi-Fi Provisioning (Async) ===");

  if (!loadWiFiCredentials()) {
    Serial.println("[Setup] No credentials found — starting AP mode.");
    startAPMode();
  } else {
    Serial.println("[Setup] Credentials loaded from SD:");
    Serial.printf("SSID: %s\n", ssid.c_str());
    Serial.printf("Password: %s\n", password.c_str());
  }
}

// =============================
// =========== LOOP ============
// =============================
void loop() {
  // AsyncWebServer runs independently — nothing needed here
}
