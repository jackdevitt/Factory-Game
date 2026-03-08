// File: src/math/iso_math.cpp
// Purpose: Isometric math helpers.

#include "math/iso_math.h"

#include "core/config.h"

// Purpose: Convert world grid coordinates to screen space offsets.
// Params: worldX/worldY - world position in tiles; cameraX/cameraY - camera center in tiles.
// Returns: screen-space offset relative to the camera center.
SDL_FPoint worldToScreen(float worldX, float worldY, float cameraX, float cameraY) {
    // Translate into camera-relative coordinates.
    const float relX = worldX - cameraX;
    const float relY = worldY - cameraY;

    // Project into isometric screen space.
    SDL_FPoint point;
    point.x = (relX - relY) * (TILE_WIDTH / 2.0f);
    point.y = (relX + relY) * (TILE_HEIGHT / 2.0f);
    return point;
}
