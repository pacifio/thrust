#include "engine_label.h"
#include "font_renderer.h"

namespace EngineLabel {

void draw(SDL_Renderer* renderer, FontRenderer& fonts,
          int cx, int y,
          const std::string& engine_name,
          const std::string& displacement)
{
    // Engine name in accent green
    SDL_Color accent = { 0x00, 0xFF, 0x88, 0xFF };
    int name_w = static_cast<int>(engine_name.size()) * 8;
    fonts.renderText(engine_name, cx - name_w / 2, y, accent, 18);

    // Displacement below in lighter text
    SDL_Color text = { 0xE0, 0xE0, 0xE0, 0xFF };
    int disp_w = static_cast<int>(displacement.size()) * 6;
    fonts.renderText(displacement, cx - disp_w / 2, y + 22, text, 14);
}

} // namespace EngineLabel
