#pragma once

class Throttle {
public:
    Throttle() = default;

    /// Set throttle position (0.0 = closed, 1.0 = wide open).
    void setPosition(float pos);

    /// Get current throttle position (raw).
    float getPosition() const { return position_; }

    /// Get effective airflow considering throttle plate nonlinearity.
    /// Returns a value in [0, 1] representing relative airflow.
    float getAirflow() const;

private:
    float position_ = 0.0f;
};
