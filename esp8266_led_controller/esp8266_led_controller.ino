/*
 * ============================================================
 *  ESP8266 LED Controller — Iteration 2
 *  WebSocket Communication over Home Wi-Fi
 * ============================================================
 *
 *  Board:     ESP-12E / NodeMCU ESP8266
 *  Framework: Arduino
 *
 *  Architecture:
 *
 *    HTML Client (browser on computer)
 *            │
 *            │ WebSocket (port 81)
 *            │
 *    Home Wi-Fi Router
 *            │
 *            │
 *    ESP8266 (Station Mode)
 *
 *  What this sketch does:
 *    1. Connects to your home Wi-Fi network (Station Mode)
 *    2. Starts a WebSocket server on port 81
 *    3. Listens for LED_ON and LED_OFF commands
 *    4. Broadcasts LED state changes to ALL connected clients
 *
 *  What changed from Iteration 1:
 *    • Removed Access Point mode — now connects to existing Wi-Fi
 *    • Removed embedded HTML page — client is a separate file
 *    • Removed HTTP server — replaced with WebSocket server
 *    • Real-time updates — no more polling or page refreshes
 *    • Multiple clients — all browsers stay in sync
 *
 *  How to test:
 *    1. Update WIFI_SSID and WIFI_PASSWORD below
 *    2. Upload this sketch to your NodeMCU
 *    3. Open Serial Monitor (115200 baud) — note the IP address
 *    4. Update the ESP_IP in client/index.html with that IP
 *    5. Open client/index.html in one or more browser windows
 *    6. Click ON/OFF and watch all windows update in real time
 *
 *  Required Libraries:
 *    • ESP8266WiFi        (built-in with ESP8266 board package)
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
// ESP8266WiFi.h      — handles Wi-Fi (Station Mode connection)
// WebSocketsServer.h — provides WebSocket server functionality
#include <ESP8266WiFi.h>
#include <WebSocketsServer.h>


// ── Wi-Fi Credentials ──────────────────────────────────────
// ⚠️  UPDATE THESE with your home Wi-Fi network details.
//     This is the only configuration you need to change.
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";


// ── Pin Definition ──────────────────────────────────────────
// The built-in LED on most NodeMCU boards is connected to GPIO 2.
// The Arduino core defines this as LED_BUILTIN, but we make it
// explicit here for clarity.
#define LED_PIN LED_BUILTIN   // GPIO 2 on NodeMCU


// ── Global Variables ────────────────────────────────────────
// ledState tracks whether the LED is currently ON or OFF.
// We start with the LED OFF (HIGH because it's active-low).
bool ledState = false;   // false = OFF, true = ON

// Create the WebSocket server on port 81.
// We use port 81 to avoid conflicts with any HTTP server
// that might run on port 80 in the future.
WebSocketsServer webSocket = WebSocketsServer(81);


// ╔══════════════════════════════════════════════════════════╗
// ║                  FUNCTION DEFINITIONS                    ║
// ╚══════════════════════════════════════════════════════════╝


// ── connectToWiFi() ─────────────────────────────────────────
// Connects the ESP8266 to an existing Wi-Fi network in
// Station Mode (STA). This is how the ESP8266 joins your
// home router — just like your phone or laptop does.
//
// The function blocks until a connection is established,
// printing dots to the Serial Monitor as progress indicators.
void connectToWiFi() {
  Serial.println("\n========================================");
  Serial.println("  Connecting to Wi-Fi...");
  Serial.println("========================================");
  Serial.print("  SSID: ");
  Serial.println(WIFI_SSID);
  Serial.println();

  // WiFi.mode(WIFI_STA) tells the ESP to act as a Station
  // (client) — it connects TO a router instead of creating
  // its own network.
  WiFi.mode(WIFI_STA);

  // Begin the connection process using the provided credentials.
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  // Wait until the connection succeeds.
  // WiFi.status() returns WL_CONNECTED when connected.
  Serial.print("  ");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  // Connection successful — print the details.
  Serial.println("\n");
  Serial.println("  ✓ Connected to WiFi!");
  Serial.println();
  Serial.print("  SSID:        ");
  Serial.println(WiFi.SSID());
  Serial.print("  IP Address:  ");
  Serial.println(WiFi.localIP());
  Serial.print("  Signal (RSSI): ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");
  Serial.println("========================================\n");
}


// ── setLED() ────────────────────────────────────────────────
// Central function to change the LED state.
// Updates the physical LED, the state variable, and
// broadcasts the new state to all WebSocket clients.
//
// This ensures that no matter where a state change originates,
// every connected client always has the correct state.
void setLED(bool newState) {
  ledState = newState;

  // Active-low: LOW = ON, HIGH = OFF
  digitalWrite(LED_PIN, ledState ? LOW : HIGH);

  // Build the broadcast message
  String stateMsg = ledState ? "LED_STATE:ON" : "LED_STATE:OFF";

  Serial.print("[LED] State changed → ");
  Serial.println(ledState ? "ON" : "OFF");

  // Broadcast the new state to ALL connected WebSocket clients.
  // broadcastTXT sends a text message to every client at once.
  Serial.print("[WS]  Broadcasting: ");
  Serial.println(stateMsg);

  webSocket.broadcastTXT(stateMsg);
}


// ── onWebSocketEvent() ──────────────────────────────────────
// This callback is triggered whenever a WebSocket event occurs.
// Events include: new connections, disconnections, and
// incoming messages.
//
// Parameters:
//   clientNum — the index of the client (0, 1, 2, ...)
//   type      — the type of event (connected, disconnected, text, etc.)
//   payload   — the data received (for text messages)
//   length    — the length of the payload
void onWebSocketEvent(uint8_t clientNum, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {

    // ── Client Disconnected ──
    case WStype_DISCONNECTED:
      Serial.printf("[WS] Client #%u disconnected\n", clientNum);
      break;

    // ── New Client Connected ──
    case WStype_CONNECTED:
      {
        // Get the IP address of the newly connected client.
        IPAddress clientIP = webSocket.remoteIP(clientNum);
        Serial.printf("[WS] Client #%u connected from %s\n", clientNum, clientIP.toString().c_str());

        // Immediately send the current LED state to the new client
        // so their UI shows the correct state right away.
        String currentState = ledState ? "LED_STATE:ON" : "LED_STATE:OFF";
        webSocket.sendTXT(clientNum, currentState);
        Serial.printf("[WS] Sent current state to client #%u: %s\n", clientNum, currentState.c_str());
      }
      break;

    // ── Text Message Received ──
    case WStype_TEXT:
      {
        // Convert the payload to a String for easy comparison.
        String message = String((char*)payload);
        Serial.printf("[WS] Received from client #%u: %s\n", clientNum, message.c_str());

        // Process the command
        if (message == "LED_ON") {
          setLED(true);
        }
        else if (message == "LED_OFF") {
          setLED(false);
        }
        else {
          Serial.printf("[WS] Unknown command: %s\n", message.c_str());
        }
      }
      break;

    // ── Other Events (binary, ping, pong, error) ──
    default:
      break;
  }
}


// ── setupWebSocket() ────────────────────────────────────────
// Initializes the WebSocket server and registers the event
// callback function.
void setupWebSocket() {
  webSocket.begin();
  webSocket.onEvent(onWebSocketEvent);

  Serial.println("[WS] WebSocket server started on port 81");
  Serial.println("[WS] Clients should connect to:");
  Serial.print("[WS]   ws://");
  Serial.print(WiFi.localIP());
  Serial.println(":81");
  Serial.println();
}


// ╔══════════════════════════════════════════════════════════╗
// ║                    ARDUINO LIFECYCLE                      ║
// ╚══════════════════════════════════════════════════════════╝


// ── setup() ─────────────────────────────────────────────────
// Runs once when the board powers on or resets.
// We initialize Serial, configure the LED, connect to Wi-Fi,
// and start the WebSocket server.
void setup() {
  // Start serial communication at 115200 baud for debug output.
  // Make sure your Serial Monitor is set to the same baud rate.
  Serial.begin(115200);
  delay(100);  // Brief pause to let Serial stabilize

  Serial.println("\n\n");
  Serial.println("╔══════════════════════════════════════╗");
  Serial.println("║   ESP8266 LED Controller - v2.0      ║");
  Serial.println("║   WebSocket + Station Mode           ║");
  Serial.println("╚══════════════════════════════════════╝");

  // Configure the LED pin as an output so we can control it.
  pinMode(LED_PIN, OUTPUT);

  // Start with LED OFF.
  // Remember: active-low means HIGH = OFF.
  digitalWrite(LED_PIN, HIGH);

  // Connect to the home Wi-Fi network
  connectToWiFi();

  // Start the WebSocket server
  setupWebSocket();

  Serial.println("[READY] System initialized. Waiting for WebSocket connections...\n");
}


// ── loop() ──────────────────────────────────────────────────
// Runs continuously after setup(). We call webSocket.loop()
// on every iteration to process WebSocket events (new
// connections, incoming messages, disconnections, etc.).
//
// Unlike the HTTP approach in Iteration 1, there is no
// polling here. The WebSocket connection is persistent —
// messages flow in both directions instantly.
void loop() {
  webSocket.loop();
}
