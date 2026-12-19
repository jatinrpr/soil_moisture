#ifndef SMART_PLANT_DISPLAY_FORMATTER_H
#define SMART_PLANT_DISPLAY_FORMATTER_H

#include <array>
#include <cstdint>

#include "irrigation_logic.h"
#include "sensor_processing.h"

namespace plant {

constexpr std::size_t kLcdCols = 16;

struct LcdPage {
    std::array<char, kLcdCols + 1> line1{};
    std::array<char, kLcdCols + 1> line2{};
};

/**
 * Formats 16x2 character LCD screens guaranteed to fit strictly within
 * 16 printable columns plus null terminator (zero truncation garbage).
 */
LcdPage format_lcd_page(
    uint8_t page_index,
    const SensorReadings& sensors,
    const IrrigationOutput& irrigation,
    IrrigationMode mode);

}  // namespace plant

#endif  // SMART_PLANT_DISPLAY_FORMATTER_H
