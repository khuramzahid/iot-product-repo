#!/usr/bin/env bash
# ============================================================
#  ESP8266 LED Controller — Build Script
#  Compiles the firmware and exports a .bin file for OTA upload
# ============================================================
#
#  PREREQUISITES:
#    Install arduino-cli (one-time):
#      curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh
#      # This installs arduino-cli to ./bin/arduino-cli
#      # Move it to your PATH, e.g.:
#      #   sudo mv bin/arduino-cli /usr/local/bin/
#
#  USAGE:
#    chmod +x build.sh    # Make executable (one-time)
#    ./build.sh           # Compile and export .bin
#
#  WHAT THIS SCRIPT DOES:
#    1. Checks that arduino-cli is installed
#    2. Installs ESP8266 board core (if not already installed)
#    3. Installs the WebSockets library (if not already installed)
#    4. Compiles the sketch for NodeMCU v2 (ESP-12E)
#    5. Outputs compiled artifacts to ./build/ directory
#
#  AFTER BUILDING:
#    The firmware binary will be copied to:
#      firmware-service/firmware/latest.bin
#
#    To upload via OTA:
#      1. Start the backend services (docker-compose up)
#      2. Open client/index.html in your browser
#      3. Scroll to "Firmware Update" section
#      4. Click "Trigger OTA Update"
#      5. The device will download the firmware and reboot automatically
#
#  TO UPLOAD VIA USB (first time only):
#    ./build.sh --upload          # Compile and upload via USB
#    ./build.sh --upload --port /dev/ttyUSB0   # Specify port
#
# ============================================================

set -e

# ── Configuration ────────────────────────────────────────────
SKETCH_DIR="$(cd "$(dirname "$0")" && pwd)"
SKETCH_FILE="${SKETCH_DIR}/esp8266_led_controller.ino"
BUILD_DIR="${SKETCH_DIR}/build"
FQBN="esp8266:esp8266:nodemcuv2"
BOARD_URL="https://arduino.esp8266.com/stable/package_esp8266com_index.json"

# ── Color Output ─────────────────────────────────────────────
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

print_step() { echo -e "${CYAN}[BUILD]${NC} $1"; }
print_ok()   { echo -e "${GREEN}  ✓${NC} $1"; }
print_warn() { echo -e "${YELLOW}  ⚠${NC} $1"; }
print_err()  { echo -e "${RED}  ✗${NC} $1"; }

# ── Parse Arguments ──────────────────────────────────────────
DO_UPLOAD=false
USB_PORT=""

while [[ $# -gt 0 ]]; do
  case $1 in
    --upload)
      DO_UPLOAD=true
      shift
      ;;
    --port)
      USB_PORT="$2"
      shift 2
      ;;
    --help|-h)
      echo ""
      echo "Usage: ./build.sh [OPTIONS]"
      echo ""
      echo "Options:"
      echo "  --upload          Compile and upload via USB (first-time flash)"
      echo "  --port <port>     Serial port for USB upload (default: auto-detect)"
      echo "                    Example: --port /dev/ttyUSB0"
      echo "  --help, -h        Show this help message"
      echo ""
      echo "Examples:"
      echo "  ./build.sh                          # Compile only (for OTA)"
      echo "  ./build.sh --upload                 # Compile + USB upload"
      echo "  ./build.sh --upload --port /dev/ttyUSB0  # Specific port"
      echo ""
      exit 0
      ;;
    *)
      print_err "Unknown option: $1"
      echo "Run ./build.sh --help for usage information."
      exit 1
      ;;
  esac
done

echo ""
echo "╔══════════════════════════════════════╗"
echo "║   ESP8266 LED Controller — Builder   ║"
echo "╚══════════════════════════════════════╝"
echo ""

# ── Step 1: Check arduino-cli ────────────────────────────────
print_step "Checking for arduino-cli..."

if ! command -v arduino-cli &> /dev/null; then
  print_err "arduino-cli not found!"
  echo ""
  echo "  Install it with:"
  echo "    curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh"
  echo "    sudo mv bin/arduino-cli /usr/local/bin/"
  echo ""
  echo "  Or see: https://arduino.github.io/arduino-cli/installation/"
  echo ""
  exit 1
fi

print_ok "arduino-cli found: $(arduino-cli version | head -n1)"

# ── Step 2: Install ESP8266 Board Core ───────────────────────
print_step "Checking ESP8266 board core..."

# Add the ESP8266 board URL if not already configured
if ! arduino-cli config dump 2>/dev/null | grep -q "esp8266com"; then
  print_warn "Adding ESP8266 board URL to arduino-cli config..."
  arduino-cli config init --overwrite 2>/dev/null || true
  arduino-cli config add board_manager.additional_urls "${BOARD_URL}"
fi

# Update the board index
arduino-cli core update-index --additional-urls "${BOARD_URL}" 2>/dev/null

# Install the core if not present
if ! arduino-cli core list 2>/dev/null | grep -q "esp8266:esp8266"; then
  print_warn "Installing ESP8266 board core (this may take a few minutes)..."
  arduino-cli core install esp8266:esp8266 --additional-urls "${BOARD_URL}"
fi

print_ok "ESP8266 board core installed"

# ── Step 3: Install Required Libraries ───────────────────────
print_step "Checking required libraries..."

if ! arduino-cli lib list 2>/dev/null | grep -q "WebSockets"; then
  print_warn "Installing WebSockets library by Markus Sattler..."
  arduino-cli lib install "WebSockets"
fi

if ! arduino-cli lib list 2>/dev/null | grep -q "PubSubClient"; then
  print_warn "Installing PubSubClient library..."
  arduino-cli lib install "PubSubClient"
fi

if ! arduino-cli lib list 2>/dev/null | grep -q "ArduinoJson"; then
  print_warn "Installing ArduinoJson library..."
  arduino-cli lib install "ArduinoJson"
fi

print_ok "All required libraries installed"

# ── Step 4: Compile ──────────────────────────────────────────
print_step "Compiling firmware..."
echo ""

mkdir -p "${BUILD_DIR}"

arduino-cli compile \
  --fqbn "${FQBN}" \
  --output-dir "${BUILD_DIR}" \
  --warnings default \
  "${SKETCH_DIR}"

COMPILE_STATUS=$?

echo ""

if [ $COMPILE_STATUS -ne 0 ]; then
  print_err "Compilation failed!"
  exit 1
fi

# ── Step 5: Report Results ───────────────────────────────────
BIN_FILE="${BUILD_DIR}/esp8266_led_controller.ino.bin"
FIRMWARE_DIR="${SKETCH_DIR}/../firmware-service/firmware"
LATEST_BIN="${FIRMWARE_DIR}/latest.bin"

if [ -f "${BIN_FILE}" ]; then
  mkdir -p "${FIRMWARE_DIR}"
  cp "${BIN_FILE}" "${LATEST_BIN}"

  BIN_SIZE=$(stat -c%s "${LATEST_BIN}" 2>/dev/null || stat -f%z "${LATEST_BIN}" 2>/dev/null)
  BIN_SIZE_KB=$((BIN_SIZE / 1024))

  echo "════════════════════════════════════════"
  print_ok "Compilation successful!"
  echo ""
  echo "  Binary:  ${LATEST_BIN}"
  echo "  Size:    ${BIN_SIZE_KB} KB (${BIN_SIZE} bytes)"
  echo ""

  # ── Optional: USB Upload ─────────────────────────────────
  if [ "$DO_UPLOAD" = true ]; then
    print_step "Uploading firmware via USB..."

    UPLOAD_ARGS="--fqbn ${FQBN} --input-dir ${BUILD_DIR}"
    if [ -n "$USB_PORT" ]; then
      UPLOAD_ARGS="${UPLOAD_ARGS} --port ${USB_PORT}"
    fi

    arduino-cli upload ${UPLOAD_ARGS} "${SKETCH_DIR}"

    if [ $? -eq 0 ]; then
      print_ok "USB upload complete!"
    else
      print_err "USB upload failed!"
      exit 1
    fi
  else
    echo "  For OTA upload:"
    echo "    1. Start the backend services (docker-compose up)"
    echo "    2. Open client/index.html in your browser"
    echo "    3. Click 'Trigger OTA Update'"
    echo ""
    echo "  For USB upload (first time):"
    echo "    ./build.sh --upload"
    echo ""
  fi

  echo "════════════════════════════════════════"
else
  print_err "Binary file not found after compilation!"
  exit 1
fi
