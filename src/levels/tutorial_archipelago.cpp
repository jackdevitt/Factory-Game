// File: src/levels/tutorial_archipelago.cpp
// Purpose: Tutorial archipelago level configuration.

#include "levels/tutorial_archipelago.h"

#include "core/config.h"
#include "levels/map_text_io.h"
#include "world/map.h"
#include "entities/entity.h"

#include <SDL3/SDL.h>
#include <string>
#include <vector>

namespace {
struct Island {
    int col;
    int row;
    int radius;
};

void buildFallbackArchipelagoTiles(Map& map) {
    map.clearTilePalette();
    map.tiles.clear();
    map.tiles.resize(MAP_ROWS, std::vector<int>(MAP_COLS, 2));

    const Island islands[] = {
        {4, 4, 4},
        {10, 6, 5},
        {15, 13, 4},
        {6, 15, 3}
    };

    for (int row = 0; row < MAP_ROWS; ++row) {
        for (int col = 0; col < MAP_COLS; ++col) {
            int tileType = 2;
            for (const Island& island : islands) {
                const int dx = col - island.col;
                const int dy = row - island.row;
                const int dist2 = dx * dx + dy * dy;
                const int radius2 = island.radius * island.radius;
                const int innerRadius = island.radius - 1;
                const int innerRadius2 = innerRadius * innerRadius;

                if (dist2 <= radius2) {
                    tileType = 0;
                }
                if (innerRadius > 0 && dist2 <= innerRadius2) {
                    tileType = 1;
                }
            }

            map.tiles[row][col] = tileType;
        }
    }
}
}

// Purpose: Populate the tutorial archipelago level data.
void buildTutorialArchipelago(Map& map) {
    map.levelId = "tutorial_archipelago";
    map.playerSpawn = {2.0f, 2.0f};
    map.exitZoneStartCol = 0;
    map.exitZoneEndCol = 2;
    map.exitZoneStartRow = -1;
    map.exitZoneEndRow = -1;
    map.exitZoneColor = {60, 170, 90, 255};
    map.exitTargetLevelId = "tutorial_island";
    map.items.clear();

    std::string error;
    if (!map_text_io::loadDenseTilesFromFile("src/maps/tutorial_archipelago.txt", MAP_ROWS, MAP_COLS, map.tiles, error)) {
        SDL_Log("Failed to load src/maps/tutorial_archipelago.txt dense tiles: %s", error.c_str());
        buildFallbackArchipelagoTiles(map);
    } else {
        std::vector<std::string> palettePaths;
        std::string paletteError;
        if (map_text_io::loadTilePaletteFromFile("src/maps/tutorial_archipelago.txt", palettePaths, paletteError)) {
            map.setTilePalettePaths(palettePaths);
        } else {
            map.clearTilePalette();
        }
    }

    auto isExitZoneTile = [&](int row, int col) {
        const bool hasRowExitZone = map.exitZoneStartRow >= 0 &&
            map.exitZoneEndRow >= map.exitZoneStartRow;
        const bool hasColExitZone = map.exitZoneStartCol >= 0 &&
            map.exitZoneEndCol >= map.exitZoneStartCol;

        if (hasRowExitZone) {
            return row >= map.exitZoneStartRow && row <= map.exitZoneEndRow;
        }
        if (hasColExitZone) {
            return col >= map.exitZoneStartCol && col <= map.exitZoneEndCol;
        }

        return false;
    };

    const char* ringRockIds[] = {"Rock_1", "Rock_2", "Rock_3"};

    for (int row = 0; row < MAP_ROWS; ++row) {
        for (int col = 0; col < MAP_COLS; ++col) {
            if (map.tiles[row][col] != 2) {
                continue;
            }

            bool nearLand = false;
            for (int offsetY = -1; offsetY <= 1 && !nearLand; ++offsetY) {
                for (int offsetX = -1; offsetX <= 1; ++offsetX) {
                    if (offsetX == 0 && offsetY == 0) {
                        continue;
                    }
                    const int checkRow = row + offsetY;
                    const int checkCol = col + offsetX;
                    if (checkRow < 0 || checkRow >= MAP_ROWS || checkCol < 0 || checkCol >= MAP_COLS) {
                        continue;
                    }
                    if (map.tiles[checkRow][checkCol] != 2) {
                        nearLand = true;
                        break;
                    }
                }
            }

            if (!nearLand || isExitZoneTile(row, col)) {
                continue;
            }

            const int rockIndex = (row * 11 + col * 7) % 3;
            map.items.push_back(new entity("Rock " + (rockIndex + 1), col, row));
        }
    }

    map.items.push_back(new entity("Rock_1", {3, 3}));
    map.items.push_back(new entity("Rock_2", {5, 6}));
    map.items.push_back(new entity("Rock_3", {10, 7}));
    map.items.push_back(new entity("Placeholder_1x2", {9, 5}));
    map.items.push_back(new entity("Rock_3", {6, 14}));
}
