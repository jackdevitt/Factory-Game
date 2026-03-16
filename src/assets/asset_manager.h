// File: src/assets/asset_manager.h
// Purpose: Asset loading and teardown entry points.

#pragma once

struct App;
struct Map;

// Purpose: Load textures and other assets needed by the app.
// Params: app - app state that owns asset storage.
// Returns: true when all assets load successfully, false otherwise.
bool loadAssets(App& app);

// Purpose: Load assets needed by the current map (terrain, props, etc.).
// Params: app - app state that owns asset storage; map - map with item definitions.
// Returns: true when all assets load successfully, false otherwise.
bool loadMapAssets(App& app, const Map& map);

// Purpose: Release all loaded assets.
// Params: app - app state that owns asset storage.
void unloadAssets(App& app);
