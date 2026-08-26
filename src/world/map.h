// File: src/world/map.h
// Purpose: Tile map container and item placement data.

#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include <cstdint>

#include "entities/entity.h"

class Machine;
class Conveyor;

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
    std::vector<entity*> items;

    std::unordered_map<int64_t, entity*> tileIndex;

    static int64_t packTile(int x, int y) {
        return (static_cast<int64_t>(x) << 32) | static_cast<uint32_t>(y);
    }

    entity* getEntityAt(int tx, int ty) const {
        auto it = tileIndex.find(packTile(tx, ty));
        return it != tileIndex.end() ? it->second : nullptr;
    }

    void registerEntityTiles(entity* e) {
        int sx = static_cast<int>(e->tileX), sy = static_cast<int>(e->tileY);
        int w = static_cast<int>(e->footprintTiles.x), h = static_cast<int>(e->footprintTiles.y);
        for (int x = sx; x < sx + w; ++x)
            for (int y = sy; y < sy + h; ++y)
                tileIndex[packTile(x, y)] = e;
    }

    void unregisterEntityTiles(entity* e) {
        int sx = static_cast<int>(e->tileX), sy = static_cast<int>(e->tileY);
        int w = static_cast<int>(e->footprintTiles.x), h = static_cast<int>(e->footprintTiles.y);
        for (int x = sx; x < sx + w; ++x)
            for (int y = sy; y < sy + h; ++y)
                tileIndex.erase(packTile(x, y));
    }

    void registerItem(entity* e);
    void unregisterItem(entity* e);

    ~Map() {
        for (auto e : items) {
            delete e;
        }
        items.clear();
    }
};  