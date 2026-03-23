#include "torque_chart.h"
#include "dyno_controller.h"
#include "hud/font_renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace TorqueChart {

static constexpr SDL_Color kTorqueColor = { 0x4E, 0xCD, 0xC4, 0xFF }; // teal
static constexpr SDL_Color kHpColor     = { 0xE9, 0x45, 0x60, 0xFF }; // coral
static constexpr SDL_Color kBoostColor  = { 0xFF, 0xD7, 0x00, 0x99 }; // amber
static constexpr SDL_Color kGridColor   = { 0x40, 0x40, 0x40, 0xFF };
static constexpr SDL_Color kTextColor   = { 0xE0, 0xE0, 0xE0, 0xFF };

void render(SDL_Renderer* renderer, FontRenderer& fonts,
            const std::vector<DynoDataPoint>& data,
            int x, int y, int w, int h)
{
    if (data.empty()) return;

    // Semi-transparent dark background
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_Rect bg = { x, y, w, h };
    SDL_SetRenderDrawColor(renderer, 0x0A, 0x0A, 0x0A, 0xDD);
    SDL_RenderFillRect(renderer, &bg);

    // Find data ranges
    float rpm_min = data.front().rpm, rpm_max = data.front().rpm;
    float tq_max = 0.0f, hp_max = 0.0f, boost_max = 0.0f;
    int peak_tq_idx = 0, peak_hp_idx = 0;

    for (size_t i = 0; i < data.size(); ++i) {
        rpm_min = std::min(rpm_min, data[i].rpm);
        rpm_max = std::max(rpm_max, data[i].rpm);
        if (data[i].torque_nm > tq_max) { tq_max = data[i].torque_nm; peak_tq_idx = static_cast<int>(i); }
        if (data[i].horsepower > hp_max) { hp_max = data[i].horsepower; peak_hp_idx = static_cast<int>(i); }
        boost_max = std::max(boost_max, data[i].boost_psi);
    }

    if (rpm_max <= rpm_min) rpm_max = rpm_min + 1.0f;
    if (tq_max <= 0.0f) tq_max = 1.0f;
    if (hp_max <= 0.0f) hp_max = 1.0f;

    // Margins
    int margin_l = 60, margin_r = 60, margin_t = 30, margin_b = 40;
    int plot_x = x + margin_l;
    int plot_y = y + margin_t;
    int plot_w = w - margin_l - margin_r;
    int plot_h = h - margin_t - margin_b;

    // Grid lines (5 horizontal)
    SDL_SetRenderDrawColor(renderer, kGridColor.r, kGridColor.g, kGridColor.b, kGridColor.a);
    for (int i = 0; i <= 5; ++i) {
        int gy = plot_y + plot_h - (i * plot_h / 5);
        SDL_RenderDrawLine(renderer, plot_x, gy, plot_x + plot_w, gy);
    }

    // Helper: map data point index to screen X
    auto mapX = [&](size_t i) -> int {
        float t = (data[i].rpm - rpm_min) / (rpm_max - rpm_min);
        return plot_x + static_cast<int>(t * plot_w);
    };

    // Helper: map a value to screen Y given max
    auto mapY = [&](float val, float val_max) -> int {
        float t = std::clamp(val / val_max, 0.0f, 1.0f);
        return plot_y + plot_h - static_cast<int>(t * plot_h);
    };

    // --- Draw torque trace (teal) ---
    SDL_SetRenderDrawColor(renderer, kTorqueColor.r, kTorqueColor.g, kTorqueColor.b, kTorqueColor.a);
    for (size_t i = 1; i < data.size(); ++i) {
        SDL_RenderDrawLine(renderer,
            mapX(i - 1), mapY(data[i - 1].torque_nm, tq_max),
            mapX(i),     mapY(data[i].torque_nm, tq_max));
    }

    // --- Draw HP trace (coral) ---
    SDL_SetRenderDrawColor(renderer, kHpColor.r, kHpColor.g, kHpColor.b, kHpColor.a);
    for (size_t i = 1; i < data.size(); ++i) {
        SDL_RenderDrawLine(renderer,
            mapX(i - 1), mapY(data[i - 1].horsepower, hp_max),
            mapX(i),     mapY(data[i].horsepower, hp_max));
    }

    // --- Optional boost trace (amber) ---
    if (boost_max > 0.5f) {
        SDL_SetRenderDrawColor(renderer, kBoostColor.r, kBoostColor.g, kBoostColor.b, kBoostColor.a);
        for (size_t i = 1; i < data.size(); ++i) {
            SDL_RenderDrawLine(renderer,
                mapX(i - 1), mapY(data[i - 1].boost_psi, boost_max),
                mapX(i),     mapY(data[i].boost_psi, boost_max));
        }
    }

    // --- Peak markers ---
    auto drawPeakMarker = [&](int idx, float val, float val_max, SDL_Color col, const char* fmt) {
        int px = mapX(idx);
        int py = mapY(val, val_max);
        // Small circle (square approximation)
        SDL_Rect mark = { px - 4, py - 4, 8, 8 };
        SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, col.a);
        SDL_RenderDrawRect(renderer, &mark);

        char buf[64];
        std::snprintf(buf, sizeof(buf), fmt, val, data[idx].rpm);
        fonts.renderText(buf, px + 8, py - 8, col, 11);
    };

    drawPeakMarker(peak_tq_idx, data[peak_tq_idx].torque_nm, tq_max,
                   kTorqueColor, "%.0f Nm @ %.0f");
    drawPeakMarker(peak_hp_idx, data[peak_hp_idx].horsepower, hp_max,
                   kHpColor, "%.0f HP @ %.0f");

    // --- Axis labels ---
    // X-axis: RPM
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.0f", rpm_min);
    fonts.renderText(buf, plot_x, plot_y + plot_h + 8, kTextColor, 11);
    std::snprintf(buf, sizeof(buf), "%.0f RPM", rpm_max);
    fonts.renderText(buf, plot_x + plot_w - 70, plot_y + plot_h + 8, kTextColor, 11);

    // Y-axis left: Torque
    std::snprintf(buf, sizeof(buf), "%.0f Nm", tq_max);
    fonts.renderText(buf, x + 2, plot_y, kTorqueColor, 11);

    // Y-axis right: HP
    std::snprintf(buf, sizeof(buf), "%.0f HP", hp_max);
    fonts.renderText(buf, x + w - 56, plot_y, kHpColor, 11);

    // --- Legend ---
    fonts.renderText("Torque", plot_x + 10, y + 6, kTorqueColor, 11);
    fonts.renderText("HP",     plot_x + 80, y + 6, kHpColor, 11);
    if (boost_max > 0.5f) {
        fonts.renderText("Boost", plot_x + 110, y + 6, kBoostColor, 11);
    }
}

} // namespace TorqueChart
