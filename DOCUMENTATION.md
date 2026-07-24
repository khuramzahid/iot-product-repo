# ESP8266 LED Controller — Documentation

## Project Overview

This project implements a Wi-Fi-connected LED controller using the ESP8266 (NodeMCU) microcontroller. It features captive portal Wi-Fi provisioning, real-time WebSocket LED control, MQTT fallback communication, mDNS device discovery, factory reset, and OTA firmware updates.

---

## Microservice Backend Architecture

### What is the new Architecture?

In previous iterations, the HTML client communicated directly with the ESP8266 via WebSockets, and used MQTT as a fallback.
This iteration introduces a **Microservice Backend Architecture**, which acts as a bridge between the frontend HTML client and the ESP8266 device.

The HTML client no longer communicates directly with the MQTT broker or the device. Instead, it uses HTTP REST APIs to communicate with the **Device Management Service**, which then publishes commands to the MQTT broker (HiveMQ). 
The ESP8266 subscribes to the MQTT broker to receive these commands.

Additionally, a **Firmware Service** has been introduced to manage device provisioning and OTA updates. The ESP8266 calls this service on boot to securely fetch its MQTT credentials, removing the need to hardcode them.

### Advantages of Microservices
- **Security:** Browsers no longer need to know the MQTT broker credentials.
- **Scalability:** The backend can manage thousands of devices efficiently.
- **Flexibility:** Prepares the foundation for future React Native apps or other integrations to control devices via standard REST APIs.
- **Centralized Updates:** The Firmware Service can centrally distribute firmware binaries to all devices.

### Architecture Diagram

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

### Topic Hierarchy

The device derives its unique ID from its Wi-Fi MAC address (e.g., `esp8266_AABBCCDDEEFF`), though for testing we use a hardcoded device ID.

- **Command Topic:** `iot/<device-id>/command` (ESP8266 subscribes, Backend publishes)
- **State Topic:** `iot/<device-id>/state` (ESP8266 publishes, Backend subscribes)
- **Update Topic:** `iot/<device-id>/update` (ESP8266 subscribes, Backend publishes)

---

## OTA (Over-the-Air) Firmware Updates

### What Are OTA Updates?

OTA (Over-the-Air) firmware updates allow you to upload new firmware to the ESP8266 over the local Wi-Fi network, without connecting it to your computer via USB cable.

Instead of the traditional workflow (connect USB → compile → upload), OTA lets you:
1. Compile the firmware on your computer
2. Open the HTML client in your browser
3. Select the compiled `.bin` file
4. Upload it wirelessly to the device

### Advantages Over USB Programming

| Feature | USB Upload | OTA Upload |
|---|---|---|
| Physical access to device | Required | Not required |
| USB cable | Required | Not required |
| Device can be in enclosure | No (need USB port access) | Yes |
| Update multiple devices | One at a time, manually | From any browser on the network |
| First-time setup | ✓ Required for initial flash | Cannot be used for first flash |

> **Note:** The very first firmware upload must be done via USB. After that, all subsequent updates can be done via OTA.

---

## How to Generate the Firmware Binary

### Option A: Using the Build Script (Recommended)

The project includes a `build.sh` script that automates compilation using `arduino-cli`.

#### Prerequisites

Install `arduino-cli` (one-time):

```bash
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh
sudo mv bin/arduino-cli /usr/local/bin/
```

#### Build the Firmware

```bash
cd esp8266_led_controller/
chmod +x build.sh    # Make executable (one-time)
./build.sh           # Compile and export .bin
```

The script will:
1. Install the ESP8266 board core (if needed)
2. Install the WebSockets library (if needed)
3. Compile the sketch
4. Output the `.bin` file to `build/`

The compiled binary will be at:
```
build/esp8266_led_controller.ino.bin
```

#### First-Time USB Upload

For the initial flash (before OTA is available):

```bash
./build.sh --upload                          # Auto-detect port
./build.sh --upload --port /dev/ttyUSB0      # Specific port
```

### Option B: Using the Arduino IDE

1. Open `esp8266_led_controller.ino` in the Arduino IDE
2. Go to **Tools → Board** and select **NodeMCU 1.0 (ESP-12E Module)**
3. Go to **Sketch → Export Compiled Binary**
4. The `.bin` file will appear in the sketch folder

---

## How to Upload Firmware via OTA

### Step-by-Step

1. **Build the firmware** using `./build.sh` or Arduino IDE.
2. **Move** the compiled `.bin` file to `firmware-service/firmware/latest.bin`.
3. **Open** `client/index.html` in your web browser.
4. **Click "Trigger OTA Update"**
5. The Device Management Service will publish an OTA command via MQTT to the device.
6. The ESP8266 will download the new firmware from the Firmware Service and reboot automatically.

### What Happens During OTA

```
Browser               Device Management Service           ESP8266                  Firmware Service
   │                              │                          │                            │
   │  POST /devices/.../ota       │                          │                            │
   │─────────────────────────────►│                          │                            │
   │                              │  MQTT Publish            │                            │
   │                              │─────────────────────────►│                            │
   │  200 OK                      │                          │                            │
   │◄─────────────────────────────│                          │  GET /firmware/latest.bin  │
   │                              │                          │───────────────────────────►│
   │                              │                          │  Download & Flash          │
   │                              │                          │◄───────────────────────────│
   │                              │                          │  Reboot                    │
```

---

## API Endpoints (Device Management Service)

### GET /devices/:deviceId/state
Returns the current known state of the device.

### POST /devices/:deviceId/led/on
Turns the LED on by publishing `LED_ON` to the device's command topic.

### POST /devices/:deviceId/led/off
Turns the LED off by publishing `LED_OFF`.

### POST /devices/:deviceId/ota
Triggers an OTA update.

### POST /devices/:deviceId/factory-reset
Triggers a factory reset on the device.

---

## Required Libraries

| Library | Source | Install Method |
|---|---|---|
| ESP8266WiFi | Built-in with ESP8266 board package | Automatic |
| ESP8266WebServer | Built-in with ESP8266 board package | Automatic |
| ESP8266mDNS | Built-in with ESP8266 board package | Automatic |
| EEPROM | Built-in with ESP8266 board package | Automatic |
| DNSServer | Built-in with ESP8266 board package | Automatic |
| Updater | Built-in with ESP8266 board package | Automatic |
| WebSockets | By Markus Sattler | Arduino Library Manager or `arduino-cli lib install "WebSockets"` |
| PubSubClient | By Nick O'Leary | Arduino Library Manager or `arduino-cli lib install "PubSubClient"` |
| Paho MQTT | Eclipse Foundation | Included in `index.html` via CDN |

---

## Testing Instructions

### Prerequisites

- ESP8266 (NodeMCU) board with firmware already flashed via USB
- Computer on the same Wi-Fi network as the ESP8266
- A web browser (Chrome, Firefox, Safari, Edge)

### Test 1: Verify Device Info Endpoint

1. Open a browser and navigate to `http://iot-led.local/device-info`
2. You should see JSON with `deviceName`, `firmwareVersion`, and `hostname`

### Test 2: Verify HTML Client Displays Version

1. Open `client/index.html`
2. Wait for WebSocket to connect (green "Connected" badge)
3. The "Firmware Update" section should show the current version

### Test 3: OTA Upload

1. Modify `FIRMWARE_VERSION` in the `.ino` file (e.g., change to `"1.0.1"`)
2. Run `./build.sh` to generate a new `.bin`
3. Move the `.bin` to `firmware-service/firmware/latest.bin`
4. Open `client/index.html`
5. Click "Trigger OTA Update"
6. Verify the success message appears ("OTA command sent successfully...")
7. Wait for the device to reboot and reconnect
8. Check that the device's state via backend returns the new version (if implemented)

### Test 4: Error Handling

1. Place an invalid firmware file in `firmware-service/firmware/latest.bin`
2. Click "Trigger OTA Update" in the HTML client
3. The device will attempt to download and flash it, but should reject it as invalid
4. Verify the device reboots and continues running with the old firmware

### Test 5: Controls Lockout

1. Click "Trigger OTA Update"
2. Verify all LED buttons and Factory Reset are disabled briefly while the command is sent
3. After completion (success or failure of the backend request), verify controls are re-enabled

### Test 6: MQTT Fallback

1. Connect to the device via the HTML client. Verify both "WS" and "MQTT" show as "Connected".
2. Turn the LED ON/OFF and verify it works.
3. Simulate a WebSocket failure (e.g., by changing the `WS_URL` in the browser console, or disconnecting the device from mDNS).
4. Verify the WS connection shows "Disconnected" or "Reconnecting...".
5. Click the ON/OFF buttons — they should still work, sending commands via MQTT!
6. Check the Serial Monitor; it should indicate: `[COMMAND] Received LED_ON via MQTT`.

### Test 7: Existing Functionality

After OTA and MQTT integration, verify all previous features still work:
- LED ON/OFF via WebSocket
- Real-time state sync across multiple browser windows via both transports
- Factory Reset
- mDNS hostname resolution

---

## Troubleshooting

| Problem | Solution |
|---|---|
| `arduino-cli` not found | Install it: `curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh \| sh` |
| Build fails: board not found | Run `arduino-cli core install esp8266:esp8266` |
| OTA upload fails: "Not enough flash space" | Your firmware may be too large for the flash partition |
| Progress bar stuck at 0% | Check that the device is reachable at `iot-led.local` |
| Device doesn't reboot after upload | Check Serial Monitor for error messages |
| Version doesn't update after OTA | Verify you changed `FIRMWARE_VERSION` before building |
| mDNS doesn't resolve | Try using the IP address directly, or install Bonjour (Windows) |

---

## Firmware Version History

| Version | Iteration | Description |
|---|---|---|
| 1.0.0 | 5 | OTA firmware updates, device info endpoint, build script |
