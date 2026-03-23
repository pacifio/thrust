#pragma once
#include <atomic>
#include <string>

struct SimState {
    // Engine State
    std::atomic<float> rpm{800.0f};
    std::atomic<float> target_rpm{800.0f};
    std::atomic<float> crank_angle{0.0f};
    std::atomic<float> torque_nm{0.0f};
    std::atomic<float> horsepower{0.0f};
    std::atomic<bool>  engine_running{false};
    std::atomic<float> engine_temp_c{20.0f};

    // Cylinder Firing Events
    std::atomic<int>   last_fired_cylinder{-1};
    std::atomic<float> last_fire_intensity{0.0f};

    // Input State
    std::atomic<float> throttle_position{0.0f};
    std::atomic<float> brake_position{0.0f};
    std::atomic<float> clutch_position{0.0f};
    std::atomic<float> steering_angle{0.0f};
    std::atomic<int>   current_gear{1};
    std::atomic<bool>  paddle_up_pressed{false};
    std::atomic<bool>  paddle_down_pressed{false};
    std::atomic<bool>  ignition_on{false};
    std::atomic<bool>  starter_engaged{false};

    // Forced Induction
    std::atomic<float> turbo_psi{0.0f};
    std::atomic<float> turbo_spool{0.0f};
    std::atomic<float> sc_rpm{0.0f};
    std::atomic<bool>  bov_triggered{false};

    // Transmission
    std::atomic<float> vehicle_speed_kmh{0.0f};
    std::atomic<float> gear_whine_intensity{0.0f};
    std::atomic<float> gear_whine_freq_hz{0.0f};

    // Engine Configuration
    std::atomic<int>   engine_type{0};
    std::atomic<int>   cylinder_count{4};
    std::atomic<int>   forced_induction_type{0};

    // Dyno Mode
    std::atomic<bool>  dyno_active{false};
    std::atomic<float> dyno_hold_rpm{3000.0f};
    std::atomic<bool>  dyno_sweep_running{false};
    std::atomic<float> dyno_measured_hp{0.0f};
    std::atomic<float> dyno_measured_torque{0.0f};

    // Crackle State
    std::atomic<bool>  decel_crackle_active{false};
    std::atomic<float> crackle_intensity{0.0f};
    std::atomic<float> exhaust_temp_c{200.0f};

    // Recording
    std::atomic<bool>  recording_active{false};
    std::atomic<int>   recording_seconds{0};

    // Spatial Audio
    std::atomic<int>   audio_channel_mode{0};
};
