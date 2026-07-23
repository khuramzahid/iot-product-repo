# Prompt for Antigravity IDE

You are implementing **Iteration 5** of an ESP8266-based IoT project. **Do not rewrite the project from scratch.** Extend the existing implementation while preserving all current functionality.

The current project already supports:

* Captive portal Wi-Fi provisioning
* EEPROM credential storage
* mDNS device discovery
* HTTP server
* WebSocket server
* External HTML client
* Real-time LED control
* Factory reset
* Automatic WebSocket reconnection

This iteration focuses on enabling **Over-the-Air (OTA) firmware updates**.

---

# Objective

The goal of this iteration is to allow firmware updates to be performed over the local Wi-Fi network without connecting the ESP8266 to the computer via USB.

The workflow should be:

```text
Arduino IDE
        │
        ▼
Compile Firmware (.bin)
        │
        ▼
HTML Client
        │
Select Firmware File
        │
        ▼
Upload via HTTP
        │
        ▼
ESP8266
        │
Validate Firmware
        │
Write to Flash
        │
Reboot
        │
Reconnect
```

The update process should occur entirely over the local network.

---

# Scope

Implement OTA firmware updates using the existing HTTP server.

Do **not** use ArduinoOTA, which requires the Arduino IDE's built-in OTA upload mechanism.

Instead, implement an HTTP-based firmware upload that allows the browser-based HTML client to upload a compiled `.bin` firmware image.

The OTA process should integrate cleanly with the existing firmware architecture.

---

# Firmware Requirements

## OTA Endpoint

Add a new HTTP endpoint.

Example:

```text
POST /update
```

This endpoint should:

* Receive the uploaded firmware image.
* Stream the firmware to flash memory.
* Validate the upload.
* Return a success or failure response.
* Restart the ESP8266 automatically after a successful update.

Use the ESP8266 `Update` library.

Avoid buffering the entire firmware in RAM.

Firmware should be written incrementally as data is received.

---

# Update Safety

Before starting an update:

* Stop accepting new WebSocket connections.
* Close existing WebSocket connections gracefully.
* Reject any new LED control requests.

During the update:

* Do not perform normal device operations.
* Keep memory usage low.
* Report upload progress.

---

# Version Information

Introduce firmware versioning.

Define the firmware version in one place.

Example:

```cpp
const char* FIRMWARE_VERSION = "1.0.0";
```

Expose the version through the existing `/device-info` endpoint (or create one if it does not already exist).

Example JSON:

```json
{
    "deviceName": "Living Room Lamp",
    "firmwareVersion": "1.0.0",
    "hostname": "iot-led.local"
}
```

The HTML client should display the current firmware version.

---

# HTML Client

Extend the existing desktop HTML client.

Preserve all existing functionality.

Add a new section:

```text
Firmware Update

Current Version:
1.0.0

Choose Firmware

[ Select File ]

Upload
```

The file selector should accept:

```text
.bin
```

firmware files only.

---

# Upload Progress

Display upload progress.

Example:

```text
Uploading...

15%

38%

62%

91%

100%
```

A progress bar is preferred.

Disable all other controls during the update.

---

# Success Handling

After a successful upload:

Display:

```text
Firmware uploaded successfully.

Device is restarting...
```

After reboot:

The HTML client should automatically reconnect using the existing reconnect logic.

Once reconnected:

Retrieve the firmware version again.

Display the updated version.

---

# Failure Handling

If the update fails:

Display an informative error.

Examples:

```text
Firmware validation failed.
```

```text
Upload interrupted.
```

```text
Insufficient flash space.
```

The device should continue running the previous firmware whenever possible.

---

# Firmware File

The HTML client should not build firmware.

Instead, assume the firmware has already been compiled on the development computer.

The user workflow should be:

1. Build firmware in Arduino IDE.
2. Export compiled binary.
3. Open HTML client.
4. Select the generated `.bin` file.
5. Upload to the ESP8266.

No automatic compilation is required.

---

# Browser Implementation

Use modern browser APIs.

Use:

* HTML File Input
* JavaScript
* XMLHttpRequest or Fetch API with upload progress support

Avoid external JavaScript libraries.

Everything should remain self-contained.

---

# HTTP Responses

Return meaningful HTTP status codes.

Examples:

```text
200 OK
```

Successful upload.

```text
400 Bad Request
```

Invalid firmware.

```text
500 Internal Server Error
```

Flash write failure.

---

# Security

This iteration should remain suitable for a trusted local development environment.

Do not implement authentication yet.

However:

Organize the OTA implementation so authentication can easily be added in a future iteration.

---

# Serial Debugging

Provide detailed logs.

Example:

```text
OTA Update Requested

Receiving Firmware...

Writing Flash...

25%

50%

75%

100%

Firmware Update Complete

Restarting...
```

If an error occurs:

```text
OTA Failed

Flash Write Error
```

---

# Code Organization

Encapsulate OTA functionality.

Suggested functions:

* initializeOTAEndpoints()
* handleOTAUpload()
* beginFirmwareUpdate()
* processFirmwareChunk()
* finalizeFirmwareUpdate()

Keep OTA code separate from LED control logic.

---

# Documentation

Update the project documentation.

Explain:

* What OTA firmware updates are.
* Advantages over USB programming.
* How the firmware image is generated.
* How to export a compiled binary from the Arduino IDE.
* How the browser uploads the firmware.
* Why the device automatically reboots.
* Why WebSocket connections are temporarily closed during the update.

---

# Required Libraries

Use only libraries available with the ESP8266 Arduino Core whenever possible.

Expected libraries include:

* ESP8266WebServer
* Update
* ESP8266WiFi
* ESP8266mDNS

Do not introduce unnecessary third-party dependencies.

---

# Deliverables

Provide:

1. Updated ESP8266 firmware.
2. Updated `client/index.html`.
3. OTA upload endpoint implementation.
4. Browser-based firmware upload implementation.
5. Upload progress UI.
6. Firmware version reporting.
7. Updated `/device-info` endpoint (if required).
8. Documentation describing the OTA workflow.
9. Testing instructions.
10. List of required libraries.

**Important:** Preserve all existing functionality, including captive portal provisioning, EEPROM storage, mDNS discovery, WebSocket-based LED control, factory reset, and automatic reconnection. The OTA implementation should integrate cleanly into the existing architecture.
