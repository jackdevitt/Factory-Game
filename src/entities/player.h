// File: src/entities/player.h
// Purpose: Player state and helper utilities.

#pragma once

enum class FacingDirection {
    Down,
    Up,
    Side
};

struct Player {
    float worldX = 5.0f;
    float worldY = 5.0f;
    bool moving = false;
    bool facingRight = true;
    FacingDirection facingDirection = FacingDirection::Down;
    int currentFrame = 0;
    float animationTimer = 0.0f;
};

// Purpose: Clamp player world position to the map bounds.
// Params: player - player state to clamp; mapCols/mapRows - grid size in tiles.
void clampPlayerToMap(Player& player, int mapCols, int mapRows);

// Purpose: Reset the player's animation state to idle.
// Params: player - player state to reset.
void resetPlayerAnimation(Player& player);
