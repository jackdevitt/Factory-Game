// File: src/assets/asset_manager.cpp
// Purpose: Asset load/unload implementations.

#include "assets/asset_manager.h"

#include "core/app.h"
#include "core/config.h"
#include "render/sprite_sheet.h"

// Purpose: Load textures and other assets needed by the app.
// Params: app - app state that owns asset storage.
// Returns: true when all assets load successfully, false otherwise.
bool loadAssets(App& app) {
    // Load player sprite sheets for each facing direction.
    if (!loadSpriteSheet(app.renderer, "images/Man.png", PLAYER_FRAME_COUNT, app.sideSheet)) {
        return false;
    }

    if (!loadSpriteSheet(app.renderer, "images/Man_up.png", PLAYER_FRAME_COUNT, app.upSheet)) {
        return false;
    }

    if (!loadSpriteSheet(app.renderer, "images/Man_down.png", PLAYER_FRAME_COUNT, app.downSheet)) {
        return false;
    }

    return true;
}

// Purpose: Release all loaded assets.
// Params: app - app state that owns asset storage.
void unloadAssets(App& app) {
    // Free sprite sheet textures.
    destroySpriteSheet(app.sideSheet);
    destroySpriteSheet(app.upSheet);
    destroySpriteSheet(app.downSheet);
}
