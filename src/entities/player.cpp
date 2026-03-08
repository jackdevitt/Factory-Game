// File: src/entities/player.cpp
// Purpose: Player state helpers.

#include "entities/player.h"

// Purpose: Clamp player world position to the map bounds.
// Params: player - player state to clamp; mapCols/mapRows - grid size in tiles.
void clampPlayerToMap(Player& player, int mapCols, int mapRows) {
    // Keep the player inside the map grid.
    if (player.worldX < 0.0f) player.worldX = 0.0f;
    if (player.worldY < 0.0f) player.worldY = 0.0f;
    if (player.worldX > mapCols - 1) player.worldX = static_cast<float>(mapCols - 1);
    if (player.worldY > mapRows - 1) player.worldY = static_cast<float>(mapRows - 1);
}

// Purpose: Reset the player's animation state to idle.
// Params: player - player state to reset.
void resetPlayerAnimation(Player& player) {
    // Reset animation state to the first frame.
    player.currentFrame = 0;
    player.animationTimer = 0.0f;
}
