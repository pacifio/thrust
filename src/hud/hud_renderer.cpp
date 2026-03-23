#include "hud_renderer.h"
#include "gauge.h"
#include "bar_gauge.h"
#include "gear_display.h"
#include "engine_label.h"
#include "util/state.h"

#include <SDL2/SDL_ttf.h>
#include <cstdio>
#include <string>

bool HudRenderer::init(SDL_Renderer* renderer, const std::string& assets_path) {
    std::string font_path = assets_path + "/fonts/RobotoMono-Bold.ttf";
    bool ok = fonts_.init(renderer, font_path, 16);
    if (!ok) {
        std::fprintf(stderr, "HUD: FAILED to load font: %s (TTF error: %s)\n",
                     font_path.c_str(), TTF_GetError());
    }
    return ok;
}

void HudRenderer::render(SDL_Renderer* renderer, const SimState& state,
                          const std::string& engine_name, bool g29_connected,
                          float redline_rpm, float max_boost_psi)
{
    // Compact centered layout: 720 x 440
    // All content centered horizontally (midpoint = 360)
    constexpr int CX = 360; // center X

    float rpm       = state.rpm.load();
    float throttle  = state.throttle_position.load();
    float brake     = state.brake_position.load();
    float clutch    = state.clutch_position.load();
    float boost     = state.turbo_psi.load();
    float hp        = state.horsepower.load();
    float torque    = state.torque_nm.load();
    int   gear      = state.current_gear.load();
    float speed     = state.vehicle_speed_kmh.load();

    // ── Engine label (top center) ──
    std::string disp_text = std::to_string(state.cylinder_count.load()) + " cyl";
    EngineLabel::draw(renderer, fonts_, CX, 8, engine_name, disp_text);

    // ── RPM gauge (left of center) ──
    Gauge::draw(renderer, fonts_, CX - 190, 175, 110,
                rpm, 0.0f, redline_rpm + 1000.0f, redline_rpm,
                "RPM", kAccent);

    // ── Gear display (dead center) ──
    GearDisplay::draw(renderer, fonts_, CX, 160, gear);

    // ── Speed gauge (right of center) ──
    Gauge::draw(renderer, fonts_, CX + 190, 175, 85,
                speed, 0.0f, 300.0f, 280.0f,
                "km/h", kBoostTeal);

    // ── HP / Torque (below gauges, centered) ──
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.0f HP", hp);
    fonts_.renderText(buf, CX - 120, 305, kTextAccent, 16);
    std::snprintf(buf, sizeof(buf), "%.0f Nm", torque);
    fonts_.renderText(buf, CX - 20, 305, kText, 14);

    // ── Bar gauges (centered block) ──
    int bar_w = 320;
    int bar_x = CX - bar_w / 2;
    int bar_h = 16;
    int bar_y = 335;

    BarGauge::draw(renderer, fonts_, bar_x, bar_y, bar_w, bar_h,
                   throttle * 100.0f, 100.0f,
                   "THR", "%",
                   {0x00, 0xFF, 0x88, 0xFF}, {0xE9, 0x45, 0x60, 0xFF});

    BarGauge::draw(renderer, fonts_, bar_x, bar_y + 20, bar_w, bar_h,
                   brake * 100.0f, 100.0f,
                   "BRK", "%",
                   {0xFF, 0x88, 0x00, 0xFF}, {0xFF, 0x22, 0x22, 0xFF});

    BarGauge::draw(renderer, fonts_, bar_x, bar_y + 40, bar_w, bar_h,
                   clutch * 100.0f, 100.0f,
                   "CLU", "%",
                   {0x44, 0x88, 0xFF, 0xFF}, {0x44, 0x44, 0xFF, 0xFF});

    // Boost bar (below pedal bars, also centered)
    int induction = state.forced_induction_type.load();
    if (induction > 0) {
        BarGauge::draw(renderer, fonts_, bar_x, bar_y + 60, bar_w, bar_h,
                       boost, max_boost_psi,
                       "BOOST", "psi",
                       {0x4E, 0xCD, 0xC4, 0xFF}, {0xFF, 0xD7, 0x00, 0xFF});
    }

    // ── Status bar (bottom, full width) ──
    drawStatusBar(renderer, state, g29_connected);
}

void HudRenderer::drawStatusBar(SDL_Renderer* renderer, const SimState& state,
                                  bool g29_connected)
{
    constexpr int kBarY = 418;
    constexpr int kBarH = 22;

    SDL_Rect bar = { 0, kBarY, 720, kBarH };
    SDL_SetRenderDrawColor(renderer, 0x12, 0x12, 0x1A, 0xFF);
    SDL_RenderFillRect(renderer, &bar);

    // Center the status text (roughly 500px of content)
    int x = 110;
    char buf[128];

    fonts_.renderText(g29_connected ? "G29" : "KB", x, kBarY + 4,
                      g29_connected ? kTextAccent : kText, 12);
    x += 36;

    std::snprintf(buf, sizeof(buf), "THR:%3.0f%%", state.throttle_position.load() * 100.0f);
    fonts_.renderText(buf, x, kBarY + 4, kText, 12);
    x += 80;

    std::snprintf(buf, sizeof(buf), "RPM:%.0f", state.rpm.load());
    fonts_.renderText(buf, x, kBarY + 4, kText, 12);
    x += 95;

    int induction = state.forced_induction_type.load();
    const char* ind_names[] = { "NA", "TURBO", "SC", "TWIN" };
    if (induction >= 0 && induction < 4) {
        fonts_.renderText(ind_names[induction], x, kBarY + 4, kBoostTeal, 12);
    }
    x += 55;

    if (state.gear_whine_intensity.load() > 0.0f) {
        fonts_.renderText("WHINE", x, kBarY + 4, kGearGold, 12);
    }
    x += 55;

    int mode = state.audio_channel_mode.load();
    const char* mode_names[] = { "ST", "5.1", "7.1" };
    if (mode >= 0 && mode < 3) {
        fonts_.renderText(mode_names[mode], x, kBarY + 4, kText, 12);
    }
    x += 36;

    if (state.recording_active.load()) {
        fonts_.renderText("REC", x, kBarY + 4, kRedline, 12);
    }
    x += 36;

    if (state.dyno_active.load()) {
        fonts_.renderText("DYNO", x, kBarY + 4,
                          state.dyno_sweep_running.load() ? kAccent : kTextAccent, 12);
    }
}
