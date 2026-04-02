// File: src/systems/movement_system.cpp
// Purpose: Convert input vectors into world movement.

#include "core/app.h"

#include "core/config.h"
#include <algorithm>
#include <cmath>

namespace {
float distanceSquaredToRect(float worldX, float worldY, float minX, float minY, float maxX, float maxY) {
    const float closestX = std::max(minX, std::min(worldX, maxX));
    const float closestY = std::max(minY, std::min(worldY, maxY));
    const float dx = worldX - closestX;
    const float dy = worldY - closestY;
    return dx * dx + dy * dy;
}

bool isBlockedByItem(const Map& map, float worldX, float worldY, float currentX, float currentY) {
    /*constexpr float kPlayerCollisionRadiusTiles = 0.2f;
    const float radiusSquared = kPlayerCollisionRadiusTiles * kPlayerCollisionRadiusTiles;
    for (const auto& item : map.items) {
        auto defIt = map.itemDefs.find(item.defId);
        if (defIt == map.itemDefs.end()) {
            continue;
        }
        const ItemDef& def = defIt->second;
        if (def.collision != CollisionType::Solid) {
            continue;
        }

        const float minX = static_cast<float>(item.tileX) + def.collisionBoxTiles.x;
        const float minY = static_cast<float>(item.tileY) + def.collisionBoxTiles.y;
        const float maxX = minX + def.collisionBoxTiles.w;
        const float maxY = minY + def.collisionBoxTiles.h;

        const float targetDist2 = distanceSquaredToRect(worldX, worldY, minX, minY, maxX, maxY);
        if (targetDist2 <= radiusSquared) {
            const float currentDist2 = distanceSquaredToRect(currentX, currentY, minX, minY, maxX, maxY);
            if (currentDist2 > radiusSquared || targetDist2 <= currentDist2) {
                return true;
            }
        }
    }
    */
    return false;
}
}

// Purpose: Apply movement based on screen-space input.
// Params: app - app state to update; deltaTime - frame delta in seconds;
//         screenMoveX/screenMoveY - normalized screen-space movement.
void applyMovement(App& app, float deltaTime, float screenMoveX, float screenMoveY) {
    // Convert screen-space input into isometric world axes.
    float worldMoveX = screenMoveX + screenMoveY;
    float worldMoveY = screenMoveY - screenMoveX;

    float worldLength = std::sqrt(worldMoveX * worldMoveX + worldMoveY * worldMoveY);
    if (worldLength > 0.0f) {
        // Normalize world movement so diagonals aren't faster.
        worldMoveX /= worldLength;
        worldMoveY /= worldLength;
    }

    // Apply movement scaled by speed and tile size.
    float moveAmount = PLAYER_SPEED * deltaTime / TILE_WIDTH;
    float targetX = app.player.worldX + worldMoveX * moveAmount;
    float targetY = app.player.worldY + worldMoveY * moveAmount;

    if (!isBlockedByItem(app.map, targetX, targetY, app.player.worldX, app.player.worldY)) {
        app.player.worldX = targetX;
        app.player.worldY = targetY;
        return;
    }

    // Allow sliding along obstacles by resolving one axis at a time.
    if (!isBlockedByItem(app.map, targetX, app.player.worldY, app.player.worldX, app.player.worldY)) {
        app.player.worldX = targetX;
    }
    if (!isBlockedByItem(app.map, app.player.worldX, targetY, app.player.worldX, app.player.worldY)) {
        app.player.worldY = targetY;
    }
}
