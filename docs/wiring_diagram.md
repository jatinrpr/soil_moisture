# Hardware Wiring & Pinout Guide

## 1. System Block Diagram

```mermaid
flowchart LR
    subgraph SENSORS["Sensors"]
        SOIL["Soil Moisture Probe\n(Capacitive / Resistive)"]
        DHT["DHT22\n(Temp & Humidity)"]
        LDR["LDR Voltage Divider\n(Light Intensity)"]
        PIR["HC-SR501 PIR\n(Motion Detection)"]
    end

    subgraph MCU["ESP32 DevKit V1"]
        ADC["ADC1_CH6 (GPIO 34)\nADC1_CH7 (GPIO 35)"]
        DIG["GPIO 4 / GPIO 27"]
        CTRL["GPIO 26 (Relay)"]
        I2C["I2C (SDA 21 / SCL 22)"]
        WIFI["Wi-Fi (Blynk IoT)"]
    end

    subgraph OUTPUTS["On-Device & Actuation"]
        LCD["16x2 LCD (PCF8574 I2C\nAddr 0x27)"]
        RELAY["5V Relay Module\n(Opto-isolated)"]
        PUMP["Submersible DC Water Pump\n(External 5V/12V Supply)"]
    end

    CLOUD["Blynk Mobile Dashboard\n(V0-V9 + Alerts)"]

    SOIL --> ADC
    LDR --> ADC
    DHT --> DIG
    PIR --> DIG
    I2C --> LCD
    CTRL --> RELAY
    RELAY --> PUMP
    WIFI <--> CLOUD
```

## 2. ESP32 Pin Assignment

> **Why ADC1 pins?** On ESP32, **ADC2 cannot be used simultaneously with Wi-Fi**. Both analog sensors are mapped to **ADC1** (`GPIO 34` and `GPIO 35`, input-only) so Blynk IoT stays stable.

| Component | Signal | ESP32 Pin | Power | Notes |
| :--- | :--- | :--- | :--- | :--- |
| Soil moisture sensor | `AOUT` | `GPIO 34` (`ADC1_CH6`) | `3.3 V` | Power at `3.3 V` to keep output within ESP32 ADC limit |
| LDR module / divider | `AOUT` | `GPIO 35` (`ADC1_CH7`) | `3.3 V` | `10 kΩ` fixed pull-down resistor recommended |
| DHT22 | `DATA` | `GPIO 4` | `3.3 V` | `10 kΩ` pull-up between `DATA` and `3.3 V` if bare sensor |
| PIR (HC-SR501) | `OUT` | `GPIO 27` | `5 V` | Logic output is `3.3 V` HIGH on standard HC-SR501 boards |
| Relay module | `IN` | `GPIO 26` | `5 V` | Most 5 V relay boards are **active-LOW** (`RELAY_ACTIVE_LOW = true`) |
| 16x2 I2C LCD (`PCF8574`) | `SDA` | `GPIO 21` | `5 V` | Default I2C address `0x27` (some modules use `0x3F`) |
| 16x2 I2C LCD (`PCF8574`) | `SCL` | `GPIO 22` | `5 V` | Use `I2C scanner` sketch if blank |
| Onboard status LED | `LED` | `GPIO 2` | Internal | Mirrors Wi-Fi / pump status |

## 3. Power & Pump Wiring Safety

1. **Never power the DC water pump from the ESP32 `5 V` or `3.3 V` pin.** Use a dedicated external power supply rated for the pump's stall current.
2. Connect the external pump power through the relay's **`COM` / `NO` (Normally Open)** contacts so the pump stays **OFF** if the relay loses power or the ESP32 resets.
3. Add a **flyback diode** (e.g., `1N4007`) across inductive DC pump terminals (cathode toward `+V`) to suppress voltage spikes when switching off.
4. Keep grounds common where required by the relay driver input, and keep water tubing well clear of the ESP32 board and mains/AC adapters.
5. Note on `HC-SR501`: allow ~30–60 seconds of warm-up after power-on before trusting motion events, and tune its onboard sensitivity/hold potentiometers for your room.
