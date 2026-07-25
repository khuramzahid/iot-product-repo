# ESP8266 IoT Platform — Documentation

## Project Overview

This project implements a multi-user, scalable Wi-Fi-connected IoT platform using the ESP8266 (NodeMCU) microcontroller. It features device provisioning, JWT authentication, device claiming, captive portal Wi-Fi configuration, real-time WebSocket state synchronization, and MQTT backend communication.

---

## Multi-User Platform Architecture

### What is the new Architecture?

In Iteration 8, the project transformed from a single-device demo into a full multi-user IoT platform. 
The HTML client no longer communicates directly with the MQTT broker or the device. Instead, it uses HTTP REST APIs and a WebSocket Gateway provided by the **Device Management Service**.

### Key Changes in Iteration 8

1. **Backend-Managed Provisioning:** Device IDs are no longer hard-coded in the firmware. When an ESP8266 boots for the first time, it requests a unique Device ID from the **Firmware Service** and permanently stores it in EEPROM.
2. **User Authentication:** The HTML client requires users to create an account and log in using JWT (JSON Web Tokens).
3. **Device Claiming:** A provisioned device belongs to the "manufacturer" until a registered user claims it using its Device ID. Once claimed, only that user can control it.
4. **WebSocket Push Architecture:** The HTML client no longer polls the backend for state updates. The Device Management Service pushes state changes in real-time over an authenticated WebSocket connection.

### Architecture Diagram

```text
                     HTML Client (SPA)
                          │
               REST + WebSocket (JWT)
                          │
                          ▼
             Device Management Service (PostgreSQL)
                          │
                   MQTT Publish/Subscribe
                          │
                          ▼
                    HiveMQ Broker
                          ▲
                          │
                     MQTT Client
                          │
                       ESP8266
                          │
                     HTTP Bootstrap & Provision
                          │
                          ▼
                 Firmware Service (PostgreSQL)
```

---

## Lifecycle of a Device

### 1. Manufacturing (Provisioning)
When the ESP8266 is flashed and boots for the first time, it has no Device ID. It connects to Wi-Fi (via captive portal if necessary) and makes an HTTP POST to `Firmware Service -> /devices/provision`. The backend allocates a unique ID (e.g., `DEVICE-000381`) from its PostgreSQL database pool and returns it. The device saves this to EEPROM. It is now "provisioned".

### 2. Customer Setup (Captive Portal)
The customer powers on the device. It broadcasts an access point (AP). The user connects, selects their home Wi-Fi, and enters the password. Upon success, the captive portal displays a "Success" screen showing the **Device ID**.

### 3. Claiming (Ownership)
The customer logs into the HTML Client (Device Management Service). They click "Claim Device" and enter the Device ID. The backend verifies the device exists in its database and hasn't been claimed yet. It then associates the device with the user's account in the PostgreSQL database.

### 4. Operation
The device uses its Device ID to subscribe to MQTT topics (`iot/DEVICE-000381/command`). When the user clicks "Turn On" in the HTML client, a REST request is sent to the Device Management Service, which verifies ownership and publishes `LED_ON` to MQTT.

---

## Why Polling Was Removed

Previously, the HTML client used `setInterval` to send an HTTP GET request to `/devices/:id/state` every 2 seconds. This was inefficient and didn't scale well.

**The New WebSocket Approach:**
1. The Device Management Service subscribes to all MQTT state topics (`iot/+/state`).
2. When the ESP8266 publishes a state change to MQTT, the backend receives it and updates PostgreSQL.
3. The backend identifies which user owns the device.
4. The backend pushes a targeted JSON message via its WebSocket Gateway to that specific user's open browser connection.
5. The HTML client instantly updates the UI.

This provides instant feedback without wasting network bandwidth on continuous polling.

---

## Separation of Responsibilities

### Firmware Service (Port 8080)
- **Database:** `firmware_db` (PostgreSQL)
- **Roles:**
  - Allocating unique Device IDs from a predefined pool.
  - Providing the Bootstrap configuration (MQTT broker details).
  - Serving OTA firmware binaries (`/firmware/latest.bin`).
- **Does NOT know about:** Users, claiming, MQTT, WebSockets.

### Device Management Service (Port 3000)
- **Database:** `device_management_db` (PostgreSQL)
- **Roles:**
  - User registration and JWT authentication.
  - Device ownership mapping (Claiming).
  - Bridging REST commands to MQTT.
  - Bridging MQTT state updates to WebSockets.
- **Does NOT know about:** Provisioning pools, firmware binaries.

---

## Database Schema (PostgreSQL)

### Device Management DB
- `users`: id, email, password_hash, created_at
- `devices`: id, device_id, allocated, claimed, claimed_by, firmware_version, hostname, online, last_seen, led_state

### Firmware DB
- `device_id_pool`: id, device_id, allocated, allocated_at

---

## API Endpoints

### Auth (Device Management Service)
- `POST /auth/register`: Create a new account.
- `POST /auth/login`: Authenticate and receive a JWT.
- `GET /auth/profile`: Get the authenticated user's profile.

### Devices (Device Management Service)
- `POST /devices/claim`: Claim a provisioned device using its ID.
- `GET /devices/my-devices`: List all devices owned by the user.
- `GET /devices/:deviceId/state`: Get current state.
- `POST /devices/:deviceId/led/on`: Send ON command.
- `POST /devices/:deviceId/led/off`: Send OFF command.
- `POST /devices/:deviceId/ota`: Trigger OTA update.
- `POST /devices/:deviceId/factory-reset`: Trigger factory reset.

### Firmware (Firmware Service)
- `POST /devices/provision`: Allocate a new Device ID.
- `GET /devices/:deviceId/bootstrap`: Get MQTT credentials.
- `GET /firmware/latest.bin`: Download OTA binary.
