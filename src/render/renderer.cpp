// File: src/render/renderer.cpp
// Purpose: Frame rendering pipeline.

#include "core/app.h"

#include "core/config.h"
#include "math/iso_math.h"
#include "entities/renderable.h"
#include "assets/sprite_registry.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>
#include <ostream>
#include <iostream>

void render(App& app) {

    SDL_SetRenderDrawColor(app.renderer, 18, 18, 24, 255);
    SDL_RenderClear(app.renderer);

    const float cameraX = app.player->tileX;
    const float cameraY = app.player->tileY;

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

            SDL_RenderTexture(app.renderer, sprite_registry::get("Tile_5").texture, nullptr, &dstRect);
        }
    }

    std::vector<entity*> itemsToRender;
    for (auto& item : app.map.items) {
        itemsToRender.push_back(item);
    }
    itemsToRender.push_back(app.player);

    if (!itemsToRender.empty()) {
        std::sort(itemsToRender.begin(), itemsToRender.end(),
            [](const entity* a, const entity* b) {
                if (a->tileX < b->centerPoint.x) {
                    return (a->centerPoint.x + a->centerPoint.y) < (b->leftCorner.x + b->leftCorner.y);
                } else {
                    return (a->centerPoint.x + a->centerPoint.y) < (b->rightCorner.x + b->rightCorner.y);
                }
            }
        );

        for (auto* sprite : itemsToRender) {
            sprite->draw(cameraX, cameraY);
        }
    }

    if (DEBUG) {
        for (const auto& item : app.map.items) {
            if (item->collision != CollisionType::Solid) continue;

            float ix = item->tileX + 0.5f + item->hitboxTransform.x;
            float iy = item->tileY + 0.5f + item->hitboxTransform.y;
            float iw = item->footprintTiles.x * item->hitboxScalar.x;
            float ih = item->footprintTiles.y * item->hitboxScalar.y;

            auto S = [&](float wx, float wy) -> SDL_FPoint {
                SDL_FPoint p = worldToScreen(wx, wy, cameraX, cameraY);
                return { p.x + WINDOW_WIDTH / 2.0f, p.y + WINDOW_HEIGHT / 2.0f };
            };

            SDL_FPoint front = S(ix,      iy     );
            SDL_FPoint right = S(ix,      iy - ih);
            SDL_FPoint left  = S(ix - iw, iy     );
            SDL_FPoint top   = S(ix - iw, iy - ih);

            SDL_SetRenderDrawColor(sprite_registry::getRenderer(), 255, 0, 0, 255);
            SDL_RenderLine(sprite_registry::getRenderer(), top.x,   top.y,   right.x, right.y);
            SDL_RenderLine(sprite_registry::getRenderer(), right.x, right.y, front.x, front.y);
            SDL_RenderLine(sprite_registry::getRenderer(), front.x, front.y, left.x,  left.y );
            SDL_RenderLine(sprite_registry::getRenderer(), left.x,  left.y,  top.x,   top.y  );
        }

        float pw = app.player->footprintTiles.x * app.player->hitboxScalar.x;
        float ph = app.player->footprintTiles.y * app.player->hitboxScalar.y;
        float px = app.player->tileX + 0.5f + app.player->hitboxTransform.x;
        float py = app.player->tileY + 0.5f + app.player->hitboxTransform.y;
 
        auto SP = [&](float wx, float wy) -> SDL_FPoint {
            SDL_FPoint p = worldToScreen(wx, wy, cameraX, cameraY);
            return { p.x + WINDOW_WIDTH / 2.0f, p.y + WINDOW_HEIGHT / 2.0f };
        };

        SDL_FPoint pFront = SP(px,      py     );
        SDL_FPoint pRight = SP(px,      py - ph);
        SDL_FPoint pLeft  = SP(px - pw, py     );
        SDL_FPoint pTop   = SP(px - pw, py - ph);

        SDL_SetRenderDrawColor(sprite_registry::getRenderer(), 0, 255, 0, 255);
        SDL_RenderLine(sprite_registry::getRenderer(), pTop.x,   pTop.y,   pRight.x, pRight.y);
        SDL_RenderLine(sprite_registry::getRenderer(), pRight.x, pRight.y, pFront.x, pFront.y);
        SDL_RenderLine(sprite_registry::getRenderer(), pFront.x, pFront.y, pLeft.x,  pLeft.y );
        SDL_RenderLine(sprite_registry::getRenderer(), pLeft.x,  pLeft.y,  pTop.x,   pTop.y  );
    }

    /*
    // Choose the sprite sheet based on facing direction.
    const SpriteSheet* currentSheet = nullptr;
    SDL_FlipMode flip = SDL_FLIP_NONE;

    SpriteSheet playerUp = app.sprites["Man_up"];
    SpriteSheet playerSide = app.sprites["Man"];
    SpriteSheet playerDown = app.sprites["Man_down"];

    switch (app.player->facingDirection) {
        case FacingDirection::Up:
            currentSheet = &playerUp;
            break;

        case FacingDirection::Down:
            currentSheet = &playerDown;
            break;

        case FacingDirection::Side:
            currentSheet = &playerSide;
            flip = app.player->facingRight ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
            break;
    }

    if (currentSheet && currentSheet->texture) {
        // Set up the source frame and destination on-screen rect.
        SDL_FRect srcRect;
        srcRect.x = static_cast<float>(app.player->currentFrame * currentSheet->frameWidth);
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
    */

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
