#pragma once
#include <SDL2/SDL.h>
#include <string>

#include "font_renderer.h"

struct SimState;

class HudRenderer {
public:
    HudRenderer() = default;

    /// Load fonts and prepare the HUD.
    bool init(SDL_Renderer* renderer, const std::string& assets_path);

    /// Draw the full HUD overlay for a 1280x720 window.
    void render(SDL_Renderer* renderer, const SimState& state,
                const std::string& engine_name, bool g29_connected,
                float redline_rpm = 7000.0f, float max_boost_psi = 25.0f);

private:
    FontRenderer fonts_;

    // Color palette
    static constexpr SDL_Color kBg          = { 0x0A, 0x0A, 0x0A, 0xFF };
    static constexpr SDL_Color kGaugeFace   = { 0x1A, 0x1A, 0x2E, 0xFF };
    static constexpr SDL_Color kAccent      = { 0xE9, 0x45, 0x60, 0xFF };
    static constexpr SDL_Color kNeedle      = { 0xFF, 0xFF, 0xFF, 0xFF };
    static constexpr SDL_Color kText        = { 0xE0, 0xE0, 0xE0, 0xFF };
    static constexpr SDL_Color kTextAccent  = { 0x00, 0xFF, 0x88, 0xFF };
    static constexpr SDL_Color kBoostTeal   = { 0x4E, 0xCD, 0xC4, 0xFF };
    static constexpr SDL_Color kRedline     = { 0xFF, 0x22, 0x22, 0xFF };
    static constexpr SDL_Color kGearGold    = { 0xFF, 0xD7, 0x00, 0xFF };

    void drawStatusBar(SDL_Renderer* renderer, const SimState& state,
                       bool g29_connected);
};
