# 1. Device Bootstrap (ESP gets MQTT config)

```text
title Device Bootstrap
ESP8266->FirmwareService: GET /devices/device123/bootstrap
FirmwareService-->ESP8266: MQTT host, port, username, password
ESP8266->HiveMQ: CONNECT
HiveMQ-->ESP8266: CONNACK
ESP8266->HiveMQ: SUBSCRIBE iot/device123/command
ESP8266->HiveMQ: SUBSCRIBE iot/device123/update
ESP8266->HiveMQ: PUBLISH iot/device123/state (ONLINE)
```

---

# 2. LED ON via HTML Client → Backend → MQTT → ESP

```text
title LED ON Command
HTMLClient->DeviceManagementService: POST /devices/device123/led/on
DeviceManagementService->HiveMQ: PUBLISH iot/device123/command {LED_ON}
HiveMQ-->ESP8266: LED_ON
ESP8266->ESP8266: Turn LED ON
ESP8266->HiveMQ: PUBLISH iot/device123/state {ON}
HiveMQ-->DeviceManagementService: ON
DeviceManagementService-->HTMLClient: 200 OK
```

---

# 3. LED OFF via HTML Client → Backend → MQTT → ESP

```text
title LED OFF Command
HTMLClient->DeviceManagementService: POST /devices/device123/led/off
DeviceManagementService->HiveMQ: PUBLISH iot/device123/command {LED_OFF}
HiveMQ-->ESP8266: LED_OFF
ESP8266->ESP8266: Turn LED OFF
ESP8266->HiveMQ: PUBLISH iot/device123/state {OFF}
HiveMQ-->DeviceManagementService: OFF
DeviceManagementService-->HTMLClient: 200 OK
```

---

# 4. OTA Update Triggered from HTML Client

```text
title OTA Update Trigger
HTMLClient->DeviceManagementService: POST /devices/device123/ota
DeviceManagementService->HiveMQ: PUBLISH iot/device123/update {version:1.1.0}
HiveMQ-->ESP8266: OTA_AVAILABLE
ESP8266->FirmwareService: GET /firmware/version
FirmwareService-->ESP8266: 1.1.0
ESP8266->FirmwareService: GET /firmware/latest.bin
FirmwareService-->ESP8266: firmware binary stream
ESP8266->ESP8266: Flash firmware
ESP8266->ESP8266: Reboot
ESP8266->HiveMQ: PUBLISH iot/device123/state {ONLINE, version:1.1.0}
HiveMQ-->DeviceManagementService: ONLINE 1.1.0
DeviceManagementService-->HTMLClient: 202 Accepted
```

---

# 5. Query Current Device State

```text
title Query Device State
HTMLClient->DeviceManagementService: GET /devices/device123/state
DeviceManagementService-->HTMLClient: {led:ON, online:true, firmwareVersion:1.1.0}
```

---

# 6. Factory Reset

```text
title Factory Reset
HTMLClient->DeviceManagementService: POST /devices/device123/factory-reset
DeviceManagementService->HiveMQ: PUBLISH iot/device123/command {FACTORY_RESET}
HiveMQ-->ESP8266: FACTORY_RESET
ESP8266->ESP8266: Clear EEPROM credentials
ESP8266->ESP8266: Reboot
ESP8266->ESP8266: Start Captive Portal
ESP8266->HiveMQ: DISCONNECT
DeviceManagementService-->HTMLClient: 200 OK
```

---

# 7. Device Reconnect After Reboot

```text
title Device Reconnect
ESP8266->FirmwareService: GET /devices/device123/bootstrap
FirmwareService-->ESP8266: MQTT configuration
ESP8266->HiveMQ: CONNECT
HiveMQ-->ESP8266: CONNACK
ESP8266->HiveMQ: SUBSCRIBE command/update topics
ESP8266->HiveMQ: PUBLISH iot/device123/state {ONLINE}
HiveMQ-->DeviceManagementService: ONLINE
```

---

# 8. WebSocket + MQTT Hybrid (Local WebSocket, Backend MQTT)

This shows that direct LAN control still works while backend services observe state through MQTT.

```text
title Hybrid WebSocket + MQTT
HTMLClient->ESP8266: WebSocket LED_ON
ESP8266->ESP8266: Turn LED ON
ESP8266->HiveMQ: PUBLISH iot/device123/state {ON}
HiveMQ-->DeviceManagementService: ON
DeviceManagementService-->HTMLClient: State available via REST
```

---

# 9. Complete End-to-End Architecture Overview

```text
title End-to-End Overview
HTMLClient->DeviceManagementService: HTTP REST
DeviceManagementService->HiveMQ: MQTT Publish
HiveMQ-->ESP8266: MQTT Command
ESP8266->FirmwareService: HTTP Firmware/Bootstrap
FirmwareService-->ESP8266: Config / Firmware
ESP8266->HiveMQ: MQTT State
HiveMQ-->DeviceManagementService: MQTT State
```
