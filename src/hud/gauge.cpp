#include "gauge.h"
#include "font_renderer.h"

#include <cmath>
#include <algorithm>
#include <cstdio>

namespace Gauge {

static constexpr float kStartAngle = 225.0f; // degrees from 3-o'clock, CCW
static constexpr float kEndAngle   = -45.0f;
static constexpr float kSweep      = 270.0f;
static constexpr float kDeg2Rad    = static_cast<float>(M_PI) / 180.0f;

static float valueToAngle(float value, float min_val, float max_val) {
    float t = std::clamp((value - min_val) / (max_val - min_val), 0.0f, 1.0f);
    float angle_deg = kStartAngle - t * kSweep;
    return angle_deg * kDeg2Rad;
}

void draw(SDL_Renderer* renderer, FontRenderer& fonts,
          int cx, int cy, int radius,
          float value, float min_val, float max_val,
          float redline_start,
          const std::string& label,
          SDL_Color accent_color)
{
    // --- Arc ---
    constexpr int kArcSegments = 90;
    for (int i = 0; i < kArcSegments; ++i) {
        float t0 = static_cast<float>(i)     / kArcSegments;
        float t1 = static_cast<float>(i + 1) / kArcSegments;
        float v0 = min_val + t0 * (max_val - min_val);

        float a0 = kStartAngle - t0 * kSweep;
        float a1 = kStartAngle - t1 * kSweep;
        float r0 = a0 * kDeg2Rad;
        float r1 = a1 * kDeg2Rad;

        int x0 = cx + static_cast<int>(std::cos(r0) * radius);
        int y0 = cy - static_cast<int>(std::sin(r0) * radius);
        int x1 = cx + static_cast<int>(std::cos(r1) * radius);
        int y1 = cy - static_cast<int>(std::sin(r1) * radius);

        if (v0 >= redline_start) {
            SDL_SetRenderDrawColor(renderer, 0xFF, 0x22, 0x22, 0xFF); // redline
        } else {
            SDL_SetRenderDrawColor(renderer, accent_color.r, accent_color.g,
                                   accent_color.b, accent_color.a);
        }
        SDL_RenderDrawLine(renderer, x0, y0, x1, y1);
    }

    // --- Tick marks ---
    int num_ticks = static_cast<int>((max_val - min_val) / ((max_val - min_val) / 8.0f));
    if (num_ticks < 4) num_ticks = 4;
    if (num_ticks > 16) num_ticks = 16;
    for (int i = 0; i <= num_ticks; ++i) {
        float t = static_cast<float>(i) / num_ticks;
        float angle = (kStartAngle - t * kSweep) * kDeg2Rad;
        float cos_a = std::cos(angle);
        float sin_a = std::sin(angle);
        int inner = radius - 10;
        int outer = radius - 2;
        int x0 = cx + static_cast<int>(cos_a * inner);
        int y0 = cy - static_cast<int>(sin_a * inner);
        int x1 = cx + static_cast<int>(cos_a * outer);
        int y1 = cy - static_cast<int>(sin_a * outer);

        SDL_SetRenderDrawColor(renderer, 0xE0, 0xE0, 0xE0, 0xFF);
        SDL_RenderDrawLine(renderer, x0, y0, x1, y1);
    }

    // --- Needle ---
    float needle_angle = valueToAngle(value, min_val, max_val);
    int needle_len = radius - 18;
    int nx = cx + static_cast<int>(std::cos(needle_angle) * needle_len);
    int ny = cy - static_cast<int>(std::sin(needle_angle) * needle_len);

    SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF); // white needle
    SDL_RenderDrawLine(renderer, cx, cy, nx, ny);

    // --- Digital readout below center ---
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.0f", value);
    fonts.renderText(buf, cx - 20, cy + 16, {0xE0, 0xE0, 0xE0, 0xFF}, 14);

    // --- Label ---
    fonts.renderText(label, cx - static_cast<int>(label.size()) * 4,
                     cy + radius + 6, accent_color, 12);
}

} // namespace Gauge
