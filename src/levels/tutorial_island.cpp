// File: src/levels/tutorial_island.cpp
// Purpose: Tutorial island level configuration.

#include "levels/tutorial_island.h"

#include "core/config.h"
#include "levels/map_text_io.h"
#include "world/map.h"
#include "entities/entity.h"

#include <SDL3/SDL.h>
#include <string>

namespace {
void buildFallbackIslandTiles(Map& map) {
    map.clearTilePalette();
    map.tiles.resize(MAP_ROWS, std::vector<int>(MAP_COLS, 0));

    for (int row = 0; row < MAP_ROWS; ++row) {
        for (int col = 0; col < MAP_COLS; ++col) {
            if ((row + col) % 7 == 0) {
                map.tiles[row][col] = 2;
            } else if ((row + col) % 11 == 0) {
                map.tiles[row][col] = 3;
            } else {
                map.tiles[row][col] = 1;
            }
        }
    }
}
}

// Purpose: Populate the tutorial island level data.
void buildTutorialIsland(Map& map) {
    map.levelId = "tutorial_island";
    map.playerSpawn = {6.0f, 10.0f};
    map.exitZoneStartCol = MAP_COLS - 3;
    map.exitZoneEndCol = MAP_COLS - 1;
    map.exitZoneStartRow = -1;
    map.exitZoneEndRow = -1;
    map.exitZoneColor = {60, 170, 90, 255};
    map.exitTargetLevelId = "tutorial_archipelago";
    map.items.clear();

    std::string error;
    if (!map_text_io::loadDenseTilesFromFile("src/maps/tutorial_island.txt", MAP_ROWS, MAP_COLS, map.tiles, error)) {
        SDL_Log("Failed to load src/maps/tutorial_island.txt dense tiles: %s", error.c_str());
        buildFallbackIslandTiles(map);
    } else {
        std::vector<std::string> palettePaths;
        std::string paletteError;
        if (map_text_io::loadTilePaletteFromFile("src/maps/tutorial_island.txt", palettePaths, paletteError)) {
            map.setTilePalettePaths(palettePaths);
        } else {
            map.clearTilePalette();
        }
    }

    // // Place some sample items for the default terrain layout.
    // map.items.push_back(new entity("Rock_1", {4, 4}));
    // map.items.push_back(new entity("Rock_2", {7, 10}));
    // map.items.push_back(new entity("Rock_2", {12, 6}));
    // map.items.push_back(new entity("Placeholder_1x2", {2, 2}));
    // map.items.push_back(new entity("Placeholder_2x2", {10, 10}));
    // map.items.push_back(new entity("Placeholder_2x2", {7, 8}));
}
