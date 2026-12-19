/**
 * Smart Plant Monitoring System (ESP32 + Blynk IoT + Relay Pump + 16x2 I2C LCD)
 *
 * Setup:
 *   1. Copy `secrets.h.example` to `secrets.h` and enter Wi-Fi + Blynk credentials.
 *   2. Install Arduino libraries:
 *        - Blynk (by Volodymyr Shymanskyy, v1.x for Blynk 2.0)
 *        - DHT sensor library (by Adafruit) + Adafruit Unified Sensor
 *        - LiquidCrystal_I2C (by Frank de Brabander)
 *   3. Select board: "ESP32 Dev Module" (Arduino IDE).
 *   4. Calibrate ADC limits in `config.h` (see docs/calibration_guide.md).
 */

#include "secrets.h"  // Defines BLYNK_TEMPLATE_ID, BLYNK_TEMPLATE_NAME, BLYNK_AUTH_TOKEN

#define BLYNK_PRINT Serial

#include <Arduino.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <Wire.h>

#include "config.h"
#include "display_formatter.h"
#include "irrigation_logic.h"
#include "sensor_processing.h"

namespace {

DHT g_dht(plant_cfg::kDhtPin, DHT22);
LiquidCrystal_I2C g_lcd(plant_cfg::kLcdI2cAddress, 16, 2);
BlynkTimer g_timer;

plant::MovingAverage<5> g_soil_filter;
plant::MovingAverage<5> g_light_filter;
plant::IrrigationController g_irrigation;
plant::SensorReadings g_readings{};
plant::IrrigationOutput g_last_irrigation{};

plant::IrrigationMode g_mode = plant::IrrigationMode::Auto;
bool g_manual_pump_req = false;
uint8_t g_lcd_page = 0;

uint32_t g_last_dry_alert_ms = 0;
uint32_t g_last_motion_alert_ms = 0;
uint32_t g_last_lockout_alert_ms = 0;
bool g_dry_alert_sent_once = false;
bool g_motion_alert_sent_once = false;
bool g_lockout_alert_sent_once = false;

void apply_relay_output(const plant::IrrigationOutput& output) {
    digitalWrite(plant_cfg::kRelayPin, output.relay_pin_high ? HIGH : LOW);
    digitalWrite(plant_cfg::kStatusLedPin, output.pump_on ? HIGH : LOW);
}

bool can_send_alert(uint32_t now_ms, uint32_t last_ms, bool sent_once) {
    return !sent_once || (now_ms - last_ms) >= plant_cfg::kAlertCooldownMs;
}

void log_event_throttled(const char* event_code, const char* message, uint32_t now_ms,
                         uint32_t& last_ms, bool& sent_once) {
    if (!Blynk.connected()) {
        return;
    }
    if (can_send_alert(now_ms, last_ms, sent_once)) {
        Blynk.logEvent(event_code, message);
        last_ms = now_ms;
        sent_once = true;
    }
}

void sample_sensors_and_control() {
    const uint32_t now_ms = millis();

    // 1. Soil moisture probe (ADC1_CH6, safe with Wi-Fi active).
    const int raw_soil = analogRead(plant_cfg::kSoilMoisturePin);
    g_readings.soil_valid = plant::is_adc_plausible(
        raw_soil, plant_cfg::kAdcMinValid, plant_cfg::kAdcMaxValid);
    if (g_readings.soil_valid) {
        const float pct = plant::adc_to_percent(
            raw_soil, plant_cfg::kSoilAdcDry, plant_cfg::kSoilAdcWet);
        g_readings.soil_moisture_pct = g_soil_filter.push(pct);
    }

    // 2. LDR light intensity sensor (ADC1_CH7).
    const int raw_ldr = analogRead(plant_cfg::kLdrPin);
    g_readings.light_valid = plant::is_adc_plausible(
        raw_ldr, plant_cfg::kAdcMinValid, plant_cfg::kAdcMaxValid);
    if (g_readings.light_valid) {
        const float pct = plant::adc_to_percent(
            raw_ldr, plant_cfg::kLdrAdcDark, plant_cfg::kLdrAdcBright);
        g_readings.light_pct = g_light_filter.push(pct);
    }

    // 3. DHT22 temperature & humidity.
    const float temp_c = g_dht.readTemperature();
    const float hum_pct = g_dht.readHumidity();
    if (plant::is_dht_reading_valid(temp_c, hum_pct)) {
        g_readings.temperature_c = temp_c;
        g_readings.humidity_pct = hum_pct;
        g_readings.dht_valid = true;
    } else {
        g_readings.dht_valid = false;
    }

    // 4. PIR motion sensor (ignore initial HC-SR501 warm-up transient).
    const bool motion = (now_ms >= plant_cfg::kPirWarmupMs) &&
                        (digitalRead(plant_cfg::kPirPin) == HIGH);
    g_readings.motion_detected = motion;
    if (motion) {
        log_event_throttled(
            "motion_detected",
            "Movement detected near the plant.",
            now_ms,
            g_last_motion_alert_ms,
            g_motion_alert_sent_once);
    }

    // 5. Evaluate irrigation control & safety logic.
    plant::IrrigationInput input{};
    input.now_ms = now_ms;
    input.soil_moisture_pct = g_readings.soil_moisture_pct;
    input.soil_valid = g_readings.soil_valid;
    input.mode = g_mode;
    input.manual_pump_request = g_manual_pump_req;

    g_last_irrigation = g_irrigation.update(input);
    apply_relay_output(g_last_irrigation);

    if (g_last_irrigation.watering_started_event && g_mode == plant::IrrigationMode::Auto) {
        log_event_throttled(
            "dry_soil",
            "Soil moisture low — automatic watering started.",
            now_ms,
            g_last_dry_alert_ms,
            g_dry_alert_sent_once);
    }

    if (g_last_irrigation.lockout_event) {
        Serial.println("[SAFETY] Pump max runtime exceeded — entered LOCKOUT.");
        log_event_throttled(
            "pump_lockout",
            "Pump stopped after max runtime safety cutoff.",
            now_ms,
            g_last_lockout_alert_ms,
            g_lockout_alert_sent_once);
    }

    Serial.printf(
        "Soil:%5.1f%%(raw=%d,%s) | L:%5.1f%%(raw=%d) | T:%4.1fC H:%4.1f%%(%s) | PIR:%d | Pump:%d [%s]\n",
        g_readings.soil_moisture_pct,
        raw_soil,
        g_readings.soil_valid ? "OK" : "ERR",
        g_readings.light_pct,
        raw_ldr,
        g_readings.temperature_c,
        g_readings.humidity_pct,
        g_readings.dht_valid ? "OK" : "ERR",
        g_readings.motion_detected ? 1 : 0,
        g_last_irrigation.pump_on ? 1 : 0,
        g_last_irrigation.status_text);
}

void push_blynk_telemetry() {
    if (!Blynk.connected()) {
        return;
    }

    if (g_readings.soil_valid) {
        Blynk.virtualWrite(plant_cfg::kVpinSoil, g_readings.soil_moisture_pct);
    }
    if (g_readings.dht_valid) {
        Blynk.virtualWrite(plant_cfg::kVpinTemp, g_readings.temperature_c);
        Blynk.virtualWrite(plant_cfg::kVpinHumidity, g_readings.humidity_pct);
    }
    if (g_readings.light_valid) {
        Blynk.virtualWrite(plant_cfg::kVpinLight, g_readings.light_pct);
    }

    Blynk.virtualWrite(plant_cfg::kVpinMotion, g_readings.motion_detected ? 1 : 0);
    Blynk.virtualWrite(plant_cfg::kVpinPumpStatus, g_last_irrigation.pump_on ? 1 : 0);
    Blynk.virtualWrite(plant_cfg::kVpinStatusText, g_last_irrigation.status_text);
}

void update_lcd_display() {
    const plant::LcdPage page =
        plant::format_lcd_page(g_lcd_page, g_readings, g_last_irrigation, g_mode);
    g_lcd_page = static_cast<uint8_t>((g_lcd_page + 1U) % 2U);

    g_lcd.clear();
    g_lcd.setCursor(0, 0);
    g_lcd.print(page.line1.data());
    g_lcd.setCursor(0, 1);
    g_lcd.print(page.line2.data());
}

}  // namespace

// -----------------------------------------------------------------------------
// Blynk Virtual Pin Handlers
// -----------------------------------------------------------------------------
BLYNK_CONNECTED() {
    // Sync dashboard controls after reconnect so device state matches the app.
    Blynk.syncVirtual(
        plant_cfg::kVpinManualPump,
        plant_cfg::kVpinMode,
        plant_cfg::kVpinDryThreshold);
}

BLYNK_WRITE(V6) {
    g_manual_pump_req = (param.asInt() != 0);
}

BLYNK_WRITE(V7) {
    g_mode = (param.asInt() != 0) ? plant::IrrigationMode::Manual : plant::IrrigationMode::Auto;
}

BLYNK_WRITE(V8) {
    g_irrigation.set_dry_threshold_pct(param.asFloat());
}

void setup() {
    Serial.begin(115200);

    // Preload safe OFF relay level BEFORE enabling output driver to avoid boot pulse.
    const bool relay_off_level = plant_cfg::kRelayActiveLow ? HIGH : LOW;
    digitalWrite(plant_cfg::kRelayPin, relay_off_level);
    pinMode(plant_cfg::kRelayPin, OUTPUT);

    pinMode(plant_cfg::kStatusLedPin, OUTPUT);
    digitalWrite(plant_cfg::kStatusLedPin, LOW);
    pinMode(plant_cfg::kPirPin, INPUT);

    analogReadResolution(12);
    analogSetPinAttenuation(plant_cfg::kSoilMoisturePin, ADC_11db);
    analogSetPinAttenuation(plant_cfg::kLdrPin, ADC_11db);

    plant::IrrigationConfig cfg{};
    cfg.dry_threshold_pct = plant_cfg::kDefaultDryThresholdPct;
    cfg.hysteresis_pct = plant_cfg::kMoistureHysteresisPct;
    cfg.min_threshold_pct = plant_cfg::kMinThresholdPct;
    cfg.max_threshold_pct = plant_cfg::kMaxThresholdPct;
    cfg.max_runtime_ms = plant_cfg::kPumpMaxRuntimeMs;
    cfg.cooldown_ms = plant_cfg::kPumpCooldownMs;
    cfg.relay_active_low = plant_cfg::kRelayActiveLow;
    g_irrigation.configure(cfg);

    g_dht.begin();

    Wire.begin(plant_cfg::kI2cSdaPin, plant_cfg::kI2cSclPin);
    g_lcd.init();
    g_lcd.backlight();
    g_lcd.setCursor(0, 0);
    g_lcd.print("Smart Plant Mon");
    g_lcd.setCursor(0, 1);
    g_lcd.print("Connecting...");

    Blynk.config(BLYNK_AUTH_TOKEN);
    WiFi.begin(kWifiSsid, kWifiPassword);

    // Non-blocking periodic tasks (avoid delay() so Blynk stays responsive).
    g_timer.setInterval(plant_cfg::kSensorSampleIntervalMs, sample_sensors_and_control);
    g_timer.setInterval(plant_cfg::kBlynkPushIntervalMs, push_blynk_telemetry);
    g_timer.setInterval(plant_cfg::kLcdRotateIntervalMs, update_lcd_display);

    sample_sensors_and_control();
}

void loop() {
    if (WiFi.status() == WL_CONNECTED) {
        Blynk.run();
    }
    g_timer.run();
}
