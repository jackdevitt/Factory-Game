// File: src/assets/asset_manager.cpp
// Purpose: Asset load/unload implementations.

#include "assets/asset_manager.h"

#include "core/app.h"
#include "core/config.h"
#include "render/sprite_sheet.h"
#include "world/map.h"

#include <string>
#include <unordered_map>

std::unordered_map<std::string, int> spriteSheetsToLoad = {
    {"player/Man.png", PLAYER_FRAME_COUNT}, 
    {"player/Man_up.png", PLAYER_FRAME_COUNT}, 
    {"player/Man_down.png", PLAYER_FRAME_COUNT},
    {"environment/objects/Rock1(1x1).png", 1},
    {"environment/objects/Rock2(1x1).png", 1},
    {"environment/objects/Rock3(1x1).png", 1},
    {"environment/objects/Rock1(1x1).png", 1},
    {"environment/tiles/tile1.png", 1},
    {"environment/tiles/tile2.png", 1},
    {"environment/tiles/tile3.png", 1},

};

static bool loadSpriteIfNeeded(App& app, const std::string& spriteKey, int frameCount) {
    auto existing = app.sprites.find(spriteKey);
    if (existing != app.sprites.end() && existing->second.texture) {
        return true;
    }

    SpriteSheet& sheet = app.sprites[spriteKey];
    return loadSpriteSheet(app.renderer, ("images/" + spriteKey).c_str(), frameCount, sheet);
}

// Purpose: Load textures and other assets needed by the app.
// Params: app - app state that owns asset storage.
// Returns: true when all assets load successfully, false otherwise.
bool loadAssets(App& app) {
    // Load player sprite sheets for each facing direction.

    for (auto const& pair : spriteSheetsToLoad) {
        if (!loadSpriteIfNeeded(app, pair.first, pair.second)) {
            return false;
        }
    }

    return true;
}

// Purpose: Load assets needed by the current map (terrain, props, etc.).
// Params: app - app state that owns asset storage; map - map with item definitions.
// Returns: true when all assets load successfully, false otherwise.
bool loadMapAssets(App& app, const Map& map) {
    for (const auto& pair : map.itemDefs) {
        const ItemDef& def = pair.second;
        if (!loadSpriteIfNeeded(app, def.spriteKey, def.frameCount)) {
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
