#pragma once
#include "collision_type.h"

struct SpriteData {
    std::string spriteKey;
    int frameWidth;
    int frameHeight;
    SDL_FPoint drawOffsetPx;
    SDL_FPoint footprintTiles;
    SDL_FRect collisionBoxTiles;
    CollisionType collision;
    SDL_FPoint hitboxScalar = {1.0f, 1.0f};
    SDL_FPoint hitboxTransform = {0.0f, 0.0f};
    float drawHeight = 0;

    SDL_Texture* texture = nullptr;
};