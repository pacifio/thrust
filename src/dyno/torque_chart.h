#pragma once
#include <SDL2/SDL.h>
#include <vector>

class FontRenderer;
struct DynoDataPoint;

namespace TorqueChart {

/// Render the dyno chart overlay.
/// data: collected sweep points.
/// x, y, w, h: chart rectangle in screen coords.
void render(SDL_Renderer* renderer, FontRenderer& fonts,
            const std::vector<DynoDataPoint>& data,
            int x, int y, int w, int h);

} // namespace TorqueChart
