#pragma once
#include <SDL2/SDL.h>

class FontRenderer;

namespace GearDisplay {

/// Draw a large gear indicator at the given center position.
/// gear: 0 = neutral, -1 = reverse, 1-6 = forward gears.
void draw(SDL_Renderer* renderer, FontRenderer& fonts,
          int cx, int cy, int gear);

} // namespace GearDisplay
