#include "core/game_state.h"

#include "core/config.h"
#include "math/iso_math.h"
#include "entities/renderable.h"
#include "entities/buildings/machines/machine.h"
#include "assets/sprite/sprite_registry.h"
#include "layer.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>
#include <ostream>
#include <iostream>

struct MainLayer : Layer {
    MainLayer() {
        order = 0;
    }

    std::function<void(Machine*)> onMachineSelected;
    float mouseX = -1.0f;
    float mouseY = -1.0f;
    bool isFocused = true;

    void onFocusGained(float mouseX, float mouseY) override {
        isFocused = true;
        this->mouseX = mouseX;
        this->mouseY = mouseY;
    }

    void onFocusLost() override {
        isFocused = false;
    }

    void render() override {

        SDL_SetRenderDrawColor(game_state::renderer, 18, 18, 24, 255);
        SDL_RenderClear(game_state::renderer);

        const float cameraX = game_state::player->tileX;
        const float cameraY = game_state::player->tileY;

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

                int tileType = game_state::map.tiles[row][col];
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

                SDL_RenderTexture(game_state::renderer, sprite_registry::get("Tile_4").texture, nullptr, &dstRect);
            }
        }

        Machine* hoveredMachine = nullptr;
        if (isFocused) {
            hoveredMachine = findHoveredMachine(mouseX, mouseY, cameraX, cameraY);
        }

        std::vector<entity*> itemsToRender;
        for (auto& item : game_state::map.items) {
            itemsToRender.push_back(item);
        }
        itemsToRender.push_back(game_state::player);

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
                if (sprite == hoveredMachine) {
                    drawFootprintOutline(hoveredMachine, cameraX, cameraY);
                }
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

    void handleMouseButton(Uint8 button, float mouseX, float mouseY) override {
        if (button != SDL_BUTTON_LEFT) return;

        const float cameraX = game_state::player->tileX;
        const float cameraY = game_state::player->tileY;

        Machine* clicked = findHoveredMachine(mouseX, mouseY, cameraX, cameraY);
        if (clicked && onMachineSelected) {
            onMachineSelected(clicked);
        }
    }

    void handleMouseMotion(float mouseX, float mouseY) override {
        this->mouseX = mouseX;
        this->mouseY = mouseY;
    }

private:
    Machine* findHoveredMachine(float mouseX, float mouseY, float camX, float camY) const {
        SDL_FPoint tile = screenToWorld(mouseX, mouseY, camX, camY);

        for (entity* item : game_state::map.items) {
            Machine* machine = dynamic_cast<Machine*>(item);
            if (!machine) continue;

            SDL_FRect box = footprintBox(machine);
            if (tile.x >= box.x && tile.x <= box.x + box.w &&
                tile.y >= box.y && tile.y <= box.y + box.h) {
                return machine;
            }
        }
        return nullptr;
    }

    static SDL_FRect footprintBox(const entity* e) {
        float ix = e->tileX + 0.5f + e->hitboxTransform.x;
        float iy = e->tileY + 0.5f + e->hitboxTransform.y;
        float iw = e->footprintTiles.x * e->hitboxScalar.x;
        float ih = e->footprintTiles.y * e->hitboxScalar.y;
        return { ix - iw, iy - ih, iw, ih };
    }

    void drawFootprintOutline(const entity* e, float camX, float camY) const {
        if (e == nullptr) return;
        SDL_Renderer* r = game_state::renderer;
        SDL_FRect box = footprintBox(e);

        auto toScreen = [&](float wx, float wy) -> SDL_FPoint {
            SDL_FPoint p = worldToScreen(wx, wy, camX, camY);
            return { p.x + WINDOW_WIDTH / 2.0f, p.y + WINDOW_HEIGHT / 2.0f };
        };

        SDL_FPoint top   = toScreen(box.x,         box.y);
        SDL_FPoint right = toScreen(box.x + box.w, box.y);
        SDL_FPoint front = toScreen(box.x + box.w, box.y + box.h);
        SDL_FPoint left  = toScreen(box.x,         box.y + box.h);

        SDL_Color outlineColor = { 140, 180, 255, 255 };

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        drawThickLine(r, right, front, kOutlineThickness, outlineColor);
        drawThickLine(r, front, left,  kOutlineThickness, outlineColor);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    }

    static constexpr float kOutlineThickness = 2.5f;

    static void drawThickLine(SDL_Renderer* r, SDL_FPoint a, SDL_FPoint b,
                               float thickness, SDL_Color color) {
        float dx = b.x - a.x;
        float dy = b.y - a.y;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.0001f) return;

        float nx = -dy / len * (thickness / 2.0f);
        float ny =  dx / len * (thickness / 2.0f);

        SDL_FColor c = {
            color.r / 255.0f, color.g / 255.0f,
            color.b / 255.0f, color.a / 255.0f
        };

        SDL_Vertex verts[4] = {
            { { a.x + nx, a.y + ny }, c, { 0, 0 } },
            { { a.x - nx, a.y - ny }, c, { 0, 0 } },
            { { b.x - nx, b.y - ny }, c, { 0, 0 } },
            { { b.x + nx, b.y + ny }, c, { 0, 0 } },
        };
        int indices[6] = { 0, 1, 2, 0, 2, 3 };

        SDL_RenderGeometry(r, nullptr, verts, 4, indices, 6);
    }
};