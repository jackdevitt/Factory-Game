// File: src/systems/input_system.cpp
// Purpose: Translate input into player intent.

#include "core/app.h"

#include <SDL3/SDL.h>
#include <cmath>

// Purpose: Apply movement based on screen-space input.
// Params: app - app state to update; deltaTime - frame delta in seconds;
//         screenMoveX/screenMoveY - normalized screen-space movement.
void applyMovement(App& app, float deltaTime, float screenMoveX, float screenMoveY);

// Purpose: Read input, update facing state, and request movement.
// Params: app - app state to update; deltaTime - frame delta in seconds.
void handleInput(App& app, float deltaTime) {
    // Sample keyboard state.
    const bool* keys = SDL_GetKeyboardState(nullptr);

    float screenMoveX = 0.0f;
    float screenMoveY = 0.0f;

    // Build a screen-space movement vector from WASD input.
    if (keys[SDL_SCANCODE_W]) screenMoveY -= 1.0f;
    if (keys[SDL_SCANCODE_S]) screenMoveY += 1.0f;
    if (keys[SDL_SCANCODE_A]) screenMoveX -= 1.0f;
    if (keys[SDL_SCANCODE_D]) screenMoveX += 1.0f;

    float length = std::sqrt(screenMoveX * screenMoveX + screenMoveY * screenMoveY);
    app.player.moving = (length > 0.0f);

    if (app.player.moving) {
        // Update facing based on dominant axis.
        if (std::fabs(screenMoveY) > std::fabs(screenMoveX)) {
            if (screenMoveY < 0.0f) {
                app.player.facingDirection = FacingDirection::Up;
            } else if (screenMoveY > 0.0f) {
                app.player.facingDirection = FacingDirection::Down;
            }
        } else {
            app.player.facingDirection = FacingDirection::Side;

            if (screenMoveX < 0.0f) {
                app.player.facingRight = false;
            } else if (screenMoveX > 0.0f) {
                app.player.facingRight = true;
            }
        }
    }

    if (length > 0.0f) {
        // Normalize movement so diagonals aren't faster.
        screenMoveX /= length;
        screenMoveY /= length;
    }

    // Hand off to the movement system.
    applyMovement(app, deltaTime, screenMoveX, screenMoveY);
}
