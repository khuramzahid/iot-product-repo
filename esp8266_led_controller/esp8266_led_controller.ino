/*
 * ============================================================
 *  ESP8266 LED Controller — Iteration 8
 *  Device Provisioning + Multi-User Platform
 * ============================================================
 *
 *  Board:     ESP-12E / NodeMCU ESP8266
 *  Framework: Arduino
 *
 *  Architecture (Dual-Mode):
 *
 *    SETUP MODE (first boot / after factory reset):
 *
 *      Phone / Laptop
 *            │
 *            │ Connects to ESP8266-Setup AP
 *            │
 *      ESP8266 (Access Point + Captive Portal)
 *            │
 *            │ User selects home Wi-Fi + enters password
 *            │
 *      Saves to EEPROM → Restarts
 *
 *    NORMAL MODE (credentials saved):
 *
 *      HTML Client (browser on computer)
 *            │
 *            │ WebSocket via mDNS hostname
 *            │ ws://iot-led.local:81
 *            │
 *      Home Wi-Fi Router
 *            │
 *            │
 *      ESP8266 (Station Mode + mDNS + OTA)
 *
 *  What this sketch does:
 *    1. Reads Wi-Fi credentials from EEPROM on boot
 *    2. If credentials exist → connects to home Wi-Fi (Normal Mode)
 *    3. If no credentials  → starts Access Point + Captive Portal (Setup Mode)
 *    4. In Normal Mode: runs WebSocket server for real-time LED control
 *    5. Advertises hostname via mDNS so clients use "iot-led.local"
 *    6. Provides factory reset via HTTP endpoint, BOOT button, or RESET button
 *    7. Accepts OTA firmware uploads via HTTP POST /update
 *    8. Reports firmware version and device info via GET /device-info
 *
 *  What changed from Iteration 4:
 *    • Added OTA firmware update via HTTP POST /update endpoint
 *    • Added firmware version constant (FIRMWARE_VERSION)
 *    • Added GET /device-info endpoint for version reporting
 *    • WebSocket connections close gracefully during OTA
 *    • LED commands are blocked while OTA is in progress
 *    • Added build.sh script for compiling firmware binaries
 *
 *  How to build the firmware binary:
 *    Option A — Using the build script (recommended):
 *      1. Install arduino-cli (see build.sh for instructions)
 *      2. Run: ./build.sh
 *      3. Binary is at: build/esp8266_led_controller.ino.bin
 *
 *    Option B — Using the Arduino IDE:
 *      1. Open this sketch in Arduino IDE
 *      2. Select Board: NodeMCU 1.0 (ESP-12E Module)
 *      3. Sketch → Export Compiled Binary
 *      4. The .bin file appears in the sketch folder
 *
 *  How to upload firmware via OTA (after first USB flash):
 *    1. Build the firmware binary (see above)
 *    2. Open client/index.html in your browser
 *    3. Scroll down to "Firmware Update" section
 *    4. Click "Choose Firmware" and select the .bin file
 *    5. Click "Upload Firmware"
 *    6. Watch the progress bar — the device will reboot automatically
 *    7. The HTML client will reconnect and show the new version
 *
 *  How to upload firmware via USB (first time only):
 *    Option A — Using the build script:
 *      ./build.sh --upload
 *      ./build.sh --upload --port /dev/ttyUSB0
 *
 *    Option B — Using the Arduino IDE:
 *      1. Select the correct port under Tools → Port
 *      2. Click Upload (→ arrow button)
 *
 *  How to test:
 *    1. Upload this sketch to your NodeMCU (USB for first time)
 *    2. Open Serial Monitor (115200 baud)
 *    3. On first boot, you'll see "Provisioning Mode" in Serial
 *    4. On your phone/laptop, connect to Wi-Fi: "ESP8266-Setup" (password: 12345678)
 *    5. A captive portal page should appear automatically
 *       (if not, open http://192.168.4.1 in your browser)
 *    6. Select your home Wi-Fi from the dropdown and enter the password
 *    7. The ESP will connect, display the hostname, and restart
 *    8. Open client/index.html — it connects via iot-led.local automatically
 *    9. Click ON/OFF and watch all windows update in real time
 *   10. Try an OTA update using the Firmware Update section
 *
 *  How to factory reset:
 *    • Method 1: Press the physical RESET button on the board
 *    • Method 2: Hold the BOOT/FLASH button for 3 seconds during power-on
 *    • Method 3: Click "Factory Reset" in the HTML client
 *    After any reset, the ESP enters Setup Mode again.
 *
 *  Required Libraries:
 *    • ESP8266WiFi        (built-in with ESP8266 board package)
 *    • ESP8266WebServer   (built-in with ESP8266 board package)
 *    • ESP8266mDNS        (built-in with ESP8266 board package)
 *    • EEPROM             (built-in with ESP8266 board package)
 *    • DNSServer          (built-in with ESP8266 board package)
 *    • Updater            (built-in with ESP8266 board package)
 *    • WebSocketsServer   (install "WebSockets" by Markus Sattler
 *                          from Arduino Library Manager)
 *
 *  Note: The NodeMCU onboard LED is "active LOW":
 *    • digitalWrite(LED, LOW)  → LED turns ON
 *    • digitalWrite(LED, HIGH) → LED turns OFF
 *
 * ============================================================
 */

// ── Includes ────────────────────────────────────────────────
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>        // mDNS for hostname advertisement
#include <EEPROM.h>
#include <DNSServer.h>
#include <WebSocketsServer.h>
#include <PubSubClient.h>       // MQTT client
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include <ESP8266httpUpdate.h>


// ── Constants & Configuration ───────────────────────────────
const char* FIRMWARE_VERSION = "1.0.0";   // Bump this on each release
const char* AP_SSID      = "ESP8266-Setup";
const char* AP_PASSWORD  = "12345678";
const char* MDNS_HOSTNAME = "iot-led";    // Advertised as iot-led.local
const char* BACKEND_SERVER_IP = "192.168.18.91"; // IMPORTANT: Change this to your backend machine's IP
const uint16_t BACKEND_SERVER_PORT = 8080;

#define LED_PIN          LED_BUILTIN  // GPIO 2 on NodeMCU
#define RESET_BUTTON_PIN 0            // GPIO 0 on NodeMCU (FLASH/BOOT button)
#define RESET_HOLD_MS    3000         // 3 seconds hold to factory reset
#define WIFI_TIMEOUT_MS  20000        // 20 seconds connection timeout

// EEPROM Layout
#define EEPROM_SIZE      256
#define EEPROM_MAGIC     0xAA
#define ADDR_MAGIC       0
#define ADDR_SSID        1            // 32 bytes max
#define ADDR_PASS        33           // 64 bytes max
#define EEPROM_DEVID_MAGIC 0xBB
#define ADDR_DEVID_MAGIC 97
#define ADDR_DEVID       98           // 16 bytes for Device ID (e.g. DEVICE-000381)

// ── Global Variables ────────────────────────────────────────
enum DeviceMode { MODE_SETUP, MODE_NORMAL };
DeviceMode currentMode = MODE_NORMAL;

bool ledState = false;       // false = OFF, true = ON
bool pendingRestart = false; // Flag to restart gracefully in loop()
bool otaInProgress = false;  // True during OTA — blocks LED commands

DNSServer dnsServer;
ESP8266WebServer httpServer(80);
WebSocketsServer webSocket = WebSocketsServer(81);

#include <WiFiClientSecure.h>

WiFiClientSecure wifiClient;
WiFiClient wifiClientHttp;
PubSubClient mqttClient(wifiClient);
String deviceId = "";
String mqttCommandTopic = "";
String mqttStateTopic = "";
String mqttUpdateTopic = "";
String mdnsHostname = "iot-led";  // Derived from Device ID after provisioning

String mqttHost = "";
uint16_t mqttPort = 0;
String mqttUser = "";
String mqttPassword = "";
String firmwareDownloadUrl = "";

unsigned long lastMQTTReconnectAttempt = 0;

String storedSSID = "";
String storedPass = "";

// ── Captive Portal HTML ─────────────────────────────────────
const char PROGMEM PROVISIONING_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP8266 Setup</title>
  <style>
    *,*::before,*::after{box-sizing:border-box;margin:0;padding:0}
    body{font-family:'Segoe UI',system-ui,sans-serif;background:linear-gradient(135deg,#0f0c29,#302b63,#24243e);color:#e0e0e0;display:flex;align-items:center;justify-content:center;min-height:100vh;padding:20px}
    .card{background:rgba(255,255,255,0.06);backdrop-filter:blur(12px);border:1px solid rgba(255,255,255,0.1);border-radius:24px;padding:40px 36px;width:100%;max-width:380px;box-shadow:0 8px 32px rgba(0,0,0,0.4)}
    h1{font-size:1.6rem;margin-bottom:8px;background:linear-gradient(90deg,#00d2ff,#7b2ff7);-webkit-background-clip:text;-webkit-text-fill-color:transparent}
    p{font-size:0.85rem;color:#aaa;margin-bottom:24px}
    .form-group{margin-bottom:20px;text-align:left}
    label{display:block;font-size:0.8rem;margin-bottom:8px;color:#ccc;text-transform:uppercase;letter-spacing:1px}
    select,input{width:100%;padding:12px;border-radius:12px;border:1px solid rgba(255,255,255,0.2);background:rgba(0,0,0,0.2);color:#fff;font-size:1rem;outline:none;transition:border-color 0.3s}
    select:focus,input:focus{border-color:#00d2ff}
    option{background:#24243e;color:#fff}
    .btn{width:100%;padding:14px;border:none;border-radius:12px;background:linear-gradient(135deg,#00b894,#00cec9);color:#fff;font-size:1rem;font-weight:600;cursor:pointer;transition:transform 0.15s,box-shadow 0.25s}
    .btn:hover{box-shadow:0 6px 20px rgba(0,184,148,0.4)}
    .btn:active{transform:scale(0.98)}
    .btn-refresh{background:rgba(255,255,255,0.1);margin-top:12px;padding:10px}
    .hidden{display:none}
  </style>
</head>
<body>
  <div class="card" id="mainCard">
    <h1>Device Setup</h1>
    <p>Connect your ESP8266 to your home Wi-Fi network.</p>
    
    <div id="loading" style="text-align:center;margin-bottom:20px;">Scanning networks...</div>
    
    <form id="setupForm" action="/save" method="POST" class="hidden">
      <div class="form-group">
        <label>Select Wi-Fi Network</label>
        <select id="ssid" name="ssid" required>
          <option value="" disabled selected>Select a network...</option>
        </select>
        <button type="button" class="btn btn-refresh" onclick="fetchNetworks()">↻ Refresh List</button>
      </div>
      <div class="form-group">
        <label>Password</label>
        <input type="password" name="password" placeholder="Leave blank if open">
      </div>
      <button type="submit" class="btn">Connect & Save</button>
    </form>
  </div>

  <script>
    function fetchNetworks() {
      document.getElementById('loading').classList.remove('hidden');
      document.getElementById('setupForm').classList.add('hidden');
      fetch('/scan').then(r => r.json()).then(networks => {
        const select = document.getElementById('ssid');
        select.innerHTML = '<option value="" disabled selected>Select a network...</option>';
        networks.forEach(n => {
          let opt = document.createElement('option');
          opt.value = n.ssid;
          opt.textContent = `${n.ssid} (${n.rssi} dBm)`;
          select.appendChild(opt);
        });
        document.getElementById('loading').classList.add('hidden');
        document.getElementById('setupForm').classList.remove('hidden');
      }).catch(e => {
        document.getElementById('loading').textContent = 'Failed to scan networks.';
      });
    }
    window.onload = fetchNetworks;
  </script>
</body>
</html>
)rawliteral";


// ╔══════════════════════════════════════════════════════════╗
// ║                  EEPROM STORAGE FUNCTIONS                  ║
// ╚══════════════════════════════════════════════════════════╝

// ── loadCredentials() ───────────────────────────────────────
bool loadCredentials() {
  EEPROM.begin(EEPROM_SIZE);
  uint8_t magic = EEPROM.read(ADDR_MAGIC);

  if (magic != EEPROM_MAGIC) {
    Serial.println("[EEPROM] No valid credentials found (Magic marker missing).");
    return false;
  }

  char ssidBuf[33];
  char passBuf[65];

  for (int i = 0; i < 32; i++) ssidBuf[i] = EEPROM.read(ADDR_SSID + i);
  ssidBuf[32] = '\0';

  for (int i = 0; i < 64; i++) passBuf[i] = EEPROM.read(ADDR_PASS + i);
  passBuf[64] = '\0';

  storedSSID = String(ssidBuf);
  storedPass = String(passBuf);

  Serial.println("[EEPROM] Credentials loaded.");
  return true;
}

// ── saveCredentials() ───────────────────────────────────────
void saveCredentials(String ssid, String pass) {
  EEPROM.begin(EEPROM_SIZE);
  
  EEPROM.write(ADDR_MAGIC, EEPROM_MAGIC);
  
  for (int i = 0; i < 32; i++) {
    EEPROM.write(ADDR_SSID + i, (i < ssid.length()) ? ssid[i] : '\0');
  }
  
  for (int i = 0; i < 64; i++) {
    EEPROM.write(ADDR_PASS + i, (i < pass.length()) ? pass[i] : '\0');
  }
  
  EEPROM.commit();
  Serial.println("[EEPROM] Credentials saved.");
}

// ── clearCredentials() ──────────────────────────────────────
void clearCredentials() {
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.write(ADDR_MAGIC, 0x00);
  EEPROM.commit();
  Serial.println("[EEPROM] Credentials cleared.");
}

// ── loadDeviceId() ──────────────────────────────────────────
bool loadDeviceId() {
  EEPROM.begin(EEPROM_SIZE);
  uint8_t magic = EEPROM.read(ADDR_DEVID_MAGIC);
  if (magic != EEPROM_DEVID_MAGIC) {
    Serial.println("[EEPROM] No Device ID found.");
    return false;
  }
  char devIdBuf[17];
  for (int i = 0; i < 16; i++) devIdBuf[i] = EEPROM.read(ADDR_DEVID + i);
  devIdBuf[16] = '\0';
  deviceId = String(devIdBuf);
  deviceId.trim();
  Serial.println("[EEPROM] Device ID found: " + deviceId);
  return deviceId.length() > 0;
}

// ── saveDeviceId() ──────────────────────────────────────────
void saveDeviceId(String id) {
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.write(ADDR_DEVID_MAGIC, EEPROM_DEVID_MAGIC);
  for (int i = 0; i < 16; i++) {
    EEPROM.write(ADDR_DEVID + i, (i < (int)id.length()) ? id[i] : '\0');
  }
  EEPROM.commit();
  Serial.println("[EEPROM] Device ID saved: " + id);
}

// ── setupDeviceTopics() ─────────────────────────────────────
void setupDeviceTopics() {
  mqttCommandTopic = "iot/" + deviceId + "/command";
  mqttStateTopic = "iot/" + deviceId + "/state";
  mqttUpdateTopic = "iot/" + deviceId + "/update";
  String numPart = deviceId.substring(deviceId.indexOf('-') + 1);
  while (numPart.length() > 1 && numPart.startsWith("0")) {
    numPart = numPart.substring(1);
  }
  mdnsHostname = "device" + numPart;
  Serial.println("[DEVICE] Topics configured:");
  Serial.println("  Command: " + mqttCommandTopic);
  Serial.println("  State:   " + mqttStateTopic);
  Serial.println("  Update:  " + mqttUpdateTopic);
  Serial.println("  Hostname: " + mdnsHostname + ".local");
}

// ── provisionDevice() ──────────────────────────────────────
bool provisionDevice() {
  Serial.println("\n========================================");
  Serial.println("  Device Provisioning");
  Serial.println("========================================");
  Serial.println("  Requesting Device ID from server...");
  String url = "http://" + String(BACKEND_SERVER_IP) + ":" + String(BACKEND_SERVER_PORT) + "/devices/provision";
  Serial.println("  URL: " + url);
  const int maxRetries = 5;
  for (int attempt = 1; attempt <= maxRetries; attempt++) {
    Serial.printf("  Attempt %d of %d...\n", attempt, maxRetries);
    HTTPClient http;
    http.begin(wifiClientHttp, url);
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(10000);
    int httpCode = http.POST("{}");
    if (httpCode == HTTP_CODE_OK || httpCode == 201) {
      String payload = http.getString();
      Serial.println("  Response: " + payload);
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, payload);
      if (error) {
        Serial.print("  JSON parse failed: ");
        Serial.println(error.f_str());
        http.end();
        return false;
      }
      deviceId = doc["deviceId"].as<String>();
      Serial.println("  Provisioned: " + deviceId);
      Serial.println("  Saving to EEPROM...");
      saveDeviceId(deviceId);
      http.end();
      Serial.println("========================================\n");
      return true;
    } else {
      Serial.printf("  Failed, HTTP code: %d\n", httpCode);
      http.end();
      if (attempt < maxRetries) {
        Serial.printf("  Retrying in %d seconds...\n", attempt * 2);
        delay(attempt * 2000);
      }
    }
  }
  Serial.println("  Provisioning failed after all retries.");
  Serial.println("========================================\n");
  return false;
}


// ╔══════════════════════════════════════════════════════════╗
// ║                 SETUP MODE (PROVISIONING)                ║
// ╚══════════════════════════════════════════════════════════╝


void handleProvisioningPage() {
  httpServer.send_P(200, "text/html", PROVISIONING_HTML);
}

void scanAvailableNetworks() {
  int n = WiFi.scanNetworks();
  String json = "[";
  for (int i = 0; i < n; i++) {
    if (i > 0) json += ",";
    json += "{\"ssid\":\"" + WiFi.SSID(i) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
  }
  json += "]";
  httpServer.send(200, "application/json", json);
}

void handleProvisionRequest() {
  if (!httpServer.hasArg("ssid")) {
    httpServer.send(400, "text/plain", "Missing SSID");
    return;
  }

  String ssid = httpServer.arg("ssid");
  String pass = httpServer.hasArg("password") ? httpServer.arg("password") : "";

  Serial.println("\n[SETUP] Received credentials.");
  Serial.print("  SSID: ");
  Serial.println(ssid);

  // Attempt connection while keeping AP alive so the browser
  // stays connected and can receive the response.
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());

  unsigned long startAttempt = millis();
  bool connected = false;
  
  Serial.print("[SETUP] Connecting");
  while (millis() - startAttempt < WIFI_TIMEOUT_MS) {
    if (WiFi.status() == WL_CONNECTED) {
      connected = true;
      break;
    }
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (connected) {
    Serial.println("[SETUP] Connection successful!");
    Serial.print("  Assigned IP: ");
    Serial.println(WiFi.localIP());
    
    saveCredentials(ssid, pass);

    // Build the mDNS hostname string for display
    String hostnameStr = mdnsHostname + ".local";
    if (mdnsHostname == "iot-led") hostnameStr = String(MDNS_HOSTNAME) + ".local"; // fallback

    // Device ID display text
    String devIdDisplay = deviceId.length() > 0 ? deviceId : "Pending";

    // Send success response with Device ID, hostname AND IP address
    String html = "<!DOCTYPE html><html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
      "<style>body{background:linear-gradient(135deg,#0f0c29,#302b63,#24243e);color:#fff;font-family:'Segoe UI',system-ui,sans-serif;text-align:center;padding:50px;min-height:100vh;display:flex;align-items:center;justify-content:center;}"
      ".card{background:rgba(255,255,255,0.06);backdrop-filter:blur(12px);border:1px solid rgba(255,255,255,0.1);border-radius:24px;padding:40px;max-width:420px;width:100%;}"
      "h2{color:#00b894;margin-bottom:16px;}p{color:#ccc;margin-bottom:12px;}"
      ".devid{font-size:1.6rem;font-weight:700;color:#ffd700;margin:12px 0;letter-spacing:2px;font-family:'Courier New',monospace;}"
      ".hostname{font-size:1.4rem;font-weight:700;color:#00d2ff;margin:12px 0;letter-spacing:1px;}"
      ".ip{font-size:1.1rem;font-weight:600;color:#aaa;margin:8px 0;}"
      ".label{font-size:0.75rem;text-transform:uppercase;letter-spacing:2px;color:#888;margin-top:16px;}"
      ".hint{font-size:0.78rem;color:#888;margin-top:20px;line-height:1.5;}</style></head>"
      "<body><div class=\"card\"><h2>Device Provisioned Successfully</h2>"
      "<p class=\"label\">Device ID</p><p class=\"devid\">" + devIdDisplay + "</p>"
      "<p class=\"label\">Hostname</p><p class=\"hostname\">" + hostnameStr + "</p>"
      "<p class=\"label\">IP Address</p><p class=\"ip\">" + WiFi.localIP().toString() + "</p>"
      "<p class=\"hint\">Use the Device ID above to claim this device in the app.<br>"
      "Device will restart in a few seconds.</p>"
      "</div></body></html>";
    httpServer.send(200, "text/html", html);

    pendingRestart = true;
  } else {
    Serial.println("[SETUP] Connection failed.");
    WiFi.disconnect();
    WiFi.mode(WIFI_AP);

    // Send failure response
    String html = "<!DOCTYPE html><html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
      "<style>body{background:linear-gradient(135deg,#0f0c29,#302b63,#24243e);color:#fff;font-family:'Segoe UI',system-ui,sans-serif;text-align:center;padding:50px;min-height:100vh;display:flex;align-items:center;justify-content:center;}"
      ".card{background:rgba(255,255,255,0.06);backdrop-filter:blur(12px);border:1px solid rgba(255,255,255,0.1);border-radius:24px;padding:40px;max-width:380px;width:100%;}"
      "h2{color:#e17055;margin-bottom:16px;}a{color:#00d2ff;text-decoration:none;}</style></head>"
      "<body><div class=\"card\"><h2>Connection Failed</h2>"
      "<p>Please verify the password and try again.</p>"
      "<p><a href=\"/\">&#8592; Go Back</a></p>"
      "</div></body></html>";
    httpServer.send(200, "text/html", html);
  }
}

void handleNotFound() {
  // Redirect to captive portal
  httpServer.sendHeader("Location", "http://192.168.4.1/", true);
  httpServer.send(302, "text/plain", "");
}

void startProvisioningMode() {
  currentMode = MODE_SETUP;
  Serial.println("\n========================================");
  Serial.println("  Provisioning Mode");
  Serial.println("========================================");
  Serial.println("  Starting Access Point...");
  
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  
  Serial.print("  SSID: ");
  Serial.println(AP_SSID);
  Serial.print("  Portal: http://");
  Serial.println(WiFi.softAPIP());
  
  // Start DNS Server for captive portal (redirect all domains to ESP IP)
  dnsServer.start(53, "*", WiFi.softAPIP());

  // Start HTTP Server routes
  httpServer.on("/", HTTP_GET, handleProvisioningPage);
  httpServer.on("/scan", HTTP_GET, scanAvailableNetworks);
  httpServer.on("/save", HTTP_POST, handleProvisionRequest);
  httpServer.onNotFound(handleNotFound);
  httpServer.begin();
  
  Serial.println("========================================\n");
}


// ╔══════════════════════════════════════════════════════════╗
// ║                 NORMAL MODE (WEBSOCKET)                  ║
// ╚══════════════════════════════════════════════════════════╝

bool connectToStoredWiFi() {
  Serial.println("\n========================================");
  Serial.println("  Connecting to Wi-Fi...");
  Serial.println("========================================");
  Serial.print("  SSID: ");
  Serial.println(storedSSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(storedSSID.c_str(), storedPass.c_str());

  unsigned long startAttempt = millis();
  Serial.print("  ");
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < WIFI_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n\n  ✓ Connected to WiFi!");
    return true;
  } else {
    Serial.println("\n\n  ✗ Failed to connect.");
    Serial.println("========================================\n");
    return false;
  }
}


// ── startMDNS() ─────────────────────────────────────────────
// Initializes mDNS (Multicast DNS) so the device is reachable
// at "iot-led.local" instead of requiring a numeric IP address.
//
// mDNS works by broadcasting the hostname on the local network.
// Any device that supports mDNS (most modern OS's) can then
// resolve "iot-led.local" to the ESP8266's IP automatically.
//
// If mDNS fails to start, we print an error but continue
// running — the HTTP and WebSocket servers still work via IP.
bool startMDNS() {
  Serial.println("[mDNS] Starting mDNS...");
  const char* hostname = mdnsHostname.c_str();

  if (MDNS.begin(hostname)) {
    Serial.println("[mDNS] mDNS started successfully.");
    Serial.print("[mDNS] Hostname: ");
    Serial.print(hostname);
    Serial.println(".local");
    return true;
  } else {
    Serial.println("[mDNS] ERROR: Failed to start mDNS.");
    return false;
  }
}


// ── printNetworkInfo() ──────────────────────────────────────
// Prints a summary of all network information to Serial.
// Called once after Wi-Fi connection and mDNS initialization.
void printNetworkInfo() {
  Serial.println("\n========================================");
  Serial.println("  Network Information");
  Serial.println("========================================");
  Serial.print("  Device ID:  ");
  Serial.println(deviceId);
  Serial.print("  SSID:       ");
  Serial.println(WiFi.SSID());
  Serial.print("  IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.print("  Hostname:   ");
  Serial.print(mdnsHostname);
  Serial.println(".local");
  Serial.println("========================================\n");
}

// ── LED & MQTT Functions ────────────────────────────────────
void publishLedState() {
  String stateMsg = ledState ? "LED_STATE:ON" : "LED_STATE:OFF";
  // 1. Broadcast via WebSocket
  webSocket.broadcastTXT(stateMsg);
  
  // 2. Publish via MQTT
  if (mqttClient.connected()) {
    String payload = ledState ? "ON" : "OFF";
    mqttClient.publish(mqttStateTopic.c_str(), payload.c_str());
    Serial.println("[MQTT] Publishing state:");
    Serial.println("Topic: " + mqttStateTopic);
    Serial.println("Payload: " + payload);
  }
}

void processLedCommand(String command, String source) {
  Serial.print("[COMMAND] Received ");
  Serial.print(command);
  Serial.print(" via ");
  Serial.println(source);
  
  if (command == "LED_ON" || command == "ON") {
    ledState = true;
  } else if (command == "LED_OFF" || command == "OFF") {
    ledState = false;
  } else {
    return;
  }
  
  digitalWrite(LED_PIN, ledState ? LOW : HIGH);
  
  publishLedState();
}

void handleMQTTMessage(char* topic, byte* payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  
  Serial.println("[MQTT] Received on topic: " + String(topic));
  Serial.println("[MQTT] Payload: " + message);
  
  if (String(topic) == mqttCommandTopic) {
    if (!otaInProgress) {
      processLedCommand(message, "MQTT");
    } else {
      Serial.println("[MQTT] Command rejected — OTA update in progress");
    }
  } else if (String(topic) == mqttUpdateTopic) {
    Serial.println("\n========================================");
    Serial.println("  OTA Command Received via MQTT");
    Serial.println("========================================");
    Serial.println("Payload: " + message);
    
    if (firmwareDownloadUrl != "") {
      Serial.println("[OTA] Starting OTA from: " + firmwareDownloadUrl);
      otaInProgress = true;
      webSocket.disconnect(); // Gracefully disconnect clients
      
      t_httpUpdate_return ret = ESPhttpUpdate.update(wifiClientHttp, firmwareDownloadUrl);
      
      switch (ret) {
        case HTTP_UPDATE_FAILED:
          Serial.printf("[OTA] Update failed (%d): %s\n", ESPhttpUpdate.getLastError(), ESPhttpUpdate.getLastErrorString().c_str());
          otaInProgress = false;
          break;
        case HTTP_UPDATE_NO_UPDATES:
          Serial.println("[OTA] No updates available.");
          otaInProgress = false;
          break;
        case HTTP_UPDATE_OK:
          Serial.println("[OTA] Update successful. Restarting...");
          break;
      }
    } else {
      Serial.println("[OTA] Failed: No firmware URL available.");
    }
  }
}

void connectToMQTT() {
  if (mqttHost == "") {
    Serial.println("[MQTT] Cannot connect: MQTT broker details missing. Did bootstrap fail?");
    return;
  }
  
  if (!mqttClient.connected()) {
    Serial.println("[MQTT] Connecting to MQTT...");
    mqttClient.setBufferSize(512); // Increase buffer for larger MQTT messages
    mqttClient.setServer(mqttHost.c_str(), mqttPort);
    
    if (mqttClient.connect(deviceId.c_str(), mqttUser.c_str(), mqttPassword.c_str())) {
      Serial.println("[MQTT] Connected.");
      bool subCmd = mqttClient.subscribe(mqttCommandTopic.c_str(), 1);
      bool subUpd = mqttClient.subscribe(mqttUpdateTopic.c_str(), 1);
      Serial.println("[MQTT] Subscribe command topic: " + String(subCmd ? "OK" : "FAILED"));
      Serial.println("[MQTT] Subscribe update topic:  " + String(subUpd ? "OK" : "FAILED"));
      Serial.println("[MQTT] Command topic: " + mqttCommandTopic);
      Serial.println("[MQTT] Update topic:  " + mqttUpdateTopic);
      publishLedState();
    } else {
      Serial.print("[MQTT] Failed, rc=");
      Serial.println(mqttClient.state());
    }
  }
}

void reconnectMQTT() {
  unsigned long now = millis();
  if (!mqttClient.connected()) {
    if (now - lastMQTTReconnectAttempt > 5000) {
      lastMQTTReconnectAttempt = now;
      Serial.println("[MQTT] MQTT Connection Lost");
      Serial.println("[MQTT] Reconnecting...");
      connectToMQTT();
    }
  }
}

// ── WebSocket Functions (From Iteration 2) ──────────────────

void onWebSocketEvent(uint8_t clientNum, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      Serial.printf("[WS] Client #%u disconnected\n", clientNum);
      break;
    case WStype_CONNECTED: {
        IPAddress clientIP = webSocket.remoteIP(clientNum);
        Serial.printf("[WS] Client #%u connected from %s\n", clientNum, clientIP.toString().c_str());
        String currentState = ledState ? "LED_STATE:ON" : "LED_STATE:OFF";
        webSocket.sendTXT(clientNum, currentState);
      } break;
    case WStype_TEXT: {
        String message = String((char*)payload);
        Serial.printf("[WS] Received: %s\n", message.c_str());

        // Reject LED commands during OTA to prevent interference
        // with the flash write process.
        if (otaInProgress) {
          Serial.println("[WS] Command rejected — OTA update in progress");
          webSocket.sendTXT(clientNum, "OTA_IN_PROGRESS");
          break;
        }

        if (message == "LED_ON" || message == "LED_OFF") {
          processLedCommand(message, "WebSocket");
        }
      } break;
    default:
      break;
  }
}

void startWebSocketServer() {
  webSocket.begin();
  webSocket.onEvent(onWebSocketEvent);
  Serial.println("[WS] WebSocket server started on port 81");
}

// ── HTTP Factory Reset ──────────────────────────────────────
void handleFactoryReset() {
  Serial.println("\n[HTTP] Factory Reset Requested");
  
  // Need to send CORS headers so the client's fetch() doesn't fail
  httpServer.sendHeader("Access-Control-Allow-Origin", "*");
  httpServer.send(200, "application/json", "{\"status\":\"success\"}");
  
  clearCredentials();
  pendingRestart = true;
}

// Add CORS handler for preflight requests
void handleOptions() {
  httpServer.sendHeader("Access-Control-Allow-Origin", "*");
  httpServer.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  httpServer.sendHeader("Access-Control-Allow-Headers", "*");
  httpServer.send(204);
}


// ╔══════════════════════════════════════════════════════════╗
// ║              DEVICE INFO ENDPOINT                        ║
// ╚══════════════════════════════════════════════════════════╝

// ── handleDeviceInfo() ──────────────────────────────────────
// Returns JSON with device name, firmware version, and hostname.
// The HTML client calls this on connect to display the version.
//
// GET /device-info
// Response: {"deviceName":"...","firmwareVersion":"1.0.0","hostname":"iot-led.local"}
void handleDeviceInfo() {
  Serial.println("[HTTP] Device info requested");

  String json = "{";
  json += "\"deviceName\":\"ESP8266 LED Controller\",";
  json += "\"firmwareVersion\":\"" + String(FIRMWARE_VERSION) + "\",";
  json += "\"hostname\":\"" + String(MDNS_HOSTNAME) + ".local\",";
  json += "\"deviceId\":\"" + deviceId + "\"";
  json += "}";

  httpServer.sendHeader("Access-Control-Allow-Origin", "*");
  httpServer.send(200, "application/json", json);
}


// ╔══════════════════════════════════════════════════════════╗
// ║              OTA FIRMWARE UPDATE                          ║
// ╚══════════════════════════════════════════════════════════╝
//
// OTA (Over-the-Air) updates allow uploading new firmware via
// the local network instead of USB. The HTML client POSTs a
// .bin file to /update, which is streamed directly to flash
// memory without buffering in RAM.
//
// Flow:
//   1. Client sends POST /update with the .bin file
//   2. handleOTAUpload() receives data chunk-by-chunk
//   3. Each chunk is written to flash via Update.write()
//   4. After the last chunk, Update.end() finalizes
//   5. handleOTAResult() sends the HTTP response
//   6. The device reboots with the new firmware
//
// Safety:
//   - WebSocket connections are closed before writing begins
//   - LED commands are blocked via the otaInProgress flag
//   - If the update fails, the old firmware continues running

// ── downloadBootstrap() ─────────────────────────────────────
bool downloadBootstrap() {
  Serial.println("\n========================================");
  Serial.println("  Requesting Bootstrap Configuration");
  Serial.println("========================================");
  
  if (deviceId.length() == 0) {
    Serial.println("  ERROR: No Device ID available for bootstrap.");
    return false;
  }
  String url = "http://" + String(BACKEND_SERVER_IP) + ":" + String(BACKEND_SERVER_PORT) + "/devices/" + deviceId + "/bootstrap";
  Serial.println("  URL: " + url);
  
  // Give the WiFi stack a moment to fully stabilize
  delay(1000);
  
  const int maxRetries = 5;
  for (int attempt = 1; attempt <= maxRetries; attempt++) {
    Serial.printf("  Attempt %d of %d...\n", attempt, maxRetries);
    
    HTTPClient http;
    http.begin(wifiClientHttp, url);
    http.setTimeout(10000); // 10 second timeout
    int httpCode = http.GET();
    
    if (httpCode == HTTP_CODE_OK) {
      String payload = http.getString();
      Serial.println("  Response:");
      Serial.println(payload);
      
      // Parse JSON
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, payload);
      
      if (error) {
        Serial.print(F("  deserializeJson() failed: "));
        Serial.println(error.f_str());
        http.end();
        return false;
      }
      
      mqttHost = doc["mqtt"]["host"].as<String>();
      mqttPort = doc["mqtt"]["port"] | 1883;
      mqttUser = doc["mqtt"]["username"].as<String>();
      mqttPassword = doc["mqtt"]["password"].as<String>();
      
      firmwareDownloadUrl = doc["firmware"]["downloadUrl"].as<String>();
      
      Serial.println("  Bootstrap successful.");
      http.end();
      return true;
    } else {
      Serial.printf("  Failed, HTTP code: %d\n", httpCode);
      http.end();
      
      if (attempt < maxRetries) {
        Serial.printf("  Retrying in %d seconds...\n", attempt * 2);
        delay(attempt * 2000); // Exponential backoff: 2s, 4s, 6s, 8s
      }
    }
  }
  
  Serial.println("  Bootstrap failed after all retries.");
  return false;
}

void startHTTPServer() {
  httpServer.on("/device-info", HTTP_GET, handleDeviceInfo);
  httpServer.on("/device-info", HTTP_OPTIONS, handleOptions);
  httpServer.on("/factory-reset", HTTP_POST, handleFactoryReset);
  httpServer.on("/factory-reset", HTTP_OPTIONS, handleOptions);

  httpServer.begin();
  Serial.println("[HTTP] Web server started on port 80");
}


// ╔══════════════════════════════════════════════════════════╗
// ║                      LIFECYCLE                           ║
// ╚══════════════════════════════════════════════════════════╝

void checkFactoryReset() {
  // ── Method 1: Hardware RESET button ──
  // ESP.getResetReason() returns "External System" when the
  // RESET pin is pulled LOW (i.e. the physical RESET button).
  // This is distinct from "Power on" (cold boot) and
  // "Software/System restart" (ESP.restart()).
  String resetReason = ESP.getResetReason();
  Serial.print("[BOOT] Reset reason: ");
  Serial.println(resetReason);

  if (resetReason == "External System") {
    Serial.println("[BOOT] Hardware RESET detected. Clearing EEPROM...");
    clearCredentials();
    // No restart needed — setup() will see empty EEPROM
    // and enter provisioning mode naturally.
    return;
  }

  // ── Method 2: BOOT/FLASH button held during power-on ──
  // If GPIO0 is held LOW for 3 seconds, clear EEPROM and restart.
  pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);
  
  if (digitalRead(RESET_BUTTON_PIN) == LOW) {
    Serial.println("\n[BOOT] BOOT button pressed. Waiting 3 seconds for Factory Reset...");
    unsigned long startHold = millis();
    bool resetTriggered = false;
    
    while (digitalRead(RESET_BUTTON_PIN) == LOW) {
      // Blink LED quickly
      digitalWrite(LED_PIN, (millis() / 100) % 2 == 0 ? LOW : HIGH);
      
      if (millis() - startHold >= RESET_HOLD_MS) {
        resetTriggered = true;
        break;
      }
      yield();
    }
    
    if (resetTriggered) {
      Serial.println("[BOOT] Factory Reset Confirmed. Clearing EEPROM...");
      digitalWrite(LED_PIN, LOW); // Solid ON
      clearCredentials();
      delay(1000);
      ESP.restart();
    } else {
      Serial.println("[BOOT] Factory Reset Aborted.");
      digitalWrite(LED_PIN, HIGH); // OFF
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);

  Serial.println("\n\n");
  Serial.println("╔══════════════════════════════════════╗");
  Serial.println("║   ESP8266 LED Controller - v8.0      ║");
  Serial.println("║   Device Provisioning + Auth         ║");
  Serial.println("╚══════════════════════════════════════╝");
  Serial.print("  Firmware Version: ");
  Serial.println(FIRMWARE_VERSION);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH); // OFF

  // 1. Check for hardware factory reset button
  //    Note: Factory reset clears Wi-Fi credentials but PRESERVES Device ID
  checkFactoryReset();

  // 2. Try to load credentials
  if (loadCredentials()) {
    // 3. Attempt Wi-Fi connection
    if (connectToStoredWiFi()) {
      currentMode = MODE_NORMAL;

      // 4. Load or provision Device ID
      if (!loadDeviceId()) {
        // First boot — request Device ID from Firmware Service
        if (!provisionDevice()) {
          Serial.println("[BOOT] WARNING: Device provisioning failed. Continuing without Device ID.");
        }
      }

      // 5. Setup MQTT topics from Device ID
      if (deviceId.length() > 0) {
        setupDeviceTopics();
      }

      // 6. Start mDNS so the device is discoverable by hostname
      startMDNS();

      // 7. Print all network info (IP, hostname, SSID, Device ID)
      printNetworkInfo();

      // 8. Setup MQTT via Bootstrap
      if (deviceId.length() > 0 && downloadBootstrap()) {
        wifiClient.setInsecure(); // Required for port 8883 (TLS)
        mqttClient.setCallback(handleMQTTMessage);
        connectToMQTT();
      }

      // 9. Start servers
      startWebSocketServer();
      startHTTPServer();

      Serial.println("[READY] System in NORMAL MODE.\n");
      return; // Success!
    }
  }

  // Fallback to setup mode
  startProvisioningMode();
}

void loop() {
  if (pendingRestart) {
    // Wait long enough for the HTTP response to be fully sent
    // to the browser before rebooting the chip.
    delay(2000);
    ESP.restart();
  }

  if (currentMode == MODE_SETUP) {
    dnsServer.processNextRequest();
    httpServer.handleClient();
  } else {
    // mDNS requires periodic updates to respond to queries.
    // MDNS.update() must be called in every loop iteration.
    MDNS.update();
    webSocket.loop();
    httpServer.handleClient();
    
    if (WiFi.status() == WL_CONNECTED) {
      if (!mqttClient.connected()) {
        reconnectMQTT();
      }
      mqttClient.loop();
    }
  }
}
