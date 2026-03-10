// File: src/render/renderer.cpp
// Purpose: Frame rendering pipeline.

#include "core/app.h"

#include "core/config.h"
#include "math/iso_math.h"
#include "sprite_sheet_struct.h"

#include <cmath>

// Purpose: Draw a filled isometric diamond tile.
// Params: renderer - SDL renderer; centerX/centerY - screen center;
//         width/height - tile dimensions in pixels.
static void drawFilledDiamond(SDL_Renderer* renderer, float centerX, float centerY, float width, float height) {
    const float halfW = width / 2.0f;
    const float halfH = height / 2.0f;

    for (int y = static_cast<int>(-halfH); y <= static_cast<int>(halfH); ++y) {
        // Compute horizontal span for this row of the diamond.
        const float t = 1.0f - std::fabs(static_cast<float>(y)) / halfH;
        const float lineHalfWidth = halfW * t;

        SDL_RenderLine(
            renderer,
            centerX - lineHalfWidth, centerY + static_cast<float>(y),
            centerX + lineHalfWidth, centerY + static_cast<float>(y)
        );
    }
}

// Purpose: Render the map and player for the current frame.
// Params: app - app state containing renderer, map, and player data.
void render(App& app) {
    // Clear the frame.
    SDL_SetRenderDrawColor(app.renderer, 18, 18, 24, 255);
    SDL_RenderClear(app.renderer);

    // Center camera on the player.
    const float cameraX = app.player.worldX;
    const float cameraY = app.player.worldY;

    // Draw the isometric tile map.
    for (int row = 0; row < MAP_ROWS; ++row) {
        for (int col = 0; col < MAP_COLS; ++col) {
            SDL_FPoint screenPos = worldToScreen(
                static_cast<float>(col),
                static_cast<float>(row),
                cameraX,
                cameraY
            );

            const float centerX = screenPos.x + WINDOW_WIDTH / 2.0f;
            const float centerY = screenPos.y + WINDOW_HEIGHT / 2.0f;

            int tileType = app.map.tiles[row][col];

            // Color tiles by type.
            if (tileType == 0) {
                SDL_SetRenderDrawColor(app.renderer, 70, 70, 85, 255);
            } else if (tileType == 1) {
                SDL_SetRenderDrawColor(app.renderer, 90, 110, 140, 255);
            } else {
                SDL_SetRenderDrawColor(app.renderer, 110, 90, 120, 255);
            }

            drawFilledDiamond(app.renderer, centerX, centerY, TILE_WIDTH, TILE_HEIGHT);

            // Draw a subtle outline.
            SDL_SetRenderDrawColor(app.renderer, 25, 25, 30, 255);
            SDL_FPoint points[5] = {
                {centerX, centerY - TILE_HEIGHT / 2.0f},
                {centerX + TILE_WIDTH / 2.0f, centerY},
                {centerX, centerY + TILE_HEIGHT / 2.0f},
                {centerX - TILE_WIDTH / 2.0f, centerY},
                {centerX, centerY - TILE_HEIGHT / 2.0f}
            };
            SDL_RenderLines(app.renderer, points, 5);
        }
    }

    // Choose the sprite sheet based on facing direction.
    const SpriteSheet* currentSheet = nullptr;
    SDL_FlipMode flip = SDL_FLIP_NONE;

    SpriteSheet playerUp = app.sprites["Man_up.png"];
    SpriteSheet playerSide = app.sprites["Man.png"];
    SpriteSheet playerDown = app.sprites["Man_down.png"];

    switch (app.player.facingDirection) {
        case FacingDirection::Up:
            currentSheet = &playerUp;
            break;

        case FacingDirection::Down:
            currentSheet = &playerDown;
            break;

        case FacingDirection::Side:
            currentSheet = &playerSide;
            flip = app.player.facingRight ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
            break;
    }

    if (currentSheet && currentSheet->texture) {
        // Set up the source frame and destination on-screen rect.
        SDL_FRect srcRect;
        srcRect.x = static_cast<float>(app.player.currentFrame * currentSheet->frameWidth);
        srcRect.y = 0.0f;
        srcRect.w = static_cast<float>(currentSheet->frameWidth);
        srcRect.h = static_cast<float>(currentSheet->frameHeight);

        const float aspect = static_cast<float>(currentSheet->frameWidth) /
                             static_cast<float>(currentSheet->frameHeight);

        SDL_FRect dstRect;
        dstRect.h = PLAYER_DRAW_HEIGHT;
        dstRect.w = PLAYER_DRAW_HEIGHT * aspect;

        dstRect.x = WINDOW_WIDTH / 2.0f - dstRect.w / 2.0f;
        dstRect.y = WINDOW_HEIGHT / 2.0f - dstRect.h + 20.0f;

        SDL_RenderTextureRotated(
            app.renderer,
            currentSheet->texture,
            &srcRect,
            &dstRect,
            0.0,
            nullptr,
            flip
        );
    }

    // Present the frame.
    SDL_RenderPresent(app.renderer);
}
