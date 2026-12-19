# Smart Plant Monitoring System

**Timeline:** October 2024 – November 2024 (Team Project)  
**Stack:** ESP32 · Arduino IDE · Blynk IoT · C++17 · IoT Sensors

IoT-based automated plant monitoring and irrigation system built on ESP32, featuring real-time soil moisture, temperature, humidity, light intensity, and motion sensing, a Blynk IoT mobile dashboard with remote manual pump control, a relay-driven water pump with safety cutoffs, and an onboard 16x2 I2C LCD display.

---

## Repository Structure

```text
.
├── docs/
│   ├── wiring_diagram.md          # ESP32 ADC1 pinout, relay/pump safety wiring, block diagram
│   ├── blynk_dashboard_setup.md   # Blynk 2.0 template, virtual pins V0-V9, alert events
│   └── calibration_guide.md       # Soil moisture & LDR ADC calibration procedure
├── smart_plant_monitor/           # Open `smart_plant_monitor.ino` directly in Arduino IDE
│   ├── smart_plant_monitor.ino    # Main ESP32 sketch (Blynk + DHT22 + PIR + Relay + I2C LCD)
│   ├── config.h                   # Pin map, ADC calibration, timing, relay polarity
│   ├── secrets.h.example          # Template for Wi-Fi & Blynk tokens (`secrets.h` gitignored)
│   ├── sensor_processing.{h,cpp}  # Moving average filter, ADC-to-% mapping, DHT22 validation
│   ├── irrigation_logic.{h,cpp}   # Rollover-safe hysteresis, cooldown, runtime lockout, manual mode
│   └── display_formatter.{h,cpp}  # 16x2 LCD page formatter (guaranteed <= 16 columns)
├── tests/
│   └── test_plant_logic.cpp       # Standalone C++17 unit tests for sensor/control/LCD logic
├── .github/workflows/ci.yml       # CMake + CTest build and test workflow
├── CMakeLists.txt
├── Makefile
└── LICENSE
```

---

## Features

- **Multi-Sensor Telemetry (Wi-Fi safe):**
  - Soil moisture probe on `GPIO 34` (`ADC1_CH6`) with 5-sample moving average and open/short fault checks
  - LDR light intensity sensor on `GPIO 35` (`ADC1_CH7`)
  - `DHT22` temperature & humidity sensor on `GPIO 4` with operating-range validation
  - `HC-SR501` PIR motion detector on `GPIO 27` with warm-up transient suppression
- **Blynk IoT Mobile Dashboard (`V0`–`V9`):**
  - Live gauges for soil moisture, temperature, humidity, and light intensity
  - Motion & pump status indicators, remote **Auto/Manual** switch, manual water pump button, adjustable dry threshold slider, and rate-limited alert events (`dry_soil`, `motion_detected`, `pump_lockout`)
  - Automatic `Blynk.syncVirtual()` on reconnect
- **Safe Automated Irrigation (`irrigation_logic.{h,cpp}`):**
  - Configurable **hysteresis** (default ON `<= 35%`, OFF `>= 50%`) to eliminate relay chatter
  - **Max continuous runtime cutoff** (`20 s`) enforced in both Auto and Manual modes to prevent flooding or dry-running the pump
  - **Post-watering cooldown** (`60 s`) so water can percolate before the next reading
  - **Rollover-safe `millis()` timing** and sensor-fault lockout forcing pump OFF
  - Configurable relay polarity (`kRelayActiveLow = true` by default) with safe OFF preload before `pinMode(..., OUTPUT)`
- **On-Device 16x2 I2C LCD:**
  - Non-blocking page rotation every `3 s` displaying live soil, light, temperature, humidity, pump state, mode, PIR status, and safety state

---

## Quick Start (Arduino IDE)

1. Install **ESP32 board support** (`esp32 by Espressif Systems`) and libraries:
   - `Blynk` (v1.x for Blynk IoT / 2.0)
   - `DHT sensor library` + `Adafruit Unified Sensor`
   - `LiquidCrystal_I2C`
2. Copy `smart_plant_monitor/secrets.h.example` to `smart_plant_monitor/secrets.h` and fill in your Wi-Fi credentials and Blynk Template/Auth Token (see [`docs/blynk_dashboard_setup.md`](docs/blynk_dashboard_setup.md)).
3. Wire sensors, relay, water pump, and LCD according to [`docs/wiring_diagram.md`](docs/wiring_diagram.md).
4. Open `smart_plant_monitor/smart_plant_monitor.ino`, select **ESP32 Dev Module**, upload, and monitor Serial at `115200 baud` to calibrate `kSoilAdcDry` / `kSoilAdcWet` per [`docs/calibration_guide.md`](docs/calibration_guide.md).

---

## Standalone C++ Logic Unit Tests

The sensor math, irrigation safety state machine, and LCD formatter have zero Arduino dependencies and can be tested directly on desktop/CI:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Or via `make`:

```bash
make test
```

---

## Verification Status

- Standalone C++17 unit test suite (`tests/test_plant_logic.cpp`) compiles cleanly under `-std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror` with zero warnings or errors.
- Automated build and test execution is configured on `ubuntu-latest` via [`.github/workflows/ci.yml`](.github/workflows/ci.yml) (local execution of newly compiled `.exe` binaries is blocked by Windows Application Control policy on the development machine).
- End-to-end ESP32 flashing, Blynk cloud dashboard binding, and pump/relay hardware testing require Arduino IDE with the listed libraries, credentials in `secrets.h`, and physical sensors/pump.

---

## License

MIT — see [`LICENSE`](LICENSE).
