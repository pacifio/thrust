#include "keyboard_fallback.h"
#include "util/state.h"

#include <algorithm>

void KeyboardFallback::processEvent(const SDL_Event& event, SimState& state) {
    if (event.type != SDL_KEYDOWN && event.type != SDL_KEYUP) return;

    bool pressed = (event.type == SDL_KEYDOWN);
    // Ignore key-repeat events for toggle buttons
    bool is_repeat = (event.key.repeat != 0);

    switch (event.key.keysym.sym) {
        // --- Analog-like held keys ---
        case SDLK_w:
        case SDLK_UP:    throttle_held_ = pressed; break;
        case SDLK_s:
        case SDLK_DOWN:  brake_held_    = pressed; break;
        case SDLK_a:     clutch_held_   = pressed; break;

        // --- Toggle / one-shot keys (only on initial press) ---
        case SDLK_e: // upshift
            if (pressed && !is_repeat) {
                int g = state.current_gear.load();
                if (g < 6) state.current_gear.store(g + 1);
            }
            break;
        case SDLK_q: // downshift
            if (pressed && !is_repeat) {
                int g = state.current_gear.load();
                if (g > 0) state.current_gear.store(g - 1);
            }
            break;
        case SDLK_i: // ignition
            if (pressed && !is_repeat)
                state.ignition_on.store(!state.ignition_on.load());
            break;
        case SDLK_k: // starter
            state.starter_engaged.store(pressed);
            break;
        case SDLK_t: // cycle engine type
            if (pressed && !is_repeat)
                state.engine_type.store((state.engine_type.load() + 1) % 8);
            break;
        case SDLK_f: // cycle forced induction
            if (pressed && !is_repeat)
                state.forced_induction_type.store(
                    (state.forced_induction_type.load() + 1) % 4);
            break;
        case SDLK_g: // gear whine toggle
            if (pressed && !is_repeat) {
                float cur = state.gear_whine_intensity.load();
                state.gear_whine_intensity.store(cur > 0.0f ? 0.0f : 1.0f);
            }
            break;
        case SDLK_SPACE: // BOV
            if (pressed && !is_repeat)
                state.bov_triggered.store(true);
            break;
        case SDLK_d: // dyno toggle
            if (pressed && !is_repeat)
                state.dyno_active.store(!state.dyno_active.load());
            break;
        case SDLK_h: // dyno sweep
            if (pressed && !is_repeat)
                state.dyno_sweep_running.store(!state.dyno_sweep_running.load());
            break;
        case SDLK_r: // recording toggle
            if (pressed && !is_repeat)
                state.recording_active.store(!state.recording_active.load());
            break;
        case SDLK_m: // surround mode cycle
            if (pressed && !is_repeat) {
                int mode = state.audio_channel_mode.load();
                state.audio_channel_mode.store((mode + 1) % 3);
            }
            break;

        // --- Direct gear selection ---
        case SDLK_1: if (pressed && !is_repeat) state.current_gear.store(1); break;
        case SDLK_2: if (pressed && !is_repeat) state.current_gear.store(2); break;
        case SDLK_3: if (pressed && !is_repeat) state.current_gear.store(3); break;
        case SDLK_4: if (pressed && !is_repeat) state.current_gear.store(4); break;
        case SDLK_5: if (pressed && !is_repeat) state.current_gear.store(5); break;
        case SDLK_6: if (pressed && !is_repeat) state.current_gear.store(6); break;
        case SDLK_n: if (pressed && !is_repeat) state.current_gear.store(0); break;

        default:
            break;
    }
}

void KeyboardFallback::tick(float dt, SimState& state) {
    // Throttle ramp
    if (throttle_held_) {
        throttle_accum_ = std::min(1.0f, throttle_accum_ + kRampUpRate * dt);
    } else {
        throttle_accum_ = std::max(0.0f, throttle_accum_ - kRampDownRate * dt);
    }
    state.throttle_position.store(throttle_accum_);

    // Brake ramp
    if (brake_held_) {
        brake_accum_ = std::min(1.0f, brake_accum_ + kRampUpRate * dt);
    } else {
        brake_accum_ = std::max(0.0f, brake_accum_ - kRampDownRate * dt);
    }
    state.brake_position.store(brake_accum_);

    // Clutch ramp
    if (clutch_held_) {
        clutch_accum_ = std::min(1.0f, clutch_accum_ + kRampUpRate * dt);
    } else {
        clutch_accum_ = std::max(0.0f, clutch_accum_ - kRampDownRate * dt);
    }
    state.clutch_position.store(clutch_accum_);
}
