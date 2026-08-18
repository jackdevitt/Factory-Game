// File: src/levels/map_creator_export.cpp
// Purpose: Debug level configuration for map_creator_export.txt.

#include "levels/map_creator_export.h"

#include "core/config.h"
#include "levels/map_text_io.h"
#include "levels/world_builder_items.h"
#include "world/map.h"

#include <SDL3/SDL.h>

#include <array>
#include <string>
#include <vector>

namespace {

void buildFallbackExportTiles(Map& map) {
    map.tiles.assign(MAP_ROWS, std::vector<int>(MAP_COLS, VOID_TILE));

    // Make fallback visible on-screen while clearly indicating the export load failed.
    for (int row = 0; row < MAP_ROWS; ++row) {
        for (int col = 0; col < MAP_COLS; ++col) {
            if (row == col || row + col == MAP_COLS - 1) {
                map.tiles[static_cast<size_t>(row)][static_cast<size_t>(col)] = 0;
            }
        }
    }
}

bool loadFirstAvailableExport(Map& map, std::string& loadedPathOut, std::string& errorOut) {
    const std::array<std::string, 2> candidatePaths = {
        MAP_CREATOR_EXPORT_FILE,
        std::string("output/") + MAP_CREATOR_EXPORT_FILE
    };

    for (const std::string& path : candidatePaths) {
        std::string pathError;
        if (map_text_io::loadTilesFromFile(path, MAP_ROWS, MAP_COLS, map.tiles, pathError)) {
            loadedPathOut = path;
            errorOut.clear();
            return true;
        }
        errorOut = pathError;
    }

    return false;
}

} // namespace

// Purpose: Populate a debug level from the latest exported map creator output.
void buildMapCreatorExport(Map& map) {
    map.levelId = "map_creator_export";
    map.playerSpawn = {MAP_COLS * 0.5f, MAP_ROWS * 0.5f};
    map.exitZoneStartCol = -1;
    map.exitZoneEndCol = -1;
    map.exitZoneStartRow = -1;
    map.exitZoneEndRow = -1;
    map.exitZoneColor = {255, 180, 60, 255};
    map.exitTargetLevelId.clear();
    map.items.clear();

    std::string loadedPath;
    std::string error;
    if (!loadFirstAvailableExport(map, loadedPath, error)) {
        SDL_Log("Failed to load %s debug level: %s", MAP_CREATOR_EXPORT_FILE, error.c_str());
        buildFallbackExportTiles(map);
        return;
    }

    SDL_Log("Loaded map creator export debug level from %s", loadedPath.c_str());
    world_builder_items::appendCollidableItemsFromTiles(map);
}
