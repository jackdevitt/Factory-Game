// File: src/world/map.h
// Purpose: Tile map container and item placement data.

#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <unordered_map>
#include <vector>

enum class CollisionType {
    None,
    Solid,
    Trigger
};

struct ItemDef {
    std::string id;
    std::string spriteKey;
    int frameCount = 1;
    SDL_FPoint drawOffsetPx = {0.0f, 0.0f};
    SDL_FPoint footprintTiles = {1.0f, 1.0f};
    SDL_FRect collisionBoxTiles = {0.0f, 0.0f, 0.0f, 0.0f};
    CollisionType collision = CollisionType::None;
};

struct ItemInstance {
    std::string defId;
    int tileX = 0;
    int tileY = 0;
    int variant = 0;
};

struct Map {
    std::string levelId;
    SDL_FPoint playerSpawn = {5.0f, 5.0f};
    int exitZoneStartCol = -1;
    int exitZoneEndCol = -1;
    int exitZoneStartRow = -1;
    int exitZoneEndRow = -1;
    SDL_Color exitZoneColor = {0, 0, 0, 255};
    std::string exitTargetLevelId;

    std::vector<std::vector<int>> tiles;
    std::unordered_map<std::string, ItemDef> itemDefs;
    std::vector<ItemInstance> items;
};
