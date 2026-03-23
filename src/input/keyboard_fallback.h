#pragma once
#include <SDL2/SDL.h>

struct SimState;

class KeyboardFallback {
public:
    KeyboardFallback() = default;

    /// Process a single SDL key event (down / up).
    void processEvent(const SDL_Event& event, SimState& state);

    /// Called every frame to handle held-key ramps (e.g. throttle).
    void tick(float dt, SimState& state);

private:
    // Held-key flags
    bool throttle_held_ = false;
    bool brake_held_ = false;
    bool clutch_held_ = false;

    // Ramp accumulators
    float throttle_accum_ = 0.0f;
    float brake_accum_ = 0.0f;
    float clutch_accum_ = 0.0f;

    static constexpr float kRampUpRate = 4.0f;   // full in 0.25 s
    static constexpr float kRampDownRate = 6.0f;  // release in 0.17 s
};
