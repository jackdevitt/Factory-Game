#pragma once

#include "entities/entity.h"
#include "building_registry.h"
#include "item_cost.h"
#include <vector>
#include <string>

enum class BuildingOrientation : int {
    FRONT_LEFT  = 0,
    FRONT_RIGHT = 1,
    BACK_RIGHT  = 2,
    BACK_LEFT   = 3
};

class building : public entity {
public:
    std::vector<ItemCost> cost;
    BuildingOrientation orientation = BuildingOrientation::FRONT_LEFT;

    building(const std::string& id, coordinate tile)
        : entity(id, tile) {
        if (const BuildingInfo* info = building_registry::getInfo(id)) {
            cost = info->cost;
        }
        sprite->animationKey = static_cast<int>(orientation);
    }

    building(const std::string& id, float x, float y)
        : entity(id, x, y) {
        if (const BuildingInfo* info = building_registry::getInfo(id)) {
            cost = info->cost;
        }
        sprite->animationKey = static_cast<int>(orientation);
    }

    virtual void rotate() {
        int next = (static_cast<int>(orientation) + 1) % 4;
        setOrientation(static_cast<BuildingOrientation>(next));
    }

    virtual void setOrientation(BuildingOrientation o) {
        orientation = o;
        sprite->animationKey = static_cast<int>(o);
    }

    virtual bool canPlaceAt(float /*tileX*/, float /*tileY*/) const {
        return true;
    }

    virtual ~building() = default;
};