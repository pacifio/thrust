#include "core/forced_induction.h"
#include "util/math_util.h"
#include <cmath>

void ForcedInduction::configure(Type type, float max_boost_psi,
                                 float lag_seconds, float sc_ratio) {
    type_ = type;
    max_boost_psi_ = max_boost_psi;
    lag_seconds_ = (lag_seconds > 0.01f) ? lag_seconds : 0.5f;
    sc_ratio_ = sc_ratio;
    reset();
}

void ForcedInduction::tick(float dt, float rpm, float throttle,
                            float exhaust_energy) {
    switch (type_) {
    case TURBO:
    case TWIN_TURBO: {
        // Exponential spool model:
        // Target spool is driven by exhaust energy (function of RPM and throttle).
        float target_spool = math_util::clamp(exhaust_energy, 0.0f, 1.0f);

        // Spool-up time constant from lag_seconds (63% rise in lag_seconds)
        // Spool-down is faster (about 60% of spool-up time)
        float tau_up = lag_seconds_;
        float tau_down = lag_seconds_ * 0.6f;
        float tau = (target_spool > spool_) ? tau_up : tau_down;

        // Exponential approach: spool += (target - spool) * (1 - exp(-dt/tau))
        float alpha = 1.0f - std::exp(-dt / tau);
        spool_ += (target_spool - spool_) * alpha;
        spool_ = math_util::clamp(spool_, 0.0f, 1.0f);

        // Boost pressure from spool level (nonlinear -- turbine efficiency curve)
        // Boost rises slowly at low spool, then ramps quickly
        float effective_spool = spool_ * spool_;  // square for nonlinearity
        current_boost_psi_ = effective_spool * max_boost_psi_;

        // Twin turbo: slightly faster spool due to smaller turbines sharing flow
        if (type_ == TWIN_TURBO) {
            // Already modeled via config (lower lag_seconds)
        }
        break;
    }

    case SUPERCHARGED: {
        // Supercharger is driven directly by crank RPM
        sc_rpm_ = rpm * sc_ratio_;

        // Boost is roughly proportional to RPM, reaching max at high RPM
        // Model with a slight curve (not purely linear)
        float rpm_fraction = math_util::clamp(rpm / 7000.0f, 0.0f, 1.0f);
        current_boost_psi_ = rpm_fraction * max_boost_psi_;

        // No spool concept for SC
        spool_ = rpm_fraction;
        break;
    }

    case NONE:
    default:
        current_boost_psi_ = 0.0f;
        spool_ = 0.0f;
        sc_rpm_ = 0.0f;
        break;
    }
}

bool ForcedInduction::detectBOV(float throttle, float prev_throttle,
                                 float boost) const {
    if (type_ != TURBO && type_ != TWIN_TURBO) return false;

    // BOV triggers when throttle snaps closed while boost is significant
    float throttle_drop = prev_throttle - throttle;
    return (throttle_drop > 0.3f && boost > max_boost_psi_ * 0.4f);
}

void ForcedInduction::reset() {
    spool_ = 0.0f;
    current_boost_psi_ = 0.0f;
    sc_rpm_ = 0.0f;
}
