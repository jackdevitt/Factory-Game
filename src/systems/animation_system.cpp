// File: src/systems/animation_system.cpp
// Purpose: Player animation and bounds updates.

#include "core/app.h"

#include "core/config.h"
#include "entities/player.h"
#include "systems/level_system.h"

// Purpose: Update player bounds and animation timers.
// Params: app - app state to update; deltaTime - frame delta in seconds.
void update(App& app, float deltaTime) {
    // Keep the player within map bounds.
    clampPlayerToMap(app.player, MAP_COLS, MAP_ROWS);

    updateLevelTransitions(app, deltaTime);

    if (app.player.moving) {
        // Advance animation frames while moving.
        app.player.animationTimer += deltaTime;

        const float frameDuration = 1.0f / PLAYER_ANIMATION_SPEED;
        if (app.player.animationTimer >= frameDuration) {
            app.player.animationTimer -= frameDuration;
            app.player.currentFrame = (app.player.currentFrame + 1) % PLAYER_FRAME_COUNT;
        }
    } else {
        // Snap back to idle when not moving.
        resetPlayerAnimation(app.player);
    }
}
