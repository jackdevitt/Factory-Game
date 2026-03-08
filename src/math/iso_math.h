// File: src/math/iso_math.h
// Purpose: Isometric coordinate conversions.

#pragma once

#include <SDL3/SDL.h>

// Purpose: Convert world grid coordinates to screen space offsets.
// Params: worldX/worldY - world position in tiles; cameraX/cameraY - camera center in tiles.
// Returns: screen-space offset relative to the camera center.
SDL_FPoint worldToScreen(float worldX, float worldY, float cameraX, float cameraY);
