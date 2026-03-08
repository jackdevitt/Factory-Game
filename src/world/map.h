// File: src/world/map.h
// Purpose: Tile map container and generation entry point.

#pragma once

#include <vector>

struct Map {
    std::vector<std::vector<int>> tiles;
};

// Purpose: Build the default tile map layout.
// Params: map - map container to populate.
void createMap(Map& map);
