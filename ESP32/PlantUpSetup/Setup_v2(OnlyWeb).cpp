#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <SD.h>
#include <SPI.h>
#include <LittleFS.h>

// =============================
// ======= PIN DEFINITIONS =====
// =============================
#define SD_MISO 13
#define SD_MOSI 11
#define SD_SCK 12
#define SD_CS 10

// =============================
// ======= CONFIGURATION =======
// =============================
#define WIFI_CONFIG_FILE "/wifi.txt"

SPIClass spiSD(FSPI);
AsyncWebServer server(80);

String ssid, password;

// =============================
// ======= SD FUNCTIONS ========
// =============================
bool initSD()
{
  spiSD.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  return SD.begin(SD_CS, spiSD);
}

bool loadWiFiCredentials()
{
  if (!initSD())
  {
    Serial.println("[SD] Initialization failed!");
    return false;
  }

  File file = SD.open(WIFI_CONFIG_FILE);
  if (!file)
  {
    Serial.println("[SD] WiFi config not found.");
    return false;
  }

  ssid = file.readStringUntil('\n');
  password = file.readStringUntil('\n');
  file.close();
  ssid.trim();
  password.trim();

  if (ssid.isEmpty())
  {
    Serial.println("[SD] Empty WiFi credentials.");
    return false;
  }

  return true;
}

void saveWiFiCredentials(const String &newSsid, const String &newPass)
{
  if (!initSD())
  {
    Serial.println("[SD] SD init failed for saving!");
    return;
  }

  File file = SD.open(WIFI_CONFIG_FILE, FILE_WRITE);
  if (!file)
  {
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
String scanNetworks()
{
  Serial.println("[Scan] Starting Wi-Fi scan...");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(1000);

  int n = WiFi.scanNetworks(false, true);
  Serial.printf("[Scan] Found %d networks.\n", n);

  String options;
  if (n == 0)
  {
    options = "<option>No networks found</option>";
  }
  else
  {
    for (int i = 0; i < n; i++)
    {
      int rssi = WiFi.RSSI(i);
      if (rssi < -80)
        continue; // ⚡ skip weak networks

      String ssidFound = WiFi.SSID(i);

      // Signal level 1–4
      int bars = 1;
      if (rssi > -50)
        bars = 4;
      else if (rssi > -60)
        bars = 3;
      else if (rssi > -70)
        bars = 2;

      // small inline signal bars
      String barsHtml = "<div class='signal'>";
      for (int b = 0; b < 4; b++)
        barsHtml += "<div class='bar" + String(b < bars ? " active" : "") + "'></div>";
      barsHtml += "</div>";

      options += "<div class='dropdown-item' onclick=\"selectSSID('" + ssidFound + "')\">" +
                 ssidFound + barsHtml + "</div>";
    }
  }

  WiFi.disconnect(true);
  return options;
}

bool testWiFiConnection(const String &testSsid, const String &testPass)
{
  Serial.printf("[WiFi] Testing connection to '%s'...\n", testSsid.c_str());
  WiFi.mode(WIFI_STA);
  WiFi.begin(testSsid.c_str(), testPass.c_str());

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 8000)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("[WiFi] Connection test successful!");
    WiFi.disconnect(true);
    return true;
  }
  else
  {
    Serial.println("[WiFi] Connection test failed!");
    WiFi.disconnect(true);
    return false;
  }
}

void startAPMode()
{
  // 1️⃣ Scan networks first (STA mode)
  String networkOptions = scanNetworks();

  // 2️⃣ Now switch to AP mode
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1),
                    IPAddress(192, 168, 4, 1),
                    IPAddress(255, 255, 255, 0));
  WiFi.softAP("PlantBox_Setup", "plantup123");
  IPAddress IP = WiFi.softAPIP();
  Serial.printf("[AP] PlantBox_Setup started at http://%s/\n", IP.toString().c_str());

  // 3️⃣ Start the web server
  server.on("/", HTTP_GET, [networkOptions](AsyncWebServerRequest *request)
            {
  String html =
  "<!DOCTYPE html><html><head>"
  "<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'>"
  "<title>Plant Up! Wi-Fi Setup</title>"
  "<style>"
  "body{margin:0;padding:0;background:#fff;font-family:'Segoe UI',Roboto,sans-serif;"
  "display:flex;flex-direction:column;align-items:center;justify-content:center;min-height:100vh;color:#333;}"
  "img.logo{width:120px;margin-bottom:20px;animation:spin 1.2s ease-in-out 1;}"
  "@keyframes spin{0%{transform:rotate(0deg) scale(0.8);opacity:0;}50%{opacity:1;}100%{transform:rotate(360deg) scale(1);opacity:1;}}"
  ".card{background:#fafafa;border-radius:14px;padding:25px 20px;width:90%;max-width:340px;"
  "box-shadow:0 4px 12px rgba(0,0,0,0.1);text-align:center;position:relative;}"
  "h2{font-weight:600;margin:0 0 15px 0;display:flex;align-items:center;justify-content:center;gap:5px;}"
  ".dropdown{position:relative;text-align:left;margin-bottom:15px;}"
  ".dropdown-btn{width:100%;padding:12px 14px;border:1px solid #ccc;border-radius:8px;"
  "font-size:15px;background:#fff;cursor:pointer;display:flex;justify-content:space-between;align-items:center;box-sizing:border-box;}"
  ".dropdown-list{position:absolute;top:105%;left:0;width:100%;max-height:180px;overflow-y:auto;"
  "background:#fff;border:1px solid #ccc;border-radius:8px;display:none;z-index:10;"
  "box-shadow:0 6px 14px rgba(0,0,0,0.15);}"
  ".dropdown-item{padding:10px 14px;display:flex;justify-content:space-between;align-items:center;"
  "cursor:pointer;transition:background 0.2s;font-size:15px;}"
  ".dropdown-item:hover{background:#f1f1f1;}"
  ".signal{display:flex;gap:2px;margin-left:6px;}"
  ".bar{width:4px;height:8px;background:#e0e0e0;border-radius:1px;}"
  ".bar.active{background:linear-gradient(90deg,#329C9C,#4FBA74);}"
  ".password-field{position:relative;width:100%;margin-bottom:18px;display:flex;align-items:center;}"
  ".password-field input{width:100%;padding:12px 44px 12px 12px;border:1px solid #ccc;border-radius:8px;"
  "font-size:15px;box-sizing:border-box;outline:none;}"
  ".password-field input:focus{border-color:#4FBA74;box-shadow:0 0 0 2px rgba(79,186,116,0.2);}"
  ".eye-btn{position:absolute;right:12px;display:flex;align-items:center;justify-content:center;"
  "width:22px;height:22px;background:none;border:none;cursor:pointer;fill:#329C9C;}"
  ".eye-btn svg{width:22px;height:22px;}"
  ".btn{width:100%;padding:14px 0;border:none;border-radius:10px;color:white;font-weight:500;"
  "background:linear-gradient(90deg,#329C9C,#4FBA74);font-size:16px;cursor:pointer;transition:0.2s;}"
  ".btn:hover{opacity:0.9;}"
  "</style></head><body>"
  "<img src='/logo.png' class='logo' alt='PlantBox Logo'>"
  "<div class='card'>"
  "<h2>🌱 Connect your PlantBox</h2>"
  "<form action='/save' method='POST'>"
  "<div class='dropdown'>"
  "<div class='dropdown-btn' onclick='toggleList()' id='dropBtn'>Select Wi-Fi <span>▼</span></div>"
  "<div class='dropdown-list' id='list'>" + networkOptions + "</div>"
  "<input type='hidden' name='ssid' id='ssidField'>"
  "</div>"
  "<div class='password-field'>"
  "<input type='password' name='pass' id='passField' placeholder='Enter Wi-Fi password'>"
  "<button type='button' class='eye-btn' id='eyeBtn' onclick='togglePass()'>"
  "<svg id='eyeOpen' xmlns='http://www.w3.org/2000/svg' viewBox='0 0 576 512'><path d='M288 144a110.94 110.94 0 0 0-31.24 5 55.4 55.4 0 0 1 7.24 27 56 56 0 0 1-56 56 55.4 55.4 0 0 1-27-7.24A111.71 111.71 0 1 0 288 144zm284.52 97.4C518.29 135.59 410.93 64 288 64S57.68 135.64 3.48 241.41a32.35 32.35 0 0 0 0 29.19C57.71 376.41 165.07 448 288 448s230.32-71.64 284.52-177.41a32.35 32.35 0 0 0 0-29.19zM288 400c-98.65 0-189.09-55-237.93-144C98.91 167 189.34 112 288 112s189.09 55 237.93 144C477.1 345 386.66 400 288 400z'/></svg>"
  "<svg id='eyeClosed' style='display:none;' xmlns='http://www.w3.org/2000/svg' viewBox='0 0 640 512'><path d='M634 471L36 3.51A16 16 0 0 0 13.51 6l-10 12.49A16 16 0 0 0 6 41l598 467.49a16 16 0 0 0 22.49-2.49l10-12.49A16 16 0 0 0 634 471zM296.79 146.47l134.79 105.38C429.36 191.91 380.48 144 320 144a112.26 112.26 0 0 0-23.21 2.47zm46.42 219.07L208.42 260.16C210.65 320.09 259.53 368 320 368a113 113 0 0 0 23.21-2.46zM320 112c98.65 0 189.09 55 237.93 144a285.53 285.53 0 0 1-44 60.2l37.74 29.5a333.7 333.7 0 0 0 52.9-75.11 32.35 32.35 0 0 0 0-29.19C550.29 135.59 442.93 64 320 64c-36.7 0-71.71 7-104.63 18.81l46.41 36.29c18.94-4.3 38.34-7.1 58.22-7.1zm0 288c-98.65 0-189.08-55-237.93-144a285.47 285.47 0 0 1 44.05-60.19l-37.74-29.5a333.6 333.6 0 0 0-52.89 75.1 32.35 32.35 0 0 0 0 29.19C89.72 376.41 197.08 448 320 448c36.7 0 71.71-7.05 104.63-18.81l-46.41-36.28C359.28 397.2 339.89 400 320 400z'/></svg>"
  "</button>"
  "</div>"
  "<input type='submit' class='btn' value='Start leveling'>"
  "</form></div>"
  "<script>"
  "function toggleList(){var l=document.getElementById('list');"
  "l.style.display=(l.style.display==='block')?'none':'block';}"
  "function selectSSID(name){document.getElementById('ssidField').value=name;"
  "document.getElementById('dropBtn').innerHTML=name+' <span>▼</span>';"
  "document.getElementById('list').style.display='none';}"
  "function togglePass(){var f=document.getElementById('passField');"
  "var open=document.getElementById('eyeOpen');var closed=document.getElementById('eyeClosed');"
  "if(f.type==='password'){f.type='text';open.style.display='none';closed.style.display='block';}"
  "else{f.type='password';open.style.display='block';closed.style.display='none';}}"
  "</script></body></html>";
  request->send(200, "text/html", html); });

  server.on("/save", HTTP_POST, [](AsyncWebServerRequest *request)
            {
    String newSsid, newPass;
    if (request->hasParam("ssid", true))
      newSsid = request->getParam("ssid", true)->value();
    if (request->hasParam("pass", true))
      newPass = request->getParam("pass", true)->value();

    if (newSsid.isEmpty()) {
      request->send(400, "text/plain", "SSID cannot be empty!");
      return;
    }

    if (testWiFiConnection(newSsid, newPass)) {
      saveWiFiCredentials(newSsid, newPass);
      request->send(200, "text/html",
                    "<html><body><h3>✅ Wi-Fi Connected and Saved! Rebooting…</h3></body></html>");
      delay(3000);
      ESP.restart();
    } else {
      request->send(200, "text/html",
                    "<html><body><h3>❌ Wrong password or network unreachable.<br>"
                    "Please try again.</h3></body></html>");
    } });
  server.serveStatic("/logo.png", LittleFS, "/logo.png");

  server.begin();
  Serial.println("[AP] Async Web Server running on port 80.");
}

// =============================
// ========== SETUP ============
// =============================
void setup()
{
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n=== Plant Up! Wi-Fi Provisioning (Async, Port 80) ===");
  // 🔹 Mount LittleFS for logo and other static assets
  if (!LittleFS.begin())
  {
    Serial.println("[LittleFS] Mount failed! Logo won't load.");
  }
  else
  {
    Serial.println("[LittleFS] Mounted successfully.");
  }

  if (!loadWiFiCredentials())
  {
    Serial.println("[Setup] No credentials found → starting AP mode.");
    startAPMode();
  }
  else
  {
    Serial.println("[Setup] Credentials loaded from SD:");
    Serial.printf("SSID: %s\n", ssid.c_str());
    Serial.printf("Password: %s\n", password.c_str());

    Serial.printf("[WiFi] Connecting to %s...\n", ssid.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), password.c_str());

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 10000)
    {
      delay(500);
      Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
    {
      Serial.println("[WiFi] Connected successfully!");
      Serial.print("[WiFi] IP address: ");
      Serial.println(WiFi.localIP());
    }
    else
    {
      Serial.println("[WiFi] Connection failed → starting AP mode again.");
      startAPMode();
    }
  }
}

// =============================
// =========== LOOP ============
// =============================
void loop()
{
  // AsyncWebServer runs in background
}
