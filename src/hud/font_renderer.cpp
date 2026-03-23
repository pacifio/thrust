#include "font_renderer.h"

FontRenderer::~FontRenderer() {
    cleanup();
}

bool FontRenderer::init(SDL_Renderer* renderer, const std::string& font_path, int default_size) {
    renderer_ = renderer;
    font_path_ = font_path;
    default_size_ = default_size;

    if (TTF_WasInit() == 0) {
        if (TTF_Init() < 0) return false;
    }

    // Pre-load the default size to verify the path is good
    return getFont(default_size_) != nullptr;
}

void FontRenderer::renderText(const std::string& text, int x, int y,
                               SDL_Color color, int size) {
    if (!renderer_ || text.empty()) return;

    int sz = (size > 0) ? size : default_size_;
    TTF_Font* font = getFont(sz);
    if (!font) return;

    SDL_Surface* surface = TTF_RenderText_Blended(font, text.c_str(), color);
    if (!surface) return;

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer_, surface);
    if (texture) {
        SDL_Rect dst = { x, y, surface->w, surface->h };
        SDL_RenderCopy(renderer_, texture, nullptr, &dst);
        SDL_DestroyTexture(texture);
    }
    SDL_FreeSurface(surface);
}

void FontRenderer::cleanup() {
    for (auto& [sz, font] : font_cache_) {
        if (font) TTF_CloseFont(font);
    }
    font_cache_.clear();
}

TTF_Font* FontRenderer::getFont(int size) {
    auto it = font_cache_.find(size);
    if (it != font_cache_.end()) return it->second;

    TTF_Font* font = TTF_OpenFont(font_path_.c_str(), size);
    if (font) {
        font_cache_[size] = font;
    }
    return font;
}
