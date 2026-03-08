// File: src/world/map.cpp
// Purpose: Tile map generation logic.

#include "world/map.h"

#include "core/config.h"

// Purpose: Build the default tile map layout.
// Params: map - map container to populate.
void createMap(Map& map) {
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
}
