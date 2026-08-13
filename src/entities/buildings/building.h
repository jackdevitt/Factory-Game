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
    std::string displayName;
    std::string group;
    BuildingOrientation orientation = BuildingOrientation::FRONT_LEFT;

    building(const std::string& id, const std::string& displayName, const std::string& group, 
        std::vector<ItemCost> cost, coordinate tile)
        : entity(id, tile),
          displayName(displayName),
          group(group),
          cost(std::move(cost)) {
        sprite->animationKey = static_cast<int>(orientation);
    }

    virtual void rotate() {
        int next = (static_cast<int>(orientation) + 1) % 4;
        setOrientation(static_cast<BuildingOrientation>(next));
 
        std::swap(footprintTiles.x, footprintTiles.y);
        std::swap(hitboxScalar.x, hitboxScalar.y);
        std::swap(hitboxTransform.x, hitboxTransform.y);
 
        calculateDepth();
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