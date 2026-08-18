#pragma once
#include "building.h"

class placeholder_building : public building {
public:
    static inline const std::string id = "Placeholder_Building";
    static inline const std::string displayName = "Placeholder Building";
    static inline const std::string group = "placeholders";
    static inline const std::vector<ItemCost> cost = { {"iron", 100}, {"copper", 50} };

    explicit placeholder_building(coordinate tile)
        : building(id, displayName, group, cost, tile) {}
};