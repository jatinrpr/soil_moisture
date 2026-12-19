#ifndef SMART_PLANT_IRRIGATION_LOGIC_H
#define SMART_PLANT_IRRIGATION_LOGIC_H

#include <cstdint>

namespace plant {

enum class IrrigationMode : uint8_t {
    Auto = 0,
    Manual = 1,
};

enum class IrrigationState : uint8_t {
    Idle = 0,
    WateringAuto = 1,
    WateringManual = 2,
    Cooldown = 3,
    SensorFault = 4,
    RuntimeLockout = 5,
};

struct IrrigationConfig {
    float dry_threshold_pct = 35.0f;
    float hysteresis_pct = 15.0f;
    float min_threshold_pct = 10.0f;
    float max_threshold_pct = 80.0f;
    uint32_t max_runtime_ms = 20000UL;
    uint32_t cooldown_ms = 60000UL;
    bool relay_active_low = true;
};

struct IrrigationInput {
    uint32_t now_ms = 0;
    float soil_moisture_pct = 0.0f;
    bool soil_valid = false;
    IrrigationMode mode = IrrigationMode::Auto;
    bool manual_pump_request = false;
};

struct IrrigationOutput {
    bool pump_on = false;
    bool relay_pin_high = true;  // Electrical GPIO level respecting active-low relays
    IrrigationState state = IrrigationState::Idle;
    bool watering_started_event = false;
    bool lockout_event = false;
    const char* status_text = "AUTO:OK";
};

/**
 * Deterministic pump controller using unsigned millis() arithmetic (rollover-safe):
 * - Hysteresis prevents relay chatter around the dry threshold.
 * - Max continuous runtime cap prevents flooding in BOTH Auto and Manual modes.
 * - Post-watering cooldown allows moisture to soak into the soil before re-checking.
 * - Invalid soil readings force safe OFF in Auto mode.
 */
class IrrigationController {
public:
    IrrigationController() = default;
    explicit IrrigationController(const IrrigationConfig& config);

    void configure(const IrrigationConfig& config);
    void set_dry_threshold_pct(float threshold_pct);
    void clear_lockout();

    float dry_threshold_pct() const { return config_.dry_threshold_pct; }
    float wet_threshold_pct() const;
    IrrigationState state() const { return state_; }
    bool pump_on() const { return pump_on_; }

    IrrigationOutput update(const IrrigationInput& input);

    bool relay_level_for(bool pump_on) const;
    static const char* state_to_status_text(IrrigationState state);

private:
    void set_pump(bool on, uint32_t now_ms);

    IrrigationConfig config_{};
    IrrigationState state_ = IrrigationState::Idle;
    bool pump_on_ = false;
    uint32_t pump_started_ms_ = 0;
    uint32_t cooldown_started_ms_ = 0;
};

}  // namespace plant

#endif  // SMART_PLANT_IRRIGATION_LOGIC_H
