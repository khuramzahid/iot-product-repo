# Sequence Diagrams

These sequence diagrams illustrate the interactions between the ESP8266 device, the microservices, the MQTT broker, and the HTML client in the Iteration 8 architecture.

They are formatted to be directly pasted into [sequencediagram.org](https://sequencediagram.org/).

## 1. Device Provisioning (First Boot)

```text
title 1. Device Provisioning (First Boot)

participant "ESP8266" as Device
participant "Firmware Service (8080)" as FS
participant "PostgreSQL (firmware_db)" as DB

Device->Device: Boot
Device->Device: Read EEPROM (Check Device ID)
opt No Device ID found
    Device->FS: POST /devices/provision
    FS->DB: UPDATE device_id_pool SET allocated = TRUE RETURNING device_id
    DB-->FS: DEVICE-000381
    FS-->Device: 201 Created { "deviceId": "DEVICE-000381" }
    Device->Device: Save DEVICE-000381 to EEPROM
end
Device->FS: GET /devices/DEVICE-000381/bootstrap
FS-->Device: 200 OK (MQTT Credentials)
```

## 2. User Authentication & Device Claiming

```text
title 2. User Authentication & Device Claiming

participant "User (Browser)" as User
participant "Device Management Service" as DMS
participant "PostgreSQL (dms_db)" as DB

User->DMS: POST /auth/login { email, password }
DMS->DB: Verify credentials
DB-->DMS: User Profile
DMS-->User: 200 OK { token: "eyJ..." }

User->DMS: POST /devices/claim { deviceId: "DEVICE-000381" } (Bearer token)
DMS->DB: Check if device exists and is unclaimed
DB-->DMS: Valid
DMS->DB: UPDATE devices SET claimed_by = UserID
DMS-->User: 200 OK (Claim Successful)
```

## 3. Real-Time State Updates (No Polling)

```text
title 3. Real-Time State Updates (No Polling)

participant "ESP8266" as Device
participant "HiveMQ Broker" as Broker
participant "Device Management Service" as DMS
participant "HTML Client (WebSocket)" as Client

note over Client, DMS: WebSocket connection established after login

Device->Broker: MQTT Publish (iot/DEVICE-000381/state, "ON")
Broker->DMS: MQTT Message Received
DMS->DMS: Update PostgreSQL (led_state='ON')
DMS->DMS: Lookup device owner (UserID)
DMS->Client: WS Push { type: "state_update", data: { led: "ON" } }
Client->Client: Update UI instantly
```

## 4. Over-The-Air (OTA) Update

```text
title 4. Over-The-Air (OTA) Update

participant "HTML Client" as Client
participant "Device Management Service" as DMS
participant "HiveMQ Broker" as Broker
participant "ESP8266" as Device
participant "Firmware Service" as FS

Client->DMS: POST /devices/DEVICE-000381/ota (Bearer token)
DMS->Broker: MQTT Publish (iot/DEVICE-000381/update, { "version": "1.1.0" })
DMS-->Client: 200 OK (Command Sent)

Broker->Device: MQTT Message Received
Device->Device: Parse target version
Device->FS: GET /firmware/latest.bin
FS-->Device: Binary Stream (.bin)
Device->Device: Flash memory & Reboot
```