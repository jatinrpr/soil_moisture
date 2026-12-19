#ifndef SMART_PLANT_CONFIG_H
#define SMART_PLANT_CONFIG_H

#include <cstdint>

namespace plant_cfg {

// -----------------------------------------------------------------------------
// ESP32 Pin Map (analog sensors strictly on ADC1 so Wi-Fi/Blynk stays stable)
// -----------------------------------------------------------------------------
constexpr uint8_t kSoilMoisturePin = 34;  // ADC1_CH6 (input-only)
constexpr uint8_t kLdrPin = 35;           // ADC1_CH7 (input-only)
constexpr uint8_t kDhtPin = 4;            // DHT22 digital data
constexpr uint8_t kPirPin = 27;           // HC-SR501 motion sensor output
constexpr uint8_t kRelayPin = 26;         // Water pump relay control
constexpr uint8_t kStatusLedPin = 2;      // ESP32 onboard LED
constexpr uint8_t kI2cSdaPin = 21;        // 16x2 LCD SDA
constexpr uint8_t kI2cSclPin = 22;        // 16x2 LCD SCL
constexpr uint8_t kLcdI2cAddress = 0x27;  // Common PCF8574 address (0x3F on some modules)

// Many 5V opto-isolated relay boards turn ON when IN is pulled LOW.
constexpr bool kRelayActiveLow = true;

// -----------------------------------------------------------------------------
// 12-bit ESP32 ADC Calibration (tune per probe using docs/calibration_guide.md)
// -----------------------------------------------------------------------------
constexpr int kAdcMinValid = 100;
constexpr int kAdcMaxValid = 4050;
constexpr int kSoilAdcDry = 3200;
constexpr int kSoilAdcWet = 1300;
constexpr int kLdrAdcDark = 3800;
constexpr int kLdrAdcBright = 400;

// -----------------------------------------------------------------------------
// Irrigation Control Defaults
// -----------------------------------------------------------------------------
constexpr float kDefaultDryThresholdPct = 35.0f;
constexpr float kMoistureHysteresisPct = 15.0f;
constexpr float kMinThresholdPct = 10.0f;
constexpr float kMaxThresholdPct = 80.0f;
constexpr uint32_t kPumpMaxRuntimeMs = 20000UL;   // 20 s continuous cap
constexpr uint32_t kPumpCooldownMs = 60000UL;     // 60 s soak cooldown

// -----------------------------------------------------------------------------
// Non-Blocking Loop Intervals & Alert Throttling
// -----------------------------------------------------------------------------
constexpr uint32_t kSensorSampleIntervalMs = 2000UL;   // DHT22 needs >= 2 s
constexpr uint32_t kBlynkPushIntervalMs = 2000UL;
constexpr uint32_t kLcdRotateIntervalMs = 3000UL;
constexpr uint32_t kAlertCooldownMs = 300000UL;        // 5 min between push alerts
constexpr uint32_t kPirWarmupMs = 30000UL;             // Wait for HC-SR501 settle

// -----------------------------------------------------------------------------
// Blynk Virtual Pin Mapping (V0-V9)
// -----------------------------------------------------------------------------
constexpr uint8_t kVpinSoil = 0;
constexpr uint8_t kVpinTemp = 1;
constexpr uint8_t kVpinHumidity = 2;
constexpr uint8_t kVpinLight = 3;
constexpr uint8_t kVpinMotion = 4;
constexpr uint8_t kVpinPumpStatus = 5;
constexpr uint8_t kVpinManualPump = 6;
constexpr uint8_t kVpinMode = 7;
constexpr uint8_t kVpinDryThreshold = 8;
constexpr uint8_t kVpinStatusText = 9;

}  // namespace plant_cfg

#endif  // SMART_PLANT_CONFIG_H
