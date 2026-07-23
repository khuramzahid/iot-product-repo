# Prompt for Antigravity IDE

You are implementing **Iteration 4** of an ESP8266-based IoT project. **Do not rewrite the project from scratch.** Extend the existing implementation while preserving all current functionality.

The current project already supports:

* Wi-Fi provisioning using a captive portal
* EEPROM storage of Wi-Fi credentials
* Automatic reconnection to the configured Wi-Fi
* HTTP server
* WebSocket server
* External HTML client
* Real-time LED control
* Factory reset

This iteration focuses **only** on eliminating the need for the user to manually configure the ESP8266's IP address in the HTML client.

---

# Objective

The goal of this iteration is to implement **automatic device discovery using mDNS (Multicast DNS)**.

After provisioning, the HTML client should connect to the ESP8266 using a hostname instead of a hardcoded IP address.

For example:

```text
Current:
ws://192.168.1.20:81

Target:
ws://iot-led.local:81
```

No IP address should need to be edited in the HTML client after the initial provisioning.

---

# Scope

Implement **mDNS only**.

Do **not** implement any fallback discovery mechanisms such as:

* Subnet scanning
* Ping sweep
* UDP broadcast
* SSDP
* UPnP
* DNS-SD service discovery beyond hostname advertisement
* Cloud registration
* MQTT discovery

If mDNS resolution fails, the client should simply report the connection failure to the user.

---

# Firmware Requirements

## Add mDNS Support

Use the ESP8266 mDNS library.

Advertise the device using a configurable hostname.

Example:

```cpp
const char* MDNS_HOSTNAME = "iot-led";
```

After connecting to Wi-Fi:

* Initialize mDNS.
* Register the hostname.
* Print the hostname to the Serial Monitor.

Example output:

```text
Connected to WiFi

SSID:
HomeWiFi

IP Address:
192.168.1.20

mDNS Hostname:
iot-led.local
```

---

## WebSocket Server

Keep the existing WebSocket server unchanged.

The WebSocket server should continue listening on the existing port.

Example:

```text
ws://iot-led.local:81
```

No protocol changes are required.

---

## HTTP Server

Keep the existing HTTP server unchanged.

All existing endpoints should continue working.

---

# Hostname Configuration

Define the hostname in a single location.

Example:

```cpp
const char* MDNS_HOSTNAME = "iot-led";
```

Avoid hardcoding `"iot-led"` throughout the project.

Future iterations may allow this hostname to become user-configurable.

---

# HTML Client

Update the desktop HTML client.

Remove the hardcoded IP address.

Replace:

```javascript
const ESP_IP = "192.168.1.20";
```

with:

```javascript
const ESP_HOST = "iot-led.local";
```

Use the hostname when creating the WebSocket connection.

Example:

```javascript
const socket = new WebSocket(`ws://${ESP_HOST}:81`);
```

---

# Connection Status

Improve the connection status display.

Possible states:

```text
Resolving Device...
Connecting...
Connected
Disconnected
Connection Failed
```

If the browser cannot resolve the hostname or establish the WebSocket connection:

* Display an informative message.
* Continue attempting automatic WebSocket reconnection using the existing reconnect logic.
* Do not attempt any alternative discovery methods.

---

# Automatic Reconnection

Preserve the existing reconnect logic.

When reconnecting:

* Continue using the mDNS hostname.
* Never fall back to an IP address.

---

# Captive Portal

The captive portal should continue to display:

* Assigned IP address
* Connected Wi-Fi network

Additionally, display the device hostname.

Example:

```text
Configuration Successful

Connected to:
HomeWiFi

Hostname:
iot-led.local

Assigned IP:
192.168.1.20
```

Explain that future browser connections should use the hostname rather than the IP address.

---

# Serial Debugging

Add useful debugging output.

Example:

```text
Connecting to WiFi...

Connected.

IP Address:
192.168.1.20

Starting mDNS...

Hostname:
iot-led.local

mDNS started successfully.

Starting HTTP Server...

Starting WebSocket Server...
```

If mDNS initialization fails:

```text
Failed to start mDNS.
```

Continue starting the HTTP and WebSocket servers so the failure can be diagnosed.

---

# Error Handling

If the hostname cannot be registered:

* Print an error message.
* Continue running the firmware normally.

The project should remain usable for debugging.

---

# Code Organization

Encapsulate the mDNS implementation.

Suggested functions:

* startMDNS()
* printNetworkInformation()

Avoid scattering mDNS code throughout the project.

---

# Documentation

Update the project documentation.

Explain:

* What mDNS is.
* Why it removes the need to manually configure IP addresses.
* Why `.local` hostnames only work on the local network.
* That browser and operating system support for mDNS may vary.
* That this iteration intentionally implements **only mDNS** to demonstrate zero-configuration networking, without introducing fallback discovery mechanisms.

---

# Code Quality

This project is part of an educational IoT development course.

The implementation should emphasize:

* readability
* modularity
* descriptive function names
* extensive comments
* beginner-friendly explanations

Avoid unnecessary abstraction.

---

# Required Libraries

List any new Arduino libraries required.

For example:

* ESP8266mDNS (provided with the ESP8266 board package)

If additional libraries are needed, explain why.

---

# Deliverables

Provide:

1. Updated ESP8266 firmware.
2. Updated `client/index.html`.
3. mDNS initialization implementation.
4. Updated network information display.
5. Updated captive portal success page.
6. Updated documentation explaining mDNS.
7. Testing instructions for verifying hostname resolution.
8. List of required Arduino libraries.

**Important:** Preserve all existing functionality, including captive portal provisioning, EEPROM credential storage, WebSocket-based LED control, factory reset, and automatic WebSocket reconnection. The only architectural change in this iteration should be replacing the hardcoded IP address with an mDNS hostname for device discovery.
