#include "dyno_hud.h"
#include "dyno_controller.h"
#include "hud/font_renderer.h"
#include "util/state.h"

#include <cstdio>
#include <cmath>

namespace DynoHud {

void render(SDL_Renderer* renderer, FontRenderer& fonts,
            const SimState& state, const DynoController& dyno)
{
    if (dyno.getMode() == DynoController::Mode::OFF) return;

    // --- "DYNO" badge (top-right area) ---
    // Pulsing red via simple sine on alpha
    static float pulse_t = 0.0f;
    pulse_t += 0.05f;
    uint8_t alpha = static_cast<uint8_t>(180 + 75 * std::sin(pulse_t));

    SDL_Rect badge = { 1150, 10, 110, 30 };
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0xFF, 0x22, 0x22, alpha);
    SDL_RenderFillRect(renderer, &badge);
    fonts.renderText("DYNO", 1170, 16, {0xFF, 0xFF, 0xFF, 0xFF}, 16);

    // --- Hold RPM display ---
    char buf[64];
    std::snprintf(buf, sizeof(buf), "HOLD: %.0f RPM", dyno.getHoldRpm());
    fonts.renderText(buf, 1100, 48, {0xE0, 0xE0, 0xE0, 0xFF}, 14);

    // --- Instantaneous HP / Torque ---
    float hp     = state.dyno_measured_hp.load();
    float torque = state.dyno_measured_torque.load();

    std::snprintf(buf, sizeof(buf), "%.1f HP", hp);
    fonts.renderText(buf, 1100, 70, {0xE9, 0x45, 0x60, 0xFF}, 16);

    std::snprintf(buf, sizeof(buf), "%.1f Nm", torque);
    fonts.renderText(buf, 1100, 92, {0x4E, 0xCD, 0xC4, 0xFF}, 16);

    // --- Sweep progress bar ---
    if (dyno.getMode() == DynoController::Mode::SWEEP) {
        float progress = dyno.getSweepProgress();

        SDL_Rect bar_bg = { 1100, 118, 160, 12 };
        SDL_SetRenderDrawColor(renderer, 0x1A, 0x1A, 0x2E, 0xFF);
        SDL_RenderFillRect(renderer, &bar_bg);

        int fill_w = static_cast<int>(progress * 160.0f);
        SDL_Rect bar_fill = { 1100, 118, fill_w, 12 };
        SDL_SetRenderDrawColor(renderer, 0xE9, 0x45, 0x60, 0xFF);
        SDL_RenderFillRect(renderer, &bar_fill);

        SDL_SetRenderDrawColor(renderer, 0x60, 0x60, 0x60, 0xFF);
        SDL_RenderDrawRect(renderer, &bar_bg);

        std::snprintf(buf, sizeof(buf), "SWEEP %.0f%%", progress * 100.0f);
        fonts.renderText(buf, 1110, 134, {0xE0, 0xE0, 0xE0, 0xFF}, 11);
    }
}

} // namespace DynoHud
