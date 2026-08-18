// File: src/systems/map_creator_system.h
// Purpose: Debug map creation mode with tile painting and export.

#pragma once

#include <SDL3/SDL.h>

namespace map_creator_system {

// Purpose: Initialize map-creator resources and optional startup mode.
void initialize();

// Purpose: Enter map-creator mode from gameplay.
bool enter();

// Purpose: Exit map-creator mode and restore gameplay state.
void exit();

// Purpose: Process map-creator specific events.
void handleEvent(const SDL_Event& event);

// Purpose: Update map-creator camera and paint interactions.
void update(float deltaTime);

// Purpose: Draw map-creator overlay UI.
void renderOverlay();

// Purpose: Release map-creator owned resources.
void shutdown();

// Purpose: Resolve texture used for a creator tileType.
SDL_Texture* getTextureForTileType(int tileType);

// Purpose: Get tile palette count for creator mode.
int getTilePaletteCount();

// Purpose: Read current runtime enabled state.
bool isEnabled();

} // namespace map_creator_system
