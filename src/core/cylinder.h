#pragma once

class Cylinder {
public:
    Cylinder() = default;
    explicit Cylinder(float firing_angle_deg);

    /// Set the firing angle for this cylinder within the 720-degree cycle.
    void setFiringAngle(float angle_deg);

    /// Returns the firing angle in degrees.
    float getFiringAngle() const { return firing_angle_deg_; }

    /// Check if the crank angle crossed this cylinder's firing angle
    /// between prev_crank_angle and crank_angle.
    bool checkFiring(float crank_angle, float prev_crank_angle) const;

    /// Calculate combustion intensity based on engine conditions.
    /// Returns a value roughly in [0, 1+] representing combustion strength.
    float getFireIntensity(float throttle, float rpm, float boost) const;

private:
    float firing_angle_deg_ = 0.0f;
};
