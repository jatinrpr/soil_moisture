#include "sensor_processing.h"

#include <algorithm>
#include <cmath>

namespace plant {

float adc_to_percent(int raw_adc, int low_ref_adc, int high_ref_adc) {
    if (low_ref_adc == high_ref_adc) {
        return 0.0f;
    }
    const float num = static_cast<float>(raw_adc - low_ref_adc);
    const float den = static_cast<float>(high_ref_adc - low_ref_adc);
    const float pct = (num / den) * 100.0f;
    return std::clamp(pct, 0.0f, 100.0f);
}

bool is_adc_plausible(int raw_adc, int min_valid, int max_valid) {
    return (raw_adc >= min_valid) && (raw_adc <= max_valid);
}

bool is_dht_reading_valid(float temperature_c, float humidity_pct) {
    if (!std::isfinite(temperature_c) || !std::isfinite(humidity_pct)) {
        return false;
    }
    // DHT22 datasheet operating envelope: -40..80 C, 0..100 %RH.
    return (temperature_c >= -40.0f) && (temperature_c <= 80.0f) &&
           (humidity_pct >= 0.0f) && (humidity_pct <= 100.0f);
}

}  // namespace plant
