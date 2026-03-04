#include <string>
#include <iostream>
#include "Sprite.h"

SDL_Texture* initImage(SDL_Renderer* renderer, const std::string& file, float* width, float* height) {
    std::string path = "images/" + file + ".bmp";

    SDL_Surface* surface = SDL_LoadBMP(path.c_str());
    if (!surface) {
        std::cerr << "Could not load " << file << ".bmp surface: " 
                  << SDL_GetError() << std::endl;
        return nullptr;
    }
    *width = surface->w;
    *height = surface->h;

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        std::cerr << "Could not create texture from " << file << ".bmp: " 
                  << SDL_GetError() << std::endl;
        SDL_DestroySurface(surface);
        return nullptr;
    }

    SDL_DestroySurface(surface);
    return texture;
}


Sprite::Sprite(SDL_Renderer* renderer, const std::string& file) {
    texture = initImage(renderer, file, &width, &height);
    if (!texture) {
        std::cerr << "Failed to initialize sprite: " << file << std::endl;
    }
}

Sprite::~Sprite() {
    if (texture) {
        SDL_DestroyTexture(texture);
    }
}

void Sprite::draw(SDL_Renderer* renderer) const {
    if (!texture) {
        std::cout << "Null texture error";
        return;
    }

    SDL_FRect rect {xPos, yPos, width, height};
    SDL_RenderTexture(renderer, texture, nullptr, &rect);
}