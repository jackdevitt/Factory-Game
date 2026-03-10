// File: src/assets/asset_manager.cpp
// Purpose: Asset load/unload implementations.

#include "assets/asset_manager.h"

#include "core/app.h"
#include "core/config.h"
#include "render/sprite_sheet.h"

#include <string>
#include <unordered_map>

std::unordered_map<std::string, int> spriteSheetsToLoad = {
    {"Man.png", PLAYER_FRAME_COUNT}, 
    {"Man_up.png", PLAYER_FRAME_COUNT}, 
    {"Man_down.png", PLAYER_FRAME_COUNT},
};

// Purpose: Load textures and other assets needed by the app.
// Params: app - app state that owns asset storage.
// Returns: true when all assets load successfully, false otherwise.
bool loadAssets(App& app) {
    // Load player sprite sheets for each facing direction.

    for (auto const& pair : spriteSheetsToLoad) {
        if (!loadSpriteSheet(app.renderer, ("images/" + pair.first).c_str(), pair.second, app.sprites[pair.first])) {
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
