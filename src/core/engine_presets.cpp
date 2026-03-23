#include "core/engine_presets.h"
#include <algorithm>
#include <cctype>

namespace engine_presets {

// ---------------------------------------------------------------------------
// 1. Inline-4 Turbo (Mitsubishi Evo / Subaru STI style)
// ---------------------------------------------------------------------------
EngineConfig makeInline4Turbo() {
    EngineConfig c;
    c.name              = "Inline-4 Turbo (Evo/STI)";
    c.cylinder_count    = 4;
    c.displacement_cc   = 1998.0f;
    c.bore_mm           = 86.0f;
    c.stroke_mm         = 86.0f;
    c.compression_ratio = 8.5f;
    c.redline_rpm       = 8000.0f;
    c.idle_rpm          = 850.0f;
    c.peak_torque_nm    = 407.0f;
    c.peak_torque_rpm   = 4000.0f;
    c.peak_hp           = 305.0f;
    c.peak_hp_rpm       = 6500.0f;
    c.bank_angle_deg    = 0.0f;

    // Firing order 1-3-4-2, evenly spaced at 180 degrees in a 720-degree cycle
    c.firing_order      = {1, 3, 4, 2};
    c.firing_angles_deg = {0.0f, 360.0f, 540.0f, 180.0f};

    c.exhaust_volume    = 0.85f;
    c.intake_volume     = 0.4f;
    c.mechanical_noise  = 0.25f;
    c.impulse_response_file = "assets/ir/inline4_turbo_exhaust.wav";
    c.is_diesel         = false;
    c.combustion_noise  = 0.45f;

    c.forced_induction_type = ForcedInduction::TURBO;
    c.max_boost_psi     = 22.0f;
    c.turbo_lag_seconds = 0.8f;
    c.sc_ratio          = 0.0f;

    c.gear_ratios       = {3.083f, 1.913f, 1.258f, 0.918f, 0.731f};
    c.final_drive_ratio = 4.529f;
    c.tire_radius_m     = 0.316f;
    c.straight_cut_gears = false;

    c.crackle_propensity        = 0.6f;
    c.crackle_rpm_threshold     = 3500.0f;
    c.overrun_fuel_cut_delay_ms = 60.0f;
    c.crackle_sample_set        = "assets/crackle/turbo_4cyl";

    c.exhaust_position_rear_m    = 2.1f;
    c.exhaust_position_lateral_m = 0.35f;
    c.intake_position_front_m    = 1.4f;

    return c;
}

// ---------------------------------------------------------------------------
// 2. V6 NA (Nissan VQ35 style)
// ---------------------------------------------------------------------------
EngineConfig makeV6NA() {
    EngineConfig c;
    c.name              = "V6 NA (VQ35)";
    c.cylinder_count    = 6;
    c.displacement_cc   = 3498.0f;
    c.bore_mm           = 95.5f;
    c.stroke_mm         = 81.4f;
    c.compression_ratio = 10.3f;
    c.redline_rpm       = 7500.0f;
    c.idle_rpm          = 700.0f;
    c.peak_torque_nm    = 363.0f;
    c.peak_torque_rpm   = 4800.0f;
    c.peak_hp           = 300.0f;
    c.peak_hp_rpm       = 6400.0f;
    c.bank_angle_deg    = 60.0f;

    // V6 60-degree, firing order 1-2-3-4-5-6, even-fire 120-degree intervals
    c.firing_order      = {1, 2, 3, 4, 5, 6};
    c.firing_angles_deg = {0.0f, 120.0f, 240.0f, 360.0f, 480.0f, 600.0f};

    c.exhaust_volume    = 0.9f;
    c.intake_volume     = 0.35f;
    c.mechanical_noise  = 0.2f;
    c.impulse_response_file = "assets/ir/v6_na_exhaust.wav";
    c.is_diesel         = false;
    c.combustion_noise  = 0.4f;

    c.forced_induction_type = ForcedInduction::NONE;
    c.max_boost_psi     = 0.0f;
    c.turbo_lag_seconds = 0.0f;
    c.sc_ratio          = 0.0f;

    c.gear_ratios       = {3.794f, 2.324f, 1.624f, 1.271f, 1.0f, 0.794f};
    c.final_drive_ratio = 3.538f;
    c.tire_radius_m     = 0.326f;
    c.straight_cut_gears = false;

    c.crackle_propensity        = 0.3f;
    c.crackle_rpm_threshold     = 3000.0f;
    c.overrun_fuel_cut_delay_ms = 45.0f;
    c.crackle_sample_set        = "assets/crackle/v6_na";

    c.exhaust_position_rear_m    = 2.0f;
    c.exhaust_position_lateral_m = 0.4f;
    c.intake_position_front_m    = 1.5f;

    return c;
}

// ---------------------------------------------------------------------------
// 3. V8 Supercharged (Dodge Hellcat style)
// ---------------------------------------------------------------------------
EngineConfig makeV8Supercharged() {
    EngineConfig c;
    c.name              = "V8 Supercharged (Hellcat)";
    c.cylinder_count    = 8;
    c.displacement_cc   = 6166.0f;
    c.bore_mm           = 103.4f;
    c.stroke_mm         = 90.9f;
    c.compression_ratio = 9.5f;
    c.redline_rpm       = 6500.0f;
    c.idle_rpm          = 675.0f;
    c.peak_torque_nm    = 881.0f;
    c.peak_torque_rpm   = 4000.0f;
    c.peak_hp           = 717.0f;
    c.peak_hp_rpm       = 6000.0f;
    c.bank_angle_deg    = 90.0f;

    // Cross-plane V8 firing order: 1-8-4-3-6-5-7-2
    // Cross-plane crank: 0, 90, 270, 180, 450, 360, 630, 540 (not evenly spaced)
    c.firing_order      = {1, 8, 4, 3, 6, 5, 7, 2};
    c.firing_angles_deg = {0.0f, 90.0f, 270.0f, 180.0f, 450.0f, 360.0f, 630.0f, 540.0f};

    c.exhaust_volume    = 1.0f;
    c.intake_volume     = 0.3f;
    c.mechanical_noise  = 0.15f;
    c.impulse_response_file = "assets/ir/v8_sc_exhaust.wav";
    c.is_diesel         = false;
    c.combustion_noise  = 0.5f;

    c.forced_induction_type = ForcedInduction::SUPERCHARGED;
    c.max_boost_psi     = 12.0f;
    c.turbo_lag_seconds = 0.0f;
    c.sc_ratio          = 2.36f;

    c.gear_ratios       = {4.71f, 3.14f, 2.10f, 1.67f, 1.29f, 1.0f, 0.84f, 0.67f};
    c.final_drive_ratio = 3.09f;
    c.tire_radius_m     = 0.345f;
    c.straight_cut_gears = false;

    c.crackle_propensity        = 0.7f;
    c.crackle_rpm_threshold     = 2500.0f;
    c.overrun_fuel_cut_delay_ms = 40.0f;
    c.crackle_sample_set        = "assets/crackle/v8_sc";

    c.exhaust_position_rear_m    = 2.3f;
    c.exhaust_position_lateral_m = 0.5f;
    c.intake_position_front_m    = 1.6f;

    return c;
}

// ---------------------------------------------------------------------------
// 4. V12 NA (Ferrari 812 Superfast style)
// ---------------------------------------------------------------------------
EngineConfig makeV12NA() {
    EngineConfig c;
    c.name              = "V12 NA (Ferrari 812)";
    c.cylinder_count    = 12;
    c.displacement_cc   = 6496.0f;
    c.bore_mm           = 94.0f;
    c.stroke_mm         = 78.0f;
    c.compression_ratio = 13.6f;
    c.redline_rpm       = 9000.0f;
    c.idle_rpm          = 750.0f;
    c.peak_torque_nm    = 718.0f;
    c.peak_torque_rpm   = 7000.0f;
    c.peak_hp           = 789.0f;
    c.peak_hp_rpm       = 8500.0f;
    c.bank_angle_deg    = 60.0f;

    // Even-fire V12 at 60-degree intervals
    c.firing_order      = {1, 7, 5, 11, 3, 9, 6, 12, 2, 8, 4, 10};
    c.firing_angles_deg = {
        0.0f, 60.0f, 120.0f, 180.0f, 240.0f, 300.0f,
        360.0f, 420.0f, 480.0f, 540.0f, 600.0f, 660.0f
    };

    c.exhaust_volume    = 1.0f;
    c.intake_volume     = 0.5f;
    c.mechanical_noise  = 0.3f;
    c.impulse_response_file = "assets/ir/v12_na_exhaust.wav";
    c.is_diesel         = false;
    c.combustion_noise  = 0.35f;

    c.forced_induction_type = ForcedInduction::NONE;
    c.max_boost_psi     = 0.0f;
    c.turbo_lag_seconds = 0.0f;
    c.sc_ratio          = 0.0f;

    c.gear_ratios       = {3.28f, 2.16f, 1.58f, 1.19f, 0.94f, 0.78f, 0.66f};
    c.final_drive_ratio = 3.29f;
    c.tire_radius_m     = 0.34f;
    c.straight_cut_gears = false;

    c.crackle_propensity        = 0.8f;
    c.crackle_rpm_threshold     = 4000.0f;
    c.overrun_fuel_cut_delay_ms = 30.0f;
    c.crackle_sample_set        = "assets/crackle/v12_na";

    c.exhaust_position_rear_m    = 2.0f;
    c.exhaust_position_lateral_m = 0.45f;
    c.intake_position_front_m    = 1.8f;

    return c;
}

// ---------------------------------------------------------------------------
// 5. Inline-6 Turbo (Toyota 2JZ-GTE style)
// ---------------------------------------------------------------------------
EngineConfig makeInline6Turbo() {
    EngineConfig c;
    c.name              = "Inline-6 Turbo (2JZ)";
    c.cylinder_count    = 6;
    c.displacement_cc   = 2997.0f;
    c.bore_mm           = 86.0f;
    c.stroke_mm         = 86.0f;
    c.compression_ratio = 8.5f;
    c.redline_rpm       = 7800.0f;
    c.idle_rpm          = 750.0f;
    c.peak_torque_nm    = 451.0f;
    c.peak_torque_rpm   = 3600.0f;
    c.peak_hp           = 320.0f;
    c.peak_hp_rpm       = 5600.0f;
    c.bank_angle_deg    = 0.0f;

    // Inline-6, even-fire 120-degree intervals, firing order 1-5-3-6-2-4
    c.firing_order      = {1, 5, 3, 6, 2, 4};
    c.firing_angles_deg = {0.0f, 480.0f, 240.0f, 600.0f, 120.0f, 360.0f};

    c.exhaust_volume    = 0.9f;
    c.intake_volume     = 0.35f;
    c.mechanical_noise  = 0.2f;
    c.impulse_response_file = "assets/ir/inline6_turbo_exhaust.wav";
    c.is_diesel         = false;
    c.combustion_noise  = 0.4f;

    c.forced_induction_type = ForcedInduction::TURBO;
    c.max_boost_psi     = 18.0f;
    c.turbo_lag_seconds = 1.2f;
    c.sc_ratio          = 0.0f;

    c.gear_ratios       = {3.827f, 2.360f, 1.685f, 1.312f, 1.0f, 0.793f};
    c.final_drive_ratio = 3.769f;
    c.tire_radius_m     = 0.322f;
    c.straight_cut_gears = false;

    c.crackle_propensity        = 0.65f;
    c.crackle_rpm_threshold     = 3000.0f;
    c.overrun_fuel_cut_delay_ms = 55.0f;
    c.crackle_sample_set        = "assets/crackle/i6_turbo";

    c.exhaust_position_rear_m    = 2.2f;
    c.exhaust_position_lateral_m = 0.3f;
    c.intake_position_front_m    = 1.5f;

    return c;
}

// ---------------------------------------------------------------------------
// 6. Diesel V8 (heavy truck / Cummins style)
// ---------------------------------------------------------------------------
EngineConfig makeDieselV8() {
    EngineConfig c;
    c.name              = "Diesel V8";
    c.cylinder_count    = 8;
    c.displacement_cc   = 5883.0f;
    c.bore_mm           = 102.0f;
    c.stroke_mm         = 90.0f;
    c.compression_ratio = 17.2f;
    c.redline_rpm       = 4500.0f;
    c.idle_rpm          = 650.0f;
    c.peak_torque_nm    = 1084.0f;
    c.peak_torque_rpm   = 1800.0f;
    c.peak_hp           = 350.0f;
    c.peak_hp_rpm       = 3000.0f;
    c.bank_angle_deg    = 90.0f;

    // Cross-plane V8 firing order
    c.firing_order      = {1, 8, 4, 3, 6, 5, 7, 2};
    c.firing_angles_deg = {0.0f, 90.0f, 270.0f, 180.0f, 450.0f, 360.0f, 630.0f, 540.0f};

    c.exhaust_volume    = 1.0f;
    c.intake_volume     = 0.2f;
    c.mechanical_noise  = 0.35f;
    c.impulse_response_file = "assets/ir/diesel_v8_exhaust.wav";
    c.is_diesel         = true;
    c.combustion_noise  = 0.8f;

    c.forced_induction_type = ForcedInduction::TURBO;
    c.max_boost_psi     = 30.0f;
    c.turbo_lag_seconds = 1.5f;
    c.sc_ratio          = 0.0f;

    c.gear_ratios       = {4.695f, 2.985f, 2.106f, 1.531f, 1.192f, 1.0f};
    c.final_drive_ratio = 3.73f;
    c.tire_radius_m     = 0.39f;
    c.straight_cut_gears = false;

    c.crackle_propensity        = 0.1f;
    c.crackle_rpm_threshold     = 2000.0f;
    c.overrun_fuel_cut_delay_ms = 80.0f;
    c.crackle_sample_set        = "assets/crackle/diesel_v8";

    c.exhaust_position_rear_m    = 2.5f;
    c.exhaust_position_lateral_m = 0.5f;
    c.intake_position_front_m    = 1.7f;

    return c;
}

// ---------------------------------------------------------------------------
// 7. F1 V10 (Ferrari F2004, 2000s era)
// ---------------------------------------------------------------------------
EngineConfig makeF1V10() {
    EngineConfig c;
    c.name              = "F1 V10 (Ferrari F2004)";
    c.cylinder_count    = 10;
    c.displacement_cc   = 2997.0f;
    c.bore_mm           = 98.0f;
    c.stroke_mm         = 39.7f;
    c.compression_ratio = 14.0f;
    c.redline_rpm       = 19000.0f;
    c.idle_rpm          = 4000.0f;
    c.peak_torque_nm    = 300.0f;
    c.peak_torque_rpm   = 16500.0f;
    c.peak_hp           = 945.0f;
    c.peak_hp_rpm       = 18300.0f;
    c.bank_angle_deg    = 90.0f;

    // Even-fire V10, 72-degree intervals
    c.firing_order      = {1, 6, 5, 10, 2, 7, 3, 8, 4, 9};
    c.firing_angles_deg = {0.0f, 72.0f, 144.0f, 216.0f, 288.0f, 360.0f, 432.0f, 504.0f, 576.0f, 648.0f};

    c.exhaust_volume    = 1.0f;
    c.intake_volume     = 0.7f;
    c.mechanical_noise  = 0.2f;
    c.impulse_response_file = "";
    c.is_diesel         = false;
    c.combustion_noise  = 0.15f;

    c.forced_induction_type = ForcedInduction::NONE;
    c.max_boost_psi     = 0.0f;
    c.turbo_lag_seconds = 0.0f;
    c.sc_ratio          = 0.0f;

    c.gear_ratios       = {3.23f, 2.44f, 1.94f, 1.61f, 1.35f, 1.15f, 1.0f};
    c.final_drive_ratio = 3.0f;
    c.tire_radius_m     = 0.33f;
    c.straight_cut_gears = true;

    c.crackle_propensity        = 0.9f;
    c.crackle_rpm_threshold     = 8000.0f;
    c.overrun_fuel_cut_delay_ms = 30.0f;
    c.crackle_sample_set        = "hard";

    c.exhaust_position_rear_m    = 1.2f;
    c.exhaust_position_lateral_m = 0.0f;
    c.intake_position_front_m    = 0.5f;

    return c;
}

// ---------------------------------------------------------------------------
// 8. V10 NA (Lexus LFA)
// ---------------------------------------------------------------------------
EngineConfig makeLFAV10() {
    EngineConfig c;
    c.name              = "V10 NA (Lexus LFA)";
    c.cylinder_count    = 10;
    c.displacement_cc   = 4805.0f;
    c.bore_mm           = 88.0f;
    c.stroke_mm         = 79.0f;
    c.compression_ratio = 12.0f;
    c.redline_rpm       = 9500.0f;
    c.idle_rpm          = 900.0f;
    c.peak_torque_nm    = 480.0f;
    c.peak_torque_rpm   = 7000.0f;
    c.peak_hp           = 553.0f;
    c.peak_hp_rpm       = 8700.0f;
    c.bank_angle_deg    = 72.0f;

    // Even-fire V10 with 72-degree bank, 72-degree intervals
    c.firing_order      = {1, 6, 5, 10, 2, 7, 3, 8, 4, 9};
    c.firing_angles_deg = {0.0f, 72.0f, 144.0f, 216.0f, 288.0f, 360.0f, 432.0f, 504.0f, 576.0f, 648.0f};

    c.exhaust_volume    = 0.9f;
    c.intake_volume     = 0.6f;
    c.mechanical_noise  = 0.15f;
    c.impulse_response_file = "";
    c.is_diesel         = false;
    c.combustion_noise  = 0.1f;

    c.forced_induction_type = ForcedInduction::NONE;
    c.max_boost_psi     = 0.0f;
    c.turbo_lag_seconds = 0.0f;
    c.sc_ratio          = 0.0f;

    c.gear_ratios       = {3.231f, 2.188f, 1.609f, 1.233f, 0.970f, 0.795f};
    c.final_drive_ratio = 3.417f;
    c.tire_radius_m     = 0.335f;
    c.straight_cut_gears = false;

    c.crackle_propensity        = 0.5f;
    c.crackle_rpm_threshold     = 4000.0f;
    c.overrun_fuel_cut_delay_ms = 40.0f;
    c.crackle_sample_set        = "soft";

    c.exhaust_position_rear_m    = 2.0f;
    c.exhaust_position_lateral_m = 0.3f;
    c.intake_position_front_m    = 1.2f;

    return c;
}

// ---------------------------------------------------------------------------
// Lookup helpers
// ---------------------------------------------------------------------------

static std::string toLower(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return out;
}

EngineConfig getPresetByIndex(int index) {
    switch (index) {
    case 0: return makeInline4Turbo();
    case 1: return makeV6NA();
    case 2: return makeV8Supercharged();
    case 3: return makeV12NA();
    case 4: return makeInline6Turbo();
    case 5: return makeDieselV8();
    case 6: return makeF1V10();
    case 7: return makeLFAV10();
    default: return makeInline4Turbo();
    }
}

EngineConfig getPresetByName(const std::string& name) {
    std::string lower = toLower(name);

    // Try partial matches
    if (lower.find("inline-4") != std::string::npos ||
        lower.find("inline4")  != std::string::npos ||
        lower.find("evo")      != std::string::npos ||
        lower.find("sti")      != std::string::npos ||
        lower.find("i4")       != std::string::npos) {
        return makeInline4Turbo();
    }
    if (lower.find("v6") != std::string::npos ||
        lower.find("vq") != std::string::npos) {
        return makeV6NA();
    }
    if (lower.find("hellcat")      != std::string::npos ||
        lower.find("supercharged") != std::string::npos ||
        (lower.find("v8") != std::string::npos && lower.find("diesel") == std::string::npos)) {
        return makeV8Supercharged();
    }
    if (lower.find("v12")     != std::string::npos ||
        lower.find("ferrari") != std::string::npos ||
        lower.find("812")     != std::string::npos) {
        return makeV12NA();
    }
    if (lower.find("inline-6") != std::string::npos ||
        lower.find("inline6")  != std::string::npos ||
        lower.find("2jz")      != std::string::npos ||
        lower.find("i6")       != std::string::npos ||
        lower.find("supra")    != std::string::npos) {
        return makeInline6Turbo();
    }
    if (lower.find("diesel") != std::string::npos) {
        return makeDieselV8();
    }
    if (lower.find("f1")   != std::string::npos ||
        lower.find("f2004") != std::string::npos) {
        return makeF1V10();
    }
    if (lower.find("lfa") != std::string::npos ||
        lower.find("lexus") != std::string::npos) {
        return makeLFAV10();
    }

    // Default fallback
    return makeInline4Turbo();
}

int getPresetCount() {
    return 8;
}

} // namespace engine_presets
