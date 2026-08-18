#include "core/game_state.h"

#include "core/config.h"
#include "math/iso_math.h"
#include "entities/renderable.h"
#include "assets/sprite/sprite_registry.h"
#include "layer.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>
#include <ostream>
#include <iostream>

struct MainLayer : Layer {
    MainLayer() {
        order = 0;
    }
    void render() override {

        SDL_SetRenderDrawColor(game_state::renderer, 18, 18, 24, 255);
        SDL_RenderClear(game_state::renderer);

        // Creator mode needs a free camera instead of the player-follow camera.
        const bool useCreatorCamera = game_state::mapCreator.enabled;
        const float cameraX = useCreatorCamera ? game_state::mapCreator.camera.x : game_state::player->tileX;
        const float cameraY = useCreatorCamera ? game_state::mapCreator.camera.y : game_state::player->tileY;

        const bool hasRowExitZone = game_state::map.exitZoneStartRow >= 0 &&
            game_state::map.exitZoneEndRow >= game_state::map.exitZoneStartRow;
        const bool hasColExitZone = game_state::map.exitZoneStartCol >= 0;
        const bool hasExitZone = !game_state::map.exitTargetLevelId.empty() && (hasRowExitZone || hasColExitZone);
        const bool useRowExitZone = hasRowExitZone;
        const int exitEndCol = (game_state::map.exitZoneEndCol >= game_state::map.exitZoneStartCol)
            ? game_state::map.exitZoneEndCol
            : MAP_COLS - 1;
        const int exitEndRow = (game_state::map.exitZoneEndRow >= game_state::map.exitZoneStartRow)
            ? game_state::map.exitZoneEndRow
            : MAP_ROWS - 1;

        const int rowCount = static_cast<int>(game_state::map.tiles.size());
        for (int row = 0; row < rowCount; ++row) {
            const auto& rowTiles = game_state::map.tiles[static_cast<size_t>(row)];
            const int colCount = static_cast<int>(rowTiles.size());

            for (int col = 0; col < colCount; ++col) {
                SDL_FPoint screenPos = worldToScreen(
                    static_cast<float>(col),
                    static_cast<float>(row),
                    cameraX,
                    cameraY
                );

                const float centerX = std::round(screenPos.x + WINDOW_WIDTH / 2.0f);
                const float centerY = std::round(screenPos.y + WINDOW_HEIGHT / 2.0f);

                const int tileType = rowTiles[static_cast<size_t>(col)];
                bool isExitTile = false;
                if (hasExitZone) {
                    if (useRowExitZone) {
                        isExitTile = row >= game_state::map.exitZoneStartRow && row <= exitEndRow;
                    } else if (hasColExitZone) {
                        isExitTile = col >= game_state::map.exitZoneStartCol && col <= exitEndCol;
                    }
                }

                SDL_FRect dstRect = {
                    centerX - TILE_WIDTH / 2.0f,
                    centerY - TILE_HEIGHT / 2.0f,
                    static_cast<float>(TILE_WIDTH),
                    static_cast<float>(TILE_HEIGHT)
                };

                if (tileType == VOID_TILE) {
                    continue;
                }

                SDL_Texture* tileTexture = sprite_registry::getEnvironmentTileTexture(tileType);
                if (!tileTexture) {
                    continue;
                }

                SDL_RenderTexture(game_state::renderer, tileTexture, nullptr, &dstRect);
            }
        }

        std::vector<entity*> itemsToRender;
        for (auto& item : game_state::map.items) {
            itemsToRender.push_back(item);
        }
        if (!useCreatorCamera) {
            itemsToRender.push_back(game_state::player);
        }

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
            for (const auto& item : game_state::map.items) {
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

            float pw = game_state::player->footprintTiles.x * game_state::player->hitboxScalar.x;
            float ph = game_state::player->footprintTiles.y * game_state::player->hitboxScalar.y;
            float px = game_state::player->tileX + 0.5f + game_state::player->hitboxTransform.x;
            float py = game_state::player->tileY + 0.5f + game_state::player->hitboxTransform.y;
    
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

        if (!useCreatorCamera) {
            float fadeAlpha = 0.0f;
            if (game_state::transition.phase == LevelTransitionPhase::FadeOut && game_state::transition.duration > 0.0f) {
                fadeAlpha = game_state::transition.timer / game_state::transition.duration;
            } else if (game_state::transition.phase == LevelTransitionPhase::FadeIn && game_state::transition.duration > 0.0f) {
                fadeAlpha = 1.0f - (game_state::transition.timer / game_state::transition.duration);
            }
            fadeAlpha = std::clamp(fadeAlpha, 0.0f, 1.0f);

            if (fadeAlpha > 0.0f) {
                SDL_SetRenderDrawBlendMode(game_state::renderer, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(game_state::renderer, 0, 0, 0, static_cast<Uint8>(fadeAlpha * 255.0f));

                SDL_FRect screenRect = {0.0f, 0.0f, static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)};
                SDL_RenderFillRect(game_state::renderer, &screenRect);

                SDL_SetRenderDrawBlendMode(game_state::renderer, SDL_BLENDMODE_NONE);
            }
        }
    }
};
