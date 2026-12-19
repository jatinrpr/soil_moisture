# Blynk IoT Dashboard Setup Guide

This firmware targets **Blynk IoT (Blynk 2.0)** via the `BlynkSimpleEsp32.h` library.

## 1. Create Template & Credentials

1. Sign in to **Blynk Console** (`blynk.cloud`) and create a new **Template** named `Smart Plant Monitor` (Hardware: `ESP32`, Connection: `WiFi`).
2. Copy the three generated `#define` lines (`BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, `BLYNK_AUTH_TOKEN`).
3. Copy `smart_plant_monitor/secrets.h.example` to `smart_plant_monitor/secrets.h` (gitignored) and paste your Wi-Fi credentials and Blynk token.

## 2. Datastream Mapping (`V0`–`V9`)

| Virtual Pin | Name | Type | Range / Values | Dashboard Widget |
| :--- | :--- | :--- | :--- | :--- |
| `V0` | Soil Moisture | Double / Integer | `0` – `100` (`%`) | Gauge |
| `V1` | Temperature | Double | `-10` – `60` (`°C`) | Gauge / Chart |
| `V2` | Humidity | Double | `0` – `100` (`%`) | Gauge / Chart |
| `V3` | Light Intensity | Double | `0` – `100` (`%`) | Gauge |
| `V4` | Motion Detected | Integer | `0` / `1` | LED / Value Display |
| `V5` | Pump Status | Integer | `0` / `1` | LED |
| `V6` | Manual Pump Control | Integer | `0` / `1` | Switch (used when `V7 = 1`) |
| `V7` | Irrigation Mode | Integer | `0` = Auto, `1` = Manual | Switch / Segmented Control |
| `V8` | Dry Threshold | Double | `10` – `80` (`%`) | Slider |
| `V9` | System Status | String | e.g., `AUTO:OK`, `AUTO:PUMP`, `COOLDOWN`, `LOCKOUT` | Value Display |

## 3. Recommended Blynk Events (Alerts)

Create these optional Event codes under **Template → Events** to receive mobile push notifications (rate-limited inside the firmware):

- `dry_soil` — Warning when soil drops below threshold and automated watering starts
- `motion_detected` — Info alert when PIR detects movement near the plant
- `pump_lockout` — Critical alert if pump hits max continuous runtime or soil sensor fault lockout
