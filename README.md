# Prompt for Antigravity IDE

You are implementing **Iteration 6** of an ESP8266-based IoT project. **Do not rewrite the project from scratch.** Extend the existing implementation while preserving all current functionality.

The current project already supports:

* Wi-Fi provisioning using a captive portal
* EEPROM credential storage
* mDNS device discovery
* HTTP server
* WebSocket server
* Browser-based HTML client
* Real-time LED control
* OTA firmware updates
* Factory reset

This iteration introduces **MQTT** while **retaining the existing WebSocket architecture**.

The goal is to demonstrate how MQTT can complement an existing IoT application rather than replace it.

---

# Objective

Integrate an MQTT broker into the project.

Both the ESP8266 and the HTML client should connect to the same MQTT broker.

The LED state should remain synchronized regardless of whether commands originate from WebSockets or MQTT.

The project should continue to support direct WebSocket communication while using MQTT as a fallback transport for the HTML client.

---

# MQTT Broker

Use HiveMQ Cloud.

For this project:

* Hard-code the MQTT broker URL.
* Hard-code the MQTT broker ports (8883 for ESP8266, 8884 for HTML Client WebSockets).
* Authentication is required (Username and Password).
* TLS/SSL is required for both the ESP8266 and HTML Client.

Example:

```cpp
const char* MQTT_HOST = "your-cluster.s1.eu.hivemq.cloud";
const uint16_t MQTT_PORT = 8883;
const char* MQTT_USER = "your_username";
const char* MQTT_PASSWORD = "your_password";
```

The same configuration should be used in the HTML client (but using port 8884 for Secure WebSockets).

Do not implement dynamic MQTT configuration in this iteration.

---

# Topic Structure

Each ESP device should communicate using a **unique MQTT topic**.

To allow the HTML client to connect to MQTT even when the device is not on the same local network, **hardcode a unique Device ID** in both the ESP8266 firmware and the HTML client.

Example:

```text
iot/<device-id>/command
iot/<device-id>/state
```

or an equivalent topic hierarchy.

The implementation should be structured so that multiple ESP devices can coexist without interfering with one another.

---

# ESP8266 MQTT Client

The ESP8266 should:

* Connect to the MQTT broker during startup.
* Automatically reconnect if the MQTT connection is lost.
* Subscribe to its unique command topic.
* Publish LED state changes to its unique state topic.

The MQTT connection should operate independently of the WebSocket server.

---

# HTML Client MQTT

Update the existing HTML client.

The HTML client should:

* Connect to the same HiveMQ broker.
* Subscribe to the ESP8266's state topic.
* Receive state updates in real time.
* Update the UI immediately when MQTT messages arrive.

The HTML client should continue supporting WebSocket communication.

To easily demonstrate the MQTT fallback behavior, add a **WebSocket Toggle Switch** to the UI that allows the user to manually disable the WebSocket connection. When disabled, the client should disconnect the WebSocket and seamlessly fall back to publishing commands via MQTT.

---

# Command Flow

When the user presses:

```
Turn ON
```

or

```
Turn OFF
```

the HTML client should first determine whether the WebSocket connection is currently established.

## Case 1 — WebSocket Connected

If the WebSocket connection is active:

* Send the command using WebSocket.
* Do not publish the command to MQTT.

This preserves the existing low-latency local communication path.

---

## Case 2 — WebSocket Disconnected

If the WebSocket connection is unavailable:

Publish the command to the MQTT command topic instead.

Example payload:

```text
LED_ON
```

or

```text
LED_OFF
```

No WebSocket command should be attempted in this case.

---

# ESP8266 Command Processing

The ESP8266 should respond to commands received from:

* WebSocket
* MQTT

Both transports should use the same internal command handler.

Avoid duplicating LED control logic.

Suggested function:

```cpp
processLedCommand(command, source);
```

where `source` identifies:

* WebSocket
* MQTT

---

# State Publishing

Whenever the LED state changes, regardless of how the change occurred:

* WebSocket
* MQTT
* Future physical button
* Future automation

the ESP8266 should immediately publish the new state to its MQTT state topic.

Example payload:

```text
ON
```

or

```text
OFF
```

This ensures all MQTT subscribers remain synchronized.

---

# WebSocket Behaviour

Preserve all existing WebSocket functionality.

Whenever the LED state changes:

* Continue broadcasting to all connected WebSocket clients.

Do not replace WebSockets with MQTT.

Both communication mechanisms should coexist.

---

# HTML Client Synchronization

The HTML client should update the UI whenever the LED state changes through either:

* WebSocket
* MQTT

The displayed LED state should always reflect the latest device state.

---

# Connection Status

Extend the connection status display.

Display both:

```
WebSocket:
Connected
Disconnected

MQTT:
Connected
Disconnected
Connecting...
```

These should be shown independently.

---

# Serial Debugging

The ESP8266 should clearly indicate the source of every received command.

Examples:

```
Received LED_ON via WebSocket

Received LED_OFF via MQTT
```

Whenever the LED state changes:

```
Publishing state:

Topic:
iot/device123/state

Payload:
ON
```

Connection messages:

```
Connecting to MQTT...

Connected.

Subscribed:

iot/device123/command
```

Reconnect messages:

```
MQTT Connection Lost

Reconnecting...
```

---

# MQTT Reconnection

Implement automatic MQTT reconnection.

If the broker becomes unavailable:

* Continue attempting reconnection periodically.
* Resubscribe to all required topics after reconnecting.

The WebSocket server should continue operating during MQTT outages.

---

# Browser Implementation

Use MQTT over WebSockets so the browser can communicate directly with HiveMQ.

Do not require any custom backend server.

Use a standard browser-compatible MQTT JavaScript client.

Document any required JavaScript library.

---

# Code Organization

Encapsulate MQTT functionality.

Suggested functions:

ESP8266

* connectToMQTT()
* reconnectMQTT()
* subscribeTopics()
* publishLedState()
* handleMQTTMessage()
* processLedCommand()

HTML Client

* connectMQTT()
* reconnectMQTT()
* subscribeMQTTTopics()
* publishCommand()
* handleMQTTState()

Avoid scattering MQTT logic throughout the project.

---

# Documentation

Update the documentation.

Explain:

* What MQTT is.
* Publish/Subscribe architecture.
* Broker.
* Topics.
* Why MQTT complements WebSockets.
* Why WebSockets remain the preferred communication method when available.
* Why MQTT is used as a fallback.
* Why each device uses its own topic hierarchy.

Include an architecture diagram similar to:

```
                HiveMQ Broker
                /           \
               /             \
         HTML Client      ESP8266
              │               │
         MQTT Publish     MQTT Subscribe
         MQTT Subscribe   MQTT Publish
              │               │
              └─────── MQTT ───────┘

HTML Client
      │
      │ WebSocket (Preferred)
      ▼
ESP8266
```

---

# Required Libraries

List all required libraries.

Expected firmware libraries include:

* PubSubClient
* ESP8266WiFi
* ESP8266WebServer
* WebSocketsServer
* ESP8266mDNS

For the HTML client, use a browser-compatible MQTT over WebSockets library and document how it is included.

---

# Deliverables

Provide:

1. Updated ESP8266 firmware.
2. Updated `client/index.html`.
3. MQTT integration.
4. Topic hierarchy implementation.
5. MQTT reconnection logic.
6. WebSocket fallback implementation.
7. Updated connection status UI.
8. Updated documentation explaining the MQTT architecture.
9. Testing instructions demonstrating both communication paths.
10. List of all required Arduino and JavaScript libraries.

**Important:** Preserve all existing functionality, including captive portal provisioning, EEPROM credential storage, mDNS discovery, OTA firmware updates, WebSocket-based LED control, factory reset, and automatic reconnection. MQTT should be introduced as an additional communication layer that complements the existing architecture while showcasing the differences between direct device communication (WebSockets) and broker-based messaging (MQTT).
