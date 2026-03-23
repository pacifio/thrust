#pragma once

#include <vector>

struct GearWhineResult {
    float intensity;
    float freq_hz;
};

class Transmission {
public:
    Transmission() = default;

    /// Configure the gearbox.
    void setGearRatios(const std::vector<float>& ratios,
                       float final_drive,
                       float tire_radius_m);

    /// Get number of forward gears.
    int getGearCount() const { return static_cast<int>(gear_ratios_.size()); }

    /// Get output (wheel) RPM for a given engine RPM and gear (1-indexed).
    float getOutputRpm(float engine_rpm, int gear) const;

    /// Get vehicle speed in km/h for a given engine RPM and gear (1-indexed).
    float getVehicleSpeed(float engine_rpm, int gear) const;

    /// Get engine RPM from vehicle speed in km/h and gear (1-indexed).
    float getRpmFromSpeed(float speed_kmh, int gear) const;

    /// Whether this gearbox uses straight-cut gears (affects gear whine).
    bool straight_cut_gears = false;

    /// Calculate gear whine intensity and frequency.
    /// torque: current engine torque, max_torque: engine peak torque.
    GearWhineResult calcGearWhine(float torque, float max_torque, int gear) const;

private:
    std::vector<float> gear_ratios_;
    float final_drive_ = 3.5f;
    float tire_radius_m_ = 0.32f;

    /// Get the total drive ratio for a gear (1-indexed). Returns 0 for invalid gear.
    float getTotalRatio(int gear) const;
};
