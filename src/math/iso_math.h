#pragma once

#include "core/config.h"
#include <SDL3/SDL_rect.h>

inline SDL_FPoint worldToScreen(float worldX, float worldY, float cameraX, float cameraY) {
    const float relX = worldX - cameraX;
    const float relY = worldY - cameraY;

    SDL_FPoint point;
    point.x = (relX - relY) * (TILE_WIDTH / 2.0f);
    point.y = (relX + relY) * (TILE_HEIGHT / 2.0f);
    return point;
}