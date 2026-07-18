// File: src/assets/font_registry.h
#pragma once
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3/SDL.h>
#include <unordered_map>
#include <string>

namespace font_registry {

    inline std::unordered_map<std::string, TTF_Font*> fonts;

    inline bool load(const std::string& id, const std::string& path, int size) {
        TTF_Font* font = TTF_OpenFont(path.c_str(), size);
        if (!font) return false;
        fonts[id] = font;
        return true;
    }

    inline TTF_Font* get(const std::string& id) {
        return fonts.at(id);
    }

    inline void drawText(SDL_Renderer* r, const std::string& fontId, const std::string& text, float x, float y, SDL_Color color = {255, 255, 255, 255}) {
        TTF_Font* font = get(fontId);
        if (!font) return;

        SDL_Surface* surface = TTF_RenderText_Blended(font, text.c_str(), 0, color);
        if (!surface) return;

        SDL_Texture* texture = SDL_CreateTextureFromSurface(r, surface);
        if (texture) {
            SDL_FRect rect = {
                x - surface->w / 2.0f,
                y - surface->h / 2.0f,
                (float)surface->w,
                (float)surface->h
            };
            SDL_RenderTexture(r, texture, nullptr, &rect);
            SDL_DestroyTexture(texture);
        }
        SDL_DestroySurface(surface);
    }

    inline void drawTextRight(SDL_Renderer* r, const std::string& fontId, const std::string& text, float right, float bottom, SDL_Color color = {255, 255, 255, 255}) {
        TTF_Font* font = get(fontId);
        if (!font) return;

        SDL_Surface* surface = TTF_RenderText_Blended(font, text.c_str(), 0, color);
        if (!surface) return;

        SDL_Texture* texture = SDL_CreateTextureFromSurface(r, surface);
        if (texture) {
            SDL_FRect rect = {
                right - surface->w,   // right-aligned
                bottom - surface->h,  // bottom-aligned
                (float)surface->w,
                (float)surface->h
            };
            SDL_RenderTexture(r, texture, nullptr, &rect);
            SDL_DestroyTexture(texture);
        }
        SDL_DestroySurface(surface);
    }

    inline void cleanup() {
        for (auto& [id, font] : fonts)
            TTF_CloseFont(font);
        fonts.clear();
    }
}