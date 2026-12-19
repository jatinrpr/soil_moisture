# Sensor Calibration Guide

Analog readings vary between capacitive and resistive soil probes, LDR resistors, and individual ESP32 ADC units. Follow these steps to calibrate `smart_plant_monitor/config.h`.

## 1. Soil Moisture Calibration (`SOIL_ADC_DRY` & `SOIL_ADC_WET`)

1. Flash the sketch and open the **Arduino Serial Monitor** at `115200 baud`.
2. Hold the probe completely **dry in air** (do not touch the sensing plates). Wait for the reading to stabilize and record the raw ADC value (`SOIL_ADC_DRY`, typically `2800–3600` for capacitive probes on 12-bit ESP32 ADC).
3. Submerge the probe up to its painted line (never wet the top electronics!) in a cup of water or freshly saturated soil. Record the stabilized value (`SOIL_ADC_WET`, typically `1100–1600`).
4. Update `SOIL_ADC_DRY` and `SOIL_ADC_WET` in `smart_plant_monitor/config.h`. Both normal (`dry > wet`) and inverted (`dry < wet`) probes are supported cleanly by `soil_adc_to_percent()`.

## 2. LDR Light Calibration (`LDR_ADC_DARK` & `LDR_ADC_BRIGHT`)

1. Cover the LDR completely and record the raw reading (`LDR_ADC_DARK`).
2. Shine bright daylight / desk lamp onto the LDR and record `LDR_ADC_BRIGHT`.
3. Update both constants in `config.h`. The conversion helper handles either divider orientation (LDR-to-VCC or LDR-to-GND).

## 3. Irrigation Threshold Tuning

- Start conservative: `DEFAULT_DRY_THRESHOLD_PCT = 35.0f`, `MOISTURE_HYSTERESIS_PCT = 15.0f` (waters at `<= 35%`, stops at `>= 50%`).
- Keep `PUMP_MAX_RUNTIME_MS` (default `20 000 ms`) short enough that even a disconnected soil probe cannot overflow the pot tray.
- Use `PUMP_COOLDOWN_MS` (default `60 000 ms`) to allow water to percolate through the soil before the next auto-watering decision.
