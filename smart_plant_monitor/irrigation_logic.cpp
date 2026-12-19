#include "irrigation_logic.h"

#include <algorithm>
#include <cmath>

namespace plant {

IrrigationController::IrrigationController(const IrrigationConfig& config) {
    configure(config);
}

void IrrigationController::configure(const IrrigationConfig& config) {
    config_ = config;
    config_.hysteresis_pct = std::max(0.0f, config_.hysteresis_pct);
    if (config_.min_threshold_pct > config_.max_threshold_pct) {
        std::swap(config_.min_threshold_pct, config_.max_threshold_pct);
    }
    set_dry_threshold_pct(config_.dry_threshold_pct);
}

void IrrigationController::set_dry_threshold_pct(float threshold_pct) {
    if (!std::isfinite(threshold_pct)) {
        return;
    }
    config_.dry_threshold_pct = std::clamp(
        threshold_pct, config_.min_threshold_pct, config_.max_threshold_pct);
}

float IrrigationController::wet_threshold_pct() const {
    return std::min(95.0f, config_.dry_threshold_pct + config_.hysteresis_pct);
}

void IrrigationController::clear_lockout() {
    if (state_ == IrrigationState::RuntimeLockout) {
        state_ = IrrigationState::Idle;
    }
}

bool IrrigationController::relay_level_for(bool pump_on) const {
    return config_.relay_active_low ? !pump_on : pump_on;
}

void IrrigationController::set_pump(bool on, uint32_t now_ms) {
    if (on && !pump_on_) {
        pump_started_ms_ = now_ms;
    } else if (!on && pump_on_) {
        cooldown_started_ms_ = now_ms;
    }
    pump_on_ = on;
}

const char* IrrigationController::state_to_status_text(IrrigationState state) {
    switch (state) {
        case IrrigationState::Idle:
            return "AUTO:OK";
        case IrrigationState::WateringAuto:
            return "AUTO:ON";
        case IrrigationState::WateringManual:
            return "MAN:ON";
        case IrrigationState::Cooldown:
            return "COOLDOWN";
        case IrrigationState::SensorFault:
            return "SENS:ERR";
        case IrrigationState::RuntimeLockout:
            return "LOCKOUT";
    }
    return "UNKNOWN";
}

IrrigationOutput IrrigationController::update(const IrrigationInput& input) {
    IrrigationOutput out{};
    const uint32_t now = input.now_ms;
    const bool was_on = pump_on_;

    // Enforce max continuous pump runtime cap in BOTH Auto and Manual modes.
    if (pump_on_ && (now - pump_started_ms_) >= config_.max_runtime_ms) {
        set_pump(false, now);
        state_ = IrrigationState::RuntimeLockout;
        out.lockout_event = true;
    }

    // Exiting lockout requires explicit manual OFF cycle (or clear_lockout()).
    if (state_ == IrrigationState::RuntimeLockout) {
        set_pump(false, now);
        if (input.mode == IrrigationMode::Manual && !input.manual_pump_request) {
            state_ = IrrigationState::Idle;
        } else if (input.mode == IrrigationMode::Auto &&
                   (now - cooldown_started_ms_) >= config_.cooldown_ms &&
                   input.soil_valid && std::isfinite(input.soil_moisture_pct) &&
                   input.soil_moisture_pct >= wet_threshold_pct()) {
            state_ = IrrigationState::Idle;
        }
        out.pump_on = pump_on_;
        out.relay_pin_high = relay_level_for(pump_on_);
        out.state = state_;
        out.status_text = state_to_status_text(state_);
        return out;
    }

    // Manual mode allows remote pump control via Blynk while still bounded by max_runtime_ms.
    if (input.mode == IrrigationMode::Manual) {
        if (input.manual_pump_request) {
            set_pump(true, now);
            state_ = IrrigationState::WateringManual;
        } else {
            set_pump(false, now);
            state_ = IrrigationState::Idle;
        }
        out.pump_on = pump_on_;
        out.relay_pin_high = relay_level_for(pump_on_);
        out.state = state_;
        out.status_text = input.manual_pump_request ? "MANUAL:ON" : "MANUAL:OFF";
        out.watering_started_event = !was_on && pump_on_;
        return out;
    }

    // Auto mode requires a valid soil moisture measurement.
    if (!input.soil_valid || !std::isfinite(input.soil_moisture_pct)) {
        set_pump(false, now);
        state_ = IrrigationState::SensorFault;
        out.pump_on = false;
        out.relay_pin_high = relay_level_for(false);
        out.state = state_;
        out.status_text = state_to_status_text(state_);
        return out;
    }

    // Recover from prior sensor fault once readings are healthy again.
    if (state_ == IrrigationState::SensorFault) {
        state_ = IrrigationState::Idle;
    }

    const float moisture = std::clamp(input.soil_moisture_pct, 0.0f, 100.0f);

    if (state_ == IrrigationState::Cooldown) {
        set_pump(false, now);
        if ((now - cooldown_started_ms_) >= config_.cooldown_ms) {
            state_ = IrrigationState::Idle;
        }
    } else if (pump_on_) {
        if (moisture >= wet_threshold_pct()) {
            set_pump(false, now);
            state_ = IrrigationState::Cooldown;
        } else {
            state_ = IrrigationState::WateringAuto;
        }
    } else {
        if (moisture <= config_.dry_threshold_pct) {
            set_pump(true, now);
            state_ = IrrigationState::WateringAuto;
        } else {
            state_ = IrrigationState::Idle;
        }
    }

    out.pump_on = pump_on_;
    out.relay_pin_high = relay_level_for(pump_on_);
    out.state = state_;
    out.status_text = state_to_status_text(state_);
    out.watering_started_event = !was_on && pump_on_;
    return out;
}

}  // namespace plant
