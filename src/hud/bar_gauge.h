#pragma once
#include <SDL2/SDL.h>
#include <string>

class FontRenderer;

namespace BarGauge {

/// Draw a horizontal bar gauge with gradient fill.
void draw(SDL_Renderer* renderer, FontRenderer& fonts,
          int x, int y, int w, int h,
          float value, float max_val,
          const std::string& label, const std::string& unit,
          SDL_Color fill_start, SDL_Color fill_end);

} // namespace BarGauge
