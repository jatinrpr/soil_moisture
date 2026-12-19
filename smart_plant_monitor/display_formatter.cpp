#include "display_formatter.h"

#include <cstdio>

namespace plant {

LcdPage format_lcd_page(
    uint8_t page_index,
    const SensorReadings& sensors,
    const IrrigationOutput& irrigation,
    IrrigationMode mode) {
    LcdPage page{};

    if ((page_index % 2U) == 0U) {
        // Page 0: Soil moisture, light, temperature, humidity.
        if (sensors.soil_valid && sensors.light_valid) {
            std::snprintf(
                page.line1.data(),
                page.line1.size(),
                "S:%3.0f%%  L:%3.0f%%",
                static_cast<double>(sensors.soil_moisture_pct),
                static_cast<double>(sensors.light_pct));
        } else {
            std::snprintf(
                page.line1.data(),
                page.line1.size(),
                "S:%s L:%s",
                sensors.soil_valid ? "OK " : "ERR",
                sensors.light_valid ? "OK " : "ERR");
        }

        if (sensors.dht_valid) {
            std::snprintf(
                page.line2.data(),
                page.line2.size(),
                "T:%4.1fC H:%3.0f%%",
                static_cast<double>(sensors.temperature_c),
                static_cast<double>(sensors.humidity_pct));
        } else {
            std::snprintf(page.line2.data(), page.line2.size(), "DHT22: ERR");
        }
    } else {
        // Page 1: Pump state, mode, PIR motion, and system status.
        std::snprintf(
            page.line1.data(),
            page.line1.size(),
            "PUMP:%-3s %-6s",
            irrigation.pump_on ? "ON" : "OFF",
            mode == IrrigationMode::Manual ? "MANUAL" : "AUTO");

        std::snprintf(
            page.line2.data(),
            page.line2.size(),
            "PIR:%-3s %-8s",
            sensors.motion_detected ? "YES" : "NO",
            irrigation.status_text);
    }

    // Defensive null-termination.
    page.line1[kLcdCols] = '\0';
    page.line2[kLcdCols] = '\0';
    return page;
}

}  // namespace plant
