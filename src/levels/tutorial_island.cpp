// File: src/levels/tutorial_island.cpp
// Purpose: Tutorial island level configuration.

#include "levels/tutorial_island.h"

#include "core/config.h"
#include "world/map.h"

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

    // Define shared item definitions used by terrain placements.
    map.itemDefs.clear();
    map.items.clear();

    ItemDef rockSmall;
    rockSmall.id = "rock_small";
    rockSmall.spriteKey = "environment/objects/Rock1(1x1).png";
    rockSmall.frameCount = 1;
    rockSmall.drawOffsetPx = {0.0f, 0.0f};
    rockSmall.footprintTiles = {1.0f, 1.0f};
    rockSmall.collisionBoxTiles = {0.1f, 0.1f, 0.8f, 0.8f};
    rockSmall.collision = CollisionType::Solid;
    map.itemDefs.emplace(rockSmall.id, rockSmall);

    ItemDef rockAlt;
    rockAlt.id = "rock_alt";
    rockAlt.spriteKey = "environment/objects/Rock2(1x1).png";
    rockAlt.frameCount = 1;
    rockAlt.drawOffsetPx = {0.0f, 0.0f};
    rockAlt.footprintTiles = {1.0f, 1.0f};
    rockAlt.collisionBoxTiles = {0.1f, 0.1f, 0.8f, 0.8f};
    rockAlt.collision = CollisionType::Solid;
    map.itemDefs.emplace(rockAlt.id, rockAlt);

    ItemDef palletHolder;
    palletHolder.id = "pallet_holder_1x2";
    palletHolder.spriteKey = "placeholders/1x2pHolder(1x2).png";
    palletHolder.frameCount = 1;
    palletHolder.drawOffsetPx = {0.0f, 0.0f};
    palletHolder.footprintTiles = {1.0f, 2.0f};
    palletHolder.collisionBoxTiles = {0.1f, 0.1f, 0.8f, 1.8f};
    palletHolder.collision = CollisionType::Solid;
    map.itemDefs.emplace(palletHolder.id, palletHolder);

    ItemDef testCube;
    testCube.id = "2x2TestCube";
    testCube.spriteKey = "placeholders/2x2TestCube.png";
    testCube.frameCount = 1;
    testCube.drawOffsetPx = {0.0f, 0.0f};
    testCube.footprintTiles = {2.0f, 2.0f};
    testCube.collisionBoxTiles = {0.1f, 0.1f, 1.8f, 1.8f};
    testCube.collision = CollisionType::Solid;
    map.itemDefs.emplace(testCube.id, testCube);

    // Place some sample items for the default terrain layout.
    map.items.push_back({"rock_small", 4, 4, 0});
    map.items.push_back({"rock_small", 7, 10, 1});
    map.items.push_back({"rock_alt", 12, 6, 0});
    map.items.push_back({"pallet_holder_1x2", 3, 14, 0});
    map.items.push_back({"2x2TestCube", 0, 1, 0});
}
