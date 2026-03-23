#pragma once
#include <SDL2/SDL.h>
#include <string>

class FontRenderer;

namespace EngineLabel {

/// Draw the engine name and displacement centered at (cx, y).
void draw(SDL_Renderer* renderer, FontRenderer& fonts,
          int cx, int y,
          const std::string& engine_name,
          const std::string& displacement);

} // namespace EngineLabel
