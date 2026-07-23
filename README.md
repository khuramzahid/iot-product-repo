# Prompt for Antigravity IDE

You are implementing **Iteration 3** of an ESP8266-based IoT project. **Do not rewrite the project from scratch.** Instead, build upon the existing Iteration 2 implementation, preserving all existing functionality unless explicitly stated otherwise.

The existing project already includes:

* ESP8266 connected to a home Wi-Fi network
* External HTML client
* WebSocket-based real-time communication
* LED control
* Multiple client support
* Automatic WebSocket reconnection

This iteration focuses exclusively on improving the Wi-Fi provisioning and device management experience.

---

# Objective

The goal of this iteration is to eliminate hard-coded Wi-Fi credentials by introducing a **first-boot provisioning flow using a captive portal**, while storing Wi-Fi credentials persistently in EEPROM.

The existing WebSocket-based LED control architecture must remain fully functional and unchanged.

---

# Architecture

The firmware should operate in two modes.

```text
Power On
    │
    ▼
Read EEPROM
    │
    ├── Credentials exist
    │       │
    │       ▼
    │  Connect to Home WiFi (20s timeout)
    │       │
    │       ├── Success → NORMAL MODE
    │       │               • HTTP Server
    │       │               • WebSocket Server
    │       │               • LED Control
    │       │
    │       └── Failure → SETUP MODE
    │
    └── No credentials
            │
            ▼
       SETUP MODE
            │
            • SoftAP
            • Captive Portal
            • Wi-Fi Scan
            • Credential Form
```

---

# Objectives for this Iteration

This iteration should:

* Remove the hard-coded `WIFI_SSID` and `WIFI_PASSWORD` constants.
* Store Wi-Fi credentials persistently in EEPROM.
* Automatically connect using stored credentials on boot.
* Enter provisioning mode when credentials are unavailable.
* Enter provisioning mode if connection fails within a configurable timeout.
* Implement a captive portal for first-time setup.
* Scan nearby Wi-Fi networks and display them in a dropdown list.
* Use `DNSServer` so phones and laptops automatically detect the captive portal.
* Add factory reset functionality.
* Update the desktop HTML client with a Factory Reset button.
* Preserve all existing LED control and WebSocket functionality.

---

# EEPROM Storage

Implement persistent storage for:

* Wi-Fi SSID
* Wi-Fi Password

Store these inside EEPROM using a dedicated data structure.

The structure should include:

* Magic marker
* SSID
* Password

The magic marker should distinguish valid credentials from uninitialized EEPROM.

Encapsulate EEPROM operations into dedicated functions.

Suggested functions:

* loadCredentials()
* saveCredentials()
* clearCredentials()

EEPROM logic should not be scattered throughout the project.

---

# Boot Behaviour

When the ESP8266 powers on:

### Case 1

If valid credentials exist:

* Read credentials from EEPROM.
* Attempt connection to Wi-Fi.
* Use a configurable timeout (approximately 20 seconds).
* Display connection progress on the Serial Monitor.

If successful:

* Print SSID.
* Print assigned IP address.
* Start HTTP Server.
* Start WebSocket Server.

If connection fails:

* Enter Setup Mode automatically.

---

### Case 2

If credentials do not exist:

Skip station mode completely.

Immediately enter Setup Mode.

---

# Setup Mode

The ESP8266 should create a Wi-Fi Access Point.

Example:

```
SSID:
ESP8266-Setup

Password:
12345678
```

The AP should host a captive portal.

Print to Serial:

```
Provisioning Mode

Connect to:

ESP8266-Setup

Portal:

http://192.168.4.1
```

---

# Captive Portal

Create a clean provisioning page.

The page should contain:

* Project title
* Brief instructions
* Dropdown containing nearby Wi-Fi networks
* Refresh button
* Password field
* Save button

The UI should be responsive and modern.

---

# Wi-Fi Scan

When the provisioning page loads:

Scan nearby Wi-Fi networks.

Populate the dropdown with:

* SSID
* Signal strength (RSSI)

Expose a dedicated endpoint such as:

```
GET /scan
```

Return JSON.

The provisioning page should populate the dropdown using JavaScript.

---

# Saving Credentials

When the user presses Save:

The firmware should:

* Receive credentials through HTTP POST.
* Validate input.
* Attempt Wi-Fi connection without immediately saving to EEPROM.

If connection succeeds:

* Save credentials.
* Commit EEPROM.
* Return a success page.

The success page should display:

```
Configuration Successful

Connected to:

<Home WiFi>

Assigned IP:

192.168.x.x
```

The assigned IP must be clearly visible because it will later be entered into the desktop HTML client.

Restart the ESP8266 after a short delay.

---

If the connection fails:

Display an error page explaining that the connection failed.

Remain in Setup Mode.

Do not erase EEPROM.

Allow the user to retry.

---

# DNS Captive Portal

Implement DNS redirection using `DNSServer`.

Unknown DNS requests should resolve to:

```
192.168.4.1
```

This should allow phones and laptops to automatically launch the captive portal.

---

# External HTML Client

Update the existing desktop HTML client.

Preserve:

* WebSocket communication
* LED controls
* Connection status
* Auto reconnect

Add:

```
Factory Reset
```

button.

Use a visually distinct style to indicate a destructive action.

---

# Factory Reset

Implement a Factory Reset API.

Example:

```
POST /factory-reset
```

When called:

* Close WebSocket connections gracefully.
* Clear EEPROM credentials.
* Commit EEPROM.
* Return HTTP success.
* Restart the ESP8266.

After restart:

The device should enter Setup Mode.

---

# Hardware Reset Behaviour

Provide a practical mechanism for clearing stored credentials using the hardware.

Because the ESP8266 RESET button cannot reliably be distinguished from every other reset source, implement a robust solution.

Examples include:

* Holding the BOOT/FLASH button during startup.
* Using reset reason detection where appropriate.

Document the chosen approach.

Avoid assuming that the RESET button alone can always be uniquely detected.

---

# Serial Output

Provide detailed debugging output.

Examples:

```
Loading credentials...

Credentials found.

Connecting to WiFi...

Connected.

SSID:
HomeWiFi

IP:
192.168.1.55
```

Provisioning:

```
No credentials found.

Entering Setup Mode...

Access Point:
ESP8266-Setup

Portal:
http://192.168.4.1
```

Saving:

```
Received credentials.

Connecting...

Connection successful.

Saving credentials.

Restarting...
```

Factory Reset:

```
Factory Reset Requested.

Clearing EEPROM...

Restarting...
```

---

# Code Organization

Refactor the firmware into well-defined functions.

Suggested functions:

* loadCredentials()
* saveCredentials()
* clearCredentials()
* connectToStoredWiFi()
* startProvisioningMode()
* scanAvailableNetworks()
* handleProvisioningPage()
* handleProvisionRequest()
* handleFactoryReset()
* startHTTPServer()
* startWebSocketServer()

Each function should have a single responsibility.

---

# Code Quality

The project is intended for an educational IoT course.

The implementation should prioritize:

* readability
* maintainability
* modularity
* beginner-friendly code
* extensive comments
* descriptive function names

Avoid unnecessary optimization or abstraction.

---

# Required Libraries

Prefer libraries included with the ESP8266 board package whenever possible.

If additional libraries are required (for example, `WebSockets` by Markus Sattler), list them clearly and explain why they are needed.

---

# Deliverables

Provide:

1. Updated ESP8266 firmware.
2. Updated external `client/index.html`.
3. EEPROM credential storage implementation.
4. Captive portal implementation.
5. Wi-Fi scanning implementation.
6. DNS captive portal implementation.
7. Factory reset implementation.
8. Explanation of the complete provisioning workflow.
9. Updated testing instructions.
10. List of all required Arduino libraries.

Do **not** remove or alter the existing WebSocket-based LED control functionality.