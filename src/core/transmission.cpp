#include "core/transmission.h"
#include "util/math_util.h"
#include <cmath>

void Transmission::setGearRatios(const std::vector<float>& ratios,
                                  float final_drive,
                                  float tire_radius_m) {
    gear_ratios_ = ratios;
    final_drive_ = final_drive;
    tire_radius_m_ = tire_radius_m;
}

float Transmission::getTotalRatio(int gear) const {
    if (gear < 1 || gear > static_cast<int>(gear_ratios_.size())) {
        return 0.0f;
    }
    return gear_ratios_[static_cast<size_t>(gear - 1)] * final_drive_;
}

float Transmission::getOutputRpm(float engine_rpm, int gear) const {
    float ratio = getTotalRatio(gear);
    if (ratio <= 0.0f) return 0.0f;
    return engine_rpm / ratio;
}

float Transmission::getVehicleSpeed(float engine_rpm, int gear) const {
    float wheel_rpm = getOutputRpm(engine_rpm, gear);
    // v = wheel_rpm * 2*pi*r / 60  (m/s)
    float speed_ms = wheel_rpm * 2.0f * static_cast<float>(M_PI) * tire_radius_m_ / 60.0f;
    // Convert to km/h
    return speed_ms * 3.6f;
}

float Transmission::getRpmFromSpeed(float speed_kmh, int gear) const {
    float ratio = getTotalRatio(gear);
    if (ratio <= 0.0f) return 0.0f;
    // speed_ms = speed_kmh / 3.6
    float speed_ms = speed_kmh / 3.6f;
    // wheel_rpm = speed_ms * 60 / (2*pi*r)
    float wheel_rpm = speed_ms * 60.0f / (2.0f * static_cast<float>(M_PI) * tire_radius_m_);
    return wheel_rpm * ratio;
}

GearWhineResult Transmission::calcGearWhine(float torque, float max_torque, int gear) const {
    GearWhineResult result{0.0f, 0.0f};

    if (!straight_cut_gears || gear < 1 ||
        gear > static_cast<int>(gear_ratios_.size())) {
        // Helical gears produce minimal whine; straight-cut gears are loud
        // Even helical gears produce some whine under load
        if (gear >= 1 && gear <= static_cast<int>(gear_ratios_.size())) {
            float load_factor = std::abs(torque) / (max_torque + 1.0f);
            result.intensity = load_factor * 0.05f;  // very subtle for helical
            result.freq_hz = gear_ratios_[static_cast<size_t>(gear - 1)] * 120.0f;
        }
        return result;
    }

    // Straight-cut gear whine: intensity proportional to torque loading
    float load_factor = std::abs(torque) / (max_torque + 1.0f);
    result.intensity = math_util::clamp(load_factor * 0.8f + 0.1f, 0.0f, 1.0f);

    // Frequency is related to gear mesh: teeth count * rotational speed
    // We approximate with gear ratio as a proxy for tooth count ratio
    float gear_ratio = gear_ratios_[static_cast<size_t>(gear - 1)];
    // Base mesh frequency scales with ratio; higher gears = higher pitch
    result.freq_hz = gear_ratio * 250.0f;

    return result;
}
