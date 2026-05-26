// File: src/systems/map_creator_system.h
// Purpose: Debug map creation mode with tile painting and export.

#pragma once

#include <SDL3/SDL.h>

struct App;

namespace map_creator_system {

// Purpose: Initialize map-creator state and map data.
void initialize(App& app);

// Purpose: Process map-creator specific events.
void handleEvent(App& app, const SDL_Event& event);

// Purpose: Update map-creator camera and paint interactions.
void update(App& app, float deltaTime);

// Purpose: Draw map-creator overlay UI.
void renderOverlay(App& app);

// Purpose: Release map-creator owned resources.
void shutdown(App& app);

// Purpose: Resolve texture used for a creator tileType.
SDL_Texture* getTextureForTileType(int tileType);

// Purpose: Get tile palette count for creator mode.
int getTilePaletteCount();

} // namespace map_creator_system
