#include "gear_display.h"
#include "font_renderer.h"

#include <string>

namespace GearDisplay {

void draw(SDL_Renderer* renderer, FontRenderer& fonts,
          int cx, int cy, int gear)
{
    // Gold: #FFD700
    SDL_Color gold = { 0xFF, 0xD7, 0x00, 0xFF };

    std::string text;
    if (gear == 0) {
        text = "N";
    } else if (gear < 0) {
        text = "R";
    } else {
        text = std::to_string(gear);
    }

    // Large font, roughly centered
    int font_size = 72;
    int offset_x = (text.size() == 1) ? 20 : 36;
    fonts.renderText(text, cx - offset_x, cy - font_size / 2, gold, font_size);
}

} // namespace GearDisplay
