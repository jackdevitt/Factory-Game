#pragma once

#include "item_cost.h"
#include "math/coordinate.h"
#include <functional>
#include <unordered_map>
#include <string>
#include <vector>

class building;

struct BuildingInfo {
    std::string displayName;
    std::string group;
    std::vector<ItemCost> cost;
    std::function<building*(coordinate)> factory;
};

class building_registry {
public:
    static void registerBuilding(const std::string& id, BuildingInfo info) {
        entries()[id] = std::move(info);
    }

    static building* create(const std::string& id, coordinate tile) {
        auto it = entries().find(id);
        if (it == entries().end()) return nullptr;
        return it->second.factory(tile);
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