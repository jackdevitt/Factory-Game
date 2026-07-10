// File: src/levels/tutorial_island.cpp
// Purpose: Tutorial island level configuration.

#include "levels/tutorial_island.h"

#include "core/config.h"
#include "world/map.h"
#include "entities/entity.h"

// Purpose: Populate the tutorial island level data.
void buildTutorialIsland(Map& map) {
    map.levelId = "tutorial_island";
    map.playerSpawn = {5.0f, 5.0f};
    map.exitZoneStartCol = MAP_COLS - 3;
    map.exitZoneEndCol = MAP_COLS - 1;
    map.exitZoneStartRow = -1;
    map.exitZoneEndRow = -1;
    map.exitZoneColor = {60, 170, 90, 255};
    map.exitTargetLevelId = "tutorial_archipelago";
    map.items.clear();

    // Allocate and fill the map grid with default tiles.
    map.tiles.resize(MAP_ROWS, std::vector<int>(MAP_COLS, 0));

    for (int row = 0; row < MAP_ROWS; ++row) {
        for (int col = 0; col < MAP_COLS; ++col) {
            // Simple pattern to vary tile types.
            if ((row + col) % 7 == 0) {
                map.tiles[row][col] = 1;
            } else if ((row + col) % 11 == 0) {
                map.tiles[row][col] = 2;
            } else {
                map.tiles[row][col] = 0;
            }
        }
    }

    // Place some sample items for the default terrain layout.
    map.items.push_back(new entity("Rock_1", {4, 4}));
    map.items.push_back(new entity("Rock_2", {7, 10}));
    map.items.push_back(new entity("Rock_2", {12, 6}));
    map.items.push_back(new entity("Placeholder_1x2", {2, 2}));
    map.items.push_back(new entity("Placeholder_2x2", {10, 10}));
    map.items.push_back(new entity("Placeholder_2x2", {7, 8}));
    map.items.push_back(new entity("Placeholder_Building", {15, 15}));
}
