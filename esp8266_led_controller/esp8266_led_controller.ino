/*
 * ============================================================
 *  ESP8266 LED Controller — First IoT Prototype
 * ============================================================
 *
 *  Board:     ESP-12E / NodeMCU ESP8266
 *  Framework: Arduino
 *
 *  What this sketch does:
 *    1. Creates a Wi-Fi Access Point (SSID: ESP8266_LED)
 *    2. Starts an HTTP web server on port 80
 *    3. Serves a mobile-friendly HTML page
 *    4. Lets you toggle the onboard LED from any connected device
 *
 *  How to test:
 *    • Upload this sketch to your NodeMCU
 *    • Connect your phone/laptop to the "ESP8266_LED" Wi-Fi
 *    • Open a browser and go to http://192.168.4.1
 *    • Tap the ON / OFF buttons to control the LED
 *
 *  Note: The NodeMCU onboard LED is "active LOW":
 *    • digitalWrite(LED, LOW)  → LED turns ON
 *    • digitalWrite(LED, HIGH) → LED turns OFF
 *
 * ============================================================
 */

// ── Includes ────────────────────────────────────────────────
// ESP8266WiFi.h  — handles Wi-Fi functionality (AP mode, station mode, etc.)
// ESP8266WebServer.h — provides a simple HTTP server that handles routes
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ── Pin Definition ──────────────────────────────────────────
// The built-in LED on most NodeMCU boards is connected to GPIO 2.
// The Arduino core defines this as LED_BUILTIN, but we make it
// explicit here for clarity.
#define LED_PIN LED_BUILTIN   // GPIO 2 on NodeMCU

// ── Access Point Credentials ────────────────────────────────
// These are the SSID and password for the Wi-Fi network the
// ESP8266 will create. Any device can connect using these.
const char* AP_SSID     = "ESP8266_LED";
const char* AP_PASSWORD = "12345678";

// ── Global Variables ────────────────────────────────────────
// ledState tracks whether the LED is currently ON or OFF.
// We start with the LED OFF (HIGH because it's active-low).
bool ledState = false;   // false = OFF, true = ON

// Create the web server object listening on port 80 (standard HTTP).
ESP8266WebServer server(80);


// ╔══════════════════════════════════════════════════════════╗
// ║                    HTML PAGE (PROGMEM)                   ║
// ╠══════════════════════════════════════════════════════════╣
// ║  The entire web page is stored in program memory         ║
// ║  (flash) to save precious RAM. We use a raw string       ║
// ║  literal R"rawliteral(...)rawliteral" so we don't have   ║
// ║  to escape quotes or special characters.                 ║
// ║                                                          ║
// ║  The page contains two placeholders:                     ║
// ║    %LED_STATE%  — replaced with "ON" or "OFF"            ║
// ║    %STATE_CLASS% — replaced with "on" or "off" for CSS   ║
// ╚══════════════════════════════════════════════════════════╝

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP8266 LED Controller</title>
  <style>
    /* ── Reset & Base ─────────────────────────────── */
    *, *::before, *::after {
      margin: 0;
      padding: 0;
      box-sizing: border-box;
    }

    body {
      font-family: 'Segoe UI', system-ui, -apple-system, sans-serif;
      min-height: 100vh;
      display: flex;
      align-items: center;
      justify-content: center;
      background: linear-gradient(135deg, #0f0c29, #302b63, #24243e);
      color: #e0e0e0;
      padding: 20px;
    }

    /* ── Card Container ───────────────────────────── */
    .card {
      background: rgba(255, 255, 255, 0.06);
      backdrop-filter: blur(12px);
      -webkit-backdrop-filter: blur(12px);
      border: 1px solid rgba(255, 255, 255, 0.1);
      border-radius: 24px;
      padding: 40px 36px;
      width: 100%;
      max-width: 380px;
      text-align: center;
      box-shadow: 0 8px 32px rgba(0, 0, 0, 0.4);
    }

    /* ── Title ─────────────────────────────────────── */
    h1 {
      font-size: 1.6rem;
      font-weight: 700;
      margin-bottom: 8px;
      background: linear-gradient(90deg, #00d2ff, #7b2ff7);
      -webkit-background-clip: text;
      -webkit-text-fill-color: transparent;
      background-clip: text;
    }

    .subtitle {
      font-size: 0.85rem;
      color: #888;
      margin-bottom: 32px;
    }

    /* ── LED Status Indicator ─────────────────────── */
    .status-container {
      margin-bottom: 36px;
    }

    .led-icon {
      width: 80px;
      height: 80px;
      border-radius: 50%;
      margin: 0 auto 16px;
      display: flex;
      align-items: center;
      justify-content: center;
      font-size: 2rem;
      transition: all 0.4s ease;
    }

    .led-icon.on {
      background: radial-gradient(circle, #ffd700, #ff8c00);
      box-shadow: 0 0 30px rgba(255, 215, 0, 0.6),
                  0 0 60px rgba(255, 140, 0, 0.3);
    }

    .led-icon.off {
      background: rgba(255, 255, 255, 0.08);
      box-shadow: 0 0 10px rgba(255, 255, 255, 0.05);
    }

    .status-label {
      font-size: 0.8rem;
      text-transform: uppercase;
      letter-spacing: 3px;
      color: #aaa;
      margin-bottom: 6px;
    }

    .status-value {
      font-size: 1.4rem;
      font-weight: 700;
      letter-spacing: 1px;
    }

    .status-value.on {
      color: #ffd700;
    }

    .status-value.off {
      color: #666;
    }

    /* ── Buttons ───────────────────────────────────── */
    .buttons {
      display: flex;
      gap: 16px;
    }

    .btn {
      flex: 1;
      padding: 16px 12px;
      border: none;
      border-radius: 16px;
      font-size: 1rem;
      font-weight: 600;
      cursor: pointer;
      text-decoration: none;
      color: #fff;
      transition: transform 0.15s ease, box-shadow 0.25s ease;
      display: flex;
      align-items: center;
      justify-content: center;
      gap: 8px;
    }

    .btn:active {
      transform: scale(0.95);
    }

    .btn-on {
      background: linear-gradient(135deg, #00b894, #00cec9);
      box-shadow: 0 4px 15px rgba(0, 184, 148, 0.4);
    }

    .btn-on:hover {
      box-shadow: 0 6px 25px rgba(0, 184, 148, 0.6);
    }

    .btn-off {
      background: linear-gradient(135deg, #e17055, #d63031);
      box-shadow: 0 4px 15px rgba(214, 48, 49, 0.4);
    }

    .btn-off:hover {
      box-shadow: 0 6px 25px rgba(214, 48, 49, 0.6);
    }

    /* ── Footer ────────────────────────────────────── */
    .footer {
      margin-top: 28px;
      font-size: 0.7rem;
      color: #555;
    }

    /* ── Responsive ────────────────────────────────── */
    @media (max-width: 400px) {
      .card {
        padding: 28px 20px;
      }
      h1 {
        font-size: 1.3rem;
      }
      .btn {
        padding: 14px 8px;
        font-size: 0.9rem;
      }
    }
  </style>
</head>
<body>
  <div class="card">
    <h1>ESP8266 LED Controller</h1>
    <p class="subtitle">NodeMCU IoT Prototype</p>

    <div class="status-container">
      <div class="led-icon %STATE_CLASS%">
        💡
      </div>
      <p class="status-label">LED Status</p>
      <p class="status-value %STATE_CLASS%">%LED_STATE%</p>
    </div>

    <div class="buttons">
      <a href="/on" class="btn btn-on">⚡ Turn ON</a>
      <a href="/off" class="btn btn-off">⭘ Turn OFF</a>
    </div>

    <p class="footer">ESP8266 Access Point — 192.168.4.1</p>
  </div>
</body>
</html>
)rawliteral";


// ╔══════════════════════════════════════════════════════════╗
// ║                  FUNCTION DEFINITIONS                    ║
// ╚══════════════════════════════════════════════════════════╝


// ── setupWiFiAP() ───────────────────────────────────────────
// Configures the ESP8266 to broadcast its own Wi-Fi network.
// Any phone, laptop, or tablet can connect to this network
// and then access the web server.
void setupWiFiAP() {
  Serial.println("\n========================================");
  Serial.println("  Setting up Wi-Fi Access Point...");
  Serial.println("========================================");

  // WiFi.mode(WIFI_AP) tells the ESP to act ONLY as an
  // Access Point (not connect to any existing router).
  WiFi.mode(WIFI_AP);

  // softAP() creates the Access Point with our SSID and password.
  // The password must be at least 8 characters.
  WiFi.softAP(AP_SSID, AP_PASSWORD);

  // Retrieve the IP address assigned to the AP interface.
  // By default this is 192.168.4.1
  IPAddress apIP = WiFi.softAPIP();

  // Print connection details so the user knows how to connect.
  Serial.println("  ✓ Access Point started successfully!");
  Serial.println();
  Serial.print("  SSID:      ");
  Serial.println(AP_SSID);
  Serial.print("  Password:  ");
  Serial.println(AP_PASSWORD);
  Serial.print("  IP Address: ");
  Serial.println(apIP);
  Serial.println();
  Serial.println("  Open a browser and navigate to:");
  Serial.print("  http://");
  Serial.println(apIP);
  Serial.println("========================================\n");
}


// ── buildPage() ─────────────────────────────────────────────
// Takes the HTML template stored in PROGMEM and replaces the
// placeholder tokens with the actual LED state values.
// Returns a complete HTML string ready to send to the client.
String buildPage() {
  // Read the PROGMEM string into a regular String object
  String page = FPSTR(INDEX_HTML);

  // Determine the display values based on current LED state
  String stateText  = ledState ? "ON" : "OFF";
  String stateClass = ledState ? "on" : "off";

  // Replace all placeholder tokens in the HTML
  page.replace("%LED_STATE%",  stateText);
  page.replace("%STATE_CLASS%", stateClass);

  return page;
}


// ── handleRoot() ────────────────────────────────────────────
// Called when a client visits the root URL ("/").
// Builds the HTML page with the current LED state and sends
// it back to the client's browser.
void handleRoot() {
  Serial.println("[REQUEST] GET /");
  server.send(200, "text/html", buildPage());
}


// ── handleLEDOn() ───────────────────────────────────────────
// Called when a client visits "/on".
// Turns the LED ON (active-low, so we write LOW),
// updates the state variable, and redirects to the main page.
void handleLEDOn() {
  Serial.println("[REQUEST] GET /on  → LED ON");

  ledState = true;                 // Update our state tracker
  digitalWrite(LED_PIN, LOW);      // Active-low: LOW = LED ON

  // Redirect the browser back to the main page so the user
  // sees the updated status without a manual refresh.
  server.sendHeader("Location", "/");
  server.send(303);                // 303 = "See Other" redirect
}


// ── handleLEDOff() ──────────────────────────────────────────
// Called when a client visits "/off".
// Turns the LED OFF (active-low, so we write HIGH),
// updates the state variable, and redirects to the main page.
void handleLEDOff() {
  Serial.println("[REQUEST] GET /off → LED OFF");

  ledState = false;                // Update our state tracker
  digitalWrite(LED_PIN, HIGH);     // Active-low: HIGH = LED OFF

  // Redirect back to the main page
  server.sendHeader("Location", "/");
  server.send(303);
}


// ── setupWebServer() ────────────────────────────────────────
// Registers the URL routes and starts the HTTP server.
// After this, the ESP listens for incoming HTTP requests.
void setupWebServer() {
  // Register route handlers:
  //   "/"    → serves the main HTML page
  //   "/on"  → turns the LED on and redirects
  //   "/off" → turns the LED off and redirects
  server.on("/",    handleRoot);
  server.on("/on",  handleLEDOn);
  server.on("/off", handleLEDOff);

  // Start listening for connections
  server.begin();

  Serial.println("[SERVER] HTTP server started on port 80");
}


// ╔══════════════════════════════════════════════════════════╗
// ║                    ARDUINO LIFECYCLE                      ║
// ╚══════════════════════════════════════════════════════════╝


// ── setup() ─────────────────────────────────────────────────
// Runs once when the board powers on or resets.
// We initialize Serial communication, configure the LED pin,
// set up the Wi-Fi Access Point, and start the web server.
void setup() {
  // Start serial communication at 115200 baud for debug output.
  // Make sure your Serial Monitor is set to the same baud rate.
  Serial.begin(115200);
  delay(100);  // Brief pause to let Serial stabilize

  Serial.println("\n\n");
  Serial.println("╔══════════════════════════════════════╗");
  Serial.println("║   ESP8266 LED Controller - v1.0      ║");
  Serial.println("║   First IoT Prototype                ║");
  Serial.println("╚══════════════════════════════════════╝");

  // Configure the LED pin as an output so we can control it.
  pinMode(LED_PIN, OUTPUT);

  // Start with LED OFF.
  // Remember: active-low means HIGH = OFF.
  digitalWrite(LED_PIN, HIGH);

  // Set up the Wi-Fi Access Point
  setupWiFiAP();

  // Set up the HTTP web server and routes
  setupWebServer();

  Serial.println("[READY] System initialized. Waiting for connections...\n");
}


// ── loop() ──────────────────────────────────────────────────
// Runs continuously after setup(). We call server.handleClient()
// on every iteration to check for and process incoming HTTP
// requests. This is a blocking/polling approach — simple and
// perfect for beginners.
void loop() {
  server.handleClient();
}
