// File: src/assets/asset_manager.cpp
// Purpose: Asset load/unload implementations.

#include "assets/asset_manager.h"

#include "core/app.h"
#include "core/config.h"
#include "assets/sprite_sheet.h"
#include "world/map.h"

#include <string>
#include <unordered_map>

SpriteSheet allocateSpriteSheet(
    std::string spriteKey, int frameCount, int framesPerRow, 
    SDL_FPoint drawOffsetPx, SDL_FPoint footprintTiles, SDL_FRect collisionBoxTiles, 
    CollisionType collision) {

    SpriteSheet spriteSheet;
    spriteSheet.spriteKey = spriteKey;
    spriteSheet.frameCount = frameCount;
    spriteSheet.framesPerRow = framesPerRow;
    spriteSheet.drawOffsetPx = drawOffsetPx;
    spriteSheet.footprintTiles = footprintTiles;
    spriteSheet.collisionBoxTiles = collisionBoxTiles;
    spriteSheet.collision = collision;
    spriteSheet.texture = nullptr;

    return spriteSheet;
}

// Purpose: Load textures and other assets needed by the app.
// Params: app - app state that owns asset storage.
// Returns: true when all assets load successfully, false otherwise.
bool loadAssets(App& app) {
    // Load player sprite sheets for each facing direction.

    for (auto& pair : app.sprites) {
        if (!loadSpriteSheet(app.renderer, pair.second)) {
            return false;
        }
    }

    return true;
}

// Purpose: Release all loaded assets.
// Params: app - app state that owns asset storage.
void unloadAssets(App& app) {
    // Free sprite sheet textures.
    for (auto& pair : app.sprites) {
        destroySpriteSheet(pair.second);
    }
}