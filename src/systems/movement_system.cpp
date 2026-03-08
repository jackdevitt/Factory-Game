// File: src/systems/movement_system.cpp
// Purpose: Convert input vectors into world movement.

#include "core/app.h"

#include "core/config.h"
#include <cmath>

// Purpose: Apply movement based on screen-space input.
// Params: app - app state to update; deltaTime - frame delta in seconds;
//         screenMoveX/screenMoveY - normalized screen-space movement.
void applyMovement(App& app, float deltaTime, float screenMoveX, float screenMoveY) {
    // Convert screen-space input into isometric world axes.
    float worldMoveX = screenMoveX + screenMoveY;
    float worldMoveY = screenMoveY - screenMoveX;

    float worldLength = std::sqrt(worldMoveX * worldMoveX + worldMoveY * worldMoveY);
    if (worldLength > 0.0f) {
        // Normalize world movement so diagonals aren't faster.
        worldMoveX /= worldLength;
        worldMoveY /= worldLength;
    }

    // Apply movement scaled by speed and tile size.
    float moveAmount = PLAYER_SPEED * deltaTime / TILE_WIDTH;
    app.player.worldX += worldMoveX * moveAmount;
    app.player.worldY += worldMoveY * moveAmount;
}
