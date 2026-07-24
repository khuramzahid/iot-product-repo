# Prompt for Antigravity IDE

You are implementing **Iteration 7** of an ESP8266-based IoT project. **Do not rewrite the project from scratch.** Extend the existing implementation while preserving all current functionality.

The current project already supports:

* Wi-Fi provisioning using a captive portal
* EEPROM credential storage
* mDNS device discovery
* HTTP server
* WebSocket server
* Browser-based HTML client
* MQTT communication with HiveMQ
* OTA firmware updates
* Factory reset

This iteration introduces a **microservice-based backend architecture** that separates device management from the browser and prepares the project for future React Native and cloud integrations.

---

# Objective

Replace the current architecture where the HTML client communicates directly with the MQTT broker.

Introduce two backend microservices:

1. **Device Management Service**
2. **Firmware Service**

The ESP8266 should obtain its MQTT configuration from the Firmware Service via HTTP.

The HTML client should no longer communicate directly with HiveMQ.

Instead, it should communicate only with the Device Management Service using HTTP REST APIs.

The Device Management Service will publish MQTT messages on behalf of the HTML client.

OTA firmware updates should also be initiated using MQTT commands instead of uploading firmware directly from the browser.

---

# New Architecture

```text
                     HTML Client
                          │
                     HTTP REST
                          │
                          ▼
             Device Management Service
                          │
                   MQTT Publish
                          │
                          ▼
                    HiveMQ Broker
                          ▲
                          │
                 MQTT Subscribe
                          │
                     ESP8266 Device
                          │
                    HTTP GET
                          │
                          ▼
                 Firmware Service
```

---

# Technology Stack

Use:

* Docker Compose
* Node.js
* NestJS
* MQTT.js
* Express (if appropriate)
* TypeScript

Each microservice should have its own Dockerfile.

---

# Docker Compose

Create a Docker Compose project containing:

```text
firmware-service

device-management-service
```

HiveMQ Cloud will continue to be used.

Do not include Mosquitto.

Both services should communicate over the Docker network.

Expose appropriate HTTP ports.

---

# Firmware Service

The Firmware Service should expose REST endpoints for ESP8266 devices.

Its responsibilities are:

* Firmware distribution
* MQTT configuration
* Device bootstrap information

It should **not** connect to the MQTT broker.

---

# Device Bootstrap Endpoint

Implement:

```text
GET /devices/:deviceId/bootstrap
```

The ESP8266 should call this endpoint immediately after successfully connecting to Wi-Fi.

The response should include:

```json
{
    "deviceId":"device123",

    "mqtt":{

        "host":"broker.hivemq.com",

        "port":1883,

        "username":"username",

        "password":"password"

    },

    "firmware":{

        "latestVersion":"1.0.0",

        "downloadUrl":"http://<server-ip>:8080/firmware/latest.bin"

    }
}
```

The Device ID remains hard-coded inside the firmware.

No user authentication is required.

---

# Firmware Download

Implement:

```text
GET /firmware/latest.bin
```

Return the latest firmware binary.

The firmware file should simply exist inside the Firmware Service.

Future iterations may automate publishing.

---

# Firmware Version Endpoint

Implement:

```text
GET /firmware/version
```

Response:

```json
{
    "version":"1.0.0"
}
```

---

# ESP8266 Boot Sequence

After connecting to Wi-Fi:

1. Read the hard-coded Device ID.
2. Call:

```text
GET /devices/{deviceId}/bootstrap
```

3. Parse the response.
4. Configure MQTT using the returned values.
5. Connect to HiveMQ.
6. Subscribe to its MQTT topics.

Do not hard-code:

* MQTT host
* MQTT port
* MQTT username
* MQTT password

Only the Device ID remains hard-coded.

---

# OTA Workflow

Remove the browser upload implementation from the previous iteration.

Instead:

The Device Management Service publishes an OTA command.

Example topic:

```text
iot/device123/update
```

Payload:

```json
{
    "version":"1.1.0"
}
```

When the ESP8266 receives this command:

* Call the Firmware Service.
* Check the latest version.
* Download:

```text
GET /firmware/latest.bin
```

Perform OTA update.

Restart.

Reconnect to MQTT.

Publish success.

---

# Device Management Service

This service connects to HiveMQ.

Responsibilities:

* Publish LED commands
* Publish OTA commands
* Publish reboot commands
* Publish factory reset commands
* Future device management

---

# REST API

The HTML client communicates only with the Device Management Service.

Implement endpoints similar to:

```text
POST /devices/:deviceId/led/on
```

```text
POST /devices/:deviceId/led/off
```

```text
POST /devices/:deviceId/ota
```

```text
POST /devices/:deviceId/reboot
```

```text
POST /devices/:deviceId/factory-reset
```

Each endpoint should publish the appropriate MQTT message.

---

# HTML Client

Update the HTML client.

Remove:

* MQTT library
* MQTT connection
* MQTT configuration

The browser should never communicate directly with HiveMQ.

Instead, every operation should be performed using HTTP requests to the Device Management Service.

Examples:

```text
Turn LED ON
```

↓

```text
POST /devices/device123/led/on
```

↓

Device Management Service

↓

MQTT Publish

↓

ESP8266

---

OTA

↓

```text
POST /devices/device123/ota
```

↓

MQTT Publish

↓

ESP downloads firmware

---

# MQTT Topics

Continue using unique topics.

Example:

```text
iot/device123/command

iot/device123/state

iot/device123/update
```

Future devices should simply change Device ID.

---

# Device State

The ESP8266 should continue publishing state updates.

Example:

```text
iot/device123/state
```

The Device Management Service should subscribe to device state topics.

Expose:

```text
GET /devices/:deviceId/state
```

Return:

```json
{
    "led":"ON",

    "online":true,

    "firmwareVersion":"1.0.0"
}
```

Maintain the latest known device state in memory.

---

# Serial Debugging

ESP8266

Examples:

```text
Requesting bootstrap configuration...

Bootstrap successful.

Connecting to MQTT...

Connected.

Waiting for commands...

OTA command received.

Downloading firmware...

Firmware updated successfully.

Restarting...
```

---

# Code Organization

Firmware

Suggested functions:

* downloadBootstrap()
* configureMQTT()
* checkFirmwareVersion()
* downloadFirmware()
* performOTA()

---

Firmware Service

Suggested modules:

* FirmwareController
* BootstrapController
* FirmwareService

---

Device Management Service

Suggested modules:

* DeviceController
* MQTTService
* DeviceStateService

---

# Documentation

Update the project documentation.

Explain:

* Why browser applications should not directly manage MQTT credentials.
* Benefits of introducing backend microservices.
* Separation of responsibilities.
* Bootstrap configuration.
* OTA workflow.
* Future compatibility with React Native.
* How this architecture can scale to many devices.

Include an architecture diagram similar to:

```text
HTML Client
      │
 HTTP REST
      ▼
Device Management Service
      │
 MQTT Publish
      ▼
 HiveMQ
      ▲
 MQTT Subscribe
      │
 ESP8266
      │
 HTTP
      ▼
Firmware Service
```

---

# Code Quality

This project is intended for an educational IoT course.

The implementation should prioritize:

* readability
* modularity
* maintainability
* descriptive naming
* extensive comments
* beginner-friendly explanations

Avoid unnecessary abstractions while following clean architecture principles.

---

# Deliverables

Provide:

1. Docker Compose project.
2. Firmware Service.
3. Device Management Service.
4. Updated ESP8266 firmware.
5. Updated HTML client.
6. MQTT bootstrap implementation.
7. OTA-over-MQTT implementation.
8. REST API documentation.
9. Updated architecture documentation.
10. Setup and testing instructions.

**Important:** Preserve all existing functionality—Wi-Fi provisioning, EEPROM credential storage, mDNS discovery, WebSocket-based LED control (if still used for direct LAN communication), OTA support, and factory reset—while introducing this microservice architecture. The design should serve as the foundation for the next iteration, where the HTML client will be replaced by a React Native application that communicates with the same backend APIs without requiring changes to the ESP8266 firmware.

---

# Setup & Run Instructions (Iteration 7)

Follow these steps to run the complete Microservice Backend Architecture:

### 1. Environment Configuration
Copy the `.env.example` file to create your own `.env` file in the root directory:
```bash
cp .env.example .env
```
You can then edit `.env` to configure your specific MQTT broker credentials if needed.


## 2. Start the Backend Microservices
Both the `device-management-service` and `firmware-service` are orchestrated using Docker Compose.

Open a terminal in the root of this repository and run:
```bash
docker-compose up --build
```
- **Firmware Service** will be available at `http://localhost:8080`.
- **Device Management Service** will be available at `http://localhost:3000`.

## 3. Configure and Flash the ESP8266
The ESP8266 needs to know the IP address of your machine to fetch its configuration from the Firmware Service.

1. Open `esp8266_led_controller/esp8266_led_controller.ino`.
2. Find the following line near the top:
   ```cpp
   const char* BACKEND_SERVER_IP = "192.168.1.100"; // IMPORTANT: Change this
   ```
3. Change `"192.168.1.100"` to your computer's actual local Wi-Fi IP address.
4. Compile and flash the firmware to your ESP8266 using the Arduino IDE or via USB using `./build.sh --upload`.

## 4. Run the HTML Client
1. Open the `esp8266_led_controller/client/index.html` file in any modern web browser.
2. The UI will connect directly to the Device Management Service REST APIs running on `localhost:3000`.
3. You should see "Backend: Connected". 
4. You can now use the UI to toggle the LED, trigger OTA updates, or perform factory resets—all of which are routed through the NestJS backend via MQTT!

## 5. Testing OTA Updates
1. Increment the `FIRMWARE_VERSION` in `esp8266_led_controller.ino` (e.g., to `"1.1.0"`).
2. Run `./build.sh` to generate the new `.bin` file.
3. Move the compiled `.bin` file to `firmware-service/firmware/latest.bin` (overwrite the dummy file).
4. Go to the HTML Client and click **Trigger OTA Update**. The device will receive the command via MQTT, download the new firmware from the Firmware Service, and reboot automatically.
