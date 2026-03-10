#pragma once
#include <SDL3/SDL.h>

struct SpriteSheet {
    SDL_Texture* texture = nullptr;
    float textureWidth = 0;
    float textureHeight = 0;
    int frameCount = 0;
    int frameWidth = 0;
    int frameHeight = 0;
};