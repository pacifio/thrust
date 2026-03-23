#pragma once

class Flywheel {
public:
    Flywheel() = default;

    /// Set the moment of inertia in kg*m^2.
    void setInertia(float kg_m2);

    /// Get current inertia.
    float getInertia() const { return inertia_; }

    /// Apply a net torque for a timestep and return the resulting RPM delta.
    /// Uses angular acceleration: alpha = torque / I, then delta_omega = alpha * dt.
    float applyTorque(float torque_nm, float dt) const;

private:
    float inertia_ = 0.1f;  // default lightweight flywheel
};
