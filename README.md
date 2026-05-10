# Krokomierz STM32 - IoT Pedometer

**Krokomierz** (Polish for "pedometer") is an IoT step-counting system built on the
STM32 B-L4S5I-IOT01A discovery board. The firmware reads the on-board LSM6DSL
accelerometer, runs a peak-detection step-counting algorithm, and publishes
real-time data over MQTT. A browser-based dashboard and any MQTT-compatible
mobile app can subscribe and display live results.

---

## Opis projektu (Project Overview)

System zlicza kroki za pomoca akcelerometru LSM6DSL i przesyla dane przez
Wi-Fi (ISM43362) do brokera MQTT. Panel webowy wyswietla licznik krokow,
dane z akcelerometru oraz wykres w czasie rzeczywistym.

The system counts steps using the LSM6DSL accelerometer and transmits data
over Wi-Fi (ISM43362) to an MQTT broker. A web dashboard displays the step
counter, accelerometer readings, and a real-time chart.

---

## Architecture / Architektura

```
+-------------------+         +-------------------+         +-------------------+
|                   |  MQTT   |                   |   WS    |                   |
|  STM32 Board      +-------->+  Mosquitto Broker +<--------+  Web Dashboard    |
|  B-L4S5I-IOT01A  | :1883   |                   |  :9001  |  (Browser)        |
|                   |         |                   |         |                   |
+-------------------+         +--------+----------+         +-------------------+
                                       |
                                       | MQTT :1883
                                       v
                              +-------------------+
                              |                   |
                              |  Mobile App       |
                              |  (MQTT Client)    |
                              |                   |
                              +-------------------+
```

---

## Hardware Requirements

| Component | Description |
|-----------|-------------|
| Board | STM32 B-L4S5I-IOT01A Discovery Kit |
| MCU | STM32L4S5VIT6 (Cortex-M4, 120 MHz, 2 MB Flash, 640 KB SRAM) |
| Accelerometer | LSM6DSL (on-board, I2C) |
| Wi-Fi | ISM43362 (on-board, SPI) |
| Debugger | ST-LINK/V2-1 (on-board) |

---

## Software Requirements

| Tool | Purpose |
|------|---------|
| `arm-none-eabi-gcc` | Cross-compiler for ARM Cortex-M4 |
| STM32CubeIDE (optional) | IDE with integrated build and debug |
| STM32 HAL/BSP libraries | Hardware Abstraction Layer (from STM32CubeL4 package) |
| Mosquitto | MQTT broker with WebSocket support |
| Modern web browser | For the IoT dashboard (Chrome, Firefox, Edge) |
| `st-flash` or OpenOCD | For flashing firmware to the board |

---

## Project Structure

```
KrokomierzSTM32/
+-- Inc/                        Header files
|   +-- config.h                User-configurable parameters
|   +-- main.h                  Main application header
|   +-- pedometer.h             Step-counting algorithm interface
|   +-- wifi_manager.h          Wi-Fi connection management
|   +-- mqtt_client.h           MQTT client interface
|   +-- stm32l4xx_it.h          Interrupt handler prototypes
+-- Src/                        Source files
|   +-- main.c                  Application entry point and main loop
|   +-- pedometer.c             Peak-detection step-counting algorithm
|   +-- wifi_manager.c          ISM43362 Wi-Fi driver wrapper
|   +-- mqtt_client.c           MQTT 3.1.1 client (Paho-based)
|   +-- stm32l4xx_it.c          Interrupt handlers
|   +-- system_stm32l4xx.c      System initialization
+-- Lib/
|   +-- paho-mqtt/MQTTPacket/   Paho Embedded C MQTT packet library
+-- Web/
|   +-- index.html              Real-time IoT monitoring dashboard
|   +-- mosquitto.conf          Example Mosquitto broker configuration
+-- Drivers/                    Placeholder for STM32 HAL/BSP (not included)
+-- Makefile                    Build system (arm-none-eabi-gcc)
+-- STM32L4S5VITx_FLASH.ld     Linker script
+-- README.md                   This file
```

---

## Configuration

Edit `Inc/config.h` to configure the device for your environment:

### Wi-Fi Settings

```c
#define WIFI_SSID           "YourNetworkSSID"
#define WIFI_PASSWORD       "YourNetworkPassword"
#define WIFI_SECURITY_TYPE  2    // 0=Open, 1=WEP, 2=WPA2
```

### MQTT Broker Settings

```c
#define MQTT_BROKER_IP      "192.168.1.100"
#define MQTT_BROKER_PORT    1883
#define MQTT_CLIENT_ID      "krokomierz_stm32"
```

### Pedometer Algorithm Tuning

```c
#define PEDOMETER_THRESHOLD_MG   300   // Step detection threshold (milli-g)
#define PEDOMETER_DEBOUNCE_MS    250   // Minimum time between steps (ms)
#define PEDOMETER_FILTER_ALPHA   300   // Low-pass filter coefficient (0-1000)
```

### Publishing Interval

```c
#define PUBLISH_INTERVAL_MS  5000  // Send MQTT data every 5 seconds
```

---

## Building

### Using Makefile (recommended)

Ensure `arm-none-eabi-gcc` is in your PATH and STM32 HAL/BSP libraries are
available in the `Drivers/` directory.

```bash
# Build the firmware
make all

# Clean build artifacts
make clean
```

The output binary will be `build/krokomierz.bin`.

### Using STM32CubeIDE

1. Open STM32CubeIDE
2. File > Import > Existing Projects into Workspace
3. Select the `KrokomierzSTM32` directory
4. Build the project (Ctrl+B)

---

## Flashing

### Using st-flash

```bash
st-flash write build/krokomierz.bin 0x08000000
```

### Using OpenOCD

```bash
openocd -f interface/stlink.cfg \
        -f target/stm32l4x.cfg \
        -c "program build/krokomierz.bin 0x08000000 verify reset exit"
```

### Using STM32CubeIDE

Click Run > Debug or use the green "Run" button with ST-LINK selected.

---

## Mosquitto Setup

### Installation

```bash
# Ubuntu / Debian
sudo apt install mosquitto mosquitto-clients

# macOS (Homebrew)
brew install mosquitto

# Windows
# Download from https://mosquitto.org/download/
```

### Configuration with WebSocket Support

Copy the provided configuration file:

```bash
sudo cp Web/mosquitto.conf /etc/mosquitto/conf.d/krokomierz.conf
```

Or start Mosquitto directly with the config:

```bash
mosquitto -c Web/mosquitto.conf -v
```

The configuration enables:
- Standard MQTT on port **1883** (for STM32 and mobile apps)
- WebSocket on port **9001** (for the web dashboard)
- Anonymous connections (development mode)

### Verify Mosquitto is Running

```bash
# Subscribe to all krokomierz topics (in one terminal)
mosquitto_sub -h localhost -t "krokomierz/#" -v

# Publish a test message (in another terminal)
mosquitto_pub -h localhost -t "krokomierz/steps" -m '{"step_count":5,"total_steps":142}'
```

---

## Web Dashboard

### Opening the Dashboard

Open `Web/index.html` directly in your web browser (no web server required):

```bash
# Linux
xdg-open Web/index.html

# macOS
open Web/index.html

# Windows
start Web/index.html
```

### Using the Dashboard

1. Enter the MQTT broker WebSocket URL (default: `ws://localhost:9001/mqtt`)
2. Click **Connect**
3. The dashboard will display:
   - Total step count (large number)
   - Session step count
   - Real-time accelerometer X/Y/Z values
   - Device online/offline status
   - Step count chart over time
   - History table of the last 20 data points
   - Connection log

### Notes

- The dashboard uses the Eclipse Paho JavaScript MQTT client (loaded from CDN)
- Chart.js is used for the time-series graph (loaded from CDN)
- An internet connection is required on first load to fetch the CDN libraries
- After loading, the page communicates only with your local MQTT broker

---

## MQTT Topic Structure

The STM32 firmware publishes to the following topics:

### `krokomierz/steps`

Step count data published at the configured interval.

```json
{
  "step_count": 5,
  "total_steps": 1427
}
```

| Field | Type | Description |
|-------|------|-------------|
| `step_count` | integer | Steps detected since last publish |
| `total_steps` | integer | Cumulative step count since boot |

### `krokomierz/accel`

Raw accelerometer readings in milli-g.

```json
{
  "x": -45,
  "y": 120,
  "z": 985
}
```

| Field | Type | Description |
|-------|------|-------------|
| `x` | integer | X-axis acceleration (mg) |
| `y` | integer | Y-axis acceleration (mg) |
| `z` | integer | Z-axis acceleration (mg) |

### `krokomierz/status`

Device status (plain text, not JSON).

```
online
```

Published values: `online` when the device connects, `offline` as the MQTT
Last Will and Testament (LWT) message when the device disconnects unexpectedly.

---

## Mobile App Integration

You can monitor your pedometer from any MQTT client app on your phone:

### Android - MQTT Dashboard

1. Install "MQTT Dashboard" from Google Play
2. Add a new broker connection:
   - Host: your broker IP (e.g., `192.168.1.100`)
   - Port: `1883`
3. Subscribe to topics:
   - `krokomierz/steps` - displays step count
   - `krokomierz/accel` - displays accelerometer data
   - `krokomierz/status` - displays device status
4. Add widgets (text, gauge, or graph) mapped to the JSON fields

### iOS - MQTTool

1. Install "MQTTool" from the App Store
2. Configure connection:
   - Host: your broker IP
   - Port: `1883`
3. Subscribe to `krokomierz/#` to receive all topics
4. Messages appear in real-time in the subscription view

### Any MQTT Client

Any MQTT 3.1.1 compatible client can subscribe to the topics. Use the
wildcard `krokomierz/#` to receive all messages from the pedometer.

---

## Troubleshooting

### STM32 does not connect to Wi-Fi

- Verify `WIFI_SSID` and `WIFI_PASSWORD` in `Inc/config.h` are correct
- Ensure the Wi-Fi network uses WPA2 (or change `WIFI_SECURITY_TYPE`)
- Check that the board is within range of the access point
- The ISM43362 module supports 2.4 GHz networks only (not 5 GHz)

### No MQTT messages received

- Verify Mosquitto is running: `systemctl status mosquitto`
- Check that `MQTT_BROKER_IP` in `config.h` matches your broker address
- Test connectivity: `mosquitto_pub -h <broker-ip> -t test -m hello`
- Ensure no firewall is blocking port 1883

### Web dashboard cannot connect

- Verify Mosquitto has the WebSocket listener enabled (port 9001)
- Check that `mosquitto.conf` includes `listener 9001` and `protocol websockets`
- If opening `index.html` as a local file, some browsers may block WebSocket
  connections - try using Chrome or Firefox
- Verify the broker URL in the dashboard matches your setup

### Steps not counting correctly

- Adjust `PEDOMETER_THRESHOLD_MG` in `config.h` (lower = more sensitive)
- Adjust `PEDOMETER_DEBOUNCE_MS` (lower = faster step detection, may cause
  false positives)
- Ensure the board is mounted securely and oriented consistently
- Check debug UART output for raw accelerometer values

### Build errors

- Ensure `arm-none-eabi-gcc` is installed and in PATH
- Verify STM32 HAL/BSP libraries are in the `Drivers/` directory
- Run `make clean` and rebuild
- Check that the linker script matches your MCU variant

---

## License

This project is provided as-is for educational purposes.
