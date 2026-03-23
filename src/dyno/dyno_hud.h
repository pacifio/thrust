#pragma once
#include <SDL2/SDL.h>

class FontRenderer;
class DynoController;
struct SimState;

namespace DynoHud {

/// Render the dyno overlay (badge, hold RPM, instantaneous readings, sweep bar).
void render(SDL_Renderer* renderer, FontRenderer& fonts,
            const SimState& state, const DynoController& dyno);

} // namespace DynoHud
