#pragma once
#include <SDL2/SDL.h>
#include <string>

class FontRenderer;

namespace Gauge {

/// Draw a circular tachometer-style gauge.
/// value is the current reading, min_val / max_val define the scale,
/// redline_start is the value at which the arc turns red.
void draw(SDL_Renderer* renderer, FontRenderer& fonts,
          int cx, int cy, int radius,
          float value, float min_val, float max_val,
          float redline_start,
          const std::string& label,
          SDL_Color accent_color);

} // namespace Gauge
