// File: src/render/renderer.cpp
// Purpose: Frame rendering pipeline.

#include "core/app.h"

#include "core/config.h"
#include "math/iso_math.h"
#include "entities/renderable.h"
#include "assets/sprite_registry.h"
#include "systems/map_creator_system.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <memory>
#include <vector>
#include <ostream>
#include <iostream>

#include <SDL3/SDL_image.h>

void render(App& app) {

    SDL_SetRenderDrawColor(app.renderer, 18, 18, 24, 255);
    SDL_RenderClear(app.renderer);

    const bool creatorMode = app.mapCreator.enabled;
    const float cameraX = creatorMode ? app.mapCreator.camera.x : app.player->tileX;
    const float cameraY = creatorMode ? app.mapCreator.camera.y : app.player->tileY;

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

    const int rowCount = static_cast<int>(app.map.tiles.size());
    for (int row = 0; row < rowCount; ++row) {
        const int colCount = static_cast<int>(app.map.tiles[static_cast<size_t>(row)].size());
        for (int col = 0; col < colCount; ++col) {
            SDL_FPoint screenPos = worldToScreen(
                static_cast<float>(col),
                static_cast<float>(row),
                cameraX,
                cameraY
            );

            const float centerX = std::round(screenPos.x + WINDOW_WIDTH / 2.0f);
            const float centerY = std::round(screenPos.y + WINDOW_HEIGHT / 2.0f);

            int tileType = app.map.tiles[row][col];
            if (tileType == VOID_TILE) {
                continue;
            }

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
            if (creatorMode) {
                SDL_Texture* texture = map_creator_system::getTextureForTileType(tileType);
                if (texture) {
                    SDL_RenderTexture(app.renderer, texture, nullptr, &dstRect);
                }
            } else {
                SDL_Texture* tileTexture = nullptr;

                if (tileType >= 0 && tileType < static_cast<int>(app.map.tilePalettePaths.size())) {
                    if (app.map.tilePaletteTextures.size() != app.map.tilePalettePaths.size()) {
                        app.map.clearTilePaletteTextures();
                        app.map.tilePaletteTextures.assign(app.map.tilePalettePaths.size(), nullptr);
                    }

                    SDL_Texture*& paletteTexture = app.map.tilePaletteTextures[static_cast<size_t>(tileType)];
                    if (!paletteTexture) {
                        const std::string& relativePath = app.map.tilePalettePaths[static_cast<size_t>(tileType)];
                        if (!relativePath.empty()) {
                            const std::string fullPath = "images/" + relativePath;
                            paletteTexture = IMG_LoadTexture(app.renderer, fullPath.c_str());
                            if (!paletteTexture) {
                                SDL_Log("Failed to load tile palette texture %s: %s", fullPath.c_str(), SDL_GetError());
                            }
                        }
                    }

                    tileTexture = paletteTexture;
                }

                if (!tileTexture) {
                    const std::string key = "Tile_" + std::to_string(tileType + 1);
                    try {
                        tileTexture = sprite_registry::get(key).texture;
                    } catch (const std::exception&) {
                        tileTexture = nullptr;
                    }
                }

                if (tileTexture) {
                    SDL_RenderTexture(app.renderer, tileTexture, nullptr, &dstRect);
                }
            }
        }
    }

    if (!creatorMode) {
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
    }

    if (DEBUG && !creatorMode) {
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

    if (!creatorMode) {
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
    } else {
        map_creator_system::renderOverlay(app);
    }

    // Present the frame.
    SDL_RenderPresent(app.renderer);
}
