#pragma once

class ForcedInduction {
public:
    enum Type {
        NONE           = 0,
        TURBO          = 1,
        SUPERCHARGED   = 2,
        TWIN_TURBO     = 3
    };

    ForcedInduction() = default;

    /// Configure the forced induction system.
    void configure(Type type, float max_boost_psi, float lag_seconds, float sc_ratio);

    /// Run one simulation step.
    void tick(float dt, float rpm, float throttle, float exhaust_energy);

    /// Current boost pressure in PSI.
    float getBoostPsi() const { return current_boost_psi_; }

    /// Current turbo spool level [0, 1].
    float getSpoolLevel() const { return spool_; }

    /// Supercharger RPM (if applicable).
    float getSuperchargerRpm() const { return sc_rpm_; }

    /// Detect blow-off valve event.
    /// Returns true on a sudden throttle snap-close while boost is high.
    bool detectBOV(float throttle, float prev_throttle, float boost) const;

    /// Get the configured type.
    Type getType() const { return type_; }

    /// Reset all internal state.
    void reset();

private:
    Type type_ = NONE;
    float max_boost_psi_ = 0.0f;
    float lag_seconds_ = 0.5f;
    float sc_ratio_ = 1.0f;

    // Internal state
    float spool_ = 0.0f;           // turbo spool [0, 1]
    float current_boost_psi_ = 0.0f;
    float sc_rpm_ = 0.0f;
};
