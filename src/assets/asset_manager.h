// File: src/assets/asset_manager.h
// Purpose: Asset loading and teardown entry points.

#pragma once
#include "assets/sprite_sheet.h"

struct App;
struct Map;

SpriteSheet allocateSpriteSheet(
    std::string spriteKey, int frameCount, int framesPerRow, 
    SDL_FPoint drawOffsetPx, SDL_FPoint footprintTiles, SDL_FRect collisionBoxTiles, 
    CollisionType collision);

// Purpose: Load textures and other assets needed by the app.
// Params: app - app state that owns asset storage.
// Returns: true when all assets load successfully, false otherwise.
bool loadAssets(App& app);

// Purpose: Release all loaded assets.
// Params: app - app state that owns asset storage.
void unloadAssets(App& app);