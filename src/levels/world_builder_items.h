// File: src/levels/world_builder_items.h
// Purpose: Convert world-builder painted collidable sprites into runtime entities.

#pragma once

#include "assets/sprite/collision_type.h"
#include "assets/sprite/sprite_registry.h"
#include "core/config.h"
#include "world/map.h"

namespace world_builder_items {

inline void appendCollidableItemsFromTiles(Map& map) {
    const int rowCount = static_cast<int>(map.tiles.size());
    for (int row = 0; row < rowCount; ++row) {
        const auto& rowTiles = map.tiles[static_cast<size_t>(row)];
        const int colCount = static_cast<int>(rowTiles.size());

        for (int col = 0; col < colCount; ++col) {
            const int tileType = rowTiles[static_cast<size_t>(col)];
            if (tileType == VOID_TILE) {
                continue;
            }

            const std::string& spriteKey = sprite_registry::getEnvironmentTileKey(tileType);
            if (spriteKey.empty()) {
                continue;
            }

            const SpriteData& sprite = sprite_registry::get(spriteKey);
            if (sprite.collision == CollisionType::None) {
                continue;
            }

            map.items.push_back(new entity(
                spriteKey,
                {static_cast<float>(col), static_cast<float>(row)}
            ));
        }
    }
}

} // namespace world_builder_items
