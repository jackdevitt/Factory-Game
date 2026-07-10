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

inline SDL_FPoint screenToWorld(float screenX, float screenY, float cameraX, float cameraY) {
    const float relScreenX = screenX - WINDOW_WIDTH  / 2.0f;
    const float relScreenY = screenY - WINDOW_HEIGHT / 2.0f;

    const float sx = relScreenX / (TILE_WIDTH  / 2.0f);
    const float sy = relScreenY / (TILE_HEIGHT / 2.0f);

    const float relX = (sx + sy) / 2.0f;
    const float relY = (sy - sx) / 2.0f;

    SDL_FPoint point;
    point.x = relX + cameraX;
    point.y = relY + cameraY;
    return point;
}