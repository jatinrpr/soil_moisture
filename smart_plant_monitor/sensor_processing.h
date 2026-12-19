#ifndef SMART_PLANT_SENSOR_PROCESSING_H
#define SMART_PLANT_SENSOR_PROCESSING_H

#include <array>
#include <cstddef>

namespace plant {

/**
 * Fixed-size ring-buffer moving average filter (zero heap allocation).
 */
template <std::size_t WindowSize>
class MovingAverage {
public:
    static_assert(WindowSize > 0, "WindowSize must be positive");

    void reset() {
        samples_.fill(0.0f);
        index_ = 0;
        count_ = 0;
        sum_ = 0.0f;
    }

    float push(float value) {
        if (count_ == WindowSize) {
            sum_ -= samples_[index_];
        } else {
            ++count_;
        }
        samples_[index_] = value;
        sum_ += value;
        index_ = (index_ + 1) % WindowSize;
        return sum_ / static_cast<float>(count_);
    }

    std::size_t count() const { return count_; }

private:
    std::array<float, WindowSize> samples_{};
    std::size_t index_ = 0;
    std::size_t count_ = 0;
    float sum_ = 0.0f;
};

struct SensorReadings {
    float soil_moisture_pct = 0.0f;
    float temperature_c = 0.0f;
    float humidity_pct = 0.0f;
    float light_pct = 0.0f;
    bool motion_detected = false;
    bool soil_valid = false;
    bool dht_valid = false;
    bool light_valid = false;
};

/**
 * Maps raw ADC counts onto [0, 100]% handling either normal (dry > wet)
 * or inverted (dry < wet) sensor polarity.
 */
float adc_to_percent(int raw_adc, int low_ref_adc, int high_ref_adc);

bool is_adc_plausible(int raw_adc, int min_valid, int max_valid);

bool is_dht_reading_valid(float temperature_c, float humidity_pct);

}  // namespace plant

#endif  // SMART_PLANT_SENSOR_PROCESSING_H
