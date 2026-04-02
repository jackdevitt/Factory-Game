// File: src/assets/sprite_sheet.h
// Purpose: Sprite sheet data and load/unload helpers.

#pragma once

#include <SDL3/SDL.h>
#include <string>

enum class CollisionType {
    None,
    Solid,
    Trigger
};

struct SpriteSheet {
    std::string spriteKey;
    int frameCount = 1;
    int framesPerRow = 1;
    int frameHeight = 0;
    int frameWidth = 0;
    SDL_FPoint drawOffsetPx = {0.0f, 0.0f};
    SDL_FPoint footprintTiles = {1.0f, 1.0f};
    SDL_FRect collisionBoxTiles = {0.0f, 0.0f, 0.0f, 0.0f};
    CollisionType collision = CollisionType::None;
    SDL_Texture* texture = nullptr;
};

// Purpose: Load a BMP sprite sheet and compute frame metadata.
// Params: renderer - SDL renderer used to create textures; path - BMP file path;
//         frameCount - number of frames in the strip; outSheet - output metadata.
// Returns: true when loading succeeds, false otherwise.
bool loadSpriteSheet(SDL_Renderer* renderer, SpriteSheet& outSheet);

// Purpose: Destroy the texture and clear sprite sheet metadata.
// Params: sheet - sprite sheet to release.
void destroySpriteSheet(SpriteSheet& sheet);
