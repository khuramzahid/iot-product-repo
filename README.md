# ESP8266 Multi-User IoT Platform

This is a production-ready IoT platform utilizing an ESP8266 (NodeMCU), a NestJS microservice backend, PostgreSQL databases, and a modern Single-Page Application (SPA) client.

## Features

- **Automated Provisioning:** Devices request unique IDs from a central pool on first boot and store them permanently in EEPROM.
- **User Authentication:** Secure JWT-based registration and login system.
- **Device Claiming:** Map provisioned physical devices to registered users.
- **Real-Time WebSockets:** Zero-polling architecture. The backend bridges MQTT state changes to authenticated WebSocket clients instantly.
- **OTA Updates:** Flash firmware wirelessly via the Device Management Dashboard.
- **Captive Portal:** Easy Wi-Fi setup broadcasting the Device ID for claiming.

## Project Structure

```
.
├── esp8266_led_controller/         # C++ Firmware for the ESP8266
│   ├── esp8266_led_controller.ino  # Main firmware file
│   └── client/                     # HTML SPA Client
│       └── index.html              # Dashboard UI
├── firmware-service/               # NestJS Microservice (Port 8080)
│   ├── src/                        # Provisioning & Bootstrap APIs
│   └── scripts/                    # PostgreSQL migrations & seeders
├── device-management-service/      # NestJS Microservice (Port 3000)
│   ├── src/                        # Auth, Claiming, MQTT, WebSockets
│   └── scripts/                    # PostgreSQL migrations & seeders
├── postgres-init/                  # Docker init scripts for PostgreSQL
├── docker-compose.yml              # Infrastructure orchestration
└── DOCUMENTATION.md                # Comprehensive Architecture Docs
```

## Quick Start

### 1. Configure Environment

Copy `.env.example` to `.env` and fill in your HiveMQ credentials and a secure JWT secret:

```bash
cp .env.example .env
# Edit .env with your favorite editor
```

### 2. Start the Backend Infrastructure

Use Docker Compose to start PostgreSQL and both microservices:

```bash
docker-compose up --build -d
```

Check the logs to ensure they started successfully:

```bash
docker-compose logs -f
```

### 3. Initialize Databases (Migration & Seeding)

Run the setup scripts to create tables and seed the initial 1,000 Device IDs:

```bash
# Firmware Service
docker-compose exec firmware-service npm run db:setup

# Device Management Service
docker-compose exec device-management-service npm run db:setup
```

### 4. Flash the Firmware

1. Install `arduino-cli` if you haven't already.
2. Connect your ESP8266 via USB.
3. Build and upload:

```bash
cd esp8266_led_controller
./build.sh --upload
```

### 5. Running the Client UI

Since the client is a modern SPA, it's best to run it through a local development server rather than just double-clicking the HTML file (to avoid CORS issues).

You can easily serve it using Node.js:
```bash
cd esp8266_led_controller/client
npx serve .
```
Then open `http://localhost:3000` (or the port `serve` provides) in your browser.

### 6. Provision & Claim

1. On first boot, the ESP8266 will fetch a Device ID (e.g., `DEVICE-000001`) from the Firmware Service.
2. Connect your phone or laptop to the `ESP8266 Setup` Wi-Fi network.
3. Enter your home Wi-Fi credentials in the captive portal. The success page will show your `Device ID`.
4. Open the HTML Client in your browser.
5. Create an account and Log In.
6. Click **Claim Device** and enter your `Device ID`.
7. You can now control your device instantly!

## Documentation

For deep technical details, see the following documents:
- [Architecture & Overview](DOCUMENTATION.md)
- [Sequence Diagrams](SEQUENCE_DIAGRAMS.md)
