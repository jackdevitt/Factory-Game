#pragma once
#include <unordered_map>
#include <string>
#include <SDL3/SDL_image.h>
#include "collision_type.h"
#include "sprite_data.h"

#include <ostream>
#include <iostream>

class sprite_registry {
    public:
        static const SpriteData& get(const std::string& key) {
            return registry.at(key);
        }

        static bool has(const std::string& key) {
            return registry.find(key) != registry.end();
        }

        static void setRenderer(SDL_Renderer* r) {
            renderer = r;
        }

        static SDL_Renderer* getRenderer() {
            return renderer;
        }

        static bool loadAssets() {
            for (auto& [key, data] : registry) {
                if (!loadSpriteSheet(data)) {
                    return false;
                }
            }
            return true;
        }

        static void unloadAssets() {
            for (auto& [key, data] : registry) {
                destroySpriteSheet(data);
            }
        }


    private:

        static inline SDL_Renderer* renderer = nullptr;

        static bool loadSpriteSheet(SpriteData& data) {
            data.texture = IMG_LoadTexture(renderer, ("assets/images/" + data.spriteKey).c_str());
            if (!data.texture) {
                SDL_Log("Failed to load texture %s: %s", data.spriteKey.c_str(), SDL_GetError());
                return false;
            }
            return true;
        }

        static void destroySpriteSheet(SpriteData& data) {
            if (data.texture) {
                SDL_DestroyTexture(data.texture);
                data.texture = nullptr;
            }
        }

        static inline std::unordered_map<std::string, SpriteData> registry = {

            // PLAYER
            {"Player", {"player/mrPlaceholder.png", 64, 90, {2.0f, -10.0f}, {1.0f, 1.0f}, {0.1f, 0.1f, 0.8f, 0.8f}, CollisionType::None, {0.60f, 0.60f}, {0.0f, 0.0f}, 80.0f}},

            // ROCKS
            {"Rock_1", {"environment/objects/Rock1(1x1).png", 64, 48, {0.0f, 0.0f}, {1.0f, 1.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid}},
            {"Rock_2", {"environment/objects/Rock2(1x1).png", 64, 50, {0.0f, 0.0f}, {1.0f, 1.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid}},
            {"Rock_3", {"environment/objects/Rock3(1x1).png", 64, 35, {0.0f, 0.0f}, {1.0f, 1.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid}},

            // TILES
            {"Tile_1", {"environment/tiles/tile1.png", 64, 37, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None}},
            {"Tile_2", {"environment/tiles/tile2.png", 64, 33, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None}},
            {"Tile_3", {"environment/tiles/tile3.png", 64, 33, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None}},
            {"Tile_4", {"environment/tiles/tile4.png", 64, 33, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None}},
            {"Tile_5", {"environment/tiles/tile5.png", 64, 33, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None}},
            {"Tile_6", {"environment/tiles/tile6.png", 64, 33, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None}},

            // PLACEHOLDERS
            {"Placeholder_1x2", {"placeholders/1x2pHolder(1x2).png", 96, 122, {18.0f, 0.5f}, {1.0f, 2.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid}},
            {"Placeholder_2x2", {"placeholders/2x2TestCube.png", 128, 102, {0.0f, 0.0f}, {2.0f, 2.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid}},
            {"Placeholder_Building", {"placeholders/rotator.png", 128, 102, {0.0f, 0.0f}, {2.0f, 2.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid}},
            {"Placeholder_Machine", {"placeholders/1x2pMachine.png", 128, 128, {0.0f, 0.0f}, {1.0f, 2.0f}, {0.1f, 0.1f, 0.9f, 0.9f}, CollisionType::Solid}},

            //UI
            {"iron", {"items/iron.png", 95, 95, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None}},
            {"copper", {"items/copper.png", 95, 95, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, CollisionType::None}},
        };
};