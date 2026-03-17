// File: src/render/renderer.cpp
// Purpose: Frame rendering pipeline.

#include "core/app.h"

#include "core/config.h"
#include "math/iso_math.h"
#include "sprite_sheet_struct.h"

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
                SDL_SetRenderDrawColor(
                    app.renderer,
                    app.map.exitZoneColor.r,
                    app.map.exitZoneColor.g,
                    app.map.exitZoneColor.b,
                    app.map.exitZoneColor.a
                );
            } else if (tileType == 0) {
                SDL_RenderTexture(app.renderer, app.sprites["environment/tiles/tile1.png"].texture, nullptr, &dstRect);
            } else if (tileType == 1) {
                SDL_RenderTexture(app.renderer, app.sprites["environment/tiles/tile2.png"].texture, nullptr, &dstRect);
            } else {
                SDL_RenderTexture(app.renderer, app.sprites["environment/tiles/tile3.png"].texture, nullptr, &dstRect);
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
            const ItemDef& defA = app.map.itemDefs.at(a->defId);
            const ItemDef& defB = app.map.itemDefs.at(b->defId);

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
            auto defIt = app.map.itemDefs.find(item->defId);
            if (defIt == app.map.itemDefs.end()) {
                continue;
            }
            const ItemDef& def = defIt->second;

            auto spriteIt = app.sprites.find(def.spriteKey);
            if (spriteIt == app.sprites.end() || !spriteIt->second.texture) {
                continue;
            }
            const SpriteSheet& sheet = spriteIt->second;

            int frameIndex = 0;
            if (sheet.frameCount > 0) {
                frameIndex = item->variant % sheet.frameCount;
                if (frameIndex < 0) {
                    frameIndex += sheet.frameCount;
                }
            }

            SDL_FRect srcRect;
            srcRect.x = static_cast<float>(frameIndex * sheet.frameWidth);
            srcRect.y = 0.0f;
            srcRect.w = static_cast<float>(sheet.frameWidth);
            srcRect.h = static_cast<float>(sheet.frameHeight);

            SDL_FPoint screenPos = worldToScreen(
                static_cast<float>(item->tileX),
                static_cast<float>(item->tileY),
                cameraX,
                cameraY
            );

            const float anchorOffsetX = static_cast<float>(sheet.frameWidth) / 2.0f;
            const float anchorOffsetY = static_cast<float>(sheet.frameHeight) / 2.0f;
            const float symmetricCorrection = std::min(def.footprintTiles.x, def.footprintTiles.y) - 1.0f;

            const float footprintOffsetX = (def.footprintTiles.x - 1.0f) * (TILE_WIDTH / 2.0f)
                                        - (def.footprintTiles.y - 1.0f) * (TILE_WIDTH / 2.0f)
                                        - symmetricCorrection * (TILE_WIDTH / 2.0f);
            const float footprintOffsetY = (def.footprintTiles.x - 1.0f) * (TILE_HEIGHT / 2.0f)
                                        + (def.footprintTiles.y - 1.0f) * (TILE_HEIGHT / 2.0f);

            const float baseX = std::round(screenPos.x + WINDOW_WIDTH / 2.0f);
            const float baseY = std::round(screenPos.y + WINDOW_HEIGHT / 2.0f);

            SDL_FRect dstRect;
            dstRect.w = static_cast<float>(sheet.frameWidth);
            dstRect.h = static_cast<float>(sheet.frameHeight);
            dstRect.x = baseX + footprintOffsetX + def.drawOffsetPx.x;
            dstRect.y = baseY - dstRect.h + footprintOffsetY + def.drawOffsetPx.y;

            SDL_RenderTexture(app.renderer, sheet.texture, &srcRect, &dstRect);
        }
    }

    // Choose the sprite sheet based on facing direction.
    const SpriteSheet* currentSheet = nullptr;
    SDL_FlipMode flip = SDL_FLIP_NONE;

    SpriteSheet playerUp = app.sprites["player/Man_up.png"];
    SpriteSheet playerSide = app.sprites["player/Man.png"];
    SpriteSheet playerDown = app.sprites["player/Man_down.png"];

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
