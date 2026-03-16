// File: src/levels/tutorial_archipelago.cpp
// Purpose: Tutorial archipelago level configuration.

#include "levels/tutorial_archipelago.h"

#include "core/config.h"
#include "world/map.h"

#include <vector>

namespace {
struct Island {
    int col;
    int row;
    int radius;
};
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

    map.itemDefs.clear();
    map.items.clear();

    ItemDef rockSmall;
    rockSmall.id = "rock_small";
    rockSmall.spriteKey = "environment/objects/Rock1(1x1).png";
    rockSmall.frameCount = 1;
    rockSmall.drawOffsetPx = {0.0f, -8.0f};
    rockSmall.footprintTiles = {1.0f, 1.0f};
    rockSmall.collisionBoxTiles = {0.1f, 0.1f, 0.8f, 0.8f};
    rockSmall.collision = CollisionType::Solid;
    map.itemDefs.emplace(rockSmall.id, rockSmall);

    ItemDef rockAlt;
    rockAlt.id = "rock_alt";
    rockAlt.spriteKey = "environment/objects/Rock2(1x1).png";
    rockAlt.frameCount = 1;
    rockAlt.drawOffsetPx = {0.0f, -8.0f};
    rockAlt.footprintTiles = {1.0f, 1.0f};
    rockAlt.collisionBoxTiles = {0.1f, 0.1f, 0.8f, 0.8f};
    rockAlt.collision = CollisionType::Solid;
    map.itemDefs.emplace(rockAlt.id, rockAlt);

    ItemDef rockMoss;
    rockMoss.id = "rock_moss";
    rockMoss.spriteKey = "environment/objects/Rock3(1x1).png";
    rockMoss.frameCount = 1;
    rockMoss.drawOffsetPx = {0.0f, -8.0f};
    rockMoss.footprintTiles = {1.0f, 1.0f};
    rockMoss.collisionBoxTiles = {0.1f, 0.1f, 0.8f, 0.8f};
    rockMoss.collision = CollisionType::Solid;
    map.itemDefs.emplace(rockMoss.id, rockMoss);

    ItemDef barrierRockSmall = rockSmall;
    barrierRockSmall.id = "rock_small_barrier";
    barrierRockSmall.collisionBoxTiles = {0.0f, 0.0f, 1.0f, 1.0f};
    map.itemDefs.emplace(barrierRockSmall.id, barrierRockSmall);

    ItemDef barrierRockAlt = rockAlt;
    barrierRockAlt.id = "rock_alt_barrier";
    barrierRockAlt.collisionBoxTiles = {0.0f, 0.0f, 1.0f, 1.0f};
    map.itemDefs.emplace(barrierRockAlt.id, barrierRockAlt);

    ItemDef barrierRockMoss = rockMoss;
    barrierRockMoss.id = "rock_moss_barrier";
    barrierRockMoss.collisionBoxTiles = {0.0f, 0.0f, 1.0f, 1.0f};
    map.itemDefs.emplace(barrierRockMoss.id, barrierRockMoss);

    ItemDef palletHolder;
    palletHolder.id = "pallet_holder_1x2";
    palletHolder.spriteKey = "placeholders/1x2pHolder(1x2).png";
    palletHolder.frameCount = 1;
    palletHolder.drawOffsetPx = {0.0f, -10.0f};
    palletHolder.footprintTiles = {1.0f, 2.0f};
    palletHolder.collisionBoxTiles = {0.1f, 0.1f, 0.8f, 1.8f};
    palletHolder.collision = CollisionType::Solid;
    map.itemDefs.emplace(palletHolder.id, palletHolder);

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

    const char* ringRockIds[] = {"rock_small_barrier", "rock_alt_barrier", "rock_moss_barrier"};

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
            map.items.push_back({ringRockIds[rockIndex], col, row, 0});
        }
    }

    map.items.push_back({"rock_small", 3, 3, 0});
    map.items.push_back({"rock_alt", 5, 6, 0});
    map.items.push_back({"rock_moss", 10, 7, 0});
    map.items.push_back({"pallet_holder_1x2", 9, 5, 0});
    map.items.push_back({"rock_moss", 6, 14, 1});
}
