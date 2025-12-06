#include "WebPortal.h"

void WebPortal::begin(WiFiManager *wifiMgr)
{
    if (!wifiMgr)
        return;

    Serial.println("[WebPortal] Starting AP provisioning portal...");

    // scan networks first
    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true);
    delay(1000);
    int n = WiFi.scanNetworks(false, true);

    String networkOptions;
    for (int i = 0; i < n; i++)
    {
        int rssi = WiFi.RSSI(i);
        if (rssi < -80)
            continue;

        String ssidFound = WiFi.SSID(i);
        int bars = 1;
        if (rssi > -50)
            bars = 4;
        else if (rssi > -60)
            bars = 3;
        else if (rssi > -70)
            bars = 2;

        String barsHtml = "<div class='signal'>";
        for (int b = 0; b < 4; b++)
            barsHtml += "<div class='bar" + String(b < bars ? " active" : "") + "'></div>";
        barsHtml += "</div>";

        networkOptions += "<div class='dropdown-item' onclick=\"selectSSID('" + ssidFound + "')\">" +
                          ssidFound + barsHtml + "</div>";
    }

    // switch to AP mode
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1),
                      IPAddress(192, 168, 4, 1),
                      IPAddress(255, 255, 255, 0));
    WiFi.softAP("PlantBox_Setup", "plantup123");

    IPAddress IP = WiFi.softAPIP();
    Serial.printf("[AP] PlantBox_Setup started at http://%s/\n", IP.toString().c_str());

    // root route (full original HTML/CSS from your script)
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
    "<svg id='eyeOpen' xmlns='http://www.w3.org/2000/svg' viewBox='0 0 576 512'><path d='M288 144a110.94 110.94 0 0 0-31.24 5 ...'/></svg>"
    "<svg id='eyeClosed' style='display:none;' xmlns='http://www.w3.org/2000/svg' viewBox='0 0 640 512'><path d='M634 471L36 ...'/></svg>"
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

    // save route
    server.on("/save", HTTP_POST, [wifiMgr](AsyncWebServerRequest *request)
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

    if (wifiMgr->testConnection(newSsid, newPass)) {
      wifiMgr->saveCredentials(newSsid, newPass);
      request->send(200, "text/html", "<html><body><h3>✅ Connected and saved! Rebooting…</h3></body></html>");
      delay(3000);
      ESP.restart();
    } else {
      request->send(200, "text/html", "<html><body><h3>❌ Wrong password or unreachable network.</h3></body></html>");
    } });

    // serve logo
    server.serveStatic("/logo.png", LittleFS, "/logo.png");
    server.begin();

    Serial.println("[WebPortal] Async Web Server running on port 80.");
}
