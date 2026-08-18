#pragma once
#include <unordered_map>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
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

        static const std::vector<std::string>& getEnvironmentTileKeys() {
            static const std::vector<std::string> orderedKeys = buildEnvironmentTileKeys();
            return orderedKeys;
        }

        static SDL_Texture* getEnvironmentTileTexture(int tileType) {
            const auto& keys = getEnvironmentTileKeys();
            if (tileType < 0 || tileType >= static_cast<int>(keys.size())) {
                return nullptr;
            }

            try {
                return get(keys[static_cast<size_t>(tileType)]).texture;
            } catch (...) {
                return nullptr;
            }
        }

        static const std::string& getEnvironmentTileKey(int tileType) {
            const auto& keys = getEnvironmentTileKeys();
            static const std::string kEmpty;
            if (tileType < 0 || tileType >= static_cast<int>(keys.size())) {
                return kEmpty;
            }
            return keys[static_cast<size_t>(tileType)];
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

        static bool parseTileSuffixIndex(const std::string& key, int& indexOut) {
            const std::string prefix = "Tile_";
            if (key.rfind(prefix, 0) != 0 || key.size() <= prefix.size()) {
                return false;
            }

            const std::string digits = key.substr(prefix.size());
            for (char c : digits) {
                if (!std::isdigit(static_cast<unsigned char>(c))) {
                    return false;
                }
            }

            indexOut = std::stoi(digits);
            return true;
        }

        static std::vector<std::string> buildEnvironmentTileKeys() {
            std::vector<std::string> keys;
            keys.reserve(registry.size());

            for (const auto& [key, data] : registry) {
                if (data.spriteKey.rfind("environment/", 0) == 0) {
                    keys.push_back(key);
                }
            }

            std::sort(keys.begin(), keys.end(), [](const std::string& a, const std::string& b) {
                int aIndex = 0;
                int bIndex = 0;
                const bool aIsTile = parseTileSuffixIndex(a, aIndex);
                const bool bIsTile = parseTileSuffixIndex(b, bIndex);

                if (aIsTile && bIsTile) {
                    if (aIndex != bIndex) {
                        return aIndex < bIndex;
                    }
                    return a < b;
                }
                if (aIsTile != bIsTile) {
                    return aIsTile;
                }
                return a < b;
            });

            return keys;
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
