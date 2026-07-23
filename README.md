# Prompt for Antigravity IDE

You are updating the existing ESP8266 LED Controller project. **Refactor the project architecture** while keeping the code clean, modular, and suitable for teaching beginners in an IoT course.

Do **not** create a new project from scratch. Instead, modify the existing implementation according to the following requirements.

---

# Objective

Replace the previous architecture:

```
Browser
    ↓
ESP8266 Access Point
    ↓
ESP8266 HTTP Server
```

with:

```
HTML Client (running on computer)
            │
            │ WebSocket
            │
Home WiFi Router
            │
            │
ESP8266 Station Mode
```

The ESP8266 and the computer running the HTML file will both connect to the same home WiFi network.

---

# Requirements

## 1. Remove Access Point Mode

Remove the ESP8266 SoftAP implementation.

Do not create a WiFi Access Point anymore.

Instead, connect the ESP8266 to an existing WiFi network.

Example:

```cpp
const char* WIFI_SSID = "...";
const char* WIFI_PASSWORD = "...";
```

These credentials should be easy to modify.

---

## 2. Connect to Home WiFi

In setup():

* Connect to the configured WiFi.
* Wait until connected.
* Print progress to Serial Monitor.

After connection, print:

```
Connected to WiFi
SSID: MyHomeWiFi
IP Address: 192.168.x.x
```

This IP address will later be copied into the HTML client.

---

## 3. Remove Embedded HTML

Delete the large HTML page stored in PROGMEM.

The ESP8266 should no longer serve any HTML.

It should only expose the APIs necessary for device communication.

---

## 4. Create a Separate HTML Client

Create a new file:

```
client/index.html
```

The HTML should run locally inside a browser.

The ESP IP should be stored as a JavaScript constant.

Example:

```javascript
const ESP_IP = "192.168.1.10";
```

It is acceptable that the IP is hardcoded because this is an educational prototype.

Do not implement automatic device discovery.

---

## 5. Replace HTTP Polling with WebSockets

The browser and ESP8266 should communicate using WebSockets.

The browser should connect to:

```
ws://<ESP_IP>:81
```

(or whichever port is appropriate).

Use a commonly used WebSocket library for ESP8266.

---

## 6. LED Control

The browser should have:

* Turn ON button
* Turn OFF button

When clicked, send WebSocket messages:

```
LED_ON
```

and

```
LED_OFF
```

The ESP8266 should interpret these commands and control the onboard LED.

Remember:

NodeMCU onboard LED is active LOW.

---

## 7. Real-Time State Synchronization

Whenever the LED state changes, the ESP8266 should immediately broadcast the new state to all connected WebSocket clients.

Example messages:

```
LED_STATE:ON
```

```
LED_STATE:OFF
```

The browser should immediately update:

```
LED Status: ON
```

or

```
LED Status: OFF
```

without refreshing the page.

No polling should exist anywhere in the project.

---

## 8. Multiple Clients

Design the implementation so multiple browser windows can connect simultaneously.

If one client changes the LED state, every connected client should immediately reflect the new state.

---

## 9. HTML UI

The HTML should remain clean and modern.

Include:

* Title

```
ESP8266 LED Controller
```

* Current LED state

* Connection status

Examples:

```
Connected
Disconnected
Reconnecting...
```

* Turn ON button

* Turn OFF button

Use plain HTML, CSS and JavaScript only.

No frameworks.

No build tools.

Everything should be contained inside a single HTML file.

---

## 10. Automatic Reconnection

If the WebSocket connection is lost:

* Display "Disconnected"
* Automatically reconnect every few seconds
* Restore normal operation after reconnection

---

## 11. Project Structure

Refactor the project into a clean structure.

ESP8266 firmware:

* WiFi connection
* WebSocket server
* LED control
* WebSocket event handlers

Browser:

* HTML
* CSS
* JavaScript
* WebSocket client
* UI updates

Keep responsibilities separated.

---

## 12. Serial Debugging

Print useful messages:

```
Connecting to WiFi...

Connected!

IP Address:
192.168.1.55

WebSocket Client Connected

Received:
LED_ON

Broadcasting:
LED_STATE:ON
```

These logs are intended for teaching and debugging.

---

# Deliverables

Provide:

1. Updated ESP8266 Arduino sketch.
2. New `client/index.html` file.
3. List of required Arduino libraries (including the WebSocket library).
4. Explanation of the WebSocket message flow.
5. Instructions for changing the WiFi credentials.
6. Instructions for updating the hardcoded ESP IP in the HTML file.
7. Instructions for testing with one or more browser windows connected to the same WiFi network.