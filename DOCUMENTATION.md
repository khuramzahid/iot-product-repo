# ESP8266 LED Controller — Documentation

## Project Overview

This project implements a Wi-Fi-connected LED controller using the ESP8266 (NodeMCU) microcontroller. It features captive portal Wi-Fi provisioning, real-time WebSocket LED control, mDNS device discovery, factory reset, and OTA firmware updates.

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

1. **Build the firmware** using `./build.sh` or Arduino IDE (see above)
2. **Open** `client/index.html` in your web browser
3. **Scroll down** to the "Firmware Update" section
4. The **Current Version** displays the firmware version running on the device
5. **Click "Choose Firmware"** and select the `.bin` file from the `build/` directory
6. **Click "Upload Firmware"**
7. **Watch the progress bar** — it shows upload percentage in real time
8. After upload completes, the device **reboots automatically**
9. The HTML client **reconnects** and displays the updated firmware version

### What Happens During OTA

```
Browser                          ESP8266
   │                                │
   │  POST /update (firmware.bin)   │
   │──────────────────────────────► │
   │                                │  Close WebSocket connections
   │                                │  Block LED commands
   │  Upload progress events        │
   │ ◄─ ─ ─ ─ ─ ─ ─ ─ ─ ─ ─ ─ ─ ─│  Write chunks to flash
   │                                │
   │  200 OK (success JSON)         │
   │ ◄──────────────────────────────│
   │                                │  Reboot
   │                                │
   │  WebSocket reconnect           │
   │──────────────────────────────► │
   │                                │  Running new firmware
   │  GET /device-info              │
   │──────────────────────────────► │
   │  {"firmwareVersion":"1.0.1"}   │
   │ ◄──────────────────────────────│
```

### Why the Device Reboots

After writing new firmware to flash memory, the ESP8266 must reboot so the bootloader loads the new firmware image. This is automatic — you don't need to do anything.

### Why WebSocket Connections Close During OTA

Writing to flash memory is a critical operation that requires:
- **Maximum available RAM** — WebSocket connections consume memory
- **No interference** — LED control commands could cause timing issues
- **Data integrity** — the flash write must complete without interruption

The HTML client handles this gracefully — it shows "Device Restarting..." and reconnects automatically.

---

## API Endpoints

### GET /device-info

Returns device information including firmware version.

**Response:**
```json
{
  "deviceName": "ESP8266 LED Controller",
  "firmwareVersion": "1.0.0",
  "hostname": "iot-led.local"
}
```

### POST /update

Accepts a firmware `.bin` file as multipart/form-data upload.

**Success Response (200):**
```json
{
  "status": "success",
  "message": "Firmware updated successfully"
}
```

**Error Response (500):**
```json
{
  "status": "error",
  "message": "Error description"
}
```

### POST /factory-reset

Clears stored Wi-Fi credentials and restarts the device in Setup Mode.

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
3. Open `client/index.html`
4. Select the new `.bin` file
5. Click "Upload Firmware"
6. Verify the progress bar advances to 100%
7. Verify the success message appears
8. Wait for reconnection
9. Verify the version display updates to "1.0.1"

### Test 4: Error Handling

1. Select a non-firmware file (e.g., a `.txt` file renamed to `.bin`)
2. Upload it — the device should reject it and show an error
3. Verify the device continues running with the old firmware

### Test 5: Controls Lockout

1. Select a `.bin` file and click Upload
2. During upload, verify all LED buttons and Factory Reset are disabled
3. After completion (success or failure), verify controls are re-enabled

### Test 6: Existing Functionality

After OTA, verify all previous features still work:
- LED ON/OFF via WebSocket
- Real-time state sync across multiple browser windows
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
