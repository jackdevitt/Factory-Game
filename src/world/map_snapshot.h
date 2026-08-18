// File: src/world/map_snapshot.h
// Purpose: Safe snapshot/restore helpers for Map-owned entities and inventories.

#pragma once

#include "entities/buildings/building.h"
#include "entities/buildings/building_registry.h"
#include "entities/buildings/machines/machine.h"
#include "items/item_registry.h"
#include "math/coordinate.h"
#include "systems/inventory_system.h"
#include "world/map.h"

#include <SDL3/SDL.h>

#include <optional>
#include <string>
#include <vector>

namespace map_snapshot {

struct ItemStackSnapshot {
    std::string id;
    int quantity = 0;
};

struct InventorySnapshot {
    int capacity = 0;
    std::vector<std::optional<ItemStackSnapshot>> slots;
};

enum class EntityKind {
    Basic,
    Building,
    Machine
};

struct EntitySnapshot {
    EntityKind kind = EntityKind::Basic;
    std::string entityId;
    float tileX = 0.0f;
    float tileY = 0.0f;
    int frameIndex = 0;
    int animationKey = 0;

    int orientation = 0;

    InventorySnapshot inputInventory;
    InventorySnapshot outputInventory;
    float workloadApplied = 0.0f;
    int activeRecipeIndex = -1;
    bool isPowered = false;
    bool isStalled = false;
    float batteryCharge = 0.0f;
};

struct MapSnapshot {
    std::string levelId;
    SDL_FPoint playerSpawn = {0.0f, 0.0f};
    int exitZoneStartCol = -1;
    int exitZoneEndCol = -1;
    int exitZoneStartRow = -1;
    int exitZoneEndRow = -1;
    SDL_Color exitZoneColor = {0, 0, 0, 255};
    std::string exitTargetLevelId;
    std::vector<std::vector<int>> tiles;
    std::vector<EntitySnapshot> items;
};

inline InventorySnapshot captureInventory(const Inventory& inventory) {
    InventorySnapshot snapshot;
    snapshot.capacity = inventory.capacity;
    snapshot.slots.resize(inventory.slots.size());

    for (size_t i = 0; i < inventory.slots.size(); ++i) {
        const auto& slot = inventory.slots[i];
        if (!slot.has_value()) {
            continue;
        }

        snapshot.slots[i] = ItemStackSnapshot{
            (*slot)->id,
            (*slot)->quantity
        };
    }

    return snapshot;
}

inline void restoreInventory(Inventory& inventory, const InventorySnapshot& snapshot) {
    inventory.capacity = snapshot.capacity;
    inventory.slots.assign(static_cast<size_t>(snapshot.capacity), std::nullopt);
    inventory.itemMap.clear();

    for (size_t i = 0; i < snapshot.slots.size(); ++i) {
        const auto& slotSnapshot = snapshot.slots[i];
        if (!slotSnapshot.has_value()) {
            continue;
        }
        if (i >= inventory.slots.size()) {
            break;
        }

        std::shared_ptr<Item> item = item_registry::create(slotSnapshot->id);
        if (!item) {
            SDL_Log("Failed to restore inventory item: %s", slotSnapshot->id.c_str());
            continue;
        }

        item->quantity = slotSnapshot->quantity;
        inventory.slots[i] = item;

        auto& entry = inventory.itemMap[slotSnapshot->id];
        entry.total += slotSnapshot->quantity;
        entry.slotIndices.push_back(static_cast<int>(i));
    }
}

inline void copyCommonEntityState(EntitySnapshot& snapshot, const entity& source) {
    snapshot.entityId = source.id;
    snapshot.tileX = source.tileX;
    snapshot.tileY = source.tileY;
    snapshot.frameIndex = source.sprite ? source.sprite->frameIndex : 0;
    snapshot.animationKey = source.sprite ? source.sprite->animationKey : 0;
}

inline EntitySnapshot captureEntity(const entity& source) {
    EntitySnapshot snapshot;
    copyCommonEntityState(snapshot, source);

    if (const auto* machine = dynamic_cast<const Machine*>(&source)) {
        snapshot.kind = EntityKind::Machine;
        snapshot.orientation = static_cast<int>(machine->orientation);
        snapshot.inputInventory = captureInventory(machine->inputInventory);
        snapshot.outputInventory = captureInventory(machine->outputInventory);
        snapshot.workloadApplied = machine->workloadApplied;
        snapshot.isPowered = machine->isPowered;
        snapshot.isStalled = machine->isStalled;
        snapshot.batteryCharge = machine->batteryCharge;

        if (machine->activeRecipe) {
            for (size_t i = 0; i < machine->recipes.size(); ++i) {
                if (&machine->recipes[i] == machine->activeRecipe) {
                    snapshot.activeRecipeIndex = static_cast<int>(i);
                    break;
                }
            }
        }

        return snapshot;
    }

    if (const auto* built = dynamic_cast<const building*>(&source)) {
        snapshot.kind = EntityKind::Building;
        snapshot.orientation = static_cast<int>(built->orientation);
    }

    return snapshot;
}

inline void applyBuildingOrientation(building& target, int orientationValue) {
    int normalized = orientationValue % 4;
    if (normalized < 0) {
        normalized += 4;
    }

    const BuildingOrientation desired = static_cast<BuildingOrientation>(normalized);
    while (target.orientation != desired) {
        target.rotate();
    }
}

inline void restoreCommonEntityState(entity& target, const EntitySnapshot& snapshot) {
    target.tileX = snapshot.tileX;
    target.tileY = snapshot.tileY;
    if (target.sprite) {
        target.sprite->frameIndex = snapshot.frameIndex;
        target.sprite->animationKey = snapshot.animationKey;
    }
    target.calculateDepth();
}

inline entity* restoreEntity(const EntitySnapshot& snapshot) {
    if (snapshot.kind == EntityKind::Machine) {
        building* created = building_registry::createByEntityId(
            snapshot.entityId,
            coordinate{snapshot.tileX, snapshot.tileY}
        );
        auto* machine = dynamic_cast<Machine*>(created);
        if (machine) {
            applyBuildingOrientation(*machine, snapshot.orientation);
            restoreInventory(machine->inputInventory, snapshot.inputInventory);
            restoreInventory(machine->outputInventory, snapshot.outputInventory);
            machine->workloadApplied = snapshot.workloadApplied;
            machine->isPowered = snapshot.isPowered;
            machine->isStalled = snapshot.isStalled;
            machine->batteryCharge = snapshot.batteryCharge;
            machine->activeRecipe = nullptr;
            if (snapshot.activeRecipeIndex >= 0 &&
                snapshot.activeRecipeIndex < static_cast<int>(machine->recipes.size())) {
                machine->activeRecipe = &machine->recipes[static_cast<size_t>(snapshot.activeRecipeIndex)];
            }
            restoreCommonEntityState(*machine, snapshot);
            return machine;
        }
        delete created;
    }

    if (snapshot.kind == EntityKind::Building) {
        building* built = building_registry::createByEntityId(
            snapshot.entityId,
            coordinate{snapshot.tileX, snapshot.tileY}
        );
        if (built) {
            applyBuildingOrientation(*built, snapshot.orientation);
            restoreCommonEntityState(*built, snapshot);
            return built;
        }
    }

    entity* basic = new entity(snapshot.entityId, coordinate{snapshot.tileX, snapshot.tileY});
    restoreCommonEntityState(*basic, snapshot);
    return basic;
}

inline MapSnapshot captureMap(const Map& map) {
    MapSnapshot snapshot;
    snapshot.levelId = map.levelId;
    snapshot.playerSpawn = map.playerSpawn;
    snapshot.exitZoneStartCol = map.exitZoneStartCol;
    snapshot.exitZoneEndCol = map.exitZoneEndCol;
    snapshot.exitZoneStartRow = map.exitZoneStartRow;
    snapshot.exitZoneEndRow = map.exitZoneEndRow;
    snapshot.exitZoneColor = map.exitZoneColor;
    snapshot.exitTargetLevelId = map.exitTargetLevelId;
    snapshot.tiles = map.tiles;
    snapshot.items.reserve(map.items.size());

    for (const entity* item : map.items) {
        if (!item) {
            continue;
        }
        snapshot.items.push_back(captureEntity(*item));
    }

    return snapshot;
}

inline void restoreMap(Map& map, const MapSnapshot& snapshot) {
    map.clearItems();

    map.levelId = snapshot.levelId;
    map.playerSpawn = snapshot.playerSpawn;
    map.exitZoneStartCol = snapshot.exitZoneStartCol;
    map.exitZoneEndCol = snapshot.exitZoneEndCol;
    map.exitZoneStartRow = snapshot.exitZoneStartRow;
    map.exitZoneEndRow = snapshot.exitZoneEndRow;
    map.exitZoneColor = snapshot.exitZoneColor;
    map.exitTargetLevelId = snapshot.exitTargetLevelId;
    map.tiles = snapshot.tiles;
    map.items.reserve(snapshot.items.size());

    for (const auto& itemSnapshot : snapshot.items) {
        entity* restored = restoreEntity(itemSnapshot);
        if (restored) {
            map.items.push_back(restored);
        }
    }
}

} // namespace map_snapshot
