#pragma once

#include "item_cost.h"
#include "math/coordinate.h"
#include <functional>
#include <unordered_map>
#include <string>
#include <vector>

class building;

struct BuildingInfo {
    std::string entityId;   // the id baked into the building instance itself -
                             // what sprite_registry lookups should use.
    std::string displayName;
    std::string group;
    std::vector<ItemCost> cost;
    std::function<building*(coordinate)> factory;
};

class building_registry {
public:
    // Registers a building type under `id` (the registry key - used for
    // create()/getInfo() lookups, and can differ from the building's own
    // entity id). Reads T::id, T::displayName, T::group, T::cost
    // directly off the type - no instance construction needed.
    //
    //   building_registry::registerBuilding<Furnace>("Furnace");
    //
    template <typename T>
    static void registerBuilding(const std::string& id) {
        BuildingInfo info;
        info.entityId = T::id;
        info.displayName = T::displayName;
        info.group = T::group;
        info.cost = T::cost;
        info.factory = [](coordinate tile) { return new T(tile); };

        entries()[id] = std::move(info);
    }

    // Manual overload, kept for cases where a building's info is
    // constructed dynamically rather than coming from a fixed type
    // (e.g. data-driven/scripted buildings).
    static void registerBuilding(const std::string& id, BuildingInfo info) {
        entries()[id] = std::move(info);
    }

    static building* create(const std::string& id, coordinate tile) {
        auto it = entries().find(id);
        if (it == entries().end()) return nullptr;
        return it->second.factory(tile);
    }

    static building* createByEntityId(const std::string& entityId, coordinate tile) {
        for (const auto& [id, info] : entries()) {
            if (info.entityId == entityId) {
                return info.factory(tile);
            }
        }
        return nullptr;
    }

    static const BuildingInfo* getInfo(const std::string& id) {
        auto it = entries().find(id);
        if (it == entries().end()) return nullptr;
        return &it->second;
    }

    static const std::unordered_map<std::string, BuildingInfo>& all() {
        return entries();
    }

private:
    static std::unordered_map<std::string, BuildingInfo>& entries() {
        static std::unordered_map<std::string, BuildingInfo> map;
        return map;
    }
};
