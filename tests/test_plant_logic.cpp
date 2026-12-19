#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <string>

#include "display_formatter.h"
#include "irrigation_logic.h"
#include "sensor_processing.h"

namespace {

int g_passed = 0;
int g_failed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        ++g_passed;
    } else {
        ++g_failed;
        std::cerr << "[FAIL] " << name << "\n";
    }
}

bool near(float a, float b, float tol = 1e-2f) {
    return std::fabs(a - b) <= tol;
}

void test_sensor_processing() {
    // Capacitive soil sensor (dry=3200 -> 0%, wet=1300 -> 100%).
    check(near(plant::adc_to_percent(3200, 3200, 1300), 0.0f), "Soil dry maps to 0%");
    check(near(plant::adc_to_percent(1300, 3200, 1300), 100.0f), "Soil wet maps to 100%");
    check(near(plant::adc_to_percent(2250, 3200, 1300), 50.0f), "Soil midpoint maps to 50%");
    check(near(plant::adc_to_percent(4000, 3200, 1300), 0.0f), "Soil clamps below 0%");
    check(near(plant::adc_to_percent(500, 3200, 1300), 100.0f), "Soil clamps above 100%");

    // Normal polarity (low=400 -> 0%, high=3800 -> 100%).
    check(near(plant::adc_to_percent(2100, 400, 3800), 50.0f), "Normal polarity midpoint maps to 50%");
    check(near(plant::adc_to_percent(1000, 1000, 1000), 0.0f), "Equal calibration refs return 0 safely");

    check(plant::is_adc_plausible(2000, 100, 4050), "Mid ADC reading plausible");
    check(!plant::is_adc_plausible(0, 100, 4050), "Disconnected low ADC flagged implausible");
    check(!plant::is_adc_plausible(4095, 100, 4050), "Saturated high ADC flagged implausible");

    check(plant::is_dht_reading_valid(24.5f, 55.0f), "Valid DHT22 reading accepted");
    check(!plant::is_dht_reading_valid(std::numeric_limits<float>::quiet_NaN(), 50.0f), "NaN DHT rejected");
    check(!plant::is_dht_reading_valid(95.0f, 50.0f), "Out-of-range DHT temperature rejected");

    plant::MovingAverage<3> avg;
    check(near(avg.push(10.0f), 10.0f), "MovingAverage first sample");
    check(near(avg.push(20.0f), 15.0f), "MovingAverage second sample");
    check(near(avg.push(30.0f), 20.0f), "MovingAverage full window");
    check(near(avg.push(40.0f), 30.0f), "MovingAverage slides old sample out");
}

void test_irrigation_hysteresis_and_cooldown() {
    plant::IrrigationConfig cfg{};
    cfg.dry_threshold_pct = 35.0f;
    cfg.hysteresis_pct = 15.0f;  // wet = 50%
    cfg.max_runtime_ms = 20000UL;
    cfg.cooldown_ms = 60000UL;
    cfg.relay_active_low = true;

    plant::IrrigationController ctrl(cfg);

    // Above threshold: stay OFF, active-LOW relay pin stays HIGH.
    auto out = ctrl.update({1000, 45.0f, true, plant::IrrigationMode::Auto, false});
    check(!out.pump_on && out.relay_pin_high, "Idle pump OFF drives active-LOW relay HIGH");

    // Cross dry threshold -> turn ON.
    out = ctrl.update({2000, 34.0f, true, plant::IrrigationMode::Auto, false});
    check(out.pump_on && !out.relay_pin_high && out.watering_started_event,
          "Dry soil starts pump and drives active-LOW relay LOW");

    // Inside hysteresis band (42% < 50%) -> keep pumping.
    out = ctrl.update({5000, 42.0f, true, plant::IrrigationMode::Auto, false});
    check(out.pump_on, "Hysteresis keeps pump ON until wet threshold");

    // Reach wet threshold -> OFF and enter cooldown.
    out = ctrl.update({8000, 50.0f, true, plant::IrrigationMode::Auto, false});
    check(!out.pump_on && out.state == plant::IrrigationState::Cooldown,
          "Wet threshold stops pump and starts cooldown");

    // Even if soil reads dry during cooldown, wait for soak timer.
    out = ctrl.update({20000, 20.0f, true, plant::IrrigationMode::Auto, false});
    check(!out.pump_on && out.state == plant::IrrigationState::Cooldown,
          "Cooldown blocks rapid restart");

    // After cooldown expires, re-evaluate and turn ON cleanly.
    out = ctrl.update({69000, 20.0f, true, plant::IrrigationMode::Auto, false});
    check(out.state == plant::IrrigationState::Idle, "Cooldown expires back to Idle");
    out = ctrl.update({70000, 20.0f, true, plant::IrrigationMode::Auto, false});
    check(out.pump_on, "Dry soil restarts pump after cooldown");
}

void test_safety_lockout_sensor_fault_and_rollover() {
    plant::IrrigationConfig cfg{};
    cfg.dry_threshold_pct = 35.0f;
    cfg.hysteresis_pct = 15.0f;
    cfg.max_runtime_ms = 10000UL;
    cfg.cooldown_ms = 5000UL;
    cfg.relay_active_low = false;  // Verify active-HIGH polarity too

    plant::IrrigationController ctrl(cfg);

    // Invalid soil reading locks pump OFF safely.
    auto out = ctrl.update({100, 10.0f, false, plant::IrrigationMode::Auto, false});
    check(!out.pump_on && !out.relay_pin_high && out.state == plant::IrrigationState::SensorFault,
          "Invalid soil reading forces safe OFF (active-HIGH LOW)");

    // Test millis() 32-bit unsigned rollover safety during Manual pump run.
    const uint32_t t_start = 0xFFFFF000UL;  // 4096 ms before rollover
    out = ctrl.update({t_start, 50.0f, true, plant::IrrigationMode::Manual, true});
    check(out.pump_on && out.relay_pin_high && out.state == plant::IrrigationState::WateringManual,
          "Manual mode energizes pump");

    // Advance 10500 ms across 0xFFFFFFFF -> 0x00000000 boundary.
    const uint32_t t_after = t_start + 10500UL;
    out = ctrl.update({t_after, 50.0f, true, plant::IrrigationMode::Manual, true});
    check(!out.pump_on && out.lockout_event && out.state == plant::IrrigationState::RuntimeLockout,
          "Max runtime safety cutoff triggers LOCKOUT cleanly across millis() rollover");

    // Manual OFF clears lockout.
    out = ctrl.update({t_after + 500UL, 50.0f, true, plant::IrrigationMode::Manual, false});
    check(out.state == plant::IrrigationState::Idle, "Manual OFF clears runtime lockout");
}

void test_lcd_formatting_bounds() {
    plant::SensorReadings sensors{};
    sensors.soil_moisture_pct = 42.0f;
    sensors.light_pct = 78.0f;
    sensors.temperature_c = 27.4f;
    sensors.humidity_pct = 61.0f;
    sensors.motion_detected = true;
    sensors.soil_valid = true;
    sensors.light_valid = true;
    sensors.dht_valid = true;

    plant::IrrigationOutput irr{};
    irr.pump_on = true;
    irr.status_text = plant::IrrigationController::state_to_status_text(plant::IrrigationState::WateringAuto);

    const auto p0 = plant::format_lcd_page(0, sensors, irr, plant::IrrigationMode::Auto);
    const auto p1 = plant::format_lcd_page(1, sensors, irr, plant::IrrigationMode::Auto);

    check(std::strlen(p0.line1.data()) <= plant::kLcdCols, "LCD page 0 line 1 fits 16 chars");
    check(std::strlen(p0.line2.data()) <= plant::kLcdCols, "LCD page 0 line 2 fits 16 chars");
    check(std::strlen(p1.line1.data()) <= plant::kLcdCols, "LCD page 1 line 1 fits 16 chars");
    check(std::strlen(p1.line2.data()) <= plant::kLcdCols, "LCD page 1 line 2 fits 16 chars");
    check(std::string(p1.line2.data()).find("AUTO:ON") != std::string::npos,
          "LCD page 1 displays status text without truncation");
}

}  // namespace

int main() {
    test_sensor_processing();
    test_irrigation_hysteresis_and_cooldown();
    test_safety_lockout_sensor_fault_and_rollover();
    test_lcd_formatting_bounds();

    std::cout << "Smart Plant C++ tests: " << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
