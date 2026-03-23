#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string>
#include <unordered_map>

class FontRenderer {
public:
    FontRenderer() = default;
    ~FontRenderer();

    /// Load the default font from the given path and prepare the default size.
    bool init(SDL_Renderer* renderer, const std::string& font_path, int default_size = 16);

    /// Render text at (x, y).  size=0 means use the default size.
    void renderText(const std::string& text, int x, int y,
                    SDL_Color color, int size = 0);

    /// Free all cached fonts and surfaces.
    void cleanup();

private:
    SDL_Renderer* renderer_ = nullptr;
    std::string font_path_;
    int default_size_ = 16;
    std::unordered_map<int, TTF_Font*> font_cache_;

    TTF_Font* getFont(int size);
};
