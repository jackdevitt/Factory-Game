// File: src/render/renderer.cpp
// Purpose: Frame rendering pipeline.

#include "core/app.h"

#include "core/config.h"
#include "math/iso_math.h"
#include "assets/sprite_sheet.h"

#include <algorithm>
#include <cmath>
#include <vector>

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

    const bool hasRowExitZone = app.map.exitZoneStartRow >= 0 &&
        app.map.exitZoneEndRow >= app.map.exitZoneStartRow;
    const bool hasColExitZone = app.map.exitZoneStartCol >= 0;
    const bool hasExitZone = !app.map.exitTargetLevelId.empty() && (hasRowExitZone || hasColExitZone);
    const bool useRowExitZone = hasRowExitZone;
    const int exitEndCol = (app.map.exitZoneEndCol >= app.map.exitZoneStartCol)
        ? app.map.exitZoneEndCol
        : MAP_COLS - 1;
    const int exitEndRow = (app.map.exitZoneEndRow >= app.map.exitZoneStartRow)
        ? app.map.exitZoneEndRow
        : MAP_ROWS - 1;

    // Draw the isometric tile map.
    for (int row = 0; row < MAP_ROWS; ++row) {
        for (int col = 0; col < MAP_COLS; ++col) {
            SDL_FPoint screenPos = worldToScreen(
                static_cast<float>(col),
                static_cast<float>(row),
                cameraX,
                cameraY
            );

            const float centerX = std::round(screenPos.x + WINDOW_WIDTH / 2.0f);
            const float centerY = std::round(screenPos.y + WINDOW_HEIGHT / 2.0f);

            int tileType = app.map.tiles[row][col];
            bool isExitTile = false;
            if (hasExitZone) {
                if (useRowExitZone) {
                    isExitTile = row >= app.map.exitZoneStartRow && row <= exitEndRow;
                } else if (hasColExitZone) {
                    isExitTile = col >= app.map.exitZoneStartCol && col <= exitEndCol;
                }
            }

            SDL_FRect dstRect = {
                centerX - TILE_WIDTH / 2.0f,
                centerY - TILE_HEIGHT / 2.0f,
                static_cast<float>(TILE_WIDTH),
                static_cast<float>(TILE_HEIGHT)
            };

            // Color tiles by type, with an exit highlight when present.
            if (isExitTile) {
                SDL_RenderTexture(app.renderer, app.sprites["Tile_1"].texture, nullptr, &dstRect);
            } else if (tileType == 0) {
                SDL_RenderTexture(app.renderer, app.sprites["Tile_4"].texture, nullptr, &dstRect);
            } else if (tileType == 1) {
                SDL_RenderTexture(app.renderer, app.sprites["Tile_5"].texture, nullptr, &dstRect);
            } else {
                SDL_RenderTexture(app.renderer, app.sprites["Tile_6"].texture, nullptr, &dstRect);
            }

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

    if (!app.map.items.empty()) {
        std::vector<const ItemInstance*> sortedItems;
        sortedItems.reserve(app.map.items.size());
        for (const auto& item : app.map.items) {
            sortedItems.push_back(&item);
        }

        // Sort props by depth so they render back-to-front.
        std::sort(sortedItems.begin(), sortedItems.end(), [&](const ItemInstance* a, const ItemInstance* b) {
            const SpriteSheet& defA = app.sprites.at(a->defId);
            const SpriteSheet& defB = app.sprites.at(b->defId);

            // Use the back corner of the footprint for depth.
            const int depthA = a->tileX + static_cast<int>(defA.footprintTiles.x - 1)
                            + a->tileY + static_cast<int>(defA.footprintTiles.y - 1);
            const int depthB = b->tileX + static_cast<int>(defB.footprintTiles.x - 1)
                            + b->tileY + static_cast<int>(defB.footprintTiles.y - 1);

            if (depthA != depthB) {
                return depthA < depthB;
            }
            return a->tileY < b->tileY;
        });

        for (const ItemInstance* item : sortedItems) {
            auto spriteIt = app.sprites.find(item->defId);
            if (spriteIt == app.sprites.end() || !spriteIt->second.texture) {
                continue;
            }
            const SpriteSheet& sheet = spriteIt->second;

            int frameIndex = 0;
            if (sheet.frameCount > 0) {
                frameIndex = item->variant % sheet.frameCount;
                if (frameIndex < 0) frameIndex += sheet.frameCount;
            }

            SDL_FRect srcRect;
            srcRect.x = static_cast<float>(frameIndex * sheet.frameWidth);
            srcRect.y = 0.0f;
            srcRect.w = static_cast<float>(sheet.frameWidth);
            srcRect.h = static_cast<float>(sheet.frameHeight);

            // For screen X: rightmost world point is (tileX + footprint.x - 1, tileY + 0)
            SDL_FPoint screenPos = worldToScreen(
                static_cast<float>(item->tileX),
                static_cast<float>(item->tileY),
                cameraX,
                cameraY
            );

            // 1. Calculate the base tile center exactly as the map loop does
            float baseCenterX = std::round(screenPos.x + WINDOW_WIDTH / 2.0f);
            float baseCenterY = std::round(screenPos.y + WINDOW_HEIGHT / 2.0f);

            // 2. Calculate the sprite's total static offset using ONLY your custom variables
            float staticOffsetX = -(sheet.frameWidth / 2.0f) + sheet.drawOffsetPx.x;
            float staticOffsetY = -sheet.frameHeight + (TILE_HEIGHT / 2.0f) + sheet.drawOffsetPx.y;

            SDL_FRect dstRect;
            dstRect.w = static_cast<float>(sheet.frameWidth);
            dstRect.h = static_cast<float>(sheet.frameHeight);
            
            // 3. Add the explicitly ROUNDED offset to the rounded base center.
            // This guarantees the sprite sits at a fixed integer distance from the tile center,
            // making sub-pixel bouncing mathematically impossible.
            dstRect.x = baseCenterX + std::round(staticOffsetX);
            dstRect.y = baseCenterY + std::round(staticOffsetY);

            SDL_RenderTexture(app.renderer, sheet.texture, &srcRect, &dstRect);
        }
    }

    // Choose the sprite sheet based on facing direction.
    const SpriteSheet* currentSheet = nullptr;
    SDL_FlipMode flip = SDL_FLIP_NONE;

    SpriteSheet playerUp = app.sprites["Man_up"];
    SpriteSheet playerSide = app.sprites["Man"];
    SpriteSheet playerDown = app.sprites["Man_down"];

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

    float fadeAlpha = 0.0f;
    if (app.transition.phase == LevelTransitionPhase::FadeOut && app.transition.duration > 0.0f) {
        fadeAlpha = app.transition.timer / app.transition.duration;
    } else if (app.transition.phase == LevelTransitionPhase::FadeIn && app.transition.duration > 0.0f) {
        fadeAlpha = 1.0f - (app.transition.timer / app.transition.duration);
    }
    fadeAlpha = std::clamp(fadeAlpha, 0.0f, 1.0f);

    if (fadeAlpha > 0.0f) {
        SDL_SetRenderDrawBlendMode(app.renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(app.renderer, 0, 0, 0, static_cast<Uint8>(fadeAlpha * 255.0f));

        SDL_FRect screenRect = {0.0f, 0.0f, static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)};
        SDL_RenderFillRect(app.renderer, &screenRect);

        SDL_SetRenderDrawBlendMode(app.renderer, SDL_BLENDMODE_NONE);
    }

    // Present the frame.
    SDL_RenderPresent(app.renderer);
}
