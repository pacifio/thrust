#include "bar_gauge.h"
#include "font_renderer.h"

#include <algorithm>
#include <cstdio>

namespace BarGauge {

void draw(SDL_Renderer* renderer, FontRenderer& fonts,
          int x, int y, int w, int h,
          float value, float max_val,
          const std::string& label, const std::string& unit,
          SDL_Color fill_start, SDL_Color fill_end)
{
    // Background
    SDL_Rect bg = { x, y, w, h };
    SDL_SetRenderDrawColor(renderer, 0x1A, 0x1A, 0x2E, 0xFF);
    SDL_RenderFillRect(renderer, &bg);

    // Filled portion with gradient
    float t = std::clamp(value / max_val, 0.0f, 1.0f);
    int fill_w = static_cast<int>(t * w);
    for (int col = 0; col < fill_w; ++col) {
        float blend = static_cast<float>(col) / std::max(fill_w, 1);
        uint8_t r = static_cast<uint8_t>(fill_start.r + blend * (fill_end.r - fill_start.r));
        uint8_t g = static_cast<uint8_t>(fill_start.g + blend * (fill_end.g - fill_start.g));
        uint8_t b = static_cast<uint8_t>(fill_start.b + blend * (fill_end.b - fill_start.b));
        SDL_SetRenderDrawColor(renderer, r, g, b, 0xFF);
        SDL_RenderDrawLine(renderer, x + col, y, x + col, y + h - 1);
    }

    // Border
    SDL_SetRenderDrawColor(renderer, 0x60, 0x60, 0x60, 0xFF);
    SDL_RenderDrawRect(renderer, &bg);

    // Label on the left
    fonts.renderText(label, x + 4, y + (h - 12) / 2, {0xE0, 0xE0, 0xE0, 0xFF}, 12);

    // Value + unit on the right
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.1f %s", value, unit.c_str());
    int text_w = static_cast<int>(std::string(buf).size()) * 7;
    fonts.renderText(buf, x + w - text_w - 4, y + (h - 12) / 2,
                     {0xE0, 0xE0, 0xE0, 0xFF}, 12);
}

} // namespace BarGauge
