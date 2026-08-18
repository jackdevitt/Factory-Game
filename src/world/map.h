// File: src/world/map.h
// Purpose: Tile map container and item placement data.

#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "entities/entity.h"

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

    void clearItems() {
        for (auto e : items) {
            delete e;
        }
        items.clear();
    }

    ~Map() {
        clearItems();
    }
};
