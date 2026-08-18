#pragma once
#include <unordered_map>
#include <string>
#include <memory>
#include <algorithm>
#include <cmath>
#include <SDL3/SDL.h>
#include "events/event_registry.h"
#include "entities/renderable.h"
#include "core/config.h"
#include "renderer/layer_manager.h"
#include "math/iso_math.h"

class input_system {
public:

    static void handleKey(SDL_Keycode key) {
        auto it = bindingsMap.find(key);
        if (it != bindingsMap.end()) {
            event_registry::invoke(it->second);
        }
    }

    static void handleMouseMotion(float mouseX, float mouseY) {
        layer_manager::activeLayer->handleMouseMotion(mouseX, mouseY);
    }

    static void handleMouseButton(Uint8 button, float mouseX, float mouseY) {
        layer_manager::activeLayer->handleMouseButton(button, mouseX, mouseY);
    }

    static void handleMovement(Player* player, float deltaTime) {
        const bool* keys = SDL_GetKeyboardState(nullptr);

        float dx = 0.0f, dy = 0.0f;

        if (keys[SDL_SCANCODE_W]) { dx -= 1.0f; dy -= 1.0f; }
        if (keys[SDL_SCANCODE_S]) { dx += 1.0f; dy += 1.0f; }
        if (keys[SDL_SCANCODE_A]) { dx -= 1.0f; dy += 1.0f; }
        if (keys[SDL_SCANCODE_D]) { dx += 1.0f; dy -= 1.0f; }

        if (dx != 0.0f || dy != 0.0f) {
            float len = std::sqrt(dx * dx + dy * dy);
            dx /= len;
            dy /= len;

            float newX = player->targetX + dx * PLAYER_SPEED * deltaTime;
            float newY = player->targetY + dy * PLAYER_SPEED * deltaTime;

            float pw = player->footprintTiles.x * player->hitboxScalar.x;
            float ph = player->footprintTiles.y * player->hitboxScalar.y;

            float minX = pw - 1.0f - player->hitboxTransform.x;
            float minY = ph - 1.0f - player->hitboxTransform.y;
            float maxX = MAP_COLS - 1.0f - player->hitboxTransform.x;
            float maxY = MAP_ROWS - 1.0f - player->hitboxTransform.y;

            newX = std::clamp(newX, minX, maxX);
            newY = std::clamp(newY, minY, maxY);

            if (!checkCollision(newX, newY, player, game_state::map.tiles, game_state::map.items)) {
                player->targetX = newX;
                player->targetY = newY;
            } else {
                if (!checkCollision(newX, player->targetY, player, game_state::map.tiles, game_state::map.items))
                    player->targetX = newX;
                if (!checkCollision(player->targetX, newY, player, game_state::map.tiles, game_state::map.items))
                    player->targetY = newY;
            }

            if (dx < 0 && dy < 0) player->anim->setAction("back");
            else if (dx > 0 && dy > 0) player->anim->setAction("front");
            else if (dx < 0 && dy > 0) player->anim->setAction("left");
            else if (dx > 0 && dy < 0) player->anim->setAction("right");
            else if (dx < 0) player->anim->setAction("back_left");
            else if (dx > 0) player->anim->setAction("front_right");
            else if (dy < 0) player->anim->setAction("back_right");
            else if (dy > 0) player->anim->setAction("front_left");

            player->anim->play = true;
        } else {
            player->anim->play = false;
        }
    }

    static inline void setBindings(std::unordered_map<SDL_Keycode, std::string> newBindings) {
        bindingsMap = newBindings;
    }

    static inline void defaultBindings() {
        bindingsMap = defaultBindingsMap;
    } 

private:
    static inline std::unordered_map<SDL_Keycode, std::string> bindingsMap = {
        {SDLK_E, "toggle_inventory"},
        {SDLK_ESCAPE, "toggle_pause"},
        {SDLK_B, "toggle_build"},
        {SDLK_T, "gimmie_iron"},
        {SDLK_Y, "take_ma_iron"},
        {SDLK_U, "gimmie_copper"}
    };

    static inline std::unordered_map<SDL_Keycode, std::string> defaultBindingsMap = {
        {SDLK_E, "toggle_inventory"},
        {SDLK_ESCAPE, "toggle_pause"},
        {SDLK_B, "toggle_build"},
        {SDLK_T, "gimmie_iron"},
        {SDLK_Y, "take_ma_iron"},
        {SDLK_U, "gimmie_copper"}
    };

    static bool checkTerrainCollision(float newX, float newY, Player* player, const std::vector<std::vector<int>>& tiles) {
        if (tiles.empty()) {
            return false;
        }

        float pw = player->footprintTiles.x * player->hitboxScalar.x;
        float ph = player->footprintTiles.y * player->hitboxScalar.y;
        float px = newX - pw + 0.5f + player->hitboxTransform.x;
        float py = newY - ph + 0.5f + player->hitboxTransform.y;

        constexpr float kEdgeEpsilon = 0.0001f;
        const int minCol = static_cast<int>(std::floor(px + 0.5f));
        const int maxCol = static_cast<int>(std::floor(px + pw - kEdgeEpsilon + 0.5f));
        const int minRow = static_cast<int>(std::floor(py + 0.5f));
        const int maxRow = static_cast<int>(std::floor(py + ph - kEdgeEpsilon + 0.5f));

        for (int row = minRow; row <= maxRow; ++row) {
            if (row < 0 || row >= static_cast<int>(tiles.size())) {
                return true;
            }

            const auto& rowTiles = tiles[static_cast<size_t>(row)];
            for (int col = minCol; col <= maxCol; ++col) {
                if (col < 0 || col >= static_cast<int>(rowTiles.size())) {
                    return true;
                }

                const int tileType = rowTiles[static_cast<size_t>(col)];
                if (tileType == VOID_TILE) {
                    return true;
                }

                // Missing sprite mappings should behave like map gaps for traversal.
                if (sprite_registry::getEnvironmentTileKey(tileType).empty()) {
                    return true;
                }
            }
        }

        return false;
    }

    static bool checkCollision(
        float newX,
        float newY,
        Player* player,
        const std::vector<std::vector<int>>& tiles,
        const std::vector<entity*>& items
    ) {
        if (checkTerrainCollision(newX, newY, player, tiles)) {
            return true;
        }

        float pw = player->footprintTiles.x * player->hitboxScalar.x;
        float ph = player->footprintTiles.y * player->hitboxScalar.y;
        float px = newX - pw + 0.5f + player->hitboxTransform.x;
        float py = newY - ph + 0.5f + player->hitboxTransform.y;

        for (const auto& item : items) {
            if (item->collision != CollisionType::Solid) continue;

            float iw = item->footprintTiles.x * item->hitboxScalar.x;
            float ih = item->footprintTiles.y * item->hitboxScalar.y;
            float ix = item->tileX - iw + 0.5f + item->hitboxTransform.x;
            float iy = item->tileY - ih + 0.5f + item->hitboxTransform.y;

            if (px < ix + iw &&
                px + pw > ix &&
                py < iy + ih &&
                py + ph > iy)
                return true;
        }
        return false;
    }
};
