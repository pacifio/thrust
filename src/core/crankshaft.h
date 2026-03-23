#pragma once

class Crankshaft {
public:
    Crankshaft() = default;

    /// Advance the crank angle based on current RPM and timestep.
    /// Wraps at 720 degrees (full 4-stroke cycle).
    void advance(float rpm, float dt);

    /// Current crank angle in degrees [0, 720).
    float getCrankAngleDeg() const { return angle_deg_; }

    /// Reset crank to a specific angle.
    void reset(float angle_deg = 0.0f);

private:
    float angle_deg_ = 0.0f;
};
